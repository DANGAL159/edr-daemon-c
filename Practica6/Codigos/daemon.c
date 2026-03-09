#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <string.h>

#define SYS_GET_SYSTEM_MONITOR 465

/* Estructuras exactas a las de sys_monitor.h */
struct top_process {                // Estructura para almacenar información de los procesos top
    char name[16];                  // Nombre del proceso (16 caracteres)
    pid_t pid;                      // PID del proceso  
    unsigned long mem_percent;      // Porcentaje de memoria usada por el proceso (en KB)
};

struct system_metrics {                 // Estructura para almacenar todas las métricas del sistema
    unsigned long mem_usada_kb;         // Memoria usada en KB
    unsigned long mem_libre_kb;         // Memoria libre en KB
    unsigned long mem_cache_kb;         // Memoria usada para cache en KB
    unsigned long swap_usada_kb;        // Swap usada en KB
    unsigned long fallos_menores;       // Número de fallos menores
    unsigned long fallos_mayores;       // Número de fallos mayores
    unsigned long paginas_activas;      // Número de páginas activas
    unsigned long paginas_inactivas;    // Número de páginas inactivas
    struct top_process procesos_top[5]; // Array para almacenar los 5 procesos que más memoria usan
};

int main() {
    struct system_metrics metrics;       // Variable para almacenar las métricas del sistema

    printf("Iniciando Daemon de Monitoreo en C...\n");
    printf("Presiona Ctrl+C para detener.\n");

    while (1) {
        long res = syscall(SYS_GET_SYSTEM_MONITOR, &metrics);   // Llamada al sistema para obtener las métricas del sistema
        
        if (res == 0) {
            // 1. Generar el archivo JSON localmente
            FILE *fp = fopen("metrics.json", "w");
            if (fp) {
                fprintf(fp, "{\n");
                fprintf(fp, "  \"memoria_usada\": %lu,\n", metrics.mem_usada_kb);
                fprintf(fp, "  \"memoria_libre\": %lu,\n", metrics.mem_libre_kb);
                fprintf(fp, "  \"memoria_cache\": %lu,\n", metrics.mem_cache_kb);
                fprintf(fp, "  \"swap_usada\": %lu,\n", metrics.swap_usada_kb);
                fprintf(fp, "  \"fallos_menores\": %lu,\n", metrics.fallos_menores);
                fprintf(fp, "  \"fallos_mayores\": %lu,\n", metrics.fallos_mayores);
                fprintf(fp, "  \"paginas_activas\": %lu,\n", metrics.paginas_activas);
                fprintf(fp, "  \"paginas_inactivas\": %lu,\n", metrics.paginas_inactivas);
                
                fprintf(fp, "  \"procesos_top\": [\n");
                for (int i = 0; i < 5; i++) {
                    fprintf(fp, "    { \"nombre\": \"%s\", \"pid\": %d, \"memoria\": %lu }%s\n",
                            metrics.procesos_top[i].name,
                            metrics.procesos_top[i].pid,
                            metrics.procesos_top[i].mem_percent,
                            (i == 4) ? "" : ","); // Evitar coma en el ultimo elemento
                }
                fprintf(fp, "  ]\n");
                fprintf(fp, "}\n");
                fclose(fp);

                printf("[+] Metricas enviadas al servidor.\n");
            }
        } else {
            perror("[-] Error llamando a sys_get_system_monitor");
        }

        // Actualizar cada 2 segundos
        sleep(2); 
    }
    return 0;
}
