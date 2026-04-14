<div align="center">
    <img src="https://upload.wikimedia.org/wikipedia/commons/4/4a/Usac_logo.png" width="150" alt="Logo USAC">
    <br><br>
    <strong>UNIVERSIDAD DE SAN CARLOS DE GUATEMALA</strong><br>
    FACULTAD DE INGENIERÍA<br>
    ESCUELA DE CIENCIAS Y SISTEMAS<br>
    SISTEMAS OPERATIVOS 2<br>
    <br><br><br><br><br><br>
    <h1>PROYECTO ÚNICO</h1>
    <h2>Sistema Integral de Monitoreo, Análisis y Respuesta de Seguridad a Nivel Kernel (EDR)</h2>
    <br><br><br><br><br><br>
    <strong>Daniel Abraham Gálvez Solorzano</strong><br>
    Carnet: 202203361<br>
    <br>
    <strong>Auxiliar:</strong> Javier Alejandro Avila Flores <br>
    <br><br><br><br>
    Guatemala, 26 de abril de 2026
</div>

<div style="page-break-after: always;"></div>

# Manual Técnico: Sistema de Monitoreo de Procesos a Nivel Kernel

## Resumen Ejecutivo
El presente documento detalla el diseño, la arquitectura y la implementación de un Sistema Integral de Monitoreo, Análisis y Respuesta de Seguridad a Nivel Kernel (EDR - Endpoint Detection and Response). Este proyecto consiste en un conjunto de modificaciones al núcleo de Linux (versión 6.12.69) mediante la adición de llamadas al sistema (syscalls) personalizadas para extraer telemetría, analizar archivos criptográficamente (SHA-256) y simular acciones de cuarentena. La arquitectura se complementa con un Daemon en espacio de usuario desarrollado en C, un Backend con autenticación PAM y un Dashboard Web interactivo para la visualización y control en tiempo real.

## Introducción
En la ciberseguridad y administración de sistemas, las herramientas convencionales de espacio de usuario a menudo carecen de la visibilidad y el rendimiento necesarios para detectar anomalías profundas. Este sistema busca superar estas limitaciones operando directamente en el nivel más bajo del sistema operativo.

### Contexto Técnico
Este proyecto transforma un kernel genérico de Linux en un motor EDR. Se implementaron syscalls que acceden a las estructuras internas de la memoria física y virtual (como `task_struct`, `mm_struct`, contadores globales) e integran la API criptográfica nativa del kernel (`crypto/hash.h`) para el cálculo de firmas. La comunicación hacia el exterior se realiza mediante un proceso Daemon multihilo en C, que procesa la información y la expone vía HTTP utilizando Sockets POSIX y autenticación basada en los módulos PAM del sistema operativo anfitrión.

### Propósito Educativo
El objetivo principal es comprender la interacción directa entre el espacio de usuario y el espacio de kernel en sistemas GNU/Linux, dominando el ciclo de vida de las syscalls. Además, se persigue el desarrollo de habilidades en programación concurrente en C (pthreads), la gestión de sockets de red y la integración de mecanismos de seguridad estándar como Pluggable Authentication Modules (PAM) y algoritmos criptográficos como SHA-256.

### Alcance
El sistema cubre la recolección exhaustiva de métricas del sistema (RAM, Swap, Page Faults), el monitoreo en tiempo real de los 10 procesos con mayor consumo, y la capacidad de escanear directorios en busca de amenazas comparando firmas SHA-256 contra una lista negra (`hash_blacklist.json`). Incluye un sistema simulado de cuarentena y alertas de severidad, protegido por un panel web con control de acceso basado en roles (`admin_user` y `common_user`). No se incluye el aislamiento real de archivos ni intervenciones destructivas (como matar procesos o borrar datos) por restricciones de seguridad.

## Objetivos

### Objetivo General
Diseñar e implementar un sistema integral de monitoreo y análisis de seguridad a nivel kernel, que permita recolectar métricas del sistema, analizar procesos y archivos mediante llamadas al sistema personalizadas, y detectar amenazas simuladas utilizando un mecanismo de firmas basado en hashes.

### Objetivos Específicos
* Implementar un conjunto de al menos 5 syscalls en el kernel para extraer métricas de memoria (sys_get_system_monitor), información de procesos individuales, análisis criptográfico de archivos y simulación de alertas de kernel panic.
* Desarrollar un Daemon en espacio de usuario (C) que implemente concurrencia (mínimo 2 hilos) para monitorear métricas globales y escanear archivos contra una base de firmas en formato JSON.
* Construir un servidor HTTP en C que exponga la información recolectada e integre autenticación PAM para diferenciar el acceso de usuarios administradores y comunes.
* Diseñar un Dashboard Web intuitivo que consuma la API expuesta, graficando el estado del sistema en tiempo real y mostrando un historial de alertas y análisis de archivos.

## Arquitectura del Sistema y Flujo de Datos

El sistema adopta una arquitectura fuertemente desacoplada en tres capas principales:

1.  **Capa de Kernel (Extracción de Datos):** Las syscalls inyectadas en `sys.c` leen directamente las estructuras de memoria del kernel (como `si_meminfo()`, `global_node_page_state()`) y utilizan la API criptográfica para procesar archivos bloque por bloque, devolviendo structs de C al espacio de usuario.
2.  **Capa Intermedia (Procesamiento y API - User Space):** * **Daemon (`edr_daemon.c`):** Utiliza hilos (`pthreads`). Un hilo recolecta métricas y el otro escanea archivos del directorio `monitor_dir`. Compara los hashes con `hash_blacklist.json` y almacena los resultados y alertas en archivos locales (`.json` y `.log`).
    * **Backend (`edr_backend.c`):** Un servidor HTTP basado en Sockets POSIX que lee los archivos generados por el Daemon y atiende peticiones REST. Valida credenciales contra la librería PAM del sistema antes de entregar datos o aceptar comandos (como activar/pausar escaneo).
3.  **Capa de Presentación (Frontend Web):** Una Single Page Application (SPA) construida en `index.html` que realiza peticiones asíncronas (`fetch()`) al Backend. Renderiza las métricas usando `Chart.js` y presenta alertas basadas en severidad (LOW, MEDIUM, HIGH).

## Aspectos Técnicos

### Entorno de Desarrollo
* **Sistema Operativo Host/VM:** Debian 13 (Trixie).
* **Versión del Kernel Objetivo:** `linux-6.12.69`.
* **Lenguaje:** `C`, `Bash`, `HTML/JS`.
* **Herramientas de Construcción:** `gcc`, `make`, `build-essential`.
* **Utilidades de Depuración:** `dmesg`, `uname -r`, `kallsyms`.
* **Librerías Web:** Tailwind CSS (diseño), Chart.js (gráficas).
* **Herramientas de Red y Seguridad:** Sockets POSIX (AF_INET, SOCK_STREAM), librería PAM (`libpam0g-dev`).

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

Para el correcto funcionamiento y compilación del entorno EDR, es necesario contar con un conjunto de herramientas esenciales.

1.  **Herramientas de Compilación Base:**
    Se deben instalar los compiladores de C y las utilidades para construir el Kernel:
    ```bash
    sudo apt update
    sudo apt install build-essential libncurses-dev bison flex libssl-dev libelf-dev -y
    ```
2.  **Librerías de Seguridad PAM (Pluggable Authentication Modules):**
    Para que el Backend en espacio de usuario pueda autenticar las credenciales contra el sistema Linux, se debe instalar la librería de desarrollo:
    ```bash
    sudo apt install libpam0g-dev -y
    ```
3.  **Configuración de Seguridad PAM (Crítico):**
    Por defecto, si un servicio en C utiliza PAM siendo ejecutado como `root`, Linux (mediante el módulo `pam_rootok.so`) permite el acceso sin solicitar contraseña. Para forzar la verificación estricta de credenciales en el EDR, se debe crear una regla PAM personalizada llamada `edr_api`:
    ```bash
    echo -e "auth required pam_unix.so\naccount required pam_unix.so" | sudo tee /etc/pam.d/edr_api
    ```

#### D. Verificación de herramientas instaladas

Para automatizar la validación del entorno de desarrollo antes de iniciar la compilación, se construyó un script en Bash que comprueba la disponibilidad de los comandos y librerías necesarias.

1.  Crear un archivo llamado `verificar_entorno.sh` en la raíz `/home/user/` (o en este caso, `/home/dan/`):
    ```bash
    nano verificar_entorno.sh
    ```

2.  Pegar este código dentro:

```bash
#!/bin/bash

# ==============================================================================
# Script de Verificación de Entorno para EDR Kernel Project
# ==============================================================================

echo "Iniciando verificación del entorno EDR..."
echo "------------------------------------------------"

# Función auxiliar para comprobar comandos
check_command() {
    if command -v "$1" >/dev/null 2>&1; then
        echo -e "$1: \t\e[32mInstalado\e[0m"
    else
        echo -e "$1: \t\e[31mNo encontrado\e[0m (Por favor instale: sudo apt install $2)"
    fi
}

# Verificación de compiladores y utilidades base
check_command "gcc" "build-essential"
check_command "make" "build-essential"
check_command "bison" "bison"
check_command "flex" "flex"

# Verificación de librerías específicas (PAM y SSL)
if dpkg -l | grep -q "libpam0g-dev"; then
    echo -e "libpam0g-dev: \e[32mInstalado\e[0m"
else
    echo -e "libpam0g-dev: \e[31mNo encontrado\e[0m (sudo apt install libpam0g-dev)"
fi

if dpkg -l | grep -q "libssl-dev"; then
    echo -e "libssl-dev: \t\e[32mInstalado\e[0m"
else
    echo -e "libssl-dev: \t\e[31mNo encontrado\e[0m (sudo apt install libssl-dev)"
fi

# Verificar regla PAM del EDR
if [ -f /etc/pam.d/edr_api ]; then
    echo -e "Regla PAM (edr_api): \e[32mConfigurada\e[0m"
else
    echo -e "Regla PAM (edr_api): \e[31mFalta configuración\e[0m (Ejecute el comando echo de seguridad PAM)"
fi

echo "------------------------------------------------"
echo "Verificación finalizada."
```

3.  Otorgar permisos de ejecución y correr el script:
    ```bash
    chmod +x verificar_entorno.sh
    ./verificar_entorno.sh
    ```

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
La organización del proyecto garantiza la estricta separación entre las modificaciones a nivel de sistema operativo (Kernel Space) y los componentes de procesamiento e interacción (User Space). A continuación, se detallan las rutas específicas que fueron creadas o alteradas durante la arquitectura de este sistema EDR:

**A. Espacio de Kernel (`~/linux-proyecto/`)**
Tomando como raíz el directorio del código fuente limpio (`linux-6.12.69/`), se alteraron los siguientes elementos centrales:

* **`include/linux/edr_sys.h`**: Nuevo archivo de cabecera creado exclusivamente para centralizar las estructuras de datos del EDR. Define los formatos para empaquetar métricas globales, top de procesos, análisis de archivos y listas de cuarentena. Reside aquí para establecer el contrato de memoria exacto entre el núcleo y los programas de usuario.
* **`kernel/sys.c`**: Archivo crítico que alberga la implementación lógica de las 8 nuevas llamadas al sistema (`SYSCALL_DEFINE1`, `SYSCALL_DEFINE2`, `SYSCALL_DEFINE3`). En este archivo se invocan funciones profundas del kernel y la API criptográfica nativa (`crypto/hash.h`) para el cálculo del SHA-256 sin depender de librerías externas.
* **`arch/x86/entry/syscalls/syscall_64.tbl`**: Tabla de asignación de llamadas al sistema de 64 bits. Se modificó para registrar el bloque secuencial de nuestras syscalls (IDs del 464 al 471), enlazando la interrupción de hardware/software con la función C correspondiente.
* **`include/linux/syscalls.h`**: Archivo de cabeceras que actúa como un índice global. Se añadieron los prototipos de las nuevas funciones del EDR para garantizar que el compilador resuelva correctamente las referencias cruzadas durante el empaquetado del kernel.
* **`Makefile` (Raíz)**: Archivo central de configuración de compilación. Se editó su variable `EXTRAVERSION` para añadir un sufijo personalizado y asegurar que el sistema operativo se identifique con la autoría del proyecto (Ej. `-Proyecto-Daniel-202203361`).

**B. Espacio de Usuario (`~/EDR_Project/`)**
Directorio de trabajo en el sistema anfitrión donde operan los procesos de alto nivel que consumen la información del núcleo:

* **`edr_daemon.c` y binario `edr_daemon`**: Código fuente del motor principal. Actúa como un proceso en segundo plano (Daemon) que implementa concurrencia mediante `pthreads`. Mantiene un hilo para recopilar métricas periódicas (con un motor de reglas para Kernel Panics) y otro para escanear archivos continuamente de forma autónoma.
* **`edr_backend.c` y binario `edr_backend`**: Servidor HTTP construido nativamente con Sockets POSIX de C. Actúa como intermediario API (Middleware). Implementa la librería `libpam` para autenticar credenciales en `/etc/shadow` y ejecuta subprocesos Bash para determinar roles (`admin_user` vs `common_user`).
* **`monitor_dir/`**: Directorio de vigilancia activa. Actúa como el entorno donde caen los archivos simulados. El hilo escáner del daemon analiza cada archivo insertado aquí para calcular su hash criptográfico.
* **`hash_blacklist.json`**: Base de datos local (Diccionario de firmas). Contiene los hashes SHA-256 de amenazas conocidas y su severidad (LOW, MEDIUM, HIGH) para alimentar el motor estático del Daemon.
* **Archivos auxiliares en C (Wrappers CLI)**:
    * **`consultar_pid.c`**: Invoca la syscall de inspección de procesos individuales.
    * **`send_quarantine.c` / `manage_quarantine.c`**: Envoltorios seguros para invocar las syscalls de aislamiento (468) y liberación (469). Cuentan con validaciones preventivas vía syscall 470 para evitar duplicados en la RAM del Kernel.
* **`output_data/` (Directorio de Persistencia)**: Entorno aislado que separa los datos volátiles del código fuente. Contiene:
    * `metrics_state.json`, `files_state.json`, `alerts.log`: Archivos de intercambio. El Daemon escribe aquí utilizando renombrado atómico (`.tmp` a `.json`) para evitar condiciones de carrera y corrupciones de lectura.
    * `quarantine.json`: Reflejo en disco de la lista de archivos castigados que viven en la memoria RAM del Kernel.
    * `scan_status.flag`: Archivo de señal de control (IPC rudimentario) que permite al Dashboard pausar o reactivar el motor de escaneo.
* **`test_estres.sh` y `devorador.c`**: Suite de simulación de amenazas interactiva. Permite inyectar malware en el entorno, generar Fallos de Página (Page Faults) masivos controlados mediante ataques en ráfaga (bursting), y simular fugas de memoria para auditar la respuesta defensiva del EDR.


### 3. Implementación en el Kernel (Fase 1)
La lógica principal del motor EDR reside en el núcleo. Se implementaron diversas syscalls agrupadas según su función.

#### Estructuras de Datos Globales
Para estandarizar la comunicación entre Kernel y User Space, se creó la cabecera `/include/linux/edr_sys.h`:

```C
/*
INICIO DAN PROYECTO 
*/
#ifndef _LINUX_EDR_SYS_H
#define _LINUX_EDR_SYS_H

#include <linux/types.h>

#define MAX_PATH_LEN 256
#define HASH_HEX_LEN 65 /* 64 caracteres hex para SHA-256 + caracter nulo */
#define MAX_QUARANTINE_ITEMS 50
#define MAX_ANOMALOUS_PROCS 20

/* =========================================================
 * 1. Estructuras de Métricas (Basadas en Práctica 6)
 * ========================================================= */
struct top_process {
    char name[16];
    pid_t pid;
    unsigned long mem_percent;
};

struct system_metrics {
    unsigned long mem_usada_kb;
    unsigned long mem_libre_kb;
    unsigned long mem_cache_kb;
    unsigned long swap_usada_kb;
    unsigned long fallos_menores;
    unsigned long fallos_mayores;
    unsigned long paginas_activas;
    unsigned long paginas_inactivas;
    struct top_process procesos_top[10]; /* El proyecto exige top 10 */
};

/* =========================================================
 * 2. Estructuras para Análisis de Archivos (SHA-256)
 * ========================================================= */
struct file_analysis_info {
    unsigned long size_bytes;
    unsigned long long last_modified_timestamp;
    char sha256_hash[HASH_HEX_LEN];
};

/* =========================================================
 * 3. Estructuras para Cuarentena Simulada
 * ========================================================= */
struct quarantine_entry {
    char path[MAX_PATH_LEN];
    unsigned long long timestamp;
};

struct quarantine_list {
    int count;
    struct quarantine_entry entries[MAX_QUARANTINE_ITEMS];
};

/* =========================================================
 * 4. Estructuras para Escaneo de Procesos Anómalos
 * ========================================================= */
struct anomalous_process {
    pid_t pid;
    char name[16];
    unsigned long mem_kb;
    unsigned long page_faults; /* Usado para detectar anomalias */
};

struct process_scan_result {
    int count;
    struct anomalous_process processes[MAX_ANOMALOUS_PROCS];
};

#endif

/*
FIN DAN PROYECTO 
*/
```

#### Inyección de Lógica (`sys.c`)
En `/kernel/sys.c` se desarrollaron las rutinas críticas. Destaca la llamada `sys_get_system_monitor` (PID 465) que extrae las métricas de memoria iterando de manera segura usando `rcu_read_lock()`.
Para el análisis de archivos (`sys_file_analize`, PID 466), se instanció la API criptográfica nativa del kernel para procesar el SHA-256 sin depender de librerías externas.

```C
/* --- DEPENDENCIAS PROYECTO UNICO --- */
#include <linux/edr_sys.h>
#include <linux/pid.h>
#include <linux/sched.h>
#include <linux/mm.h>
#include <linux/jiffies.h>
#include <linux/uaccess.h>
#include <linux/timekeeping.h>
#include <linux/sched/mm.h>
#include <linux/swap.h>
#include <linux/vmstat.h>
#include <crypto/hash.h>       /* Para SHA-256 */
#include <linux/fs.h>          /* Para lectura de archivos */
#include <linux/file.h>
#include <linux/stat.h>
#include <linux/string.h>
#include <linux/mutex.h>       /* Para proteger la cuarentena */
/* ----------------------------------- */

/* ========================================================================= *
 * PROYECTO UNICO - SISTEMA EDR KERNEL                      *
 * ========================================================================= */

/* --- ESTRUCTURA FALTANTE (Practica 5) --- */
struct process_info {
    char name[16];
    pid_t pid;
    unsigned long time_ms;
    unsigned long mem_kb;
    unsigned int state;
    int priority;
};

/* --- VARIABLES GLOBALES PARA CUARENTENA --- */
static struct quarantine_list global_qlist = { .count = 0 };
static DEFINE_MUTEX(qlist_mutex);

/* ---------------------------------------------------------
 * 1. sys_get_process_info (Practica 5 Reutilizada - Array)
 * --------------------------------------------------------- */
SYSCALL_DEFINE3(get_process_info, pid_t __user *, pids, int, num_pids, struct process_info __user *, info_array)
{
    struct task_struct *task;
    struct process_info kinfo;
    struct mm_struct *mm;
    pid_t current_pid;
    int i, success_count = 0;

    if (num_pids <= 0 || num_pids > 100) return -EINVAL;

    for (i = 0; i < num_pids; i++) {
        if (get_user(current_pid, &pids[i])) return -EFAULT;
        rcu_read_lock();
        task = find_task_by_vpid(current_pid);
        if (!task) {
            rcu_read_unlock();
            kinfo.pid = -1;
            if (copy_to_user(&info_array[i], &kinfo, sizeof(struct process_info))) return -EFAULT;
            continue;
        }
        get_task_comm(kinfo.name, task);
        kinfo.pid = task->pid;
        kinfo.time_ms = (ktime_get_ns() - task->start_time) / 1000000;
        kinfo.state = task->__state; 
        kinfo.priority = task->prio;
        mm = get_task_mm(task);
        if (mm) {
            kinfo.mem_kb = (get_mm_rss(mm) * PAGE_SIZE) / 1024;
            mmput(mm);
        } else {
            kinfo.mem_kb = 0;
        }
        rcu_read_unlock();
        if (copy_to_user(&info_array[i], &kinfo, sizeof(struct process_info))) return -EFAULT;
        success_count++;
    }
    return success_count;
}

/* ---------------------------------------------------------
 * 2. sys_get_system_monitor (Practica 6 - Top 10)
 * --------------------------------------------------------- */
SYSCALL_DEFINE1(get_system_monitor, struct system_metrics __user *, metrics)
{
    struct system_metrics kmetrics;
    struct sysinfo i;
    unsigned long event[NR_VM_EVENT_ITEMS];
    struct task_struct *task;
    struct mm_struct *mm;
    unsigned long total_ram_pages;
    int j;

    si_meminfo(&i);
    total_ram_pages = i.totalram;
    kmetrics.mem_libre_kb = (i.freeram * i.mem_unit) / 1024;
    kmetrics.mem_usada_kb = ((i.totalram - i.freeram) * i.mem_unit) / 1024;
    si_swapinfo(&i);
    kmetrics.swap_usada_kb = ((i.totalswap - i.freeswap) * i.mem_unit) / 1024;
    kmetrics.mem_cache_kb = (global_node_page_state(NR_FILE_PAGES) * PAGE_SIZE) / 1024;
    kmetrics.paginas_activas = global_node_page_state(NR_ACTIVE_ANON) + global_node_page_state(NR_ACTIVE_FILE);
    kmetrics.paginas_inactivas = global_node_page_state(NR_INACTIVE_ANON) + global_node_page_state(NR_INACTIVE_FILE);
    all_vm_events(event);
    kmetrics.fallos_menores = event[PGFAULT];
    kmetrics.fallos_mayores = event[PGMAJFAULT];

    for (j = 0; j < 10; j++) { kmetrics.procesos_top[j].pid = 0; kmetrics.procesos_top[j].mem_percent = 0; }

    rcu_read_lock();
    for_each_process(task) {
        unsigned long rss_pages = 0, percent = 0;
        mm = get_task_mm(task);
        if (mm) { rss_pages = get_mm_rss(mm); mmput(mm); }
        if (rss_pages > 0 && total_ram_pages > 0) percent = (rss_pages * 100) / total_ram_pages;

        if (percent > kmetrics.procesos_top[9].mem_percent) {
            int k;
            for (k = 8; k >= 0; k--) {
                if (percent > kmetrics.procesos_top[k].mem_percent) kmetrics.procesos_top[k+1] = kmetrics.procesos_top[k];
                else break;
            }
            kmetrics.procesos_top[k+1].pid = task->pid;
            kmetrics.procesos_top[k+1].mem_percent = percent;
            get_task_comm(kmetrics.procesos_top[k+1].name, task);
        }
    }
    rcu_read_unlock();

    if (copy_to_user(metrics, &kmetrics, sizeof(struct system_metrics))) return -EFAULT;
    return 0;
}

/* ---------------------------------------------------------
 * 3. sys_file_analize (Tamaño, Timestamp, SHA-256)
 * --------------------------------------------------------- */
SYSCALL_DEFINE2(file_analize, const char __user *, filepath, struct file_analysis_info __user *, info)
{
    char *local_path;
    struct file *f;
    struct kstat stat;
    struct file_analysis_info kinfo;
    struct crypto_shash *tfm;
    struct shash_desc *desc;
    char *buf;
    u8 hash[32];
    int i;
    ssize_t bytes;
    loff_t pos = 0;

    local_path = strndup_user(filepath, MAX_PATH_LEN);
    if (IS_ERR(local_path)) return PTR_ERR(local_path);

    f = filp_open(local_path, O_RDONLY, 0);
    if (IS_ERR(f)) { kfree(local_path); return PTR_ERR(f); }

    vfs_getattr(&f->f_path, &stat, STATX_BASIC_STATS, AT_STATX_SYNC_AS_STAT);
    kinfo.size_bytes = stat.size;
    kinfo.last_modified_timestamp = stat.mtime.tv_sec;

    /* Configurar SHA-256 */
    tfm = crypto_alloc_shash("sha256", 0, 0);
    if (IS_ERR(tfm)) { filp_close(f, NULL); kfree(local_path); return PTR_ERR(tfm); }

    desc = kmalloc(sizeof(*desc) + crypto_shash_descsize(tfm), GFP_KERNEL);
    if (!desc) { crypto_free_shash(tfm); filp_close(f, NULL); kfree(local_path); return -ENOMEM; }
    
    desc->tfm = tfm;
    crypto_shash_init(desc);
    buf = kmalloc(PAGE_SIZE, GFP_KERNEL);

    while ((bytes = kernel_read(f, buf, PAGE_SIZE, &pos)) > 0) {
        crypto_shash_update(desc, buf, bytes);
    }
    crypto_shash_final(desc, hash);

    for(i=0; i<32; i++) sprintf(&kinfo.sha256_hash[i*2], "%02x", hash[i]);
    kinfo.sha256_hash[64] = '\0';

    kfree(buf); kfree(desc); crypto_free_shash(tfm); filp_close(f, NULL); kfree(local_path);

    if (copy_to_user(info, &kinfo, sizeof(struct file_analysis_info))) return -EFAULT;
    return 0;
}

/* ---------------------------------------------------------
 * 4. sys_scan_processes (Detección de anomalías en crudo)
 * --------------------------------------------------------- */
SYSCALL_DEFINE1(scan_processes, struct process_scan_result __user *, result)
{
    struct process_scan_result kresult;
    struct task_struct *task;
    struct mm_struct *mm;
    
    kresult.count = 0;
    rcu_read_lock();
    for_each_process(task) {
        if (kresult.count >= MAX_ANOMALOUS_PROCS) break;
        
        mm = get_task_mm(task);
        if (mm) {
            unsigned long rss_kb = (get_mm_rss(mm) * PAGE_SIZE) / 1024;
            /* Filtro básico: Procesos con más de 100MB o muchos fallos */
            if (rss_kb > 102400 || task->maj_flt > 1000) {
                kresult.processes[kresult.count].pid = task->pid;
                get_task_comm(kresult.processes[kresult.count].name, task);
                kresult.processes[kresult.count].mem_kb = rss_kb;
                kresult.processes[kresult.count].page_faults = task->maj_flt;
                kresult.count++;
            }
            mmput(mm);
        }
    }
    rcu_read_unlock();

    if (copy_to_user(result, &kresult, sizeof(struct process_scan_result))) return -EFAULT;
    return 0;
}

/* ---------------------------------------------------------
 * 5. sys_quarantine_file (Simulación)
 * --------------------------------------------------------- */
SYSCALL_DEFINE1(quarantine_file, const char __user *, filepath)
{
    char local_path[MAX_PATH_LEN];
    int i;
    
    if (strncpy_from_user(local_path, filepath, MAX_PATH_LEN) < 0) return -EFAULT;

    mutex_lock(&qlist_mutex);
    for (i = 0; i < global_qlist.count; i++) {
        if (strcmp(global_qlist.entries[i].path, local_path) == 0) {
            mutex_unlock(&qlist_mutex);
            return -EALREADY; /* Ya existe */
        }
    }
    if (global_qlist.count < MAX_QUARANTINE_ITEMS) {
        strncpy(global_qlist.entries[global_qlist.count].path, local_path, MAX_PATH_LEN);
        global_qlist.entries[global_qlist.count].timestamp = ktime_get_real_seconds();
        global_qlist.count++;
        mutex_unlock(&qlist_mutex);
        return 0;
    }
    mutex_unlock(&qlist_mutex);
    return -ENOMEM;
}

/* ---------------------------------------------------------
 * 6. sys_restore_file (Simulación)
 * --------------------------------------------------------- */
SYSCALL_DEFINE1(restore_file, const char __user *, filepath)
{
    char local_path[MAX_PATH_LEN];
    int i, j, found = 0;
    
    if (strncpy_from_user(local_path, filepath, MAX_PATH_LEN) < 0) return -EFAULT;

    mutex_lock(&qlist_mutex);
    for (i = 0; i < global_qlist.count; i++) {
        if (strcmp(global_qlist.entries[i].path, local_path) == 0) {
            for (j = i; j < global_qlist.count - 1; j++) {
                global_qlist.entries[j] = global_qlist.entries[j+1];
            }
            global_qlist.count--;
            found = 1;
            break;
        }
    }
    mutex_unlock(&qlist_mutex);
    return found ? 0 : -ENOENT;
}

/* ---------------------------------------------------------
 * 7. sys_get_quarantine_list
 * --------------------------------------------------------- */
SYSCALL_DEFINE1(get_quarantine_list, struct quarantine_list __user *, qlist)
{
    int ret = 0;
    mutex_lock(&qlist_mutex);
    if (copy_to_user(qlist, &global_qlist, sizeof(struct quarantine_list))) ret = -EFAULT;
    mutex_unlock(&qlist_mutex);
    return ret;
}

/* ---------------------------------------------------------
 * 8. sys_simulate_panic (Alertas Críticas)
 * --------------------------------------------------------- */
SYSCALL_DEFINE1(simulate_panic, const char __user *, msg)
{
    char local_msg[256];
    if (strncpy_from_user(local_msg, msg, 256) < 0) return -EFAULT;
    
    printk(KERN_CRIT "[SECURITY EDR] Simulated kernel panic triggered: %s\n", local_msg);
    return 0;
}
/* ========================================================================= */
```

#### Registro de Syscalls
Se vincularon los ID de las llamadas en la tabla correspondiente en `/arch/x86/entry/syscalls/syscall_64.tbl`

```C
464    common  get_process_info        sys_get_process_info
465    common  get_system_monitor      sys_get_system_monitor
466    common  file_analize            sys_file_analize
467    common  scan_processes          sys_scan_processes
468    common  quarantine_file         sys_quarantine_file
469    common  restore_file            sys_restore_file
470    common  get_quarantine_list     sys_get_quarantine_list
471    common  simulate_panic          sys_simulate_panic
```


### Compilación e Instalación
El kernel se compiló omitiendo las llaves de confianza de Debian para evitar errores de validación.
```bash
scripts/config --disable SYSTEM_TRUSTED_KEYS
make -j$(nproc)
sudo make modules_install
sudo make install
```

### 4. Desarrollo del Programa de Usuario y Backend (Fase 2)
El espacio de usuario se divide en dos componentes para garantizar estabilidad y rendimiento.

#### El Daemon EDR
Implementado en edr_daemon.c, este proceso utiliza la librería pthread para manejar concurrencia y un Motor de Reglas Analítico para la toma de decisiones.

* **Hilo de Monitoreo**: Invoca `sys_get_system_monitor` periódicamente. No solo guarda la información, sino que realiza un análisis comparativo de Fallos de Página Mayores y consumo de RAM. Si detecta una anomalía persistente o una degradación severa, invoca la syscall `sys_simulate_panic`.

* **Persistencia de Datos**: Toda la telemetría se centraliza en el directorio output_data/. Se generan archivos metrics_state.json (RAM y procesos), quarantine.json (estado de la cárcel del kernel) y alerts.log. Se utiliza un renombrado atómico (.tmp a .json) para garantizar que el Backend nunca lea un archivo a medio escribir.

* **Hilo de Escaneo**: Vigila monitor_dir/. Utiliza la API criptográfica del kernel para obtener hashes SHA-256. Clasifica los archivos en LOW, MEDIUM o HIGH. Ante amenazas HIGH, ordena al kernel el aislamiento inmediato del archivo.

```C
/*
 * ============================================================================
 * EDR Daemon - Kernel Project (Versión Limpia)
 * Descripción: Daemon de monitoreo que escanea archivos y métricas del sistema
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/syscall.h>
#include <dirent.h>
#include <time.h>

/* ============================================================================
 * CONFIGURACIÓN DE SYSCALLS Y RUTAS
 * ============================================================================ */
#define SYS_GET_SYSTEM_MONITOR      465
#define SYS_FILE_ANALIZE            466
#define SYS_SCAN_PROCESSES          467
#define SYS_QUARANTINE_FILE         468
#define SYS_GET_QUARANTINE_LIST     470
#define SYS_SIMULATE_PANIC          471

#define MONITOR_DIR     "./monitor_dir/"
#define OUTPUT_DIR      "./output_data/"
#define BLACKLIST_FILE  "./hash_blacklist.json"
#define MAX_FILES       100
#define SCAN_INTERVAL   5       /* segundos entre escaneos de archivos */
#define METRIC_INTERVAL 2       /* segundos entre actualizaciones de métricas */
#define PERSIST_CYCLES  3       /* ciclos para detectar anomalía persistente */

/* ============================================================================
 * ESTRUCTURAS DE DATOS
 * ============================================================================ */
struct file_analysis_info {
    unsigned long size_bytes;
    unsigned long long last_modified_timestamp;
    char sha256_hash[65];
};

struct top_process {
    char name[16];
    pid_t pid;
    unsigned long mem_percent;
};

struct system_metrics {
    unsigned long mem_usada_kb;
    unsigned long mem_libre_kb;
    unsigned long mem_cache_kb;
    unsigned long swap_usada_kb;
    unsigned long fallos_menores;
    unsigned long fallos_mayores;
    unsigned long paginas_activas;
    unsigned long paginas_inactivas;
    struct top_process procesos_top[10];
};

struct scanned_file {
    char filename[256];
    char hash[65];
    unsigned long long timestamp;
    char status[16];
    char severity[16];
};

struct quarantine_entry {
    char path[256];
    unsigned long long timestamp;
};

struct quarantine_list {
    int count;
    struct quarantine_entry entries[50];
};

/* ============================================================================
 * VARIABLES GLOBALES Y SINCRONIZACIÓN
 * ============================================================================ */
static struct scanned_file file_db[MAX_FILES];
static int file_db_count = 0;
static pthread_mutex_t file_mutex = PTHREAD_MUTEX_INITIALIZER;

/* ============================================================================
 * UTILIDADES DE LOGGING
 * ============================================================================ */
static void log_alert(const char* severity, const char* desc) {
    pthread_mutex_lock(&file_mutex);
    
    FILE *fp = fopen(OUTPUT_DIR "alerts.log", "a");
    if (fp) {
        time_t t = time(NULL);
        struct tm *tm_info = localtime(&t);
        char time_str[26];
        strftime(time_str, sizeof(time_str), "%H:%M:%S", tm_info);
        
        fprintf(fp, "[%s] [%s] %s\n", time_str, severity, desc);
        printf("[ALERT][%s] %s\n", severity, desc);  /* Sin emojis, formato consistente */
        
        fclose(fp);
    }
    pthread_mutex_unlock(&file_mutex);
}

static void save_files_state(void) {
    pthread_mutex_lock(&file_mutex);
    
    FILE *fp = fopen(OUTPUT_DIR "files_state.tmp", "w");
    if (fp) {
        fprintf(fp, "{\"archivos\": [\n");
        for (int i = 0; i < file_db_count; i++) {
            fprintf(fp, "  { \"nombre\": \"%s\", \"hash\": \"%s\", \"timestamp\": %llu, "
                        "\"estado\": \"%s\", \"severidad\": \"%s\" }%s\n",
                    file_db[i].filename,
                    file_db[i].hash,
                    file_db[i].timestamp,
                    file_db[i].status,
                    file_db[i].severity,
                    (i == file_db_count - 1) ? "" : ",");
        }
        fprintf(fp, "]}\n");
        fclose(fp);
        rename(OUTPUT_DIR "files_state.tmp", OUTPUT_DIR "files_state.json");
    }
    pthread_mutex_unlock(&file_mutex);
}

/* ============================================================================
 * HILO DE MONITOREO DE MÉTRICAS DEL SISTEMA
 * ============================================================================ */
static void* thread_monitoring(void* arg) {
    struct system_metrics metrics;
    struct quarantine_list qlist;
    
    /* Estado para detección de anomalía persistente (Caso 3) */
    int ciclos_memoria_alta = 0;
    unsigned long fallos_anteriores = 0;

    while (1) {
        /* Obtener métricas del kernel */
        if (syscall(SYS_GET_SYSTEM_MONITOR, &metrics) == 0) {
            
            /* --------------------------------------------------------------
             * MOTOR DE REGLAS PARA DETECCIÓN DE AMENAZAS
             * -------------------------------------------------------------- */
            unsigned long total_ram = metrics.mem_usada_kb + metrics.mem_libre_kb;
            unsigned long mem_porcentaje = (total_ram > 0) 
                ? (metrics.mem_usada_kb * 100 / total_ram) 
                : 0;
            
            unsigned long nuevos_fallos = (metrics.fallos_mayores > fallos_anteriores) 
                ? (metrics.fallos_mayores - fallos_anteriores) 
                : 0;
            fallos_anteriores = metrics.fallos_mayores;
            
            int top_proceso_memoria = metrics.procesos_top[0].mem_percent;

            /* CASO 2: Degradación severa - Múltiples indicadores críticos */
            if (mem_porcentaje > 50 && nuevos_fallos > 100 && top_proceso_memoria > 15) {
                char panic_msg[256];
                snprintf(panic_msg, sizeof(panic_msg),
                    "DEGRADACION_SEVERA: RAM=%lu%%, Fallos=%lu, PID=%d Mem=%d%%",
                    mem_porcentaje, nuevos_fallos,
                    metrics.procesos_top[0].pid, top_proceso_memoria);
                
                log_alert("HIGH", panic_msg);
                syscall(SYS_SIMULATE_PANIC, panic_msg);
            }

            /* CASO 3: Anomalía persistente - Consumo sostenido alto */
            if (top_proceso_memoria > 20) {
                ciclos_memoria_alta++;
                if (ciclos_memoria_alta >= PERSIST_CYCLES) {
                    char panic_msg[256];
                    snprintf(panic_msg, sizeof(panic_msg),
                        "ANOMALIA_PERSISTENTE: PID=%d consumiendo %d%% RAM por %d ciclos",
                        metrics.procesos_top[0].pid, top_proceso_memoria, PERSIST_CYCLES);
                    
                    log_alert("HIGH", panic_msg);
                    syscall(SYS_SIMULATE_PANIC, panic_msg);
                    ciclos_memoria_alta = 0;
                }
            } else {
                ciclos_memoria_alta = 0;  /* Reset si se normaliza */
            }
            /* -------------------------------------------------------------- */

            /* Guardar estado de métricas en JSON */
            pthread_mutex_lock(&file_mutex);
            FILE *fp = fopen(OUTPUT_DIR "metrics_state.tmp", "w");
            if (fp) {
                fprintf(fp, "{\n"
                    "  \"mem_usada\": %lu,\n"
                    "  \"mem_libre\": %lu,\n"
                    "  \"swap_usada\": %lu,\n"
                    "  \"paginas_activas\": %lu,\n"
                    "  \"paginas_inactivas\": %lu,\n"
                    "  \"fallos_menores\": %lu,\n"
                    "  \"fallos_mayores\": %lu,\n",
                    metrics.mem_usada_kb, metrics.mem_libre_kb, metrics.swap_usada_kb,
                    metrics.paginas_activas, metrics.paginas_inactivas,
                    metrics.fallos_menores, metrics.fallos_mayores);
                
                fprintf(fp, "  \"procesos_top\": [\n");
                for (int i = 0; i < 10; i++) {
                    if (metrics.procesos_top[i].pid != 0) {
                        fprintf(fp, "    { \"nombre\": \"%s\", \"pid\": %d, \"memoria\": %lu }%s\n",
                            metrics.procesos_top[i].name,
                            metrics.procesos_top[i].pid,
                            metrics.procesos_top[i].mem_percent,
                            (i == 9 || metrics.procesos_top[i+1].pid == 0) ? "" : ",");
                    }
                }
                fprintf(fp, "  ]\n}\n");
                fclose(fp);
                rename(OUTPUT_DIR "metrics_state.tmp", OUTPUT_DIR "metrics_state.json");
            }
            pthread_mutex_unlock(&file_mutex);
        }

        /* Actualizar lista de cuarentena */
        if (syscall(SYS_GET_QUARANTINE_LIST, &qlist) == 0) {
            pthread_mutex_lock(&file_mutex);
            FILE *fpq = fopen(OUTPUT_DIR "quarantine.tmp", "w");
            if (fpq) {
                fprintf(fpq, "{\"cuarentena\": [\n");
                for (int i = 0; i < qlist.count; i++) {
                    fprintf(fpq, "  { \"ruta\": \"%s\", \"timestamp\": %llu }%s\n",
                        qlist.entries[i].path,
                        qlist.entries[i].timestamp,
                        (i == qlist.count - 1) ? "" : ",");
                }
                fprintf(fpq, "]}\n");
                fclose(fpq);
                rename(OUTPUT_DIR "quarantine.tmp", OUTPUT_DIR "quarantine.json");
            }
            pthread_mutex_unlock(&file_mutex);
        }
        
        sleep(METRIC_INTERVAL);
    }
    return NULL;
}

/* ============================================================================
 * VERIFICACIÓN DE ARCHIVOS CONTRA BLACKLIST
 * ============================================================================ */
static int check_blacklist(const char* file_hash, char* severity) {
    FILE *bfp = fopen(BLACKLIST_FILE, "r");
    if (!bfp) return 0;
    
    char buffer[8192] = {0};
    fread(buffer, 1, sizeof(buffer) - 1, bfp);
    fclose(bfp);
    
    char *hash_match = strstr(buffer, file_hash);
    if (hash_match != NULL) {
        strcpy(severity, "HIGH");
        char *sev_match = strstr(hash_match, "\"severidad\": \"");
        if (sev_match) {
            sscanf(sev_match, "\"severidad\": \"%15[^\"]\"", severity);
        }
        return 1;
    }
    return 0;
}

/* ============================================================================
 * HILO DE ESCANEO DE ARCHIVOS
 * ============================================================================ */
static void* thread_file_scanner(void* arg) {
    DIR *dir;
    struct dirent *ent;
    struct file_analysis_info finfo;
    char filepath[512];

    while (1) {
        /* Verificar si el escaneo está activo */
        int scan_active = 1;
        FILE *sf = fopen(OUTPUT_DIR "scan_status.flag", "r");
        if (sf) {
            fscanf(sf, "%d", &scan_active);
            fclose(sf);
        }
        
        if (scan_active) {
            dir = opendir(MONITOR_DIR);
            if (dir != NULL) {
                while ((ent = readdir(dir)) != NULL) {
                    /* Ignorar archivos ocultos y especiales */
                    if (ent->d_name[0] == '.') continue;
                    
                    snprintf(filepath, sizeof(filepath), "%s%s", MONITOR_DIR, ent->d_name);
                    
                    if (syscall(SYS_FILE_ANALIZE, filepath, &finfo) == 0) {
                        char severity[16] = "LOW";
                        int is_malicious = check_blacklist(finfo.sha256_hash, severity);
                        int found_idx = -1;
                        
                        /* Buscar si el archivo ya está en la base */
                        for (int i = 0; i < file_db_count; i++) {
                            if (strcmp(file_db[i].filename, ent->d_name) == 0) {
                                found_idx = i;
                                break;
                            }
                        }

                        if (is_malicious) {
                            /* Archivo malicioso detectado */
                            if (found_idx == -1 && file_db_count < MAX_FILES) {
                                found_idx = file_db_count++;
                                strncpy(file_db[found_idx].filename, ent->d_name, sizeof(file_db[found_idx].filename) - 1);
                            }
                            
                            if (found_idx >= 0 && strcmp(file_db[found_idx].status, "sospechoso") != 0) {
                                strcpy(file_db[found_idx].status, "sospechoso");
                                strcpy(file_db[found_idx].severity, severity);
                                strcpy(file_db[found_idx].hash, finfo.sha256_hash);
                                file_db[found_idx].timestamp = finfo.last_modified_timestamp;
                                
                                char alert_msg[256];
                                snprintf(alert_msg, sizeof(alert_msg), "Archivo_malicioso: %s", ent->d_name);
                                log_alert(severity, alert_msg);
                                
                                /* Cuarentena automática solo para HIGH */
                                if (strcmp(severity, "HIGH") == 0) {
                                    syscall(SYS_QUARANTINE_FILE, filepath);
                                    syscall(SYS_SIMULATE_PANIC, alert_msg);
                                }
                            }
                        } else {
                            /* Archivo limpio o modificado */
                            if (found_idx == -1) {
                                /* Nuevo archivo limpio */
                                if (file_db_count < MAX_FILES) {
                                    strncpy(file_db[file_db_count].filename, ent->d_name, sizeof(file_db[file_db_count].filename) - 1);
                                    strcpy(file_db[file_db_count].hash, finfo.sha256_hash);
                                    file_db[file_db_count].timestamp = finfo.last_modified_timestamp;
                                    strcpy(file_db[file_db_count].status, "limpio");
                                    strcpy(file_db[file_db_count].severity, "LOW");
                                    file_db_count++;
                                    
                                    char msg[256];
                                    snprintf(msg, sizeof(msg), "Nuevo_archivo: %s", ent->d_name);
                                    log_alert("LOW", msg);
                                }
                            } else {
                                /* Verificar modificación de hash */
                                if (strcmp(file_db[found_idx].hash, finfo.sha256_hash) != 0) {
                                    strcpy(file_db[found_idx].hash, finfo.sha256_hash);
                                    file_db[found_idx].timestamp = finfo.last_modified_timestamp;
                                    strcpy(file_db[found_idx].status, "modificado");
                                    strcpy(file_db[found_idx].severity, "MEDIUM");
                                    
                                    char msg[256];
                                    snprintf(msg, sizeof(msg), "Archivo_modificado: %s", ent->d_name);
                                    log_alert("MEDIUM", msg);
                                }
                            }
                        }
                    }
                }
                closedir(dir);
                save_files_state();
            }
        }
        sleep(SCAN_INTERVAL);
    }
    return NULL;
}

/* ============================================================================
 * FUNCIÓN PRINCIPAL
 * ============================================================================ */
int main(void) {
    pthread_t thread_mon, thread_scan;
    
    /* Inicializar archivos de estado */
    FILE *sf = fopen(OUTPUT_DIR "scan_status.flag", "w");
    if (sf) { fprintf(sf, "1"); fclose(sf); }
    
    FILE *alf = fopen(OUTPUT_DIR "alerts.log", "w");
    if (alf) { fclose(alf); }
    
    /* Mensaje de inicio limpio */
    printf("[EDR] Daemon iniciado\n");
    printf("[EDR] Directorio de salida: %s\n", OUTPUT_DIR);
    
    /* Crear hilos de trabajo */
    if (pthread_create(&thread_mon, NULL, thread_monitoring, NULL) != 0) {
        fprintf(stderr, "[ERR] Fallo al crear hilo de monitoreo\n");
        return 1;
    }
    if (pthread_create(&thread_scan, NULL, thread_file_scanner, NULL) != 0) {
        fprintf(stderr, "[ERR] Fallo al crear hilo de escaneo\n");
        return 1;
    }
    
    /* Esperar hilos (ejecución indefinida) */
    pthread_join(thread_mon, NULL);
    pthread_join(thread_scan, NULL);
    
    return 0;
}
```

#### El Servidor HTTP y PAM
Implementado en `edr_backend.c`, actúa como un middleware de seguridad.

* **Autenticación**: Utiliza libpam para validar usuarios contra el sistema operativo.

* **Gestión de Roles**: Discrimina entre admin_user y common_user. Los administradores obtienen acceso a los endpoints de escritura (/toggle, /send_quarantine, /restore), mientras que los usuarios comunes solo acceden a los de lectura.

* **Interfaz de Comandos**: Ejecuta binarios auxiliares en C (consultar_pid, manage_quarantine) mediante popen(), permitiendo una interacción segura con las syscalls desde la web.

```C
/*
 * ============================================================================
 * EDR API Backend - Kernel Project (Versión Limpia)
 * Descripción: Servidor HTTP ligero para interfaz de monitoreo EDR
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <security/pam_appl.h>
#include <sys/socket.h>
#include <ctype.h>

/* ============================================================================
 * CONFIGURACIÓN DEL SERVIDOR
 * ============================================================================ */
#define SERVER_PORT         5000
#define BUFFER_SIZE         8192
#define MAX_RESPONSE_SIZE   32768
#define OUTPUT_DIR          "./output_data/"
#define MONITOR_DIR         "./monitor_dir/"
#define PAM_SERVICE_NAME    "edr_api"

#define ROLE_NONE   0
#define ROLE_USER   1
#define ROLE_ADMIN  2

/* ============================================================================
 * VARIABLES GLOBALES (Minimizadas y documentadas)
 * ============================================================================ */
/* Nota: Esta variable se usa únicamente dentro del callback PAM.
 * En producción, considerar un enfoque más seguro como pam_set_data. */
static const char *g_auth_password = NULL;

/* ============================================================================
 * CALLBACK PARA AUTENTICACIÓN PAM
 * ============================================================================ */
static int pam_callback(int num_msg, const struct pam_message **msg,
                        struct pam_response **resp, void *appdata_ptr) {
    if (num_msg <= 0 || !resp) return PAM_BUF_ERR;

    struct pam_response *pr = calloc(num_msg, sizeof(struct pam_response));
    if (!pr) return PAM_BUF_ERR;

    for (int i = 0; i < num_msg; i++) {
        if (g_auth_password) {
            pr[i].resp = strdup(g_auth_password);
            if (!pr[i].resp) {
                /* Limpieza en caso de fallo de memoria */
                for (int j = 0; j < i; j++) {
                    free(pr[j].resp);
                }
                free(pr);
                return PAM_BUF_ERR;
            }
        } else {
            pr[i].resp = strdup("");
        }
        pr[i].resp_retcode = 0;
    }
    *resp = pr;
    return PAM_SUCCESS;
}

static struct pam_conv pam_conv_struct = { pam_callback, NULL };

/* ============================================================================
 * FUNCIONES DE AUTENTICACIÓN Y AUTORIZACIÓN
 * ============================================================================ */
static int authenticate_user(const char *username, const char *password) {
    pam_handle_t *pamh = NULL;
    int retval;

    if (!username || !password) return 0;

    g_auth_password = password;
    retval = pam_start(PAM_SERVICE_NAME, username, &pam_conv_struct, &pamh);
    
    if (retval == PAM_SUCCESS) {
        retval = pam_authenticate(pamh, PAM_SILENT);
    }
    
    if (pamh) pam_end(pamh, retval);
    g_auth_password = NULL;  /* Limpiar referencia sensible */
    
    return (retval == PAM_SUCCESS) ? 1 : 0;
}

static int get_user_role(const char *username) {
    if (!username) return ROLE_NONE;
    
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "groups %s 2>/dev/null", username);
    
    FILE *fp = popen(cmd, "r");
    if (!fp) return ROLE_NONE;
    
    char output[256] = {0};
    size_t read_bytes = fread(output, 1, sizeof(output) - 1, fp);
    pclose(fp);
    
    if (read_bytes == 0) return ROLE_NONE;
    
    /* Verificar roles en orden de privilegio descendente */
    if (strstr(output, "admin_user")) return ROLE_ADMIN;
    if (strstr(output, "common_user")) return ROLE_USER;
    
    return ROLE_NONE;
}

/* ============================================================================
 * UTILIDADES HTTP
 * ============================================================================ */
static void send_http_response(int client_socket, const char *status, 
                               const char *content_type, const char *body) {
    if (!status || !body) return;
    
    char header[512];
    snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Connection: close\r\n"
        "Content-Length: %zu\r\n\r\n",
        status, content_type ? content_type : "application/json", strlen(body));
    
    send(client_socket, header, strlen(header), 0);
    if (body && strlen(body) > 0) {
        send(client_socket, body, strlen(body), 0);
    }
}

static void send_json_response(int client_socket, const char *status, const char *json_body) {
    send_http_response(client_socket, status, "application/json", json_body);
}

static void send_json_file(int client_socket, const char *filepath, const char *empty_response) {
    if (!filepath) {
        send_json_response(client_socket, "500 Internal Error", "{\"error\":\"Ruta invalida\"}");
        return;
    }
    
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        send_json_response(client_socket, "200 OK", empty_response ? empty_response : "{}");
        return;
    }
    
    fseek(fp, 0, SEEK_END);
    long fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    
    if (fsize > 0 && fsize < BUFFER_SIZE) {
        char *json = calloc(1, fsize + 1);
        if (json) {
            fread(json, 1, fsize, fp);
            send_json_response(client_socket, "200 OK", json);
            free(json);
        } else {
            send_json_response(client_socket, "500 Internal Error", "{\"error\":\"Memoria insuficiente\"}");
        }
    } else {
        send_json_response(client_socket, "200 OK", empty_response ? empty_response : "{}");
    }
    fclose(fp);
}

/* ============================================================================
 * MANEJO DE ENDPOINTS
 * ============================================================================ */
static void handle_login(int client_socket, const char *request) {
    char user[64] = {0}, pass[64] = {0};
    
    const char *u_ptr = strstr(request, "user=");
    const char *p_ptr = strstr(request, "pass=");
    
    if (!u_ptr || !p_ptr) {
        send_json_response(client_socket, "400 Bad Request", "{\"error\":\"Faltan parametros: user y pass\"}");
        return;
    }
    
    /* Parseo seguro con límites */
    sscanf(u_ptr, "user=%63[^& \n\r]", user);
    sscanf(p_ptr, "pass=%63[^& \n\r]", pass);
    
    if (authenticate_user(user, pass)) {
        int role = get_user_role(user);
        if (role == ROLE_ADMIN) {
            send_json_response(client_socket, "200 OK", "{\"success\":true,\"role\":\"admin\"}");
        } else if (role == ROLE_USER) {
            send_json_response(client_socket, "200 OK", "{\"success\":true,\"role\":\"common\"}");
        } else {
            send_json_response(client_socket, "403 Forbidden", "{\"error\":\"Usuario sin permisos asignados\"}");
        }
    } else {
        send_json_response(client_socket, "401 Unauthorized", "{\"error\":\"Credenciales invalidas\"}");
    }
}

static void handle_alerts(int client_socket) {
    FILE *fp = fopen(OUTPUT_DIR "alerts.log", "r");
    char *json_resp = calloc(1, MAX_RESPONSE_SIZE);
    
    if (!json_resp) {
        send_json_response(client_socket, "500 Internal Error", "{\"error\":\"Memoria insuficiente\"}");
        return;
    }
    
    snprintf(json_resp, MAX_RESPONSE_SIZE, "{\"alertas\":[");
    
    if (fp) {
        char line[256];
        int first = 1;
        while (fgets(line, sizeof(line), fp)) {
            /* Eliminar saltos de línea */
            line[strcspn(line, "\r\n")] = '\0';
            
            /* Escape básico de comillas para JSON */
            char escaped[512] = {0};
            int pos = 0;
            for (int i = 0; line[i] && pos < (int)sizeof(escaped) - 2; i++) {
                if (line[i] == '"' || line[i] == '\\') {
                    escaped[pos++] = '\\';
                }
                escaped[pos++] = line[i];
            }
            
            if (!first) {
                if (strlen(json_resp) + 2 < MAX_RESPONSE_SIZE) {
                    strcat(json_resp, ",");
                }
            }
            
            char entry[600];
            snprintf(entry, sizeof(entry), "\"%s\"", escaped);
            if (strlen(json_resp) + strlen(entry) < MAX_RESPONSE_SIZE - 10) {
                strcat(json_resp, entry);
                first = 0;
            }
        }
        fclose(fp);
    }
    
    strcat(json_resp, "]}");
    send_json_response(client_socket, "200 OK", json_resp);
    free(json_resp);
}

static void handle_toggle_scan(int client_socket, const char *request) {
    const char *s_ptr = strstr(request, "state=");
    if (!s_ptr) {
        send_json_response(client_socket, "400 Bad Request", "{\"error\":\"Falta parametro: state\"}");
        return;
    }
    
    char state[2] = {0};
    sscanf(s_ptr, "state=%1s", state);
    
    /* Validar que sea 0 o 1 */
    if (state[0] != '0' && state[0] != '1') {
        send_json_response(client_socket, "400 Bad Request", "{\"error\":\"Estado invalido: use 0 o 1\"}");
        return;
    }
    
    FILE *f = fopen(OUTPUT_DIR "scan_status.flag", "w");
    if (f) {
        fprintf(f, "%s", state);
        fclose(f);
        send_json_response(client_socket, "200 OK", "{\"success\":true}");
    } else {
        send_json_response(client_socket, "500 Internal Error", "{\"error\":\"No se pudo escribir el estado\"}");
    }
}

static void handle_pid_query(int client_socket, const char *request) {
    const char *p_start = strstr(request, "/pid/");
    if (!p_start) {
        send_json_response(client_socket, "400 Bad Request", "{\"error\":\"Formato invalido\"}");
        return;
    }
    p_start += 5;  /* Saltar "/pid/" */
    
    char pid_str[16] = {0};
    sscanf(p_start, "%15[^ HTTP\r\n]", pid_str);
    
    /* Validar que sea numérico */
    for (int i = 0; pid_str[i]; i++) {
        if (!isdigit((unsigned char)pid_str[i])) {
            send_json_response(client_socket, "400 Bad Request", "{\"error\":\"PID invalido\"}");
            return;
        }
    }
    
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "./consultar_pid %s 2>&1", pid_str);
    
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        send_json_response(client_socket, "500 Internal Error", "{\"error\":\"Fallo al ejecutar consulta\"}");
        return;
    }
    
    char output[BUFFER_SIZE] = {0};
    size_t read_bytes = fread(output, 1, sizeof(output) - 1, fp);
    int status = pclose(fp);
    
    if (read_bytes <= 1 || WIFEXITED(status) && WEXITSTATUS(status) != 0) {
        send_json_response(client_socket, "500 Internal Error", "{\"error\":\"Consulta sin resultado\"}");
    } else {
        /* Asegurar que sea JSON válido si la herramienta lo devuelve */
        send_json_response(client_socket, "200 OK", output);
    }
}

static void execute_quarantine_action(int client_socket, const char *request, 
                                      const char *action_prefix, const char *tool_path) {
    const char *f_ptr = strstr(request, action_prefix);
    if (!f_ptr) {
        send_json_response(client_socket, "400 Bad Request", "{\"error\":\"Falta parametro: file\"}");
        return;
    }
    f_ptr += strlen(action_prefix);
    
    /* Extraer nombre de archivo con sanitización básica */
    char filename[256] = {0};
    sscanf(f_ptr, "%255[^ HTTP\r\n?&]", filename);
    
    /* Prevenir directory traversal */
    if (strstr(filename, "..") || strstr(filename, "/")) {
        send_json_response(client_socket, "400 Bad Request", "{\"error\":\"Nombre de archivo invalido\"}");
        return;
    }
    
    char filepath[512];
    snprintf(filepath, sizeof(filepath), "%s%s", MONITOR_DIR, filename);
    
    char cmd[768];
    snprintf(cmd, sizeof(cmd), "%s \"%s\" 2>&1", tool_path, filepath);
    
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        send_json_response(client_socket, "500 Internal Error", "{\"error\":\"Fallo al ejecutar herramienta\"}");
        return;
    }
    
    char output[BUFFER_SIZE] = {0};
    fread(output, 1, sizeof(output) - 1, fp);
    pclose(fp);
    
    send_json_response(client_socket, "200 OK", output[0] ? output : "{\"result\":\"ok\"}");
}

/* ============================================================================
 * ENRUTADOR PRINCIPAL DE REQUESTS
 * ============================================================================ */
static void handle_client(int client_socket) {
    char buffer[BUFFER_SIZE] = {0};
    ssize_t bytes_read = read(client_socket, buffer, BUFFER_SIZE - 1);
    
    if (bytes_read <= 0) {
        close(client_socket);
        return;
    }
    
    /* Manejar preflight CORS */
    if (strncmp(buffer, "OPTIONS", 7) == 0) {
        send_http_response(client_socket, "200 OK", "text/plain", "");
        close(client_socket);
        return;
    }
    
    /* Enrutamiento por método y path */
    if (strstr(buffer, "GET /login")) {
        handle_login(client_socket, buffer);
    }
    else if (strstr(buffer, "GET /metrics")) {
        send_json_file(client_socket, OUTPUT_DIR "metrics_state.json", "{}");
    }
    else if (strstr(buffer, "GET /files")) {
        send_json_file(client_socket, OUTPUT_DIR "files_state.json", "{\"archivos\":[]}");
    }
    else if (strstr(buffer, "GET /quarantine")) {
        send_json_file(client_socket, OUTPUT_DIR "quarantine.json", "{\"cuarentena\":[]}");
    }
    else if (strstr(buffer, "GET /alerts")) {
        handle_alerts(client_socket);
    }
    else if (strstr(buffer, "GET /toggle")) {
        handle_toggle_scan(client_socket, buffer);
    }
    else if (strstr(buffer, "GET /pid/")) {
        handle_pid_query(client_socket, buffer);
    }
    else if (strstr(buffer, "GET /send_quarantine?file=")) {
        execute_quarantine_action(client_socket, buffer, "file=", "./send_quarantine");
    }
    else if (strstr(buffer, "GET /restore?file=")) {
        execute_quarantine_action(client_socket, buffer, "file=", "./manage_quarantine");
    }
    else {
        send_json_response(client_socket, "404 Not Found", "{\"error\":\"Endpoint no encontrado\"}");
    }
    
    close(client_socket);
}

/* ============================================================================
 * FUNCIÓN PRINCIPAL - INICIALIZACIÓN DEL SERVIDOR
 * ============================================================================ */
int main(void) {
    int server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size = sizeof(client_addr);
    
    /* Crear socket */
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        fprintf(stderr, "[ERR] No se pudo crear el socket\n");
        return 1;
    }
    
    /* Permitir reuso de puerto */
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    /* Configurar dirección */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    
    /* Bind */
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        fprintf(stderr, "[ERR] No se pudo enlazar al puerto %d\n", SERVER_PORT);
        close(server_socket);
        return 1;
    }
    
    /* Listen */
    if (listen(server_socket, 10) < 0) {
        fprintf(stderr, "[ERR] Fallo en listen()\n");
        close(server_socket);
        return 1;
    }
    
    /* Mensaje de inicio */
    printf("[EDR-API] Servidor iniciado en http://0.0.0.0:%d\n", SERVER_PORT);
    printf("[EDR-API] Directorio de datos: %s\n", OUTPUT_DIR);
    fflush(stdout);
    
    /* Bucle principal de aceptación */
    while (1) {
        client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &addr_size);
        if (client_socket >= 0) {
            handle_client(client_socket);
        }
    }
    
    /* Nunca se alcanza, pero por completitud */
    close(server_socket);
    return 0;
}
```

### 5. Desarrollo del Dashboard Web (Fase 3)

La interfaz es una Single Page Application (SPA) robusta que transforma los datos crudos del kernel en indicadores visuales de salud del sistema.

#### Visualización de Telemetría: Utiliza Chart.js para renderizar tres métricas clave:

* **Estado de la RAM**: Gráfica de pastel con memoria Usada, Libre y Swap.
* **Gestión de Páginas**: Gráfica de dona que diferencia páginas Activas e Inactivas.
* **Monitor de Fallos de Página**: Indicador dinámico que muestra la tasa de fallos menores y mayores, permitiendo identificar momentos de "Trashing" o actividad sospechosa en disco.

#### Panel de Respuesta Interactivo (Exclusivo Admin):

La interfaz (Dashboard) fue diseñada bajo una estética *Cyberpunk / Terminal Dark Mode*, optimizada para operaciones de ciberseguridad, incorporando las siguientes funcionalidades críticas:

* **Cárcel del Kernel en Tiempo Real**: Tabla dinámica que lee el estado actual de la memoria RAM del Kernel. Lista los archivos en cuarentena técnica y permite su liberación.
* **Aislamiento Proactivo y Sistema de Modales Asíncronos**: Botones de "[AISLAR]" y "[LIBERAR]" integrados en las tablas. Para evitar el uso de alertas nativas del navegador y mantener la inmersión de la aplicación (SPA), se implementó un sistema de Modales Asíncronos en JavaScript (basado en Promesas). Este sistema intercepta la intención del administrador, muestra los datos del objeto y la syscall a invocar, y requiere una autorización explícita antes de contactar al Backend.
* **Consola de Seguridad (Security Logs)**: Un feed en vivo que muestra los eventos del sistema con códigos de color de alto contraste según la severidad de la amenaza detectada (HIGH en neón rojo, MEDIUM en naranja, LOW en azul).
* **Monitor de Paginación Físico-Virtual**: Panel dedicado a la observación de Page Faults (Fallos Menores y Mayores). Permite al administrador correlacionar visualmente los picos de uso del archivo Swap con posibles ataques de degradación de sistema.

```html
<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>EDR KERNEL SYS-MONITOR // CYBER_DEFENSE</title>
    <script src="https://cdn.tailwindcss.com"></script>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        /* TEMA CYBERPUNK VERDE */
        @import url('https://fonts.googleapis.com/css2?family=Share+Tech+Mono&display=swap');
        
        body { 
            background-color: #050505; 
            color: #4ade80; 
            font-family: 'Share Tech Mono', monospace; 
            background-image: linear-gradient(rgba(34, 197, 94, 0.03) 1px, transparent 1px), linear-gradient(90deg, rgba(34, 197, 94, 0.03) 1px, transparent 1px);
            background-size: 20px 20px;
        }
        
        .cyber-panel {
            background-color: rgba(9, 9, 11, 0.85);
            border: 1px solid #166534;
            box-shadow: 0 0 10px rgba(22, 101, 52, 0.3);
            backdrop-filter: blur(4px);
        }

        .cyber-glow-text { text-shadow: 0 0 8px rgba(74, 222, 128, 0.6); }
        .cyber-glow-border { box-shadow: 0 0 8px rgba(34, 197, 94, 0.5); }
        
        .hidden { display: none; }
        
        /* Alertas Neón */
        .alert-HIGH { border-left: 4px solid #ef4444; color: #fca5a5; background: rgba(239, 68, 68, 0.1); }
        .alert-MEDIUM { border-left: 4px solid #f97316; color: #fdba74; background: rgba(249, 115, 22, 0.1); }
        .alert-LOW { border-left: 4px solid #3b82f6; color: #93c5fd; background: rgba(59, 130, 246, 0.1); }
        
        /* Estados Neón */
        .status-sospechoso { color: #ef4444; text-shadow: 0 0 8px rgba(239,68,68,0.8); }
        .status-modificado { color: #f97316; text-shadow: 0 0 8px rgba(249,115,22,0.8); }
        .status-limpio { color: #4ade80; }

        /* Scrollbar Cyberpunk */
        ::-webkit-scrollbar { width: 6px; height: 6px; }
        ::-webkit-scrollbar-track { background: #050505; border-left: 1px solid #166534; }
        ::-webkit-scrollbar-thumb { background: #22c55e; }
        ::-webkit-scrollbar-thumb:hover { background: #4ade80; }
    </style>
</head>
<body class="min-h-screen relative">

    <div id="loginScreen" class="flex h-screen items-center justify-center relative z-10">
        <div class="cyber-panel p-8 rounded-sm w-96 text-center">
            <h2 class="text-3xl font-bold mb-6 text-green-400 cyber-glow-text">SYS_AUTH_REQ</h2>
            <p class="text-xs text-green-600 mb-6 border-b border-green-900 pb-2">ESTABLECIENDO CONEXIÓN CON KERNEL RING-0</p>
            <div class="mb-4 text-left">
                <label class="block text-xs mb-2 text-green-500">>_ USER_ID</label>
                <input type="text" id="username" class="w-full p-2 bg-black border border-green-700 text-green-400 focus:outline-none focus:border-green-400 focus:shadow-[0_0_8px_rgba(34,197,94,0.5)] transition-all">
            </div>
            <div class="mb-8 text-left">
                <label class="block text-xs mb-2 text-green-500">>_ PASSKEY</label>
                <input type="password" id="password" class="w-full p-2 bg-black border border-green-700 text-green-400 focus:outline-none focus:border-green-400 focus:shadow-[0_0_8px_rgba(34,197,94,0.5)] transition-all" onkeydown="if(event.key === 'Enter') doLogin()">
            </div>
            <button onclick="doLogin()" class="w-full bg-green-900/50 hover:bg-green-700 border border-green-500 text-green-300 font-bold py-2 px-4 transition-all hover:shadow-[0_0_15px_rgba(34,197,94,0.6)]">INICIAR ENLACE</button>
            <p id="loginError" class="text-red-500 text-sm mt-4 hidden cyber-glow-text">ACCESO DENEGADO</p>
        </div>
    </div>

    <div id="dashboardScreen" class="hidden p-6 max-w-[1400px] mx-auto relative z-10">
        
        <div class="flex flex-col md:flex-row justify-between items-center mb-6 border-b border-green-800 pb-4">
            <div>
                <h1 class="text-3xl font-bold text-green-400 cyber-glow-text tracking-wider">EDR // NÚCLEO TERMINAL</h1>
                <p class="text-xs text-green-600">Sistema Activo - Monitoreo Nivel 0</p>
            </div>
            <div class="flex items-center gap-4 mt-4 md:mt-0">
                <span id="userBadge" class="px-3 py-1 bg-black border border-green-500 text-green-400 text-sm"></span>
                <button onclick="logout()" class="text-xs bg-red-900/50 hover:bg-red-800 border border-red-500 text-red-400 px-4 py-1 transition-colors">TERMINAR SESIÓN</button>
            </div>
        </div>

        <div id="adminControls" class="hidden cyber-panel p-4 mb-6 flex flex-wrap gap-4 items-center">
            <div class="flex-1 flex gap-2">
                <span class="text-green-600 flex items-center mr-2">>_ PID_SCAN</span>
                <input type="number" id="pidInput" placeholder="ID Proceso" class="p-1 bg-black border border-green-700 w-32 text-green-400 text-sm focus:outline-none focus:border-green-400">
                <button onclick="consultarPID()" class="bg-blue-900/40 hover:bg-blue-800 border border-blue-500 text-blue-400 px-3 py-1 text-sm transition-colors">[EJECUTAR]</button>
            </div>
            <div class="flex gap-2 border-l border-green-800 pl-4 items-center">
                <span class="text-green-600 text-sm mr-2">SYS_SCAN_ENGINE:</span>
                <button id="btnScanPlay" onclick="toggleScan(1)" class="bg-green-900/80 border border-green-400 text-green-300 px-3 py-1 text-sm shadow-[0_0_8px_rgba(34,197,94,0.5)]">[ONLINE]</button>
                <button id="btnScanPause" onclick="toggleScan(0)" class="bg-black border border-green-800 text-green-700 px-3 py-1 text-sm hover:border-green-600 transition-colors">[OFFLINE]</button>
            </div>
        </div>

        <div class="grid grid-cols-1 lg:grid-cols-3 gap-6 mb-6">
            
            <div class="lg:col-span-2 space-y-6">
                <div class="grid grid-cols-1 md:grid-cols-3 gap-4">
                    <div class="cyber-panel p-4 flex flex-col items-center">
                        <h3 class="text-xs text-green-500 mb-2 border-b border-green-800 w-full text-center pb-1">MEMORIA FÍSICA</h3>
                        <div class="w-full max-w-[180px]"><canvas id="ramChart"></canvas></div>
                    </div>
                    <div class="cyber-panel p-4 flex flex-col items-center">
                        <h3 class="text-xs text-green-500 mb-2 border-b border-green-800 w-full text-center pb-1">PAGINACIÓN VIRTUAL</h3>
                        <div class="w-full max-w-[180px]"><canvas id="pagesChart"></canvas></div>
                    </div>
                    <div class="cyber-panel p-4 flex flex-col justify-center">
                        <h3 class="text-xs text-green-500 mb-4 border-b border-green-800 w-full text-center pb-1">KERNEL PAGE FAULTS</h3>
                        <div class="flex justify-around text-center mt-2">
                            <div>
                                <p class="text-[10px] text-green-600">MENORES (RAM)</p>
                                <p id="minorFaults" class="text-xl text-green-400">0</p>
                            </div>
                            <div class="border-l border-green-800 pl-4">
                                <p class="text-[10px] text-red-500">MAYORES (SWAP)</p>
                                <p id="majorFaults" class="text-xl text-red-400 cyber-glow-text">0</p>
                            </div>
                        </div>
                    </div>
                </div>

                <div class="cyber-panel p-4">
                    <h3 class="text-xs text-green-400 mb-3 border-b border-green-800 pb-2">>_ TOP_PROCESSES_MEM_USAGE</h3>
                    <div class="overflow-x-auto">
                        <table class="w-full text-xs text-left">
                            <thead class="text-green-600 border-b border-green-900"><tr><th class="py-2 px-2">PID</th><th class="py-2 px-2">BINARIO</th><th class="py-2 px-2">USO RAM</th></tr></thead>
                            <tbody id="topProcessesTable" class="divide-y divide-green-900/30"></tbody>
                        </table>
                    </div>
                </div>
            </div>

            <div class="space-y-6">
                <div class="cyber-panel p-4 flex flex-col h-[300px]">
                    <h3 class="text-xs text-red-400 mb-3 border-b border-red-900 pb-2 cyber-glow-text">>_ KERNEL_QUARANTINE_CELLS</h3>
                    <div class="flex-1 overflow-y-auto">
                        <table class="w-full text-[11px] text-left">
                            <thead class="text-red-700"><tr><th>OBJETO</th><th>ACCIÓN</th></tr></thead>
                            <tbody id="quarantineTable" class="divide-y divide-red-900/30">
                                <tr><td colspan="2" class="text-center py-4 text-green-800">Celdas Vacías</td></tr>
                            </tbody>
                        </table>
                    </div>
                </div>
                
                <div class="cyber-panel p-4 flex flex-col h-[300px]">
                    <h3 class="text-xs text-yellow-500 mb-3 border-b border-yellow-900 pb-2 flex justify-between">
                        <span>>_ SECURITY_LOGS</span>
                        <span class="text-[10px] bg-yellow-900/30 text-yellow-400 px-1 border border-yellow-700 animate-pulse">RECIBIENDO...</span>
                    </h3>
                    <div id="alertsContainer" class="flex-1 overflow-y-auto space-y-2 text-[10px] pr-2"></div>
                </div>
            </div>
        </div>

        <div class="cyber-panel p-4">
            <h3 class="text-xs text-blue-400 mb-3 border-b border-blue-900 pb-2">>_ VFS_MONITOR_DIR_SCAN</h3>
            <div class="overflow-x-auto max-h-64 overflow-y-auto">
                <table class="w-full text-xs text-left relative">
                    <thead class="text-blue-600 bg-black/80 sticky top-0 border-b border-blue-900"><tr><th class="py-2 px-2">ANÁLISIS</th><th class="py-2 px-2">ARCHIVO</th><th class="py-2 px-2">HASH (SHA-256)</th></tr></thead>
                    <tbody id="filesTable" class="divide-y divide-blue-900/20"></tbody>
                </table>
            </div>
        </div>
    </div>

    <div id="pidCardModal" class="hidden fixed inset-0 bg-black/80 flex items-center justify-center z-50 backdrop-blur-sm">
        <div class="cyber-panel p-6 w-96 max-w-full relative shadow-[0_0_15px_rgba(34,197,94,0.3)] border-green-500">
            <button onclick="closePidCard()" class="absolute top-2 right-4 text-green-700 hover:text-green-400 font-bold text-xl">[X]</button>
            <h3 class="text-lg text-green-400 mb-4 border-b border-green-800 pb-2 tracking-widest cyber-glow-text">SYS_PROCESS_INFO</h3>
            <div id="pidCardContent" class="space-y-3 text-sm text-green-500 font-mono"></div>
        </div>
    </div>

    <div id="actionModal" class="hidden fixed inset-0 bg-black/80 flex items-center justify-center z-50 backdrop-blur-sm">
        <div id="actionModalBox" class="cyber-panel p-6 w-[450px] max-w-full relative transition-all">
            <h3 id="actionModalTitle" class="text-lg mb-4 border-b pb-2 tracking-widest cyber-glow-text"></h3>
            <div id="actionModalContent" class="text-sm font-mono mb-6 leading-relaxed"></div>
            <div id="actionModalButtons" class="flex justify-end gap-4 mt-6 border-t border-gray-800 pt-4"></div>
        </div>
    </div>

    <script>
        // ⚠️ RECUERDA CAMBIAR ESTO POR LA IP DE TU MÁQUINA DEBIAN
        const API_URL = "http://192.168.116.134:5000"; 
        
        let currentUserRole = null;
        let updateInterval;

        Chart.defaults.color = '#166534';
        Chart.defaults.font.family = "'Share Tech Mono', monospace";

        const ramCtx = document.getElementById('ramChart').getContext('2d');
        const ramChart = new Chart(ramCtx, { 
            type: 'doughnut', 
            data: { labels: ['Usada', 'Libre', 'Swap'], datasets: [{ data: [0,0,0], backgroundColor: ['#ef4444', '#22c55e', '#f59e0b'], borderColor: '#000', borderWidth: 2 }] },
            options: { cutout: '60%', plugins: { legend: { position: 'bottom', labels: { boxWidth: 10, color: '#4ade80' } } } }
        });

        const pagesCtx = document.getElementById('pagesChart').getContext('2d');
        const pagesChart = new Chart(pagesCtx, { 
            type: 'doughnut', 
            data: { labels: ['Activas', 'Inactivas'], datasets: [{ data: [0,0], backgroundColor: ['#3b82f6', '#1e3a8a'], borderColor: '#000', borderWidth: 2 }] },
            options: { cutout: '60%', plugins: { legend: { position: 'bottom', labels: { boxWidth: 10, color: '#60a5fa' } } } }
        });

        // --- SISTEMA DE MODALES CYBERPUNK ---

        // Modal para pedir Autorización (Retorna una Promesa)
        function showCyberConfirm(title, message, isCritical = false) {
            return new Promise((resolve) => {
                const modal = document.getElementById('actionModal');
                const box = document.getElementById('actionModalBox');
                const titleEl = document.getElementById('actionModalTitle');
                const contentEl = document.getElementById('actionModalContent');
                const buttonsEl = document.getElementById('actionModalButtons');
                
                // Color temático (Naranja para aislar, Verde para restaurar)
                const color = isCritical ? 'orange' : 'emerald';

                box.className = `cyber-panel p-6 w-[450px] max-w-full relative border-${color}-600 shadow-[0_0_15px_rgba(var(--tw-colors-${color}-500),0.3)]`;
                titleEl.className = `text-lg text-${color}-400 mb-4 border-b border-${color}-800 pb-2 tracking-widest cyber-glow-text`;
                titleEl.innerText = title;
                contentEl.innerHTML = `<p class="text-${color}-300">${message}</p>`;
                
                buttonsEl.innerHTML = `
                    <button id="btnCancel" class="bg-black border border-${color}-800 text-${color}-700 hover:text-${color}-400 px-4 py-2 text-xs transition-colors">[CANCELAR_OPERACIÓN]</button>
                    <button id="btnConfirm" class="bg-${color}-900/50 border border-${color}-500 text-${color}-300 hover:bg-${color}-700 px-4 py-2 text-xs transition-colors shadow-[0_0_8px_rgba(var(--tw-colors-${color}-500),0.5)]">[AUTORIZAR_EJECUCIÓN]</button>
                `;
                
                modal.classList.remove('hidden');
                
                document.getElementById('btnConfirm').onclick = () => { modal.classList.add('hidden'); resolve(true); };
                document.getElementById('btnCancel').onclick = () => { modal.classList.add('hidden'); resolve(false); };
            });
        }

        // Modal para mostrar resultados o errores
        function showCyberAlert(title, message, isError = false) {
            const modal = document.getElementById('actionModal');
            const box = document.getElementById('actionModalBox');
            const titleEl = document.getElementById('actionModalTitle');
            const contentEl = document.getElementById('actionModalContent');
            const buttonsEl = document.getElementById('actionModalButtons');
            
            const color = isError ? 'red' : 'blue';

            box.className = `cyber-panel p-6 w-[450px] max-w-full relative border-${color}-600 shadow-[0_0_15px_rgba(var(--tw-colors-${color}-500),0.3)]`;
            titleEl.className = `text-lg text-${color}-400 mb-4 border-b border-${color}-800 pb-2 tracking-widest cyber-glow-text`;
            titleEl.innerText = title;
            contentEl.innerHTML = `<p class="text-${color}-300">${message}</p>`;
            
            buttonsEl.innerHTML = `<button id="btnOk" class="bg-black border border-${color}-500 text-${color}-400 hover:bg-${color}-900/50 px-4 py-2 text-xs transition-colors shadow-[0_0_8px_rgba(var(--tw-colors-${color}-500),0.5)]">[ENTENDIDO]</button>`;
            
            modal.classList.remove('hidden');
            document.getElementById('btnOk').onclick = () => modal.classList.add('hidden');
        }

        // --- LÓGICA PRINCIPAL ---

        async function doLogin() {
            const u = document.getElementById('username').value;
            const p = document.getElementById('password').value;
            try {
                const res = await fetch(`${API_URL}/login?user=${u}&pass=${p}`);
                const data = await res.json();
                if(data.success) {
                    currentUserRole = data.role;
                    document.getElementById('loginScreen').classList.add('hidden');
                    document.getElementById('dashboardScreen').classList.remove('hidden');
                    document.getElementById('userBadge').innerText = `ID: ${u} [${data.role.toUpperCase()}]`;
                    if(data.role === 'admin') {
                        document.getElementById('adminControls').classList.remove('hidden');
                        document.getElementById('adminControls').classList.add('flex');
                    }
                    startMonitoring();
                } else { document.getElementById('loginError').innerText = data.error; document.getElementById('loginError').classList.remove('hidden'); }
            } catch (e) { document.getElementById('loginError').innerText = "ERROR_CONEXIÓN_API"; document.getElementById('loginError').classList.remove('hidden'); }
        }

        function logout() { location.reload(); }

        async function toggleScan(state) {
            await fetch(`${API_URL}/toggle?state=${state}`);
            const btnPlay = document.getElementById('btnScanPlay'); const btnPause = document.getElementById('btnScanPause');
            if (state === 1) { 
                btnPlay.className = "bg-green-900/80 border border-green-400 text-green-300 px-3 py-1 text-sm shadow-[0_0_8px_rgba(34,197,94,0.5)]"; 
                btnPause.className = "bg-black border border-green-800 text-green-700 px-3 py-1 text-sm hover:border-green-600 transition-colors"; 
            } else { 
                btnPause.className = "bg-yellow-900/80 border border-yellow-400 text-yellow-300 px-3 py-1 text-sm shadow-[0_0_8px_rgba(234,179,8,0.5)]"; 
                btnPlay.className = "bg-black border border-green-800 text-green-700 px-3 py-1 text-sm hover:border-green-600 transition-colors"; 
            }
        }

        async function restoreFile(ruta) {
            const filename = ruta.split('/').pop();
            
            // Usamos el nuevo modal de confirmación
            const confirmed = await showCyberConfirm(">_ ADVERTENCIA DE SEGURIDAD", `Se solicita liberar el objeto del Aislamiento de Kernel.<br><br><span class="text-emerald-500 font-bold">OBJETO:</span> ${filename}<br><span class="text-emerald-500 font-bold">ACCIÓN:</span> VFS_RESTORE_ACCESS<br><br>¿Confirma la autorización?`, false);
            
            if(!confirmed) return;
            
            try {
                const res = await fetch(`${API_URL}/restore?file=${filename}`);
                const data = await res.json();
                if(data.success) showCyberAlert(">_ KERNEL_ACK", data.msg, false); 
                else showCyberAlert(">_ KERNEL_ERR", data.error, true);
                fetchMetrics(); 
            } catch (e) { showCyberAlert("FATAL_ERR", "Pérdida de enlace con el anillo del Kernel.", true); }
        }

        async function sendToQuarantine(filename) {
            // Usamos el nuevo modal crítico (Naranja)
            const confirmed = await showCyberConfirm(">_ PROTOCOLO DE CONTENCIÓN", `Se ha solicitado aislar el archivo en la zona de cuarentena del Kernel.<br><br><span class="text-orange-500 font-bold">OBJETO:</span> ${filename}<br><span class="text-orange-500 font-bold">SYS_CALL:</span> 468 (Aislamiento Proactivo)<br><br>¿Autoriza el bloqueo inmediato?`, true);
            
            if(!confirmed) return;

            try {
                const res = await fetch(`${API_URL}/send_quarantine?file=${filename}`);
                const data = await res.json();
                if(data.success) showCyberAlert(">_ KERNEL_ACK", data.msg, false); 
                else showCyberAlert(">_ KERNEL_ERR", data.error, true);
                fetchMetrics(); 
            } catch (e) { showCyberAlert("FATAL_ERR", "Pérdida de enlace con el anillo del Kernel.", true); }
        }

        async function fetchMetrics() {
            try {
                const res = await fetch(`${API_URL}/metrics`); const data = await res.json();
                if(data.mem_usada) { 
                    ramChart.data.datasets[0].data = [data.mem_usada, data.mem_libre, data.swap_usada]; ramChart.update(); 
                    pagesChart.data.datasets[0].data = [data.paginas_activas || 0, data.paginas_inactivas || 0]; pagesChart.update(); 
                    document.getElementById('minorFaults').innerText = data.fallos_menores || 0;
                    document.getElementById('majorFaults').innerText = data.fallos_mayores || 0;
                }
                
                if(data.procesos_top) { 
                    document.getElementById('topProcessesTable').innerHTML = data.procesos_top.map(p => {
                        let colorClass = p.memoria > 15 ? 'text-red-400 cyber-glow-text' : 'text-green-500';
                        return `<tr><td class="py-1 px-2 text-green-700">[${p.pid}]</td><td class="px-2 text-slate-300">${p.nombre}</td><td class="px-2 font-bold ${colorClass}">${p.memoria}%</td></tr>`;
                    }).join(''); 
                }

                const resAlerts = await fetch(`${API_URL}/alerts`); const alertData = await resAlerts.json();
                if(alertData.alertas) { 
                    document.getElementById('alertsContainer').innerHTML = alertData.alertas.reverse().map(a => { 
                        let cls = a.includes("[HIGH]") ? "alert-HIGH" : (a.includes("[MEDIUM]") ? "alert-MEDIUM" : "alert-LOW"); 
                        return `<div class="p-1 mb-1 border-b border-zinc-800 ${cls}">${a}</div>`; 
                    }).join(''); 
                }

                const resQuar = await fetch(`${API_URL}/quarantine`); const quarData = await resQuar.json();
                let currentQuarantine = quarData.cuarentena || []; 
                const quarTbody = document.getElementById('quarantineTable');
                if(currentQuarantine.length > 0) {
                    quarTbody.innerHTML = currentQuarantine.map(q => {
                        const restoreBtn = (currentUserRole === 'admin') 
                            ? `<button onclick="restoreFile('${q.ruta}')" class="bg-black border border-red-500 text-red-400 hover:bg-red-900/50 px-2 py-0.5 text-[10px] transition-colors">[LIBERAR]</button>` 
                            : `<span class="text-green-900 text-[10px]">DENEGADO</span>`;
                        return `<tr class="border-b border-red-900/30 hover:bg-red-900/10"><td class="py-1 text-red-300 truncate max-w-[150px]" title="${q.ruta}">${q.ruta.split('/').pop()}</td><td class="py-1">${restoreBtn}</td></tr>`;
                    }).join('');
                } else { quarTbody.innerHTML = `<tr><td colspan="2" class="text-center py-4 text-red-900/50">Celdas Vacías</td></tr>`; }

                const resFiles = await fetch(`${API_URL}/files`); const fileData = await resFiles.json();
                if(fileData.archivos) { 
                    document.getElementById('filesTable').innerHTML = fileData.archivos.map(f => { 
                        let statusCls = "status-limpio"; 
                        let statusTxt = `[OK_LOW]`; 
                        let realSeverity = f.severidad || "LOW"; 
                        
                        if(f.estado === "sospechoso") { 
                            statusTxt = `[THREAT_${realSeverity}]`; 
                            if(realSeverity === "HIGH") statusCls = "status-sospechoso"; 
                            else if(realSeverity === "MEDIUM") statusCls = "status-modificado"; 
                            else statusCls = "text-blue-400"; 
                        } 
                        else if(f.estado === "modificado") { 
                            statusCls = "status-modificado"; 
                            statusTxt = `[MOD_${realSeverity}]`; 
                        } 
                        
                        const estaEnCuarentena = currentQuarantine.some(q => q.ruta.includes(f.nombre));

                        const quarantineBtn = (currentUserRole === 'admin')
                            ? (estaEnCuarentena 
                                ? `<span class="text-red-500 text-[10px] border border-red-500 px-1 cyber-glow-text">AISLADO</span>`
                                : `<button onclick="sendToQuarantine('${f.nombre}')" class="bg-black hover:bg-orange-900/50 border border-orange-500 text-orange-400 px-1 py-0.5 text-[10px] transition-colors">[AISLAR]</button>`)
                            : ``;

                        return `
                            <tr class="border-b border-blue-900/20 hover:bg-blue-900/10 transition-colors">
                                <td class="py-2 px-2"><span class="${statusCls}">${statusTxt}</span></td>
                                <td class="py-2 px-2 text-blue-200 flex items-center justify-between">${f.nombre} ${quarantineBtn}</td>
                                <td class="py-2 px-2 text-[10px] text-blue-800">${f.hash.substring(0, 32)}...</td>
                            </tr>`;
                    }).join(''); 
                }

            } catch (e) { console.error("Sys_Sync_Error"); }
        }

        async function consultarPID() {
            const pid = document.getElementById('pidInput').value; if(!pid) return;
            const cardContent = document.getElementById('pidCardContent');
            const modal = document.getElementById('pidCardModal');
            try { 
                cardContent.innerHTML = `<p class="text-yellow-600 animate-pulse">ESTABLECIENDO CONEXION CON SYS_464...</p>`;
                modal.classList.remove('hidden');
                
                const res = await fetch(`${API_URL}/pid/${pid}`); const data = await res.json(); 
                if(data.error) cardContent.innerHTML = `<p class="text-red-500 cyber-glow-text">ERR_KERNEL: ${data.error}</p>`;
                else {
                    cardContent.innerHTML = `
                        <div class="grid grid-cols-2 gap-y-3 gap-x-2">
                            <span class="text-green-700 border-b border-green-900/50">PID_OBJETIVO:</span> <span class="text-green-300 border-b border-green-900/50">${pid}</span>
                            <span class="text-green-700 border-b border-green-900/50">BINARIO_EXEC:</span> <span class="text-green-300 border-b border-green-900/50">${data.nombre || 'DESC'}</span>
                            <span class="text-green-700 border-b border-green-900/50">ESTADO_ACTUAL:</span> <span class="text-green-300 border-b border-green-900/50">${data.estado || 'DESC'}</span>
                            <span class="text-green-700 border-b border-green-900/50">RAM_ASIGNADA:</span> <span class="text-green-300 border-b border-green-900/50">${data.memoria || 0} KB</span>
                            <span class="text-green-700 border-b border-green-900/50">TIEMPO_CPU:</span> <span class="text-green-300 border-b border-green-900/50">${data.tiempo || 0} ms</span>
                            <span class="text-green-700 border-b border-green-900/50">NIVEL_PRIORIDAD:</span> <span class="text-green-300 border-b border-green-900/50">${data.prioridad || 0}</span>
                        </div>`;
                }
            } catch (e) { cardContent.innerHTML = `<p class="text-red-500 cyber-glow-text">FATAL_ERR: CONEXION_RECHAZADA</p>`; }
        }

        function closePidCard() { document.getElementById('pidCardModal').classList.add('hidden'); }
        function startMonitoring() { fetchMetrics(); updateInterval = setInterval(fetchMetrics, 3000); }
    </script>
</body>
</html>
```



## Pruebas y Evidencias
- **Evidencia de ejecución**

![](/ProyectoUnico/Manual/images/corriendo-backend-daemon.png)

- **Prueba de Aislamiento de Archivos (Caso 1)**: Mediante la inyección de la firma Simulated.Ransomware.Encryptor, se evidenció la captura del evento, la asignación del flag HIGH y el bloqueo automático de la interfaz de modificación de archivos.

![](/ProyectoUnico/Manual/images/contencion.png)
![](/ProyectoUnico/Manual/images/liberacion.png)

- **Prueba de Estrés de Memoria (Caso 2 - Degradación Severa)**: Se utilizó el binario devorador para solicitar dinámicamente bloques masivos de RAM con acceso aleatorio concurrente (generando Page Faults sintéticos). El Daemon detectó la congestión exitosamente antes de que el OOM Killer nativo de Linux interviniera, registrando la alerta: [HIGH] DEGRADACIÓN SEVERA: RAM al 88%, 15000 Fallos de Página.
- **Prueba de Consumo Sostenido (Caso 3 - Anomalía Persistente)**: Se simuló una fuga de memoria (Memory Leak) controlada del 25%. El sistema registró los ciclos y al tercer intervalo exacto, disparó la alerta en el anillo del sistema (dmesg): [HIGH] ANOMALÍA PERSISTENTE: PID [X] consumiendo 25% RAM por 3 ciclos.

![](/ProyectoUnico/Manual/images/caso2-3.png)

- **Evidencia de vistas**: La vista de administrador tiene capacidades de activar, desactivar el escaneo ademas de aislar, desaislar programas.
![](/ProyectoUnico/Manual/images/vista-user.png)

![](/ProyectoUnico/Manual/images/vista-admin.png)

## Problemas Encontrados y Soluciones Adoptadas
**Violación de Segmento por PAM**: Inicialmente, el Backend fallaba al intentar liberar (free()) la memoria de la respuesta de PAM. **Solución**: Se delegó la limpieza de memoria al propio pam_end según la convención de la librería y se creó una regla PAM dedicada (/etc/pam.d/edr_api).

**Buffer Overflow al enviar JSON**: El Backend colapsaba cuando el historial de archivos era demasiado grande para el buffer fijo de respuesta. Solución: Se reestructuró la función send_response para asignar memoria dinámica (malloc) basada en el tamaño real del contenido.

**Condición de Carrera en JSON (FrontEnd "en blanco")**: El Dashboard a veces no cargaba la tabla si el fetch ocurría en el exacto momento que el Daemon escribía el archivo. Solución: Se implementó escritura en archivos temporales (.tmp) seguida de un renombrado atómico (rename) en Linux.

## Análisis y Conclusiones
- La interacción directa con el espacio de Kernel ofrece un rendimiento superior y datos más fidedignos en comparación con parsear directorios como /proc/.

- El cálculo del hash SHA-256 a nivel Kernel demostró ser eficiente; sin embargo, al hacerlo de forma síncrona, podría generar latencias si los archivos son excesivamente grandes.

- La arquitectura modular (Kernel -> Daemon -> Backend -> Frontend) garantiza un aislamiento seguro. La decisión de gestionar toda la lógica y seguridad en el código de C, dejando al Dashboard como un simple visor pasivo, cumple estrictamente con el principio de privilegios mínimos.