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
    if (argc != 2) {
        printf("{\"error\": \"Falta el PID\"}\n");
        return 1;
    }

    pid_t pids[1];
    pids[0] = atoi(argv[1]);
    struct process_info infos[1];

    long res = syscall(SYS_GET_PROCESS_INFO, pids, 1, infos);

    if (res > 0 && infos[0].pid != -1) {
        printf("{\n");
        printf("  \"pid\": %d,\n", infos[0].pid);
        printf("  \"nombre\": \"%s\",\n", infos[0].name);
        printf("  \"memoria\": %lu,\n", infos[0].mem_kb);
        printf("  \"tiempo\": %lu,\n", infos[0].time_ms);
        printf("  \"estado\": %u,\n", infos[0].state);
        printf("  \"prioridad\": %d\n", infos[0].priority);
        printf("}\n");
    } else {
        printf("{\"error\": \"Proceso no encontrado o murio\"}\n");
    }

    return 0;
}
