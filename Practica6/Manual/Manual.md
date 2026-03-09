<div align="center">
    <img src="https://upload.wikimedia.org/wikipedia/commons/4/4a/Usac_logo.png" width="150" alt="Logo USAC">
    <br><br>
    <strong>UNIVERSIDAD DE SAN CARLOS DE GUATEMALA</strong><br>
    FACULTAD DE INGENIERÍA<br>
    ESCUELA DE CIENCIAS Y SISTEMAS<br>
    SISTEMAS OPERATIVOS 2<br>
    <br><br><br><br><br><br>
    <h1>PRÁCTICA 6</h1>
    <h2>Monitoreo de procesos en tiempo real mediante syscalls y visualización gráfica</h2>
    <br><br><br><br><br><br>
    <strong>Daniel Abraham Gálvez Solorzano</strong><br>
    Carnet: 202203361<br>
    <br>
    <strong>Auxiliar:</strong> Javier Alejandro Avila Flores <br>
    <br><br><br><br>
    Guatemala, 16 de marzo de 2026
</div>

<div style="page-break-after: always;"></div>

# Manual Técnico: Sistema de Monitoreo de Procesos a Nivel Kernel

## Resumen Ejecutivo
El presente informe documenta el diseño e implementación de un sistema integral de monitoreo de recursos y procesos en tiempo real para entornos GNU/Linux. El proyecto adopta una arquitectura de tres capas (Kernel, Backend en C y Frontend Web) para extraer, procesar y visualizar métricas críticas del sistema operativo. Se desarrollaron e integraron llamadas al sistema (syscalls) personalizadas capaces de extraer telemetría de la memoria RAM, el uso de la partición Swap, la tasa de fallos de página y un ranking de los procesos con mayor consumo de recursos, exponiendo esta información a través de una API HTTP implementada desde cero en lenguaje C hacia un Dashboard interactivo.

## Introducción
El monitoreo del rendimiento es un pilar fundamental en la administración de sistemas operativos y la ingeniería de confiabilidad (SRE). Las herramientas de espacio de usuario tradicionales suelen tener latencias o sobrecargas derivadas de la lectura constante de archivos en el pseudo-sistema de archivos `/proc/`. 

### Contexto Técnico
Esta práctica demuestra cómo extraer métricas vitales directamente desde las estructuras internas del kernel de Linux (como `sysinfo`, `task_struct`, y los contadores globales del nodo de memoria) minimizando el overhead. Se reutiliza la llamada al sistema de inspección de procesos individuales (Práctica 5) y se introduce una nueva syscall para obtener instantáneas globales del estado del sistema.

### Propósito Educativo
- Diseñar e implementar arquitecturas cliente-servidor de bajo nivel.
- Comprender la gestión de la memoria física y virtual en Linux (páginas activas, inactivas, caché y swap).
- Desarrollar servidores HTTP concurrentes o iterativos en C usando Sockets POSIX.
- Integrar tecnologías web (Frontend) con servicios del sistema operativo.

### Alcance
El sistema cubre la recolección de memoria (usada, libre, caché, swap), tasa de fallos de página (menores y mayores), estados de páginas (activas/inactivas) y el "Top 5" de procesos por consumo de RAM. No incluye el control (matar/suspender) de dichos procesos por motivos de seguridad.

## Objetivos

### Objetivo General
Desarrollar un sistema de monitoreo y análisis de procesos a nivel kernel capaz de recolectar métricas del sistema relacionadas con el uso de memoria y presentar la información en una interfaz gráfica en tiempo real.

### Objetivos Específicos
* Implementar la syscall `sys_get_system_monitor` para obtener métricas globales de memoria y procesos.
* Reutilizar la syscall `sys_get_process_info` para la consulta detallada de un PID específico.
* Desarrollar un programa intermediario (Daemon) en C que invoque periódicamente las syscalls y estructure la información en formato JSON.
* Implementar un servidor Backend capaz de exponer los archivos JSON a través de una red local.
* Construir un Dashboard Web en la máquina host que consuma los datos vía HTTP y los visualice en gráficas dinámicas.

## Arquitectura del Sistema y Flujo de Datos

El proyecto se diseñó bajo un modelo estricto de separación de responsabilidades en tres capas fundamentales:

1. **Kernel Modificado (Capa de Extracción - Máquina Virtual):**
   Posee las syscalls `sys_get_process_info` (PID 464) y `sys_get_system_monitor` (PID 465). Se encarga de la recolección segura de datos desde las estructuras protegidas de memoria.

2. **Backend Intermediario (Capa de Procesamiento - Máquina Virtual):**
   Compuesta por dos elementos en C:
   * **Daemon de Monitoreo (`daemon_monitor.c`):** Un proceso en bucle infinito que invoca la syscall global cada 2 segundos, traduce los structs de C a formato texto estructurado (JSON) y los escribe a disco.
   * **Servidor HTTP (`backend.c`):** Un servidor de Sockets que escucha en el puerto 5000. Atiende peticiones GET del frontend, despachando el archivo `metrics.json` o ejecutando bajo demanda la consulta de un PID específico, inyectando cabeceras CORS para habilitar la comunicación cross-origin.

3. **Frontend Dashboard (Capa de Presentación - Máquina Host):**
   Una Single Page Application (SPA) construida con HTML puro, estilizada con Tailwind CSS y potenciada por Chart.js. Realiza peticiones asíncronas (`fetch`) al servidor en la máquina virtual, actualizando el DOM y repintando las gráficas sin recargar la página.

## Aspectos Técnicos

### Entorno de Desarrollo
* **Sistema Operativo Host/VM:** Debian 13 (Trixie).
* **Versión del Kernel Objetivo:** `linux-6.12.69`.
* **Lenguaje:** `C`, `Bash`, `HTML/JS`. 
* **Herramientas de Construcción:** `gcc`, `make`, `build-essential`.
* **Utilidades de Depuración:** `dmesg`, `uname -r`, `kallsyms`.
* **Librerías Web:** Tailwind CSS (diseño), Chart.js (gráficas).
* **Herramientas de Red:** Sockets POSIX (AF_INET, SOCK_STREAM).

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

#### F. Verificación de que la máquina virtual tenga una IP disponible

1. Ejecuta el comando para visualizar la configuración de red:
```bash
ip addr

```

2. Verifica que aparezca una dirección IPv4 válida tipo `192.168.x.x` o `10.x.x.x` (descarta `127.0.0.1` o `169.254.x.x`).

3. Si la VM está configurada en **NAT**, cámbiala a **Adaptador Puente (Bridged)** desde los ajustes de Red del virtualizador para que obtenga una IP directa de tu red física.

4. (Opcional) Si no aparece IP, fuerza la renovación con:
```bash
sudo dhclient -v

```

### 2. Directorios utilizados explicados
La modificación del kernel requiere navegar por su extenso árbol de código fuente. A continuación, se detallan las rutas específicas que fueron alteradas durante esta práctica, tomando como raíz el directorio del código fuente descargado (`linux-6.12.69/`):

`include/linux/process_info.h`: Nuevo archivo de cabecera creado exclusivamente para este proyecto. Define la estructura de datos que empaqueta la información del proceso. Debe residir aquí para ser accesible tanto por el kernel como por la API exportada a los programas de usuario.

`include/linux/sys_monitor.h`: Nuevo archivo de cabecera creado exclusivamente para este proyecto. Define la estructura de datos que empaqueta la información del sistema. Debe residir aquí para ser accesible tanto por el kernel como por la API exportada a los programas de usuario.

`kernel/sys.c`: Archivo que alberga la implementación lógica de la nueva syscall (`SYSCALL_DEFINE1`). Aquí se utilizan las funciones internas del kernel para localizar los PIDs y extraer los tiempos, páginas y memoria.

`arch/x86/entry/syscalls/syscall_64.tbl`: Tabla de asignación de llamadas al sistema. Se modificó para registrar el número único de nuestra syscall, enlazando el número de interrupción con la función en C.

`include/linux/syscalls.h`: Archivo de cabeceras que actúa como un índice global de las llamadas al sistema disponibles. Se añadió el prototipo de la nueva función para garantizar que el compilador resuelva las referencias correctamente.

`Makefile` (Raíz): Archivo central de configuración de la herramienta make. Se editó para modificar la variable EXTRAVERSION, lo que permite añadir un sufijo personalizado al nombre final de la compilación del kernel (ej. -DanielGalvez-202203361).


### 2. Implementación en el Kernel (Fase 1)

#### Creación de las Estructuras de Datos
Se definió el archivo de cabecera `include/linux/sys_monitor.h` para establecer el contrato de datos entre el kernel y el espacio de usuario:

```c
#ifndef _LINUX_SYS_MONITOR_H
#define _LINUX_SYS_MONITOR_H

#include <linux/types.h>

/* Estructura para almacenar los procesos que más consumen */
struct top_process {
    char name[16];              // Nombre del proceso (task_struct->comm)
    pid_t pid;                  // PID del proceso
    unsigned long mem_percent;  // Porcentaje de memoria usada por el proceso (calculado como mem_kb / total_mem_kb * 100)
};

/* Estructura para las métricas globales del sistema */
struct system_metrics {
    unsigned long mem_usada_kb;         // Memoria usada en KB
    unsigned long mem_libre_kb;         // Memoria libre en KB
    unsigned long mem_cache_kb;         // Memoria en cache en KB
    unsigned long swap_usada_kb;        // Swap usada en KB
    unsigned long fallos_menores;       // Cantidad de fallos de página menores
    unsigned long fallos_mayores;       // Cantidad de fallos de página mayores
    unsigned long paginas_activas;      // Cantidad de páginas activas
    unsigned long paginas_inactivas;    // Cantidad de páginas inactivas
    struct top_process procesos_top[5]; /* Top 5 procesos */
};

#endif

```

#### Inyección de la Syscall
Se modificó kernel/sys.c para incorporar la lógica de recolección de memoria. Se utilizaron los siguientes métodos de la API del Kernel:

- `si_meminfo()` y `si_swapinfo()`: Para obtener métricas generales de RAM y Swap.
- `global_node_page_state()`: Para contabilizar las páginas de caché, activas e inactivas.
- `all_vm_events()`: Para extraer los contadores globales de fallos de página (Page Faults).
- `for_each_process(task)`: Para iterar sobre el árbol completo de procesos y encontrar a los mayores consumidores mediante un algoritmo de inserción ordenada.

```c
SYSCALL_DEFINE1(get_system_monitor, struct system_metrics __user *, metrics)
{
    struct system_metrics kmetrics;
    struct sysinfo i;
    unsigned long event[NR_VM_EVENT_ITEMS];
    struct task_struct *task;
    struct mm_struct *mm;
    unsigned long total_ram_pages;
    int j;

    /* 1. Obtener información general de la memoria */
    si_meminfo(&i);
    total_ram_pages = i.totalram;
    
    kmetrics.mem_libre_kb = (i.freeram * i.mem_unit) / 1024;
    kmetrics.mem_usada_kb = ((i.totalram - i.freeram) * i.mem_unit) / 1024;
    
    /* Swap */
    si_swapinfo(&i);
    kmetrics.swap_usada_kb = ((i.totalswap - i.freeswap) * i.mem_unit) / 1024;

    /* Memoria Cache, Paginas activas e inactivas */
    kmetrics.mem_cache_kb = (global_node_page_state(NR_FILE_PAGES) * PAGE_SIZE) / 1024;
    kmetrics.paginas_activas = global_node_page_state(NR_ACTIVE_ANON) + global_node_page_state(NR_ACTIVE_FILE);
    kmetrics.paginas_inactivas = global_node_page_state(NR_INACTIVE_ANON) + global_node_page_state(NR_INACTIVE_FILE);

    /* Fallos de pagina (Page Faults) */
    all_vm_events(event);
    kmetrics.fallos_menores = event[PGFAULT];
    kmetrics.fallos_mayores = event[PGMAJFAULT];

    /* 2. Inicializar el arreglo del Top 5 Procesos */
    for (j = 0; j < 5; j++) {
        kmetrics.procesos_top[j].pid = 0;
        kmetrics.procesos_top[j].mem_percent = 0;
    }

    /* 3. Buscar los procesos que más memoria consumen */
    rcu_read_lock();
    for_each_process(task) {
        unsigned long rss_pages = 0;
        unsigned long percent = 0;

        mm = get_task_mm(task);
        if (mm) {
            rss_pages = get_mm_rss(mm);
            mmput(mm);
        }

        if (rss_pages > 0 && total_ram_pages > 0) {
            percent = (rss_pages * 100) / total_ram_pages;
        }

        /* Lógica simple de inserción para mantener el Top 5 */
        if (percent > kmetrics.procesos_top[4].mem_percent) {
            int k;
            /* Desplazar e insertar */
            for (k = 3; k >= 0; k--) {
                if (percent > kmetrics.procesos_top[k].mem_percent) {
                    kmetrics.procesos_top[k+1] = kmetrics.procesos_top[k];
                } else {
                    break;
                }
            }
            kmetrics.procesos_top[k+1].pid = task->pid;
            kmetrics.procesos_top[k+1].mem_percent = percent;
            get_task_comm(kmetrics.procesos_top[k+1].name, task);
        }
    }
    rcu_read_unlock();

    /* 4. Enviar datos al User Space */
    if (copy_to_user(metrics, &kmetrics, sizeof(struct system_metrics))) {
        return -EFAULT;
    }

    return 0;
}

```

#### Registro
La syscall se registró en `syscall_64.tbl` con el `ID 465` y se agregó su prototipo a `syscalls.h`. 

```c
465    common  get_system_monitor      sys_get_system_monitor
```

### Compilación e Instalación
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
![alt text](/Practica6/Manual/images/compile-install.png)

- Menú de arranque GRUB mostrando "Advanced options for Debian GNU/Linux" (Sin realizar estos pasos no funciona ya que el grub siempre escoge el kernel mas actual)
![alt text](/Practica6/Manual/images/grub/search-kernel.png)

- Selección manual del kernel modificado (versión 6.12.69) desde el menú avanzado de GRUB
![alt text](/Practica6/Manual/images/grub/select-kernel.png)

- Verificación del kernel activo en ejecución
![alt text](/Practica6/Manual/images/grub/show-kernel.png)


### 3. Desarrollo del Programa de Usuario y Backend (Fase 2)
Para estructurar la información sin sobrecargar el servidor web, se separó la generación de datos de su distribución.

#### Daemon Generador de JSON
Se desarrolló un binario (daemon_monitor.c) encargado de solicitar la métrica al kernel cada 2 segundos y formatearla como un archivo JSON local (metrics.json).

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <string.h>

#define SYS_GET_SYSTEM_MONITOR 465

/* Estructuras exactas a las de sys_monitor.h */
struct top_process {                // Estructura para almacenar información de los procesos top
    char name[16];                  // Nombre del proceso (16 caracteres)
    pid_t pid;                      // PID del proceso  
    unsigned long mem_percent;      // Porcentaje de memoria usada por el proceso (en KB)
};

struct system_metrics {                 // Estructura para almacenar todas las métricas del sistema
    unsigned long mem_usada_kb;         // Memoria usada en KB
    unsigned long mem_libre_kb;         // Memoria libre en KB
    unsigned long mem_cache_kb;         // Memoria usada para cache en KB
    unsigned long swap_usada_kb;        // Swap usada en KB
    unsigned long fallos_menores;       // Número de fallos menores
    unsigned long fallos_mayores;       // Número de fallos mayores
    unsigned long paginas_activas;      // Número de páginas activas
    unsigned long paginas_inactivas;    // Número de páginas inactivas
    struct top_process procesos_top[5]; // Array para almacenar los 5 procesos que más memoria usan
};

int main() {
    struct system_metrics metrics;       // Variable para almacenar las métricas del sistema

    printf("Iniciando Daemon de Monitoreo en C...\n");
    printf("Presiona Ctrl+C para detener.\n");

    while (1) {
        long res = syscall(SYS_GET_SYSTEM_MONITOR, &metrics);   // Llamada al sistema para obtener las métricas del sistema
        
        if (res == 0) {
            // 1. Generar el archivo JSON localmente
            FILE *fp = fopen("metrics.json", "w");
            if (fp) {
                fprintf(fp, "{\n");
                fprintf(fp, "  \"memoria_usada\": %lu,\n", metrics.mem_usada_kb);
                fprintf(fp, "  \"memoria_libre\": %lu,\n", metrics.mem_libre_kb);
                fprintf(fp, "  \"memoria_cache\": %lu,\n", metrics.mem_cache_kb);
                fprintf(fp, "  \"swap_usada\": %lu,\n", metrics.swap_usada_kb);
                fprintf(fp, "  \"fallos_menores\": %lu,\n", metrics.fallos_menores);
                fprintf(fp, "  \"fallos_mayores\": %lu,\n", metrics.fallos_mayores);
                fprintf(fp, "  \"paginas_activas\": %lu,\n", metrics.paginas_activas);
                fprintf(fp, "  \"paginas_inactivas\": %lu,\n", metrics.paginas_inactivas);
                
                fprintf(fp, "  \"procesos_top\": [\n");
                for (int i = 0; i < 5; i++) {
                    fprintf(fp, "    { \"nombre\": \"%s\", \"pid\": %d, \"memoria\": %lu }%s\n",
                            metrics.procesos_top[i].name,
                            metrics.procesos_top[i].pid,
                            metrics.procesos_top[i].mem_percent,
                            (i == 4) ? "" : ","); // Evitar coma en el ultimo elemento
                }
                fprintf(fp, "  ]\n");
                fprintf(fp, "}\n");
                fclose(fp);

                printf("[+] Metricas enviadas al servidor.\n");
            }
        } else {
            perror("[-] Error llamando a sys_get_system_monitor");
        }

        // Actualizar cada 2 segundos
        sleep(2); 
    }
    return 0;
}

```

#### Consultor de PID (Reutilización de Práctica 5)
Se construyó una herramienta CLI (`consultar_pid.c`) que acepta un número por argumento, invoca la syscall 464, y escupe el resultado en JSON estricto.

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>

#define SYS_GET_PROCESS_INFO 464 // Syscall de la Práctica 5

struct process_info {           // Estructura para almacenar la información del proceso
    char name[16];              // Nombre del proceso (16 caracteres)
    pid_t pid;                  // PID del proceso
    unsigned long time_ms;      // Tiempo de CPU usado por el proceso en milisegundos
    unsigned long mem_kb;       // Memoria usada por el proceso en KB
    unsigned int state;         // Estado del proceso
    int priority;               // Prioridad del proceso
};

int main(int argc, char *argv[]) {
    // Verificar que se ha proporcionado un PID como argumento
    if (argc != 2) {
        printf("{\"error\": \"Falta el PID\"}\n");
        return 1;
    }

    // Convertir el argumento a PID
    pid_t target_pid = atoi(argv[1]);
    
    // En la Practica 5 lo hicimos para arreglos
    pid_t pids[1] = { target_pid };     // Arreglo con un solo PID para la syscall
    struct process_info infos[1];       // Arreglo para almacenar la información del proceso

    // Llamada al sistema para obtener la información del proceso
    long res = syscall(SYS_GET_PROCESS_INFO, pids, 1, infos);

    // Verificar el resultado de la syscall
    if (res > 0 && infos[0].pid != -1) {
        // Imprimir directamente en formato JSON
        printf("{\n");
        printf("  \"pid\": %d,\n", infos[0].pid);
        printf("  \"nombre\": \"%s\",\n", infos[0].name);
        printf("  \"memoria\": %lu,\n", infos[0].mem_kb);
        printf("  \"tiempo\": %lu,\n", infos[0].time_ms);
        printf("  \"estado\": %u,\n", infos[0].state);
        printf("  \"prioridad\": %d\n", infos[0].priority);
        printf("}\n");
    } else {
        printf("{\"error\": \"Proceso no encontrado o no autorizado\"}\n");
    }

    return 0;
}

```

#### Servidor HTTP en C
Se implementó un servidor Web (`backend.c`) mediante Sockets que expone dos rutas:

`GET /metrics`: Lee y retorna el archivo `metrics.json`.

`GET /pid/{id}`: Ejecuta el binario `consultar_pid` utilizando `popen()` y devuelve el resultado estándar.

```c
#include <stdio.h>      // Para funciones de entrada/salida
#include <stdlib.h>     // Para funciones de utilidad general
#include <string.h>     // Para funciones de manipulación de cadenas
#include <unistd.h>     // Para funciones de sistema como read, write, close
#include <arpa/inet.h>  // Para funciones de red como socket, bind, listen, accept

// Puerto y buffer para el servidor
#define PORT 5000
#define BUFFER_SIZE 4096

/* Función para responder peticiones HTTP con CORS habilitado */
void send_response(int client_socket, const char *status, const char *content_type, const char *body) {
    char response[BUFFER_SIZE * 2];
    sprintf(response, "HTTP/1.1 %s\r\n"
                      "Content-Type: %s\r\n"
                      "Access-Control-Allow-Origin: *\r\n"
                      "Connection: close\r\n\r\n%s", 
                      status, content_type, body);
    send(client_socket, response, strlen(response), 0);
}

// Función para manejar las peticiones entrantes
void handle_client(int client_socket) {
    char buffer[BUFFER_SIZE];
    read(client_socket, buffer, BUFFER_SIZE - 1);   // Leer la petición del cliente
    buffer[BUFFER_SIZE - 1] = 0; // Asegurar que el buffer esté null-terminated
    
    // Ruta 1: Obtener métricas globales
    if (strncmp(buffer, "GET /metrics", 12) == 0) { 
        FILE *fp = fopen("metrics.json", "r");  // Abrir el archivo JSON generado por el daemon de monitoreo    
        if (fp) {
            fseek(fp, 0, SEEK_END);             // Mover el puntero al final del archivo para obtener su tamaño
            long fsize = ftell(fp);             // Obtener el tamaño del archivo
            fseek(fp, 0, SEEK_SET);             // Volver al inicio del archivo para leer su contenido
            
            char *json = malloc(fsize + 1);     // Reservar memoria para el contenido del archivo
            fread(json, 1, fsize, fp);          // Leer el contenido del archivo JSON
            json[fsize] = 0;                    // Asegurar que el JSON esté null-terminated
            fclose(fp);                         // Cerrar el archivo
            
            send_response(client_socket, "200 OK", "application/json", json);   // Enviar el JSON al cliente
            free(json);         // Liberar la memoria reservada para el JSON
        } else {
            // Si el archivo no existe o no se puede abrir, enviar un error al cliente
            send_response(client_socket, "500 Internal Server Error", "application/json", "{\"error\": \"No hay metricas aun\"}");
        }
    } 
    // Ruta 2: Buscar un PID especifico
    else if (strncmp(buffer, "GET /pid/", 9) == 0) {    // Extraer el PID de la URL
        char pid_str[16] = {0};
        sscanf(buffer, "GET /pid/%15s HTTP", pid_str);     
        
        char cmd[64];
        sprintf(cmd, "./consultar_pid %s", pid_str);        // Construir el comando para ejecutar el binario de la Fase 2 con el PID especificado
        
        // Ejecutar el binario de la Fase 2 y leer su salida
        FILE *fp = popen(cmd, "r");                     // Abrir un proceso para ejecutar el comando y leer su salida
        if (fp) {
            char output[BUFFER_SIZE] = {0};             // Buffer para almacenar la salida del comando
            fread(output, 1, BUFFER_SIZE - 1, fp);      // Leer la salida del comando
            pclose(fp);                                 // Cerrar el proceso del comando
            send_response(client_socket, "200 OK", "application/json", output);
        } else {
             send_response(client_socket, "500 Internal Server Error", "application/json", "{\"error\": \"Fallo al ejecutar\"}");
        }
    } 
    // Ruta por defecto
    else {
        send_response(client_socket, "404 Not Found", "application/json", "{\"error\": \"Ruta no encontrada\"}");
    }
    close(client_socket);
}

int main() {
    // Configuración del servidor TCP
    int server_socket, client_socket;
    // Estructuras para la dirección del servidor y del cliente
    struct sockaddr_in server_addr, client_addr;
    // Variable para el tamaño de la dirección del cliente
    socklen_t addr_size;


    server_socket = socket(AF_INET, SOCK_STREAM, 0); // Crear un socket TCP
    int opt = 1; // Opción para reutilizar el puerto
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); // Prevenir error de puerto en uso
    
    server_addr.sin_family = AF_INET;           // Configurar la dirección del servidor
    server_addr.sin_port = htons(PORT);         // Configurar el puerto del servidor
    server_addr.sin_addr.s_addr = INADDR_ANY;   // Aceptar conexiones desde cualquier dirección

    // Enlazar el socket a la dirección y puerto configurados
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Error en bind");
        return 1;
    }
    
    listen(server_socket, 10);  // Escuchar por conexiones entrantes (máximo 10 en cola)
    printf("Backend en C escuchando en http://0.0.0.0:%d\n", PORT); // Imprimir mensaje indicando que el servidor está listo

    // Bucle principal para aceptar y manejar conexiones entrantes
    while(1) {
        addr_size = sizeof(client_addr);    // Obtener el tamaño de la estructura de dirección del cliente
        client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &addr_size);  // Aceptar una conexión entrante y obtener un nuevo socket para comunicarse con el cliente
        handle_client(client_socket);   // Manejar la conexión con el cliente en una función separada
    }
    return 0;
}

```

### 4. Desarrollo del Dashboard Web (Fase 3)
Se programó el archivo index.html en la máquina anfitriona. Este utiliza JavaScript asíncrono para consumir las APIs expuestas por el servidor C de la máquina virtual y renderiza múltiples tipos de gráficas.

```html
<!DOCTYPE html>
<html lang="es">

<head>
    <meta charset="UTF-8">
    <title>Kernel Monitor Dashboard</title>
    <link href="https://cdn.jsdelivr.net/npm/tailwindcss@2.2.19/dist/tailwind.min.css" rel="stylesheet">
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
</head>

<body class="bg-gray-900 text-white font-sans p-6">

    <h1 class="text-3xl font-bold mb-8 text-center text-blue-400">Linux Kernel Real-Time Monitor</h1>

    <div class="mb-8 flex justify-center">
        <input type="number" id="pidInput" placeholder="Ingrese PID a consultar..."
            class="px-4 py-2 rounded-l text-black outline-none w-64">
        <button onclick="buscarPID()" class="bg-blue-600 px-4 py-2 rounded-r hover:bg-blue-500 font-bold">Buscar
            Proceso</button>
    </div>

    <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-6">

        <div class="bg-gray-800 p-4 rounded-lg shadow-lg">
            <h2 class="text-xl font-semibold mb-4 text-center">Desglose de Memoria</h2>
            <canvas id="memPieChart"></canvas>
        </div>

        <div class="bg-gray-800 p-4 rounded-lg shadow-lg">
            <h2 class="text-xl font-semibold mb-4 text-center">Tasa Fallos de Página</h2>
            <canvas id="faultsBarChart"></canvas>
            <div class="bg-gray-800 p-4 rounded-lg shadow-lg">
                <h2 class="text-xl font-semibold mb-4 text-center">Tasa Fallos de Página</h2>
                <canvas id="faultsBarChart"></canvas>

                <div class="flex justify-around mt-4 text-sm font-bold border-t border-gray-700 pt-4">
                    <div class="text-center">
                        <p class="text-blue-400">Menores</p>
                        <span id="valMenores" class="text-xl">0</span>
                    </div>
                    <div class="text-center">
                        <p class="text-purple-400">Mayores</p>
                        <span id="valMayores" class="text-xl">0</span>
                    </div>
                </div>
            </div>
        </div>

        <div class="bg-gray-800 p-4 rounded-lg shadow-lg">
            <h2 class="text-xl font-semibold mb-4 text-center">Páginas de Memoria</h2>
            <canvas id="pagesChart"></canvas>
        </div>

        <div class="bg-gray-800 p-4 rounded-lg shadow-lg md:col-span-2 lg:col-span-3">
            <h2 class="text-xl font-semibold mb-4 text-center">Evolución de RAM y Swap</h2>
            <div style="height: 300px;"><canvas id="historyLineChart"></canvas></div>
        </div>

        <div class="bg-gray-800 p-4 rounded-lg shadow-lg md:col-span-2 lg:col-span-3">
            <h2 class="text-xl font-semibold mb-4 text-center text-red-400">Top 5 Procesos (Consumo RAM)</h2>
            <table class="w-full text-left">
                <thead>
                    <tr class="border-b border-gray-700 text-gray-400">
                        <th class="py-2">PID</th>
                        <th class="py-2">Nombre</th>
                        <th class="py-2">Uso RAM (%)</th>
                    </tr>
                </thead>
                <tbody id="topProcessesTable">
                </tbody>
            </table>
        </div>
    </div>

    <script>
        // ¡IMPORTANTE! Cambia esto por la IP de tu Máquina Virtual
        const BACKEND_URL = "http://192.168.116.134:5000";

        // Configuración de Gráficas
        const ctxPie = document.getElementById('memPieChart').getContext('2d');
        const memPieChart = new Chart(ctxPie, { type: 'pie', data: { labels: ['Usada', 'Libre', 'Caché'], datasets: [{ data: [0, 0, 0], backgroundColor: ['#EF4444', '#10B981', '#F59E0B'] }] } });

        const ctxFaults = document.getElementById('faultsBarChart').getContext('2d');
        const faultsBarChart = new Chart(ctxFaults, { type: 'bar', data: { labels: ['Menores', 'Mayores'], datasets: [{ label: 'Fallos', data: [0, 0], backgroundColor: ['#3B82F6', '#8B5CF6'] }] } });

        const ctxPages = document.getElementById('pagesChart').getContext('2d');
        const pagesChart = new Chart(ctxPages, { type: 'doughnut', data: { labels: ['Activas', 'Inactivas'], datasets: [{ data: [0, 0], backgroundColor: ['#06B6D4', '#6B7280'] }] } });

        const ctxLine = document.getElementById('historyLineChart').getContext('2d');
        const historyLineChart = new Chart(ctxLine, {
            type: 'line', data: {
                labels: [], datasets: [
                    { label: 'Memoria Usada (KB)', data: [], borderColor: '#EF4444', tension: 0.1 },
                    { label: 'Swap Usada (KB)', data: [], borderColor: '#F59E0B', tension: 0.1 }
                ]
            }, options: { maintainAspectRatio: false }
        });

        // Función Principal de Monitoreo
        async function fetchMetrics() {
            try {
                const res = await fetch(`${BACKEND_URL}/metrics`);
                const data = await res.json();

                // Actualizar Pie
                memPieChart.data.datasets[0].data = [data.memoria_usada, data.memoria_libre, data.memoria_cache];
                memPieChart.update();

                // Actualizar Barras
                faultsBarChart.data.datasets[0].data = [data.fallos_menores, data.fallos_mayores];
                faultsBarChart.update();

                // Actualizar Valores Numéricos
                document.getElementById('valMenores').innerText = data.fallos_menores.toLocaleString();
                document.getElementById('valMayores').innerText = data.fallos_mayores.toLocaleString();

                // Actualizar Doughnut
                pagesChart.data.datasets[0].data = [data.paginas_activas, data.paginas_inactivas];
                pagesChart.update();

                // Actualizar Linea Histórica (Máximo 10 puntos)
                const timeNow = new Date().toLocaleTimeString();
                if (historyLineChart.data.labels.length > 10) {
                    historyLineChart.data.labels.shift();
                    historyLineChart.data.datasets[0].data.shift();
                    historyLineChart.data.datasets[1].data.shift();
                }
                historyLineChart.data.labels.push(timeNow);
                historyLineChart.data.datasets[0].data.push(data.memoria_usada);
                historyLineChart.data.datasets[1].data.push(data.swap_usada);
                historyLineChart.update();

                // Actualizar Tabla de Procesos
                const tbody = document.getElementById('topProcessesTable');
                tbody.innerHTML = '';
                data.procesos_top.forEach(p => {
                    tbody.innerHTML += `<tr class="border-b border-gray-800">
                        <td class="py-2 text-blue-300 font-mono">${p.pid}</td>
                        <td class="py-2">${p.nombre}</td>
                        <td class="py-2 font-bold">${p.memoria}%</td>
                    </tr>`;
                });

            } catch (e) {
                console.error("Error conectando al backend", e);
            }
        }

        // Consultar PID Específico
        async function buscarPID() {
            const pid = document.getElementById('pidInput').value;
            if (!pid) return;
            try {
                const res = await fetch(`${BACKEND_URL}/pid/${pid}`);
                const data = await res.json();
                if (data.error) alert(data.error);
                else alert(`Datos del Proceso:\nNombre: ${data.nombre}\nEstado: ${data.estado}\nMemoria: ${data.memoria} KB\nPrioridad: ${data.prioridad}`);
            } catch (e) {
                alert("Error de conexión con el backend");
            }
        }

        // Iniciar ciclo de monitoreo (cada 2 segundos)
        setInterval(fetchMetrics, 2000);
        fetchMetrics();
    </script>
</body>

</html>

```

## Pruebas y Evidencias
La puesta en marcha del ecosistema requiere ejecutar los binarios en la VM y abrir la interfaz en el host anfitrión.

### 1. Ejecución del Backend en la Máquina Virtual
Se inicializaron de manera concurrente el Daemon y el Servidor HTTP. El servidor notificó estar en escucha exitosamente en el puerto 5000, y el daemon comenzó a actualizar silenciosamente el log de métricas.

![Captura de las dos terminales en Debian ejecutando ./daemon_monitor y ./backend](/Practica6/Manual/images/app/image-0.png)

### 2. Visualización Global en el Dashboard
Al ingresar desde el navegador del host a la interfaz, Chart.js inicializó y comenzó a renderizar el uso de RAM, caché, y fallos de página. El Top 5 de procesos mostró actividad coherente, identificando correctamente a `systemd` y entornos gráficos si los hubiera.

![Captura panorámica del Dashboard Web con las gráficas cargadas](/Practica6/Manual/images/app/image-1.png)
![Captura panorámica del Dashboard Web con las gráficas cargadas](/Practica6/Manual/images/app/image-2.png)

### 3. Prueba de Consulta por PID
Se ingresó el valor "1" (PID de systemd) en el buscador de la cabecera. El Frontend realizó la petición dinámica `/pid/1`, el Backend ejecutó el subproceso, invocó al kernel y devolvió la alerta con éxito.

![Captura de la alerta o resultado en pantalla tras buscar el PID 1](/Practica6/Manual/images/app/image-3.png)


## Problemas Encontrados y Soluciones Adoptadas

### 1. Problemas de Origen Cruzado (CORS) en el Frontend:

Problema: El navegador del Host bloqueaba las solicitudes AJAX hacia la Máquina Virtual por violar las políticas de seguridad (CORS).

Solución: Se tuvo que intervenir el código del servidor en C (`backend.c`) para inyectar manualmente la cabecera HTTP `Access-Control-Allow-Origin: *` dentro de la función generadora de respuestas.

### 2. Conversión de medidas de memoria:

Problema: Las métricas internas del Kernel (como en `get_mm_rss` o `global_node_page_state`) no se manejan en Bytes o Megabytes, sino en "páginas". Mostrar estos datos crudos resultaba confuso en el frontend.

Solución: Se implementó una fórmula estándar en el código del kernel y de usuario para multiplicar el valor obtenido por la constante macro `PAGE_SIZE` y dividirlo entre 1024, estandarizando así toda la salida a Kilobytes (KB).

## Análisis y Conclusiones

**Eficiencia y Minimización de Overhead**: Diseñar un sistema de monitoreo que evite la necesidad de analizar múltiples archivos de texto dentro de `/proc/` y, en su lugar, lea los datos brutos de memoria con una sola syscall (sys_get_system_monitor) demostró una eficiencia masiva. El impacto en el procesador por recolectar el estado de miles de procesos cada 2 segundos fue imperceptible.

**Integración C a Web**: Esta práctica comprobó la viabilidad y el alto rendimiento de usar C nativo para desarrollar servidores backend REST. Al manejar los Sockets POSIX y procesar las peticiones de red manualmente, se obtiene una latencia increíblemente baja.

**Paginación y Memoria Virtual**: El análisis gráfico dejó en evidencia que el consumo de "Memoria Libre" real en Linux suele ser muy bajo a propósito. El sistema operativo prioriza convertir la memoria inactiva en "Memoria Caché", demostrando la naturaleza dinámica y optimizada de la gestión de RAM moderna.
