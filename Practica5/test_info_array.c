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