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