#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>

#define SYS_RESTORE_FILE 469

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("{\"error\": \"Falta la ruta del archivo\"}\n");
        return 1;
    }

    long res = syscall(SYS_RESTORE_FILE, argv[1]);

    if (res == 0) {
        printf("{\"success\": true, \"msg\": \"Archivo restaurado\"}\n");
    } else {
        printf("{\"error\": \"Archivo no encontrado en cuarentena\"}\n");
    }

    return 0;
}
