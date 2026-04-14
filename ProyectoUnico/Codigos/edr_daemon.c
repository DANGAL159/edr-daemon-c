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