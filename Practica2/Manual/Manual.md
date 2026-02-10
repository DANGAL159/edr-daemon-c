<div align="center">
    <img src="https://upload.wikimedia.org/wikipedia/commons/4/4a/Usac_logo.png" width="150" alt="Logo USAC">
    <br><br>
    <strong>UNIVERSIDAD DE SAN CARLOS DE GUATEMALA</strong><br>
    FACULTAD DE INGENIERÍA<br>
    ESCUELA DE CIENCIAS Y SISTEMAS<br>
    SISTEMAS OPERATIVOS 2<br>
    <br><br><br><br><br><br>
    <h1>PRÁCTICA 2</h1>
    <h2>Exploración del kernel y laboratorio de módulos básicos</h2>
    <br><br><br><br><br><br>
    <strong>Daniel Abraham Gálvez Solorzano</strong><br>
    Carnet: 202203361<br>
    <br>
    <strong>Auxiliar:</strong> Javier Alejandro Avila Flores <br>
    <br><br><br><br>
    Guatemala, 9 de febrero del 2026
</div>

<div style="page-break-after: always;"></div>

# Manual Técnico: Módulos del Kernel Linux

## Resumen Ejecutivo
El presente informe documenta el proceso de creación, compilación e inserción de un Módulo de Kernel Cargable (LKM) en el sistema operativo GNU/Linux. La práctica abarca la programación en lenguaje C utilizando la API del kernel para interactuar con estructuras internas del sistema, tales como `task_struct` (para información de procesos) y `sysinfo` (para estadísticas de memoria). Se detalla el ciclo de vida del módulo mediante los comandos `insmod` y `rmmod`, verificando su correcto funcionamiento a través de la bitácora del sistema (`dmesg`).

## Descripción del Proyecto
En el contexto de la organización TechCore Labs, se requiere comprender la arquitectura modular del kernel Linux. Este proyecto consiste en la implementación de un módulo de kernel que no solo demuestre la capacidad de carga y descarga dinámica, sino que también realice tareas de auditoría básica al registrar qué usuario y proceso solicitaron la carga, así como el estado actual de la memoria RAM del servidor. Esto simula un escenario real de monitoreo y extensión de funcionalidades del sistema operativo sin necesidad de reiniciarlo.

## Objetivos

### Objetivo General
Desarrollar y ejecutar un módulo básico del kernel Linux en lenguaje C, comprendiendo su estructura, compilación, carga y descarga, así como la observación de mensajes generados en el sistema.

### Objetivos Específicos
* Crear un módulo en lenguaje C que utilice la API del kernel (`printk`, macros de inicio/fin).
* Implementar un archivo `Makefile` para automatizar la compilación del objeto kernel (`.ko`).
* Utilizar punteros a estructuras del kernel para extraer información dinámica (PID, UID, Memoria RAM).
* Gestionar el ciclo de vida del módulo utilizando los comandos `insmod` y `rmmod`.
* Verificar la correcta ejecución mediante el análisis de logs con `dmesg`.

## Aspectos Técnicos

### Entorno de Desarrollo
* **Sistema Operativo:** Linux Mint 22.3 (Base Debian/Ubuntu).
* **Kernel:** Linux 6.x (Generic).
* **Compilador:** GCC (GNU Compiler Collection).
* **Herramienta de Construcción:** GNU Make.
* **Editor:** Visual Studio Code / Nano.

### Estructura del Código Fuente
El módulo desarrollado (`hola_mundo.c`) incluye las siguientes características técnicas:

1.  **Cabeceras del Kernel:**
    * `<linux/module.h>`: Necesaria para todos los módulos.
    * `<linux/sched.h>`: Permite acceso a la estructura `current`, que contiene datos del proceso actual.
    * `<linux/mm.h>`: Permite acceso a `si_meminfo` para estadísticas de memoria.

2.  **Lectura de Metadatos del Proceso:**
    Se utiliza la macro global `current` para acceder a:
    * `current->comm`: Nombre del comando que ejecutó el módulo.
    * `current->pid`: Identificador del proceso.
    * `current_uid().val`: ID del usuario propietario del proceso.

3.  **Cálculo de Memoria RAM:**
    Se utiliza `struct sysinfo` para obtener la memoria en unidades de página y se convierte a Megabytes (MB) mediante la fórmula:
    $$Memoria_{MB} = \frac{TotalPages \times PageSize}{1024 \times 1024}$$

## Desarrollo de la Práctica

### 1. Código Fuente (`hola_mundo.c`)
El siguiente código implementa la lógica del módulo. Se definen las funciones de inicialización (`__init`) y limpieza (`__exit`).

```c
/* Fragmento clave de la función de inicio */
static int __init modulo_inicio(void) {
    struct sysinfo inf; 
    si_meminfo(&inf); // Obtener info de RAM

    printk(KERN_INFO "Practica 2: Modulo cargado exitosamente.\n");
    
    // Imprimir información del contexto
    printk(KERN_INFO "Comando: [%s] | PID: %d | UID: %d\n", 
           current->comm, current->pid, current_uid().val);
           
    return 0;
}
```

### 2. Archivo de Compilación (Makefile)
Para la compilación se utiliza un Makefile que invoca al sistema de construcción del kernel actual:
```Makefile
obj-m += hola_mundo.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
```

## Compilación y Ejecución

### Paso 1: Compilación del Módulo
Se ejecuta el comando make en el directorio del proyecto. Esto genera el archivo hola_mundo.ko.

### Paso 2: Carga del Módulo (insmod)
Se inserta el módulo en el kernel utilizando permisos de superusuario.

```bash
sudo insmod hola_mundo.ko
```
![alt text](/Practica2/Manual/images/carga.png)

### Paso 3: Verificación de Logs y Funcionalidad (dmesg)
Se verifica la bitácora del kernel para confirmar la carga y visualizar los datos recolectados (Memoria y Usuario). Se utiliza en 10 porque es la cantidad de lineas de informacion que se desea ver.
```bash
sudo dmesg | tail -n 10
```
Análisis de la salida: En la siguiente captura se evidencia:
1. El mensaje de carga exitosa.
2. El comando que lo cargó (insmod) y quién lo cargo.
3. El cálculo de la memoria RAM total y libre del sistema.

![carga del módulo](/Practica2/Manual/images/verificar-carga.png)

### Paso 4: Información del Módulo
Se verifica la información de autoría y descripción usando modinfo.
```bash
modinfo hola_mundo.ko
```
![alt text](/Practica2/Manual/images/verificar-info.png)

### Paso 5: Descarga del Módulo (rmmod)
Se retira el módulo del kernel para liberar recursos.
```bash
sudo rmmod hola_mundo
```
![alt text](/Practica2/Manual/images/descarga.png)

### Paso 6: Verificación de Logs de descarga (dmesg)
Se verifica la bitácora del kernel para confirmar la descarga, se observa el mensaje de salida programado en la función modulo_salida.
```bash
sudo dmesg | tail
```
![alt text](/Practica2/Manual/images/verificar-descarga.png)

## Investigación: Compilación de un Kernel Personalizado
Compilar un kernel personalizado permite optimizar el sistema operativo eliminando drivers innecesarios o habilitando características experimentales. A continuación, se documenta el proceso estándar:

1. Obtención del Código Fuente: Descarga desde kernel.org (ej. versión 6.x).

2. Limpieza: Ejecución de make mrproper para limpiar configuraciones previas.

3. Configuración (.config): 
- Se puede copiar la configuración actual: cp /boot/config-$(uname -r) .config.
- Personalización mediante menú gráfico: make menuconfig.

4. Compilación: Comando: 
- make -j$(nproc) (utiliza todos los núcleos del CPU).
- Este proceso genera la imagen comprimida del kernel (bzImage).

5. Instalación de Módulos: sudo make modules_install.

6. Instalación del Kernel: sudo make install (copia archivos a /boot y actualiza initramfs).

7. Actualización del Bootloader: sudo update-grub para reconocer el nuevo kernel al inicio.

## Conclusiones

- **Acceso Privilegiado**: A diferencia de los programas de usuario, el desarrollo de módulos de kernel (Kernel Space) permite acceso directo a estructuras críticas del sistema, como sysinfo para la gestión de memoria y current para la gestión de procesos.

- **Modularidad**: Linux demuestra su arquitectura monolítica modular, permitiendo agregar funcionalidades (como el monitoreo de RAM implementado) en tiempo de ejecución sin necesidad de reiniciar el equipo, lo cual es vital para servidores de alta disponibilidad.

- **Depuración**: El uso de printk y dmesg es fundamental para la depuración en nivel de kernel, ya que no se dispone de la salida estándar (stdout) utilizada en la programación convencional.

- **Gestión de Memoria**: Se comprendió que el kernel maneja la memoria en páginas y unidades internas, requiriendo conversiones matemáticas explícitas para presentar datos legibles (MB/GB) al administrador.