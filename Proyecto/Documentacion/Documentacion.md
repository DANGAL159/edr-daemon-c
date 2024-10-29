### Pasos detallados 

# Universidad de San Carlos de Guatemala
## Segundo Semestre 2024

```
Universidad San Carlos de Guatemala
Nombre: Geremias López Suruy
Carne: 200313184
Correo: glopez1206@gmail.com
```


## Documentación
### Es necesario:
conocer bien las caracteristicas de nuestra computadora para si poder llevar la configuracion de la mas optima condicion.

### Desarrollo e Implementación de llamadas al sistema
Primero  vamos a dirigir a la carpeta ``` linux-6.6.46 ``` ya que ahí vamos a agregar nuestros archivos modificados.

#### Llamada de my_sys.c
Ya ubicados en ``` linux-6.6.46 ``` se creará un archivo llamado ``` my_sys.c ```, este archivo contendrá todo lo siguiente:

1. Includes: Estos includes contienen las definiciones necesarias para trabajar con llamadas al sistema (syscalls)
```
#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/mm.h>
#include <linux/swap.h>
#include <linux/uaccess.h>
#include <linux/vmstat.h>
#include <linux/sched/signal.h>
#include <linux/printk.h>
#include <linux/slab.h>
#include <linux/fs.h>        // Para manipulacion de  archivos
#include <linux/slab.h>      // Para manejo el memoria dinámica

#include <linux/sched.h>
#include <linux/ktime.h>

```

2. get_ram_stats: Este syscall recopila estadísticas sobre el uso de RAM del sistema. Recoge data como por ejemplo, la memoria total, la memoria usada, la memoria en caché y también buffers. Utiliza la función "si_meminfo" para obtener estos datos, luego, calcula la memoria usada restando la memoria libre, buffers y caché de la memoria total.
La información se formatea en un buffer en formato JSON y se copia el espacio de usuario mediante "copy_to_user". Si la copia falla, retorna un error del tipo -EFAULT, de lo contrario, imprime la información en el log del kernel y devuelve 0 para indicar una salida sin fallos.
```
SYSCALL_DEFINE1(get_ram_stats, char __user *, user_buffer) {
    struct sysinfo inf;
    char buffer[256];
    unsigned long cached_mem, used_mem;

    // Obtener información de memoria
    si_meminfo(&inf);

    // Calcular memoria caché correctamente
    cached_mem = global_node_page_state(NR_FILE_PAGES) - inf.bufferram;
    cached_mem *= PAGE_SIZE;

    // Calcular memoria usada: total - (free + buffers + cached)
    used_mem = (inf.totalram - inf.freeram - inf.bufferram - cached_mem / inf.mem_unit) * inf.mem_unit;

    // Escribir la información en el buffer
    snprintf(buffer, sizeof(buffer),
             "\"ram_stats\": {\n"
             "  \"total\": %lu,\n"
             "  \"used\": %lu,\n"
             "  \"free\": %lu,\n"
             "  \"cache\": %lu,\n"
             "  \"buffers\": %lu,\n"
             "  \"percentage_used\": %lu\n"
             "}\n",
             inf.totalram * inf.mem_unit,
             used_mem,
             inf.freeram * inf.mem_unit,
             cached_mem,
             inf.bufferram * inf.mem_unit,
             used_mem * 100 / (inf.totalram * inf.mem_unit));

    // Copiar la información al espacio de usuario
    if (copy_to_user(user_buffer, buffer, sizeof(buffer))) {
        return -EFAULT;
    }

    printk(KERN_INFO "RAM stats: %s\n", buffer);
    return 0;
}

```

3. get_swap_info: Esta syscall proporciona estadísticas de la memoria swap del sistema, como la cantidad total, la cantidad usada y la cantidad libre. Obtiene esta información usando la función "si_swapinfo" para poder llenar la estructura "sysinfo", luego, calcula el swap usado restando el swap libre del total. Los resultados los roganiza en formato JSON y se envían al espacio de usuario con "copy_to_user". Retorna 0 si es una salida exitosa o -EFAULT en caso de obtener error.
```
SYSCALL_DEFINE1(get_swap_info, char __user *, user_buffer) {
    struct sysinfo sys_info;      // Estructura para almacenar información del sistema
    unsigned long swap_used;      // Variable para almacenar la cantidad de swap usado
    char buffer[128];             // Buffer para construir la respuesta a enviar al espacio de usuario

    // Obtiene la información de swap y la almacena en la estructura sys_info
    si_swapinfo(&sys_info);

    // Calcula el swap usado restando el swap libre del total
    swap_used = sys_info.totalswap - sys_info.freeswap;

    // Construye el mensaje en formato JSON con las estadísticas de swap
    snprintf(buffer, sizeof(buffer),
             "\"swap_info\": {\n"
             "  \"total\": %lu,\n"
             "  \"used\": %lu,\n"
             "  \"free\": %lu\n"
             "}\n",
             sys_info.totalswap << (PAGE_SHIFT - 10),  // Total de swap en kilobytes
             swap_used << (PAGE_SHIFT - 10),          // Swap usado en kilobytes
             sys_info.freeswap << (PAGE_SHIFT - 10)); // Swap libre en kilobytes

    // Copia el contenido del buffer al espacio de usuario
    if (copy_to_user(user_buffer, buffer, sizeof(buffer))) {
        return -EFAULT;  // Retorna un error si falla la copia
    }

    // Imprime las estadísticas de swap en el registro del kernel
    printk(KERN_INFO "Swap stats: %s\n", buffer);
    return 0;  // Retorna 0 en caso de éxito
}
```

4. get_page_faults_info: Esta función se encarga de reportar las estadísticas sobre los fallos de página (tanto menores como mayores). Calcula el número de fallos menores restando las páginas libres de los totales de archivos y obtiene los fallos mayores a partir de las imágenes mapeadas. La información se formatea y organiza en JSON y se envía al espacio de usuario. Nuevamente, devuelve 0 si es exitoso o -EFAULT si salta algún error.
```
// Define la llamada al sistema para obtener estadísticas de fallos de página
SYSCALL_DEFINE1(get_page_faults_info, char __user *, user_buffer) {
    unsigned long minor_page_faults, major_page_faults; // Variables para contar fallos de página
    char buffer[128];   // Buffer para construir la respuesta

    // Calcula los fallos de página menores y mayores
    minor_page_faults = global_node_page_state(NR_FILE_PAGES) - global_node_page_state(NR_FREE_PAGES);
    major_page_faults = global_node_page_state(NR_FILE_MAPPED);

    // Construye el mensaje en formato JSON con las estadísticas de fallos de página
    snprintf(buffer, sizeof(buffer),
             "\"page_faults_info\": {\n"
             "  \"minor_faults\": %lu,\n"
             "  \"major_faults\": %lu\n"
             "}\n",
             minor_page_faults, major_page_faults);

    // Copia el contenido del buffer al espacio de usuario
    if (copy_to_user(user_buffer, buffer, sizeof(buffer))) {
        return -EFAULT;  // Retorna un error si falla la copia
    }

    // Imprime las estadísticas de fallos de página en el registro del kernel
    printk(KERN_INFO "Page faults: %s\n", buffer);
    return 0;  // Retorna 0 en caso de éxito
}
```

5. get_memory_pages_info: Esta syscall devuelve información sobre las páginas de memoria activas e inactivas del sistema. Calcula el número de páginas activas (tanto anónimas como de archivos) e inactivas utilizando la función "global_node_page_state". Los datos se organizan en formato JSON y se copian al espacio de usuario, como las demás syscalls, igualmente, retornando 0 si es exitoso o -EFAULT si existe algún error.
```
// Define la llamada al sistema para obtener estadísticas de páginas de memoria
SYSCALL_DEFINE1(get_memory_pages_info, char __user *, user_buffer) {
    unsigned long active_memory_pages, inactive_memory_pages; // Variables para contar páginas activas e inactivas
    char buffer[128];   // Buffer para construir la respuesta

    // Calcula las páginas activas e inactivas
    active_memory_pages = global_node_page_state(NR_ACTIVE_ANON) + global_node_page_state(NR_ACTIVE_FILE);
    inactive_memory_pages = global_node_page_state(NR_INACTIVE_ANON) + global_node_page_state(NR_INACTIVE_FILE);

    // Construye el mensaje en formato JSON con las estadísticas de páginas de memoria
    snprintf(buffer, sizeof(buffer),
             "\"memory_pages_info\": {\n"
             "  \"active\": %lu,\n"
             "  \"inactive\": %lu\n"
             "}\n",
             active_memory_pages, inactive_memory_pages);

    // Copia el contenido del buffer al espacio de usuario
    if (copy_to_user(user_buffer, buffer, sizeof(buffer))) {
        return -EFAULT;  // Retorna un error si falla la copia
    }

    // Imprime las estadísticas de páginas de memoria en el registro del kernel
    printk(KERN_INFO "Memory pages: %s\n", buffer);
    return 0;  // Retorna 0 en caso de éxito
}
```

6. obtener_info_procesos: Esta función obtiene información sobre los procesos activos del sistema. Inicializa una estructura para almacenar los datos y reserva memoria para hasta 1024 procesos. Luego, itera a través de todos los procesos, obteniendo el PID, el RSS o memoria residente, el tiempo total del CPU y el nombre de cada proceso, calculando también el uso de CPU en relación con el tiempo total del sistema. Actualiza el conteo de procesos y devuelve 0 si todo fue exitoso.
```
// Función para obtener la información de los procesos
static int obtener_info_procesos(struct proc_mem_info **procs, int *count) {
    struct task_struct *task;
    int proc_count = 0, max_procs = 1024;
    unsigned long total_time_ns = ktime_get_ns(); // Tiempo total en nanosegundos desde el inicio del sistema

    // Reservar memoria para almacenar los procesos
    *procs = kmalloc_array(max_procs, sizeof(struct proc_mem_info), GFP_KERNEL);
    if (!*procs)
        return -ENOMEM;

    // Recorre todos los procesos y guarda su RSS y PID
    for_each_process(task) {
        if (task->mm) {
            if (proc_count < max_procs) {
                unsigned long task_total_time = task->utime + task->stime; // Tiempo total de CPU usado por el proceso
                (*procs)[proc_count].pid = task->pid;
                (*procs)[proc_count].rss = get_mm_rss(task->mm) << PAGE_SHIFT;
                (*procs)[proc_count].cpu_time = task_total_time;
                strncpy((*procs)[proc_count].comm, task->comm, TASK_COMM_LEN);

                // Cálculo del porcentaje de CPU: tiempo de CPU del proceso dividido por el tiempo total del sistema
                (*procs)[proc_count].cpu_percentage = (task_total_time * 100) / (total_time_ns / 1000000000); // Convertir de nanosegundos a segundos
                proc_count++;
            }
        }
    }

    *count = proc_count;
    return 0;
}
```

7. SYSCALL_DEFINE2: Esta función define la syscall para que los usuarios puedan acceder a la información de los procesos. Llama a "obtener_info_procesos" para llenar una estructura con los datos recopilados. Reserva memoria para un buffer de salida en formato JSON y si tiene éxito, construye una salida incluyendo los cinco procesos que más memoria utilizan, luego, copia los datos al espacio del usuario y libera la memoria utilizada, finalizando con 0 si el proceso resultó exitoso.
```
SYSCALL_DEFINE2(procesos_info, char __user *, buffer, size_t, size) {
    struct proc_mem_info *procs;
    int proc_count, err;
    char *output;
    int output_size = size;

    // Obtener información de los procesos
    err = obtener_info_procesos(&procs, &proc_count);
    if (err) {
        return err; // Error al obtener procesos
    }

    // Crear un buffer para la salida
    output = kmalloc(output_size, GFP_KERNEL);
    if (!output) {
        kfree(procs);
        return -ENOMEM;
    }

    // Agregar información de los procesos en formato JSON
    snprintf(output, output_size, "{\n  \"Procesos_que_mas_memoria_usan\": [\n");

    // Escribir los primeros 5 procesos que más memoria usan
    for (int i = 0; i < 5 && i < proc_count; i++) {
        snprintf(output + strlen(output), output_size - strlen(output), 
            "    { \"pid\": %d, \"name\": \"%s\", \"rss\": %lu, \"cpu_time\": %lu, \"cpu_percentage\": %lu }%s\n",
            procs[i].pid, procs[i].comm, procs[i].rss, procs[i].cpu_time, procs[i].cpu_percentage,
            (i == 4 || i == proc_count - 1) ? "" : ",");
    }

    snprintf(output + strlen(output), output_size - strlen(output), "  ]\n}\n");

    // Copiar datos al espacio del usuario
    if (copy_to_user(buffer, output, strlen(output))) {
        kfree(procs);
        kfree(output);
        return -EFAULT;
    }

    // Liberar la memoria utilizada
    kfree(procs);
    kfree(output);

    return 0;
}
```

### Crear el Archivo de Encabezado
Ahora bien, nos dirigirémos al archivo ``` linux-6.6.46/include/linux ``` y crea el archivo ``` syscalls_usac.h ``` el cual tendrá el siguiente código:

``` 
#ifndef _SYSCALLS_USAC_H
#define _SYSCALLS_USAC_H

#include <linux/types.h>

asmlinkage long sys_my_encrypt(const char __user *input_path, const char __user *output_path, const char __user *key_path, int num_threads);

asmlinkage long sys_my_dencrypt(const char __user *input_path, const char __user *output_path, const char __user *key_path, int num_threads);

asmlinkage long get_ram_stats(char __user *buffer, size_t size);
asmlinkage long get_swap_info(char __user *buffer, size_t size);
asmlinkage long get_page_faults_info(char __user *buffer, size_t size);
asmlinkage long get_memory_pages_info(char __user *buffer, size_t size);
asmlinkage long procesos_info(char __user *buffer, size_t size);

#endif // _SYSCALLS_USAC_H
```

### Actualizar syscall_64.tbl
Ahora  dirigirse al archivo ``` arch/x86/entry/syscalls/syscall_64.tbl ``` y se agrega  lo siguiente:
```
454     64      get_ram_stats           sys_get_ram_stats
455     64      get_swap_info           sys_get_swap_info
456     64      get_page_faults_info    sys_get_page_faults_info
457     64      get_memory_pages_info   sys_get_memory_pages_info
458     64      procesos_info           sys_procesos_info
```

### Actualizar Makefile
Ahora toca dirigirse al archivo ``` kernel/Makefile ``` y agregar al archivo lo siguiente, esto con el objetivo de que las 2 llamadas implementadas al sistema funcionen:
```
obj-y += my_encrypt.o
obj-y += my_decrypt.o
obj-y += my_sys.o
```

### Actualizar syscall.h
Ahora toca dirigirse al archivo ``` include/linux/syscall.h ``` y agrega al archivo lo siguiente, con el objetivo de que funcionen las 2 llamadas implementadas al sistema:
```
asmlinkage long get_ram_stats(char __user *buffer, size_t size);
asmlinkage long get_swap_info(char __user *buffer, size_t size);
asmlinkage long get_page_faults_info(char __user *buffer, size_t size);
asmlinkage long get_memory_pages_info(char __user *buffer, size_t size);
asmlinkage long procesos_info(char __user *buffer, size_t size);
```

### Compilación del Kernel
Primeramente necesitamos un archivo de configuración ya que no tenemos uno disponible, debemos copiar el archivo que ya se encuentra en el sistema y copiarlo con el siguiente comando:
```
cp -v /boot/config-"$(uname -r)" .config
```

Ya que hay drivers que no necesitamos ya que están compilados en nuestro sistema, colocamos el siguiente comando que omitirá todos estos archivos:
```
make localmodconfig
```

*Nota: Al ejecutar el comando anterior, se solicitará algún input, simplemente presionar "Enter" cada vez (sin escribir ninguna respuesta). Luego, tenemos que modificar el .config, ya que al copiar nuestro .config se incluyeron algunas llaves privadas, por lo que toca eliminarlas. Este paso es muy importante y crucial en el proceso de compilación.
```
scripts/config --disable SYSTEM_TRUSTED_KEYS
scripts/config --disable SYSTEM_REVOCATION_KEYS
scripts/config --set-str CONFIG_SYSTEM_TRUSTED_KEYS ""
scripts/config --set-str CONFIG_SYSTEM_REVOCATION_KEYS ""
```

Ahora es el momento de compilar el kernel, para esto usaremos este comando, este comando nos ayuda a que no se nos congele el sistema al compilar:
```
fakeroot make -j$(nproc)
```

Para comprobar el estado del proceso al finalizar la compilación, usar el siguiente comando:
```
echo $?
```

Si la salida es 0, significa que no hubo ningún error en la compilación, en cambio, si su salida es otro número significa que ocurrió un erorr y se debe de volver a compilar el Kernel nuevamente.

### Instalación del Kernel
Primero vamos a instalar los módulos del kernel con este comando:
```
sudo make modules_install
sudo make install
```

Después, reiniciamos la computadora para que se complete la instalación:
```
sudo reboot
```






### Creacion de la API

craremos un archivo llamado consumo.c que accedera a las suscalls instaladas en el kernel linus-6-6-46
y la estructura del archivo sera el siguiente:


``` 

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <microhttpd.h>
#include <cjson/cJSON.h>
#include <stdlib.h> // Agregar esta línea

#define PORT 8888

#define SYS_get_ram_stats 454
#define SYS_get_swap_info 455
#define SYS_get_page_faults_info 456
#define SYS_get_memory_pages_info 457
#define SYS_procesos_info 458

// Función que realiza la llamada al sistema y convierte el resultado en JSON
cJSON *get_system_info(int syscall_num) {
    char buffer[912];
    memset(buffer, 0, sizeof(buffer));

    // Llamada al sistema
    if (syscall(syscall_num, buffer, sizeof(buffer)) == 0) {
        // Crear el objeto JSON
        cJSON *json = cJSON_CreateObject();
        cJSON_AddStringToObject(json, "data", buffer);
        return json;
    } else {
        // Manejo de errores
        perror("syscall error");
        return NULL;
    }
}

// Función para manejar RAM stats y convertir el string en JSON
cJSON *handle_ram_stats() {
    cJSON *ram_stats_json = get_system_info(SYS_get_ram_stats);
    
    if (ram_stats_json != NULL) {
        char *ram_stats_str = cJSON_GetObjectItem(ram_stats_json, "data")->valuestring;

        // Crear un nuevo objeto JSON para los resultados de RAM
        cJSON *ram_stats = cJSON_CreateObject();

        // Extraer los valores del string
        unsigned long total, used, free_memory, cache, percentage_used; // Cambiado 'free' a 'free_memory'
        sscanf(ram_stats_str, "\"ram_stats\": {\n  \"total\": %lu,\n  \"used\": %lu,\n  \"free\": %lu,\n  \"cache\": %lu,\n  \"percentage_used\": %lu\n}", 
               &total, &used, &free_memory, &cache, &percentage_used);

        // Agregar los valores al nuevo objeto JSON
        cJSON_AddNumberToObject(ram_stats, "total", total);
        cJSON_AddNumberToObject(ram_stats, "used", used);
        cJSON_AddNumberToObject(ram_stats, "free", free_memory); // Usar 'free_memory' aquí
        cJSON_AddNumberToObject(ram_stats, "cache", cache);
        cJSON_AddNumberToObject(ram_stats, "percentage_used", percentage_used);

        // Crear un objeto JSON padre y agregar el objeto de RAM
        cJSON *response_json = cJSON_CreateObject();
        cJSON_AddItemToObject(response_json, "ram_stats", ram_stats);

        cJSON_Delete(ram_stats_json); // Liberar el JSON original
        return response_json; // Devolver el nuevo JSON
    } else {
        printf("Failed to retrieve RAM stats.\n");
        return NULL;
    }
}

cJSON *handle_swap_info() {
    cJSON *swap_info_json = get_system_info(SYS_get_swap_info);
    if (swap_info_json != NULL) {
        char *swap_info_str = cJSON_GetObjectItem(swap_info_json, "data")->valuestring;

        // Crear un nuevo objeto JSON para los resultados de RAM
        cJSON *swap_info = cJSON_CreateObject();

        // Extraer los valores del string
        unsigned long total, used, free_memory; // Cambiado 'free' a 'free_memory'
        sscanf(swap_info_str, "\"swap_info\": {\n  \"total\": %lu,\n  \"used\": %lu,\n  \"free\": %lu\n}", 
               &total, &used, &free_memory);

        // Agregar los valores al nuevo objeto JSON
        cJSON_AddNumberToObject(swap_info, "total", total);
        cJSON_AddNumberToObject(swap_info, "used", used);
        cJSON_AddNumberToObject(swap_info, "free", free_memory);

        // Crear un objeto JSON padre y agregar el objeto de RAM
        cJSON *response_json = cJSON_CreateObject();
        cJSON_AddItemToObject(response_json, "swap_info", swap_info);

        cJSON_Delete(swap_info_json); // Liberar el JSON original
        return response_json; // Devolver el nuevo JSON
    } else {
        printf("Failed to retrieve RAM stats.\n");
        return NULL;
    }
}

cJSON *handle_page_faults_info() {
    cJSON *system_info_json = get_system_info(SYS_get_page_faults_info);
    if (system_info_json != NULL) {
        char *system_info_str = cJSON_GetObjectItem(system_info_json, "data")->valuestring;

        // Crear un nuevo objeto JSON para los resultados de RAM
        cJSON *system_info = cJSON_CreateObject();

        // Extraer los valores del string
        unsigned long minor_faults, major_faults; 
        sscanf(system_info_str, "\"page_faults_info\": {\n  \"minor_faults\": %lu,\n  \"major_faults\": %lu\n}", 
               &minor_faults, &major_faults);

        // Agregar los valores al nuevo objeto JSON
        cJSON_AddNumberToObject(system_info, "minor_faults", minor_faults);
        cJSON_AddNumberToObject(system_info, "major_faults", major_faults);

        // Crear un objeto JSON padre y agregar el objeto de RAM
        cJSON *response_json = cJSON_CreateObject();
        cJSON_AddItemToObject(response_json, "page_faults_info", system_info);

        cJSON_Delete(system_info_json); // Liberar el JSON original
        return response_json; // Devolver el nuevo JSON
    } else {
        printf("Failed to retrieve page faults info.\n");
        return NULL;
    }
}

cJSON *handle_memory_pages_info() {
    cJSON *memory_info_json = get_system_info(SYS_get_memory_pages_info);
    if (memory_info_json != NULL) {
        char *memory_info_str = cJSON_GetObjectItem(memory_info_json, "data")->valuestring;

        // Crear un nuevo objeto JSON para los resultados de RAM
        cJSON *memory_info = cJSON_CreateObject();

        // Extraer los valores del string
        unsigned long active, inactive; 
        sscanf(memory_info_str, "\"memory_pages_info\": {\n  \"active\": %lu,\n  \"inactive\": %lu\n}", 
               &active, &inactive);

        // Agregar los valores al nuevo objeto JSON
        cJSON_AddNumberToObject(memory_info, "active", active);
        cJSON_AddNumberToObject(memory_info, "inactive", inactive);

        // Crear un objeto JSON padre y agregar el objeto de RAM
        cJSON *response_json = cJSON_CreateObject();
        cJSON_AddItemToObject(response_json, "memory_pages_info", memory_info);

        cJSON_Delete(memory_info_json); // Liberar el JSON original
        return response_json; // Devolver el nuevo JSON
    } else {
        printf("Failed to retrieve memory pages info.\n");
        return NULL;
    }
}
cJSON *handle_procesos_info() {
    cJSON *process_info_json = get_system_info(SYS_procesos_info);
    if (process_info_json != NULL) {
        char *memory_info_str = cJSON_GetObjectItem(process_info_json, "data")->valuestring;
        
        if (memory_info_str == NULL) {
            printf("No se encontró el string 'data' en el JSON.\n");
            cJSON_Delete(process_info_json);
            return NULL;
        }
        
        printf("String de entrada: %s\n", memory_info_str);  // Depuración

        cJSON *parsed_json = cJSON_Parse(memory_info_str);
        if (!parsed_json) {
            printf("Error al parsear el string de entrada como JSON.\n");
            cJSON_Delete(process_info_json); // Liberar el JSON original
            return NULL;
        }

        // Verificar la estructura del JSON parseado
        printf("JSON parseado: %s\n", cJSON_Print(parsed_json));  // Depuración
        
        cJSON *process_array = cJSON_GetObjectItem(parsed_json, "Procesos_que_mas_memoria_usan");
        if (!cJSON_IsArray(process_array)) {
            printf("No se encontró un array de procesos válido.\n");
            cJSON_Delete(parsed_json);
            cJSON_Delete(process_info_json); // Liberar el JSON original
            return NULL;
        }

        // Crear un nuevo array para los procesos
        cJSON *new_process_array = cJSON_CreateArray();
        cJSON *process;
        cJSON_ArrayForEach(process, process_array) {
            cJSON *new_process = cJSON_CreateObject();
            cJSON_AddNumberToObject(new_process, "pid", cJSON_GetObjectItem(process, "pid")->valuedouble);
            cJSON_AddStringToObject(new_process, "name", cJSON_GetObjectItem(process, "name")->valuestring);
            cJSON_AddNumberToObject(new_process, "rss", cJSON_GetObjectItem(process, "rss")->valuedouble);
            cJSON_AddNumberToObject(new_process, "cpu_time", cJSON_GetObjectItem(process, "cpu_time")->valuedouble);
            cJSON_AddItemToArray(new_process_array, new_process);
        }

        // Crear el JSON final con título y lista de procesos
        cJSON *response_json = cJSON_CreateObject();
        cJSON_AddItemToObject(response_json, "Procesos_que_mas_memoria_usan", new_process_array);

        cJSON_Delete(parsed_json);
        cJSON_Delete(process_info_json);
        return response_json;
    } else {
        printf("Failed to retrieve memory pages info.\n");
        return NULL;
    }
}



// Función manejadora de las solicitudes HTTP
enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                const char *url, const char *method,
                                const char *version, const char *upload_data,
                                size_t *upload_data_size, void **con_cls) {
    cJSON *json_response = NULL;

    // Crear la respuesta
    struct MHD_Response *response = NULL;

    // Si el método es OPTIONS, responder inmediatamente
    if (strcmp(method, "OPTIONS") == 0) {
        const char *response_str = "";
        response = MHD_create_response_from_buffer(strlen(response_str), (void *)response_str, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Access-Control-Allow-Origin", "*");
        MHD_add_response_header(response, "Access-Control-Allow-Methods", "GET, OPTIONS");
        MHD_add_response_header(response, "Access-Control-Allow-Headers", "Content-Type");
        MHD_queue_response(connection, MHD_HTTP_OK, response);
        MHD_destroy_response(response);
        return MHD_YES;
    }

    // Identificar la URL solicitada y ejecutar la syscall correspondiente
    if (strcmp(url, "/ram_stats") == 0) {
        json_response = handle_ram_stats();
    } else if (strcmp(url, "/swap_info") == 0) {
        json_response = handle_swap_info();
    } else if (strcmp(url, "/page_faults_info") == 0) {
        json_response = handle_page_faults_info();
    } else if (strcmp(url, "/memory_pages_info") == 0) {
        json_response = handle_memory_pages_info();
    } else if (strcmp(url, "/procesos_info") == 0) {
        json_response = handle_procesos_info(); // Cambiado a la nueva función manejadora
    } else {
        json_response = cJSON_CreateObject();
        cJSON_AddStringToObject(json_response, "error", "Invalid endpoint");
    }

    // Crear respuesta JSON
    if (json_response) {
        char *json_string = cJSON_Print(json_response);
        response = MHD_create_response_from_buffer(strlen(json_string), (void *)json_string, MHD_RESPMEM_MUST_COPY);
        MHD_add_response_header(response, "Content-Type", "application/json");
        MHD_add_response_header(response, "Access-Control-Allow-Origin", "*");
        MHD_add_response_header(response, "Access-Control-Allow-Methods", "GET, OPTIONS");
        MHD_add_response_header(response, "Access-Control-Allow-Headers", "Content-Type");
        MHD_queue_response(connection, MHD_HTTP_OK, response);
        free(json_string);
        cJSON_Delete(json_response);
    } else {
        response = MHD_create_response_from_buffer(0, NULL, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Access-Control-Allow-Origin", "*");
        MHD_queue_response(connection, MHD_HTTP_INTERNAL_SERVER_ERROR, response);
    }

    if (response) {
        MHD_destroy_response(response);
    }

    return MHD_YES;
}

// Función principal del servidor
int main() {
    struct MHD_Daemon *daemon;
    daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD, PORT, NULL, NULL,
                              &request_handler, NULL, MHD_OPTION_END);
    if (daemon == NULL) {
        return 1;
    }
    getchar(); // Espera la entrada del usuario para detener el servidor
    MHD_stop_daemon(daemon);
    return 0;
}

```








Ante de compilar ,es necesario de 2 librerias que son las siguientes:
1. libcjson-dev
2. libmicrohttpd-dev


Para realizar eso debemos  abrir una terminal e ingresaremos los siguientes comandos:
```
sudo apt-get install libmicrohttpd-dev
sudo apt-get install libcjson-dev
```

Después,  de eejecutar los comando anteriores  es necesario compilar  nuestro archivo ``` lopez.c ```, para esto,  utilizamos el siguiente comando indicando también las 2 librerías que instalamos anteriormente:
```
gcc -o lopez lopez.c -lcjson -lmicrohttpd
```

El comando anterior  lo que nos generará es un ejecutable con el cual podremos encriptar un archivo, para esto, usamos el siguiente comando:
```
./lopez
```


Tendremos una salida tal que así:
![](https://i.ibb.co/yFQ77sK/image.png)

Como podremos observar, no sale nada, esto es buena señal ya que significa que nuestra API está levantada correctamente en el puerto 8888, específicamente en ```http:localhost:8888/```

Ahora bien, si abrimos otra terminal e ingresamos el comando ```curl http:localhost:8888/ram_stats``` deberíamos de tener una salida similar a esto:


Si ingresamos el siguiente comando ```curl http:localhost:8888/swap_info``` obtenemos lo siguiente:
imagen en carpeta de imagenes

Si ingresamos el siguiente comando ```curl http:localhost:8888/page_faults_info``` obtenemos lo siguiente:
imagen en carpeta de imagenes

Si ingresamos el siguiente comando ```curl http:localhost:8888/memory_pages_info``` obtenemos lo siguiente:
imagen en carpeta de imagenes

Si ingresamos el siguiente comando ```curl http:localhost:8888/procesos_info``` obtenemos lo siguiente:
imagen en carpeta de imagenes







## Errores En El Desarrollo Del Proyecto
###  Errores 
Otros error producidos por mi laptop
Era que tuve que realizar varias pruebas varias maquinas virtuales y al final me di cuente que las maquinas virtuales se estaban llenando
facilmente .

Esto provocaba el parpadelo de pantalla y bloque.

Otro error fue que consumia casi la totalidad de la ram y la cantidad de nucleos asignadas no eran adecuadas .
para solucionarlos modifique la cantidad de ram y y cantiad de cpus.


### Error #2: Error de referencia
Este error se produce cuando la Referencia "_x64_get_memory_pages_info" no está definida o no se encuentra a la hora del proceso de compilación del kernel.

La solución fue simplemente cambiar el nombre en el archivo ``` syscall_64.tbl ```:

```
457     64      get_memory_pages_info       sys_get_memory_pages_info
```