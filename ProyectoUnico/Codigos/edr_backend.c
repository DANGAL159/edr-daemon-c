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