## compilar e instalar el kernel de Linux

### 1. Instalacion de Dependencias
##### 
1. $ sudo apt install build-essential libncurses-dev bison flex libssl-dev libelf-dev fakeroot dwarves

###  descargar complementos del kernell
2. $ wget https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.6.44.tar.xz

###   con el siguiente comando se descomprime el archivo descargado.
3. $ tar -xf linux-6.6.44.tar.xz

}
### 2. Modificaciones al Kernel
1. nano include/linux/uts.h: Se debe ubicar la linea UTS_SYSNAME "Linux" y modificar por Usac Linux, luego control 0 y enter.
2. nano init/main.c,  Dentro de la función start_kernel(), añade tu mensaje: printk(KERN_INFO "Bienvenido a USACLinux - Nombre Geremias Lopez Suruy, Carnet 200313184\n");

### 3. Configuracion del Kernel
1.  cd linux-6.6.46 (ubicar en esta carpeta)
2. make localmodconfig (realizar configuracion)
**----Reeliminar llaves privadas----**
3.  scripts/config --disable SYSTEM_TRUSTED_KEYS
4.  scripts/config --disable SYSTEM_REVOCATION_KEYS
5.  scripts/config --set-str CONFIG_SYSTEM_TRUSTED_KEYS ""
6.  scripts/config --set-str CONFIG_SYSTEM_REVOCATION_KEYS ""

### 4. Compilacion de Kernel
1. $ fakeroot make -j4 **(compilacion utilizando cuatro nucleos)**
2. $ echo$?  **0 exitos otro valor error**
3. $ sudo$ make modules_install
4. $ sudo$ make install
5. $ sudo$ update-grub **--actualiza grub de arranque**
6. $ sudo$ reeboot **--reiniciar**
7. uname -s  **--Verificar nombre**



### 5. Crear las funciones de las llamadas al sistema


kernel/sys.c
****
SYSCALL_DEFINE0(get_time) {
    struct timespec64 ts;
    ktime_get_real_ts64(&ts);
    return ts.tv_sec;
}
****
****
SYSCALL_DEFINE0(tiempo_actividad) {
    struct timespec ts;
    get_monotonic_boottime(&ts);
    return ts.tv_sec;
}

****

****
SYSCALL_DEFINE2(ultimos_logs, char __user *, buffer, size_t, size) {
    // Código para recuperar los últimos 5 mensajes del log del kernel
    struct printk_log log;
    int i;
    for (i = 0; i < 5; i++) {
        printk_get_last_log(&log); // función ficticia para ilustrar
        copy_to_user(buffer + i * LOG_SIZE, log.msg, LOG_SIZE);
    }
    return 0;
}

****

arch/x86/entry/syscalls/syscall_64.tbl agregar:

1. 548    64    get_time            sys_get_time    
2. 549    64    tiempo_actividad    sys_tiempo_actividad
3. 550    64    ultimos_logs        sys_ultimos_logs

include/linux/syscalls.h:
1. asmlinkage long sys_get_time(void);
2. asmlinkage long sys_tiempo_actividad(void);
3. asmlinkage long sys_ultimos_logs(char __user *buffer, size_t size);

### Recompilacion del Kerne

1. make j$(nproc)
2. sudo make modules_install
3. sudo make install

### Reinicio

1. sudo update-grub
2. sudo reboot

## Archivo de prueba 



### 6. Programa de Pruebas para llamadas al sistema

1. Crea una carpeta pruebas_syscalls
2. se crea archivo pruebas_syscalls.c
3. Se agrega metod main para la llamada
#include <sys/syscall.h>
include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#define SYSCALL_system_time_activity 549

#define BUFFER_SIZE 1024
#define SYSCALL_last_five_logs 550


pruebas_syscall/pruebas_syscalls.c

    int main() {

    long current_time;
    struct tm *local_time;
    
    //tiempo actual en segundos
    long get_time = syscall(548);
    char buffer[BUFFER_SIZE];
    ssize_t bytes_copied;

    if (get_time == -1){
    printf("Fallo %d \n",errno);
    perror("Descripcion");
    }
    else
    {
    printf("Tiempo actual en segundos: %ld segundos \n ",get_time);
    };
    

    // tiempo de actividad 
    
    current_time = syscall(SYSCALL_system_time_activity);

        if (current_time == -1) {
        perror("syscall");
        return 1;
    }

    printf("Tiempo de actividad : %ld\n", current_time);
    bytes_copied = syscall(SYSCALL_last_five_logs, buffer, BUFFER_SIZE);

    if (bytes_copied < 0) {
        perror("Error en la llamada al sistema getlogskernelss");
        return errno;
    }

    printf("Últimos 5 registros de logs  logs :\n");
    printf("%.*s", (int)bytes_copied, buffer);

    return 0;
    }

    // ultimos 5 logs

    SYSCALL_DEFINE2(ultimos_logs, char __user *, user_log_buffer, size_t, buffer_length) {
    struct kmsg_dump_iter log_iter;
    char *kernel_log_buffer;
    char *output_buffer;
    size_t current_line_length;
    int output_offset = 0;
    int lines_processed = 0;
    int total_log_lines = 0;

    if (buffer_length < KERNEL_LOG_BUFFER_SIZE) {
        return -EINVAL;
    }

    output_buffer = kzalloc(buffer_length, GFP_KERNEL);
    if (!output_buffer) {
        return -ENOMEM;
    }

    kernel_log_buffer = kmalloc(KERNEL_LOG_BUFFER_SIZE, GFP_KERNEL);
    if (!kernel_log_buffer) {
        kfree(output_buffer);
        return -ENOMEM;
    }
    ==========================================================================
### Problemas o Errores:

    kmsg_dump_rewind(&log_iter);
    printf("Tiempo de actividad : %ld\n", current_time);
    bytes_copied = syscall(SYSCALL_last_five_logs, buffer, BUFFER_SIZE);

    if (bytes_copied < 0) {
        perror("Error en la llamada al sistema getlogskernelss");
        return errno;
    }

    printf("Últimos 5 registros de logs  logs :\n");
    printf("%.*s", (int)bytes_copied, buffer);

    return 0;
    }
    printf("Tiempo de actividad : %ld\n", current_time);
    bytes_copied = syscall(SYSCALL_last_five_logs, buffer, BUFFER_SIZE);

    if (bytes_copied < 0) {
        perror("Error en la llamada al sistema getlogskernelss");
        return errno;
    }

    printf("Últimos 5 registros de logs  logs :\n");
    printf("%.*s", (int)bytes_copied, buffer);

    return 0;
    }

### Problemas o Errores:

1. No se instalaron el kernel solo los modulos , por lo tanto no aparecio el grub.
2. Error en sintaxis no estaban las comas.
3. error con Make, el inconveniete se estaba debido a sintaxis incorrecta en la definicon de metodos en sys.c



