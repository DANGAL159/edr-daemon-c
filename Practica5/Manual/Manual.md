<div align="center">
    <img src="https://upload.wikimedia.org/wikipedia/commons/4/4a/Usac_logo.png" width="150" alt="Logo USAC">
    <br><br>
    <strong>UNIVERSIDAD DE SAN CARLOS DE GUATEMALA</strong><br>
    FACULTAD DE INGENIERÍA<br>
    ESCUELA DE CIENCIAS Y SISTEMAS<br>
    SISTEMAS OPERATIVOS 2<br>
    <br><br><br><br><br><br>
    <h1>PRÁCTICA 5</h1>
    <h2>Creación de una nueva llamada al sistema</h2>
    <br><br><br><br><br><br>
    <strong>Daniel Abraham Gálvez Solorzano</strong><br>
    Carnet: 202203361<br>
    <br>
    <strong>Auxiliar:</strong> Javier Alejandro Avila Flores <br>
    <br><br><br><br>
    Guatemala, 2 de marzo de 2026
</div>

<div style="page-break-after: always;"></div>

# Manual Técnico: Creación de una Nueva Llamada al Sistema

## Resumen Ejecutivo
El presente informe técnico documenta el diseño, implementación y validación de una llamada al sistema (syscall) personalizada denominada `sys_get_process_info` en el kernel de Linux. Esta práctica aborda la creación de estructuras de datos compartidas entre el espacio de kernel y el espacio de usuario, permitiendo extraer información crítica de los procesos (PID, nombre, tiempo de ejecución, uso de memoria, estado y prioridad) mediante la lectura de las estructuras internas `task_struct` y `mm_struct`. El desarrollo incluye el soporte para procesamiento por lotes (arrays), registro de auditoría en `dmesg` y automatización de reportes mediante un script Bash, validando todo el ecosistema con un programa cliente escrito en C.

## Introducción

La extensión de las capacidades del sistema operativo mediante la adición de nuevas llamadas al sistema es una tarea avanzada que requiere un conocimiento profundo de la gestión de memoria y la seguridad. Este manual técnico documenta la creación de un canal de comunicación directo y seguro entre las aplicaciones de usuario y el núcleo del sistema.

### Contexto Técnico
El kernel de Linux expone un conjunto limitado y controlado de funciones a través de la interfaz de syscalls. Para obtener información detallada sobre un proceso específico, los administradores suelen recurrir al sistema de archivos virtual `/proc/`. Sin embargo, implementar una syscall directa para esta tarea reduce la sobrecarga de Entrada/Salida (I/O) al acceder directamente a los descriptores de procesos en memoria RAM.

### Propósito Educativo
Esta práctica tiene como finalidad:
- Comprender la transferencia segura de datos entre *Kernel Space* y *User Space* utilizando funciones como `copy_to_user`.
- Analizar cómo el kernel almacena y administra la información de los procesos activos.
- Fortalecer habilidades de programación en C orientada a sistemas a bajo nivel.
- Desarrollar criterios para la validación de parámetros de entrada para prevenir caídas del sistema (Kernel Panics).

### Alcance y Limitaciones
**Incluye:**
- Definición de cabeceras (`.h`) personalizadas en el árbol del kernel.
- Implementación de `sys_get_process_info` con soporte para arreglos de procesos (procesamiento en lote).
- Integración de parámetros adicionales: prioridad y estado del proceso.
- Automatización de consultas y reportes en espacio de usuario.

**No incluye:**
- Modificación de procesos o alteración de su estado de ejecución.
- Soporte para arquitecturas distintas a x86_64.

### Advertencias de Seguridad
> **Importante:** La modificación del kernel conlleva riesgos significativos. Este procedimiento debe ejecutarse exclusivamente en máquinas virtuales o entornos de prueba aislados. Nunca aplique estos cambios en sistemas de producción sin validación exhaustiva, pruebas de regresión y respaldo completo del sistema.

### Estructura del Documento
1. **Objetivos:** Metas generales y específicas de la práctica.
2. **Aspectos Técnicos:** Herramientas, versiones y dependencias requeridas.
3. **Desarrollo:** Paso a paso de la preparación, modificación y compilación.
4. **Pruebas y Evidencias:** Validación funcional y análisis de rendimiento.
5. **Conclusiones:** Hallazgos, aprendizajes y recomendaciones finales.

## Descripción del Proyecto
El proyecto consiste en dotar al sistema operativo de una nueva herramienta de introspección. Se modificó el kernel de Linux (versión 6.12.69) para agregar la syscall `sys_get_process_info`. Esta función recibe un arreglo de PIDs desde una aplicación de usuario, localiza las estructuras correspondientes dentro del kernel, extrae metadatos vitales (incluyendo conversiones de tiempo a milisegundos y páginas de memoria a Kilobytes), y retorna de forma segura un arreglo de estructuras con la información recopilada. Se complementa con un entorno de validación en espacio de usuario que formatea e imprime los resultados en consola.

## Objetivos

### Objetivo General
Diseñar e implementar una llamada al sistema (syscall) personalizada en el kernel de Linux, que pueda ser invocada desde un programa de usuario de forma segura y eficiente para obtener telemetría de procesos.

### Objetivos Específicos
* Definir una estructura de datos compartida (`struct process_info`) en las cabeceras del kernel.
* Implementar la función `sys_get_process_info` extrayendo datos de `task_struct` y `mm_struct`.
* Garantizar la seguridad de la memoria utilizando `get_user` y `copy_to_user`.
* **(Extensión Lograda):** Ampliar la syscall para recibir un array de PIDs y devolver un array de structs.
* **(Extensión Lograda):** Incluir parámetros adicionales en la consulta (estado y prioridad).
* **(Extensión Lograda):** Registrar los accesos a la syscall en el log del kernel (`dmesg`) para propósitos de depuración.
* **(Extensión Lograda):** Crear un script adicional en Bash que consulte automáticamente varios procesos clave y genere un reporte de texto.

## Aspectos Técnicos

### Entorno de Desarrollo
* **Sistema Operativo Host/VM:** Debian 13 (Trixie).
* **Versión del Kernel Objetivo:** `linux-6.12.69`.
* **Lenguaje:** `C`, `Bash`.
* **Herramientas de Construcción:** `gcc`, `make`, `build-essential`.
* **Utilidades de Depuración:** `dmesg`, `uname -r`, `kallsyms`.

## Desarrollo de la Práctica

### 1. Preparación del Entorno

#### A. Activación de usuario sudo en debian

```bash
# Acceder como Superusuario (ingresar contraseña de root cuando se solicite)
su -

# Actualizar repositorios e instalar sudo
apt update && apt install sudo -y

# Añadir tu usuario al grupo sudo (reemplaza 'tu_usuario' con tu usuario real)
usermod -aG sudo tu_usuario

# Verificar que el usuario fue añadido al grupo
groups tu_usuario
# Salida esperada: tu_usuario : tu_usuario sudo
```

```bash
# Aplicar los cambios: reiniciar o cerrar sesión
sudo reboot
```

```bash
# Verificar que sudo funciona correctamente
sudo whoami
# Salida esperada: root 
```

#### B. Instalación de SSH-Server
Para permitir la conexión remota a la máquina virtual (útil para trabajar desde el host con VS Code, transferir archivos o ejecutar comandos sin abrir la ventana de VirtualBox/VM-ware), se instaló y configuró el servicio SSH:

```bash
# Instalar el servidor OpenSSH
sudo apt install openssh-server -y

# Verificar que el servicio está activo
sudo systemctl status ssh

# Habilitar el servicio para que inicie automáticamente al arrancar
sudo systemctl enable ssh

# (Opcional) Permitir conexión root por SSH - SOLO para entornos de desarrollo
sudo nano /etc/ssh/sshd_config
# Cambiar: PermitRootLogin yes
# Luego reiniciar el servicio:
sudo systemctl restart ssh
```

```bash
# Verificar la IP de la VM para conectarse desde el host
ip a show eth0 | grep inet
# Salida típica: inet 192.168.1.50/24
```

```bash
# Desde una terminal en tu sistema anfitrión:
ssh tu_usuario@192.168.1.50
```

#### C. Instalaciones previas necesarias

Para garantizar el correcto proceso de construcción del kernel, fue imperativo preparar el sistema operativo anfitrión (Debian 13) con la cadena de herramientas (toolchain) y las bibliotecas de desarrollo requeridas. Se ejecutó el siguiente comando para satisfacer todas las dependencias:

```bash
sudo apt update && sudo apt upgrade -y
sudo apt install build-essential gcc make gdb libncurses-dev flex bison libssl-dev libelf-dev bc dwarves wget nano gawk strace curl -y
```

- Compiladores y Construcción: `build-essential`, `gcc`, `make`.
- Depuración y Análisis: `gdb`, `strace`.
- Procesamiento de Texto y Análisis Léxico: `gawk`, `flex`, `bison`.
- Bibliotecas del Kernel: `libncurses-dev` (para menús de configuración), `libssl-dev` (criptografía), `libelf-dev` (manejo de binarios ELF).

#### D. Verificación de herramientas instaladas
Crear un script en Bash para verificar que todas las herramientas están instaladas correctamente.

1. Crea un archivo llamado `verificar_entorno.sh` en la raíz `/home/user`:
```bash
nano verificar_entorno.sh
```

2. Pega este código dentro:
```bash
#!/bin/bash
echo "=== Verificación de Entorno de Compilación ==="
echo "[1] Versión de GCC:"
gcc --version | head -n 1
echo "[2] Versión de Make:"
make --version | head -n 1
echo "[3] Versión de Flex:"
flex --version | head -n 1
echo "[4] Versión de Bison:"
bison --version | head -n 1
echo "[5] Versión de GDB:"
gdb --version | head -n 1
echo "[6] Versión de Strace:"
strace -V 2>&1 | head -n 1
echo "[7] Bibliotecas de Desarrollo:"
dpkg -l | grep -E "libncurses-dev|libssl-dev|libelf-dev" | awk '{print $2, $3}'
echo "============================================="
echo "Si ves las versiones arriba, tu entorno está listo."
```

3. Guárdalo, dale permisos de ejecución y córrelo:
```bash
chmod +x verificar_entorno.sh
./verificar_entorno.sh
```
![alt text](/Practica5/Manual/images/verificar-entorno.png)

#### E. Descarga del Kernel 6.12.69

1. Descarga el código fuente usando `wget` en la raíz `/home/user`:
```bash
wget https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.12.69.tar.xz
```

2. Descomprime el archivo (esto tomará un par de minutos):
```bash
tar -xvf linux-6.12.69.tar.xz
```

3. Ingresa a la carpeta del código fuente:
```bash
cd linux-6.12.69
```

### 2. Directorios utilizados explicados
La modificación del kernel requiere navegar por su extenso árbol de código fuente. A continuación, se detallan las rutas específicas que fueron alteradas durante esta práctica, tomando como raíz el directorio del código fuente descargado (`linux-6.12.69/`):

`include/linux/process_info.h`: Nuevo archivo de cabecera creado exclusivamente para este proyecto. Define la estructura de datos que empaqueta la información del proceso. Debe residir aquí para ser accesible tanto por el kernel como por la API exportada a los programas de usuario.

`kernel/sys.c`: Archivo que alberga la implementación lógica de la nueva syscall (`SYSCALL_DEFINE3`). Aquí se utilizan las funciones internas del kernel para localizar los PIDs y extraer los tiempos y memoria.

`arch/x86/entry/syscalls/syscall_64.tbl`: Tabla de asignación de llamadas al sistema. Se modificó para registrar el número único de nuestra syscall, enlazando el número de interrupción con la función en C.

`include/linux/syscalls.h`: Archivo de cabeceras que actúa como un índice global de las llamadas al sistema disponibles. Se añadió el prototipo de la nueva función para garantizar que el compilador resuelva las referencias correctamente.

`Makefile` (Raíz): Archivo central de configuración de la herramienta make. Se editó para modificar la variable EXTRAVERSION, lo que permite añadir un sufijo personalizado al nombre final de la compilación del kernel (ej. -DanielGalvez-202203361).

### 3. Creación de la Estructura de Datos (Cabecera)
Para estandarizar la comunicación entre el kernel y el usuario, se creó el archivo `include/linux/process_info.h` que contiene el `struct` con los campos obligatorios y opcionales requeridos:

```c
#ifndef _LINUX_PROCESS_INFO_H
#define _LINUX_PROCESS_INFO_H

#include <linux/types.h> // Para pid_t y otros tipos de datos estándar

struct process_info {
    char name[16];          
    pid_t pid;              
    unsigned long time_ms;  
    unsigned long mem_kb;   
    unsigned int state;     /* OPCIONAL: Estado del proceso */
    int priority;           /* OPCIONAL: Prioridad del proceso */
};

#endif
```

### 4. Implementación de la Syscall (sys_get_process_info)
Se editó el archivo `kernel/sys.c`, agregando en la parte superior las dependencias necesarias (`<linux/process_info.h>`, `<linux/uaccess.h>`, etc.). 

```c
#include <linux/process_info.h>  /* Nuestro struct personalizado */
#include <linux/pid.h>           /* Para buscar PIDs */
#include <linux/sched.h>         /* Para task_struct */
#include <linux/mm.h>            /* Para leer la memoria */
#include <linux/jiffies.h>       /* Para calcular el tiempo */
#include <linux/uaccess.h>       /* CRÍTICO: Para copy_to_user */
#include <linux/timekeeping.h>   /* Para ktime_get_ns() */
#include <linux/sched/mm.h>      /* Para get_task_mm() */
```

Al final del archivo, se implementó la lógica principal con soporte para arreglos y validación de seguridad:

**Métodos de la API del Kernel Utilizados:**
Para extraer la información solicitada desde el espacio de kernel, la syscall hace uso de las siguientes funciones y macros internas de Linux:
* `find_task_by_vpid()`: Permite localizar el descriptor del proceso (`task_struct`) a partir de su identificador numérico (PID). Se envuelve en `rcu_read_lock()` para garantizar que la estructura no sea destruida por otro hilo mientras se lee.
* `get_task_comm()`: Extrae de forma segura el nombre del ejecutable asociado al proceso y lo almacena en nuestro arreglo de caracteres.
* `ktime_get_ns()`: Obtiene el tiempo actual del sistema en nanosegundos. Al restarle `task->start_time`, se obtiene el tiempo de ejecución absoluto, el cual se divide entre un millón para retornarlo en milisegundos.
* `get_task_mm()` y `get_mm_rss()`: Obtienen el descriptor de memoria (`mm_struct`) del proceso y calculan el "Resident Set Size" (RSS) en páginas de memoria. Se multiplica por `PAGE_SIZE` y se divide entre 1024 para entregar el valor legible en Kilobytes.

```c
SYSCALL_DEFINE3(get_process_info, pid_t __user *, pids, int, num_pids, struct process_info __user *, info_array)
{
    struct task_struct *task;
    struct process_info kinfo;
    struct mm_struct *mm;
    pid_t current_pid;
    int i;
    int success_count = 0;

    /* Validacion de seguridad (evitar ataques pidiendo millones de PIDs) */
    if (num_pids <= 0 || num_pids > 100) {
        return -EINVAL;
    }

    /* OPCIONAL: Registro en dmesg */
    printk(KERN_INFO "sys_get_process_info invocada para buscar %d procesos en lote\n", num_pids);

    /* Iterar sobre el array de PIDs que nos envió el usuario */
    for (i = 0; i < num_pids; i++) {
        /* Leer un PID del array del usuario */
        if (get_user(current_pid, &pids[i])) return -EFAULT;

        rcu_read_lock();
        task = find_task_by_vpid(current_pid);
        
        if (!task) {
            rcu_read_unlock();
            /* Si no existe, llenamos el pid con -1 para que el usuario lo sepa */
            kinfo.pid = -1;
            if (copy_to_user(&info_array[i], &kinfo, sizeof(struct process_info))) return -EFAULT;
            continue;
        }
        
        /* Extraer informacion obligatoria */
        get_task_comm(kinfo.name, task);
        kinfo.pid = task->pid;
        kinfo.time_ms = (ktime_get_ns() - task->start_time) / 1000000;
        
        /* Extraer informacion opcional */
        kinfo.state = task->__state; 
        kinfo.priority = task->prio;

        /* Calcular memoria */
        mm = get_task_mm(task);
        if (mm) {
            kinfo.mem_kb = (get_mm_rss(mm) * PAGE_SIZE) / 1024;
            mmput(mm);
        } else {
            kinfo.mem_kb = 0;
        }
        rcu_read_unlock();

        /* Escribir este struct en la posicion 'i' del array del usuario */
        if (copy_to_user(&info_array[i], &kinfo, sizeof(struct process_info))) {
            return -EFAULT;
        }
        success_count++;
    }

    return success_count; /* Retornar cantidad de PIDs encontrados */
}
```

### 5. Registro y Enlace de la Syscall
Se asignó el siguiente identificador numérico disponible en la tabla de syscalls (`arch/x86/entry/syscalls/syscall_64.tbl`):`

```c
464    common  get_process_info        sys_get_process_info
```

Seguidamente, se registró la firma de la función al final del archivo `include/linux/syscalls.h`:

```c
struct process_info;
asmlinkage long sys_get_process_info(pid_t __user *pids, int num_pids, struct process_info __user *info_array);
```

### 6. Compilación e Instalación
Para aplicar las modificaciones, se forzó la actualización de los archivos alterados mediante el comando touch y se recompiló el núcleo optimizando el uso de núcleos de procesamiento:

```bash
# Copiar la configuración del kernel en ejecución como base
cp /boot/config-$(uname -r) .config

# Generar configuración mínima basada en módulos cargados
make localmodconfig

# Deshabilitar verificación de claves de firmado del kernel
scripts/config --disable SYSTEM_TRUSTED_KEYS
scripts/config --disable SYSTEM_REVOCATION_KEYS

# Deshabilitar información de debug BTF (BPF Type Format)
scripts/config --disable DEBUG_INFO_BTF

# Limpiar valores de cadenas de claves
scripts/config --set-str SYSTEM_TRUSTED_KEYS ""
scripts/config --set-str SYSTEM_REVOCATION_KEYS ""

# Actualiza la hora de modificación del archivo asegurando su compilación
touch kernel/sys.c
touch include/linux/syscalls.h

# Compilación paralela con medición de tiempo
time make -j$(nproc)

# Instalación de módulos en /lib/modules/
sudo make modules_install

# Instalación de la imagen del kernel en /boot/
sudo make install
```

Se verificó la inyección exitosa revisando el archivo System.map o /proc/kallsyms antes del reinicio

```bash
# Busca si la función sí está dentro del mapa del núcleo recién creado (si no devuelve nada existe un error en kernel/sys.c)
grep get_process_info System.map

# Verifica que el kernel haya guardado la función  (si no devuelve una dirección de memoria hubo un problema en kernel/sys.c o arch/x86/entry/syscalls/syscall_64.tbl)
sudo cat /proc/kallsyms | grep sys_get_process_info

# Reiniciar el sistema
sudo reboot
```

- Proceso de compilación del kernel modificado
![alt text](/Practica5/Manual/images/compile-install.png)

- Menú de arranque GRUB mostrando "Advanced options for Debian GNU/Linux" (Sin realizar estos pasos no funciona ya que el grub siempre escoge el kernel mas actual)
![alt text](/Practica5/Manual/images/grub/search-kernel.png)

- Selección manual del kernel modificado (versión 6.12.69) desde el menú avanzado de GRUB
![alt text](/Practica5/Manual/images/grub/select-kernel.png)

- Verificación del kernel activo en ejecución
![alt text](/Practica5/Manual/images/grub/show-kernel.png)

### Pruebas y Evidencias

Una vez iniciado el sistema con el nuevo núcleo, se procedió a validar el funcionamiento con herramientas desarrolladas en el espacio de usuario.

#### Programa de Usuario en C (Procesamiento en Lote)
Se desarrolló `test_info_array.c`, un programa que toma múltiples PIDs como argumentos, prepara los arreglos de memoria correspondientes, e invoca la syscall una única vez para minimizar los cambios de contexto.

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>

#define SYS_GET_PROCESS_INFO 464 

struct process_info {
    char name[16];
    pid_t pid;
    unsigned long time_ms;
    unsigned long mem_kb;
    unsigned int state;
    int priority;
};

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Uso: %s <PID1> <PID2> ... <PID_N>\n", argv[0]);
        return 1;
    }

    int num_pids = argc - 1;
    pid_t pids[num_pids];
    struct process_info infos[num_pids];

    /* Llenar el array de PIDs desde los argumentos */
    for (int i = 0; i < num_pids; i++) {
        pids[i] = atoi(argv[i + 1]);
    }

    /* Enviar ambos arrays al kernel con UNA SOLA llamada */
    long encontrados = syscall(SYS_GET_PROCESS_INFO, pids, num_pids, infos);

    if (encontrados < 0) {
        perror("Error critico en la syscall");
        return 1;
    }

    printf("=== LECTURA EN LOTE COMPLETADA (%ld/%d encontrados) ===\n\n", encontrados, num_pids);

    for (int i = 0; i < num_pids; i++) {
        if (infos[i].pid == -1) {
            printf("[-] PID %d no existe o ya murio.\n\n", pids[i]);
        } else {
            printf("[+] PID: %d | Nombre: %s\n", infos[i].pid, infos[i].name);
            printf("    Tiempo: %lu ms | Memoria: %lu KB\n", infos[i].time_ms, infos[i].mem_kb);
            printf("    Estado: %u | Prioridad: %d\n\n", infos[i].state, infos[i].priority);
        }
    }

    return 0;
}
```

Comandos para generar el compilar y ejecutar

```bash
gcc test_info_array.c -o test_info_array
./test_info_array x, ...
```

![alt text](/Practica5/Manual/images/evidencias/test_info_array.png)


#### Automatización y Reportes (Script Bash)
Para cumplir con los requerimientos de extensión, se programó un script (`generar_reporte.sh`) que interactúa con el binario en C para consultar procesos críticos del sistema (como el PID 1) y exportar los resultados a un archivo de texto.

```bash
#!/bin/bash
# Este script cumple el opcional de reportes automaticos

ARCHIVO_SALIDA="reporte_procesos.txt"

echo "======================================" > $ARCHIVO_SALIDA
echo "  REPORTE AUTOMATICO DE PROCESOS" >> $ARCHIVO_SALIDA
echo "  Fecha: $(date)" >> $ARCHIVO_SALIDA
echo "======================================" >> $ARCHIVO_SALIDA
echo "" >> $ARCHIVO_SALIDA

# Consultaremos el PID 1 (init), 2 (kthreadd) y nuestro propio shell ($$)
PIDS_A_CONSULTAR="1 2 $$"

echo "-> Consultando los siguientes PIDs: $PIDS_A_CONSULTAR"
./test_info_array $PIDS_A_CONSULTAR >> $ARCHIVO_SALIDA

echo "¡Reporte generado exitosamente en '$ARCHIVO_SALIDA'!"
cat $ARCHIVO_SALIDA
```

Comandos para dar permisos de ejecución y correr el programa

```bash
chmod +x generar_reporte.sh
./generar_reporte.sh
```

![alt text](/Practica5/Manual/images/evidencias/generar_reporte.png)


#### Verificación de Logs del Kernel
Se comprobó la bitácora del sistema para confirmar que la syscall registró su ejecución de manera adecuada en el anillo de mensajes del núcleo.

```bash
sudo dmesg | grep "sys_get_process_info" | tail -n 5
```

![alt text](/Practica5/Manual/images/evidencias/logs.png)


## Problemas Encontrados y Soluciones Adoptadas

Durante la fase de desarrollo e implementación de la llamada al sistema, se presentaron los siguientes retos técnicos que fueron resueltos exitosamente:

**1. Error de compilación por tipos de datos desconocidos:**
* **Problema:** Al compilar el kernel, el proceso falló con el error fatal `unknown type name 'pid_t'` dentro del archivo `process_info.h`.
* **Causa:** El compilador no reconocía el tipo de dato `pid_t` porque nuestra cabecera personalizada no estaba enlazada con las definiciones estándar del núcleo.
* **Solución:** Se incluyó explícitamente la directiva `#include <linux/types.h>` al inicio de `process_info.h` para proveer la definición del tipo al compilador.

**2. Error de "Function not implemented" (ENOSYS) en espacio de usuario:**
* **Problema:** Al ejecutar el primer prototipo de `test_info.c`, el programa retornaba un error indicando que la función no estaba implementada, a pesar de que el kernel había compilado "sin errores".
* **Causa:** Debido a la naturaleza incremental de la herramienta `make`, esta no detectó las modificaciones realizadas en `kernel/sys.c` ni en la tabla de syscalls, empaquetando un núcleo sin la nueva función inyectada.
* **Solución:** Se forzó la actualización de las marcas de tiempo de los archivos modificados utilizando el comando `touch kernel/sys.c include/linux/syscalls.h`. Posteriormente, se recompiló y se verificó la correcta inyección leyendo el mapa de símbolos del núcleo mediante `grep get_process_info System.map` antes de proceder con la instalación y el reinicio.

**3. Variables huérfanas generando advertencias:**
* **Problema:** El compilador generó un `warning` indicando `unused variable 'runtime_jiffies'`.
* **Causa:** En las versiones iniciales del código se planificó usar *jiffies* para calcular el tiempo, pero la implementación final se optimizó usando `ktime_get_ns()`, dejando la variable sin uso.
* **Solución:** Se limpió el código eliminando la declaración sobrante para mantener una compilación estricta y limpia, una buena práctica en la programación del kernel.


## Análisis y Conclusiones

**Aislamiento y Seguridad de Memoria:** Se evidenció que el kernel y las aplicaciones de usuario residen en espacios de memoria virtual separados. No es posible retornar un puntero directo desde el kernel al usuario; fue estrictamente necesario utilizar las macros de la API del kernel (`get_user` y `copy_to_user`) para transferir los arreglos de PIDs y los resultados sin provocar violaciones de segmento (Segmentation Faults).

**Estructuras de Datos Internas:** La práctica permitió explorar cómo el sistema operativo abstrae los procesos. Se comprendió que la información vital está dividida: los metadatos de planificación y estado se encuentran en el `task_struct`, mientras que las estadísticas de consumo de RAM deben extraerse del `mm_struct` gestionando adecuadamente los contadores de referencias para evitar fugas de memoria.

**Eficiencia del Procesamiento por Lotes:** La extensión implementada para recibir múltiples PIDs en una sola llamada demostró ser una optimización arquitectónica significativa. Al reducir la cantidad de veces que la CPU debe realizar un cambio de contexto (Context Switch) de Modo Usuario a Modo Kernel, se minimizó el overhead asociado a las interrupciones de software, lo cual es crítico en aplicaciones de monitoreo masivo de sistemas.