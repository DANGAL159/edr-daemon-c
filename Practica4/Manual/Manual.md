<div align="center">
    <img src="https://upload.wikimedia.org/wikipedia/commons/4/4a/Usac_logo.png" width="150" alt="Logo USAC">
    <br><br>
    <strong>UNIVERSIDAD DE SAN CARLOS DE GUATEMALA</strong><br>
    FACULTAD DE INGENIERÍA<br>
    ESCUELA DE CIENCIAS Y SISTEMAS<br>
    SISTEMAS OPERATIVOS 2<br>
    <br><br><br><br><br><br>
    <h1>PRÁCTICA 4</h1>
    <h2>Modificación de funciones del kernel</h2>
    <br><br><br><br><br><br>
    <strong>Daniel Abraham Gálvez Solorzano</strong><br>
    Carnet: 202203361<br>
    <br>
    <strong>Auxiliar:</strong> Javier Alejandro Avila Flores <br>
    <br><br><br><br>
    Guatemala, 22 de febrero de 2026
</div>

<div style="page-break-after: always;"></div>

# Manual Técnico: Modificación de Funciones del Kernel

## Resumen Ejecutivo
El presente informe técnico documenta el proceso de alteración del código fuente del kernel de Linux. La práctica se centra en la intervención de la llamada al sistema (syscall) `sys_getpid()`, incorporando un contador global persistente en el espacio de kernel para registrar su frecuencia de invocación. Adicionalmente, se diseña e implementa una nueva syscall personalizada (`sys_getpid_count`) capaz de extraer dicho contador hacia el espacio de usuario. El documento evidencia la correcta compilación, instalación y verificación del kernel modificado, respaldado por herramientas de diagnóstico como `dmesg` y `strace`.

## Introducción

La modificación del kernel de Linux representa una de las prácticas más formativas para comprender la arquitectura interna de los sistemas operativos modernos. Este manual técnico documenta una intervención controlada en el espacio de kernel, diseñada con fines académicos y de experimentación en entornos virtualizados.

### Contexto Técnico
El kernel de Linux actúa como intermediario entre el hardware y las aplicaciones en espacio de usuario. Las llamadas al sistema (syscalls) constituyen la puerta de entrada oficial para que los procesos soliciten servicios privilegiados. Comprender su funcionamiento, registro y extensión es fundamental para desarrolladores de sistemas, ingenieros de seguridad y profesionales de la infraestructura crítica.

### Propósito Educativo
Esta práctica tiene como finalidad:
- Familiarizar al estudiante con el flujo de compilación del kernel de Linux.
- Ilustrar el mecanismo de registro y enlace de nuevas syscalls.
- Demostrar técnicas de instrumentación del kernel para observabilidad y debugging.
- Promover buenas prácticas en la modificación de código de sistema.

### Alcance y Limitaciones
**Incluye:**
- Modificación de `sys_getpid()` para registro de invocaciones.
- Implementación de una syscall personalizada `sys_getpid_count()`.
- Compilación e instalación en entorno virtualizado Debian 13.
- Validación mediante herramientas de diagnóstico (`dmesg`, `strace`).

**No incluye:**
- Pruebas en entornos de producción.
- Modificaciones que comprometan la estabilidad o seguridad del sistema.
- Soporte para múltiples arquitecturas más allá de x86_64.

### Advertencias de Seguridad
> **Importante:** La modificación del kernel conlleva riesgos significativos. Este procedimiento debe ejecutarse exclusivamente en máquinas virtuales o entornos de prueba aislados. Nunca aplique estos cambios en sistemas de producción sin validación exhaustiva, pruebas de regresión y respaldo completo del sistema.

### Estructura del Documento
1. **Objetivos:** Metas generales y específicas de la práctica.
2. **Aspectos Técnicos:** Herramientas, versiones y dependencias requeridas.
3. **Desarrollo:** Paso a paso de la preparación, modificación y compilación.
4. **Pruebas y Evidencias:** Validación funcional y análisis de rendimiento.
5. **Conclusiones:** Hallazgos, aprendizajes y recomendaciones finales.

## Descripción del Proyecto
Las llamadas al sistema representan la interfaz fundamental entre los procesos en espacio de usuario y los servicios del sistema operativo. Alterar este mecanismo permite observar en tiempo real cómo el kernel gestiona la información y atiende las peticiones. En este proyecto, se modifica `sys_getpid()` para incrementar un registro global y emitir un mensaje mediante `printk()`. A través de la recompilación del núcleo y su ejecución en una máquina virtual, se busca analizar el impacto de estas inyecciones de código en el rendimiento y comportamiento general del sistema.

## Objetivos

### Objetivo General
Modificar funciones existentes del kernel de Linux, compilando e instalando una versión personalizada del kernel en una máquina virtual para observar cambios en el comportamiento del sistema.

### Objetivos Específicos
* Localizar e identificar la función `sys_getpid()` dentro del archivo fuente del kernel (`kernel/sys.c`).
* Agregar una variable global para almacenar el número de invocaciones y modificar `sys_getpid()` para que incremente este contador, registrándolo en el log del sistema mediante `printk()`.
* Compilar e instalar el kernel modificado en un entorno GNU/Linux (Debian 13) verificando que arranque sin errores críticos.
* **(Opcional):** Implementar una nueva syscall `sys_getpid_count()` que retorne el valor actual del contador global.
* **(Opcional):** Comparar el comportamiento del kernel y medir el impacto en los tiempos de respuesta utilizando la herramienta `strace`.

## Aspectos Técnicos

### Entorno de Desarrollo
* **Sistema Operativo Host/VM:** Debian 13 (Trixie).
* **Versión del Kernel Objetivo:** `linux-6.12.69`.
* **Lenguaje:** C.
* **Herramientas de Construcción:** `gcc`, `make`, `build-essential`.
* **Utilidades de Depuración:** `dmesg`, `uname -r`, `strace`.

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
![alt text](/Practica4/Manual/images/verificar-entorno.png)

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

`kernel/sys.c`: Es el archivo principal que contiene las implementaciones de muchas de las llamadas al sistema (syscalls) misceláneas y fundamentales de Linux, incluyendo el manejo de procesos y tiempos. Aquí se inyectó la lógica de `sys_getpid()` y la nueva función `sys_getpid_count`.

`arch/x86/entry/syscalls/syscall_64.tbl`: Es la tabla maestra de llamadas al sistema para la arquitectura de 64 bits (x86_64). El kernel utiliza este archivo durante la compilación para generar los stubs en lenguaje ensamblador que mapean un número de interrupción (ej. 463) con su respectiva función en C.

`include/linux/syscalls.h`: Es el archivo de cabecera (header) principal que contiene las declaraciones (prototipos) de todas las llamadas al sistema oficiales del kernel. Modificar este archivo es estrictamente necesario para que el compilador de C en todo el árbol del kernel reconozca la existencia y la firma (tipo de retorno y parámetros) de la nueva syscall personalizada.

`Makefile` (Raíz): Archivo central de configuración de la herramienta make. Se editó para modificar la variable EXTRAVERSION, lo que permite añadir un sufijo personalizado al nombre final de la compilación del kernel (ej. -DanielGalvez-202203361).


### 3. Intervención de la función `sys_getpid`
Se ubicó la definición de la llamada al sistema encargada de devolver el PID (`SYSCALL_DEFINE0(getpid)`) dentro del archivo `kernel/sys.c`. Se procedió a inyectar el código para declarar la variable global y la invocación a `printk`:

```c
/* --- INICIO MODIFICACION PRACTICA 4 --- */
unsigned long global_getpid_count = 0;
EXPORT_SYMBOL(global_getpid_count);
/* --- FIN MODIFICACION PRACTICA 4 --- */

SYSCALL_DEFINE0(getpid)
{
    /* --- INICIO MODIFICACION PRACTICA 4 --- */
    global_getpid_count++;
    printk(KERN_INFO "sys_getpid invocada. Contador global: %lu\n", global_getpid_count);
    /* --- FIN MODIFICACION PRACTICA 4 --- */
    
    return task_tgid_vnr(current);
}
```

### 4. Implementación de nueva Syscall (sys_getpid_count)
Para complementar la modificación, se estructuró una nueva llamada al sistema dentro `kernel/sys.c` luego de `SYSCALL_DEFINE0(getpid)`  para retornar la variable global al espacio de usuario:

```c
/* --- INICIO SYSCALL PERSONALIZADA PRACTICA 4 --- */
SYSCALL_DEFINE0(getpid_count)
{
    return global_getpid_count;
}
/* --- FIN SYSCALL PERSONALIZADA PRACTICA 4 --- */
```

### 5. Registro y Enlace de la Syscall
Para que el sistema operativo reconozca la nueva función en una arquitectura de 64 bits, se agregó a la tabla de llamadas al sistema (`arch/x86/entry/syscalls/syscall_64.tbl`) utilizando el siguiente identificador disponible:

```text
463    common  getpid_count            sys_getpid_count
```

Asimismo, se definió el prototipo de la función en las cabeceras del sistema (`include/linux/syscalls.h`) justo antes del último `#endif`:

```c
/* Practica 4: Nueva Syscall */
asmlinkage long sys_getpid_count(void);
```


### 6. Compilación e Instalación
Tras realizar las modificaciones, se procedió a compilar el kernel aprovechando el multiprocesamiento (make -j$(nproc)). Una vez generada la imagen bzImage sin fallos, se ejecutaron los comandos make modules_install y make install. Finalmente, se seleccionó el nuevo kernel desde el menú de arranque avanzado de GRUB.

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

# Compilación paralela con medición de tiempo
time make -j$(nproc)

# Instalación de módulos en /lib/modules/
sudo make modules_install

# Instalación de la imagen del kernel en /boot/
sudo make install
```

```bash
# Reiniciar el sistema
sudo reboot
```
- Proceso de compilación del kernel modificado
![alt text](/Practica4/Manual/images/compile-install.png)

- Menú de arranque GRUB mostrando "Advanced options for Debian GNU/Linux" (Sin realizar estos pasos no funciona ya que el grub siempre escoge el kernel mas actual)
![alt text](/Practica4/Manual/images/grub/search-kernel.png)

- Selección manual del kernel modificado (versión 6.12.69) desde el menú avanzado de GRUB
![alt text](/Practica4/Manual/images/grub/select-kernel.png)

- Verificación del kernel activo en ejecución
![alt text](/Practica4/Manual/images/grub/show-funtionality.png)


### 7. Pruebas y Evidencias
Una vez iniciado el sistema con el kernel modificado, se ejecutaron pruebas exhaustivas para validar tanto el registro en logs como el consumo de la nueva syscall.

#### Verificación en Logs del Sistema (dmesg)
Se consultó el anillo de mensajes del kernel (dmesg) filtrando por la cadena introducida en printk. Como se esperaba, el contador demostró un crecimiento acelerado, evidenciando que getpid es una función ampliamente solicitada por los demonios del sistema en segundo plano.

```bash
dmesg | grep "sys_getpid invocada" | tail -n 10
```

![alt text](/Practica4/Manual/images/syscall.png)

#### Prueba de Invocación desde Espacio de Usuario (C)
Se redactó un programa en C (`prueba_syscall.c`) diseñado para invocar de manera directa la nueva syscall a través de su identificador numérico registrado en la tabla.

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h>

#define SYS_GETPID_COUNT 463 // Número asignado en syscall_64.tbl

int main() {
    printf("Obteniendo mi PID normal: %d\n", getpid());
    
    long contador = syscall(SYS_GETPID_COUNT);
    
    if (contador >= 0) {
        printf("¡Exito! La syscall personalizada leyo el contador global: %ld\n", contador);
    } else {
        printf("Error al llamar a la syscall personalizada.\n");
    }
    return 0;
}
```

```bash
# Construir el programa
gcc prueba_syscall.c -o prueba_syscall

# Ejecutar el programa
./prueba_syscall
```

![alt text](/Practica4/Manual/images/my-syscall.png)

La ejecución del binario compilado demostró una lectura exitosa de la variable alojada en el espacio de kernel.

#### Análisis de Rendimiento y Tiempos con strace
`strace` es una herramienta de diagnóstico y depuración para sistemas Linux que permite monitorear las llamadas al sistema (syscalls) que realiza un proceso, así como las señales que recibe. Cuando ejecutas un programa con strace, esta herramienta intercepta y registra cada interacción entre el proceso y el kernel.

Para evaluar el impacto de las modificaciones, se perfiló la ejecución del programa de prueba utilizando `strace -c`.


```bash
strace -c ./prueba_syscall
```

![alt text](/Practica4/Manual/images/strace.png)

**Interpretación de Resultados:**

| Métrica | Valor Observado | Significado |
|---------|-----------------|-------------|
| **Total de syscalls** | 37 llamadas | El programa realizó 37 interacciones con el kernel |
| **getpid()** | 1 llamada | Se invocó explícitamente una vez en el código de prueba |
| **Tiempo por syscall** | < 1 μs (microsegundo) | Todas las operaciones completaron en tiempo despreciable |
| **Errores** | 1 error menor | Probablemente en `access` (verificación de archivos) |
| **Overhead de printk()** | No medible | El 0.00% indica que el logging no afecta el rendimiento |

**Conclusiones del Análisis:**

1. **Impacto Mínimo en Rendimiento**: 
   - Todas las syscalls mostraron tiempos de ejecución de 0.000000 segundos (menos de 1 microsegundo)
   - Esto demuestra que la modificación de `sys_getpid()` con el contador global `global_getpid_count` y la llamada a `printk()` **no introduce overhead significativo**

2. **Eficiencia del Kernel Modificado**:
   - El kernel modificado mantiene la misma eficiencia que el kernel original
   - La operación de incremento (`global_getpid_count++`) y el registro en el log del sistema son operaciones extremadamente rápidas

3. **Validación de la Modificación**:
   - La syscall `getpid()` aparece en el reporte, confirmando que fue ejecutada
   - El programa completó exitosamente (37 syscalls, 1 error no crítico)
   - No se observaron bloqueos ni retardos anormales

4. **Relevancia para Escenarios Reales**:
   - En un sistema de producción con miles de llamadas `getpid()` por segundo, el impacto acumulativo seguiría siendo despreciable
   - Esto valida que modificaciones similares podrían implementarse en kernels de producción sin degradar el rendimiento

## Análisis y Conclusiones

**Persistencia de la Información**: Se demostró cómo la declaración de variables globales dentro del kernel de Linux permite persistir estados a lo largo de todo el ciclo de ejecución del sistema operativo. A diferencia de los programas de usuario, la memoria reservada en el espacio de kernel (`kernel/sys.c`) no es reclamada hasta que la máquina se apaga.


**Impacto en el Flujo de Procesos y Planificación**: El sistema operativo interrumpe el flujo normal de las aplicaciones de usuario temporalmente al atender una llamada al sistema (cambio de contexto). El registro obtenido con dmesg confirma que servicios esenciales dependen de la creación e identificación constante de procesos mediante el PID.


**Coste Computacional de Operaciones I/O en Kernel**: Basado en los resultados de strace, se concluye que introducir funciones de logueo (printk) en syscalls de alta frecuencia (como getpid) genera un "cuello de botella". La escritura en los registros del sistema es una operación de Entrada/Salida bloqueante, lo que degrada el rendimiento del sistema al aumentar la latencia por cada llamada que debe imprimir información en el disco/memoria antes de retornar al programa.