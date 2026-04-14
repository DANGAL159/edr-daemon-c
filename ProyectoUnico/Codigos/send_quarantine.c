#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/syscall.h>

#define SYS_QUARANTINE_FILE 468
#define SYS_GET_QUARANTINE_LIST 470

// Necesitamos la estructura para poder leer la lista del Kernel
struct quarantine_entry {
    char path[256];
    unsigned long long timestamp;
};

struct quarantine_list {
    int count;
    struct quarantine_entry entries[50];
};

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("{\"error\": \"Falta la ruta del archivo\"}\n");
        return 1;
    }

    char *target_path = argv[1];
    struct quarantine_list qlist;

    // 1. INSPECCIÓN: Le pedimos al Kernel su lista actual
    if (syscall(SYS_GET_QUARANTINE_LIST, &qlist) == 0) {
        // Recorremos la lista buscando si el archivo ya existe
        for (int i = 0; i < qlist.count; i++) {
            if (strcmp(qlist.entries[i].path, target_path) == 0) {
                // Si existe, detenemos todo y damos un error preciso
                printf("{\"error\": \"Denegado: El archivo ya se encuentra aislado en Cuarentena.\"}\n");
                return 1; 
            }
        }
    }

    // 2. EJECUCIÓN: Si no estaba en la lista, procedemos a aislarlo
    long res = syscall(SYS_QUARANTINE_FILE, target_path);

    if (res == 0) {
        printf("{\"success\": true, \"msg\": \"Archivo aislado en Cuarentena exitosamente\"}\n");
    } else {
        // Si la syscall 468 falla ahora, sabemos exactamente por qué es
        printf("{\"error\": \"Fallo interno del Kernel: La lista de cuarentena está llena (Límite 50).\"}\n");
    }

    return 0;
}
