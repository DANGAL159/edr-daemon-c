#include <stdio.h>      // Para funciones de entrada/salida
#include <stdlib.h>     // Para funciones de utilidad general
#include <string.h>     // Para funciones de manipulación de cadenas
#include <unistd.h>     // Para funciones de sistema como read, write, close
#include <arpa/inet.h>  // Para funciones de red como socket, bind, listen, accept

// Puerto y buffer para el servidor
#define PORT 5000
#define BUFFER_SIZE 4096

/* Función para responder peticiones HTTP con CORS habilitado */
void send_response(int client_socket, const char *status, const char *content_type, const char *body) {
    char response[BUFFER_SIZE * 2];
    sprintf(response, "HTTP/1.1 %s\r\n"
                      "Content-Type: %s\r\n"
                      "Access-Control-Allow-Origin: *\r\n"
                      "Connection: close\r\n\r\n%s", 
                      status, content_type, body);
    send(client_socket, response, strlen(response), 0);
}

// Función para manejar las peticiones entrantes
void handle_client(int client_socket) {
    char buffer[BUFFER_SIZE];
    read(client_socket, buffer, BUFFER_SIZE - 1);   // Leer la petición del cliente
    buffer[BUFFER_SIZE - 1] = 0; // Asegurar que el buffer esté null-terminated
    
    // Ruta 1: Obtener métricas globales
    if (strncmp(buffer, "GET /metrics", 12) == 0) { 
        FILE *fp = fopen("metrics.json", "r");  // Abrir el archivo JSON generado por el daemon de monitoreo    
        if (fp) {
            fseek(fp, 0, SEEK_END);             // Mover el puntero al final del archivo para obtener su tamaño
            long fsize = ftell(fp);             // Obtener el tamaño del archivo
            fseek(fp, 0, SEEK_SET);             // Volver al inicio del archivo para leer su contenido
            
            char *json = malloc(fsize + 1);     // Reservar memoria para el contenido del archivo
            fread(json, 1, fsize, fp);          // Leer el contenido del archivo JSON
            json[fsize] = 0;                    // Asegurar que el JSON esté null-terminated
            fclose(fp);                         // Cerrar el archivo
            
            send_response(client_socket, "200 OK", "application/json", json);   // Enviar el JSON al cliente
            free(json);         // Liberar la memoria reservada para el JSON
        } else {
            // Si el archivo no existe o no se puede abrir, enviar un error al cliente
            send_response(client_socket, "500 Internal Server Error", "application/json", "{\"error\": \"No hay metricas aun\"}");
        }
    } 
    // Ruta 2: Buscar un PID especifico
    else if (strncmp(buffer, "GET /pid/", 9) == 0) {    // Extraer el PID de la URL
        char pid_str[16] = {0};
        sscanf(buffer, "GET /pid/%15s HTTP", pid_str);     
        
        char cmd[64];
        sprintf(cmd, "./consultar_pid %s", pid_str);        // Construir el comando para ejecutar el binario de la Fase 2 con el PID especificado
        
        // Ejecutar el binario de la Fase 2 y leer su salida
        FILE *fp = popen(cmd, "r");                     // Abrir un proceso para ejecutar el comando y leer su salida
        if (fp) {
            char output[BUFFER_SIZE] = {0};             // Buffer para almacenar la salida del comando
            fread(output, 1, BUFFER_SIZE - 1, fp);      // Leer la salida del comando
            pclose(fp);                                 // Cerrar el proceso del comando
            send_response(client_socket, "200 OK", "application/json", output);
        } else {
             send_response(client_socket, "500 Internal Server Error", "application/json", "{\"error\": \"Fallo al ejecutar\"}");
        }
    } 
    // Ruta por defecto
    else {
        send_response(client_socket, "404 Not Found", "application/json", "{\"error\": \"Ruta no encontrada\"}");
    }
    close(client_socket);
}

int main() {
    // Configuración del servidor TCP
    int server_socket, client_socket;
    // Estructuras para la dirección del servidor y del cliente
    struct sockaddr_in server_addr, client_addr;
    // Variable para el tamaño de la dirección del cliente
    socklen_t addr_size;


    server_socket = socket(AF_INET, SOCK_STREAM, 0); // Crear un socket TCP
    int opt = 1; // Opción para reutilizar el puerto
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); // Prevenir error de puerto en uso
    
    server_addr.sin_family = AF_INET;           // Configurar la dirección del servidor
    server_addr.sin_port = htons(PORT);         // Configurar el puerto del servidor
    server_addr.sin_addr.s_addr = INADDR_ANY;   // Aceptar conexiones desde cualquier dirección

    // Enlazar el socket a la dirección y puerto configurados
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Error en bind");
        return 1;
    }
    
    listen(server_socket, 10);  // Escuchar por conexiones entrantes (máximo 10 en cola)
    printf("Backend en C escuchando en http://0.0.0.0:%d\n", PORT); // Imprimir mensaje indicando que el servidor está listo

    // Bucle principal para aceptar y manejar conexiones entrantes
    while(1) {
        addr_size = sizeof(client_addr);    // Obtener el tamaño de la estructura de dirección del cliente
        client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &addr_size);  // Aceptar una conexión entrante y obtener un nuevo socket para comunicarse con el cliente
        handle_client(client_socket);   // Manejar la conexión con el cliente en una función separada
    }
    return 0;
}