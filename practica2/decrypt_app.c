#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/syscall.h>
#include <errno.h>

#define SYS_MY_DECRYPT 552 // define para el Número de syscall para my_decrypt

void print_usage() {
    printf("Usage: decrypt_app -p <input_file> -o <output_file> -j <threads> -k <key_file>\n");
}

int main(int argc, char *argv[]) {
    char *input_file_path = NULL;
    char *output_file_path = NULL;
    int threads = 0;
    char *key_file_path = NULL;
    int input_fd, output_fd, key_fd;

    // for para Procesar argumentos
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            input_file_path = argv[++i];
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            output_file_path = argv[++i];
        } else if (strcmp(argv[i], "-j") == 0 && i + 1 < argc) {
            threads = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-k") == 0 && i + 1 < argc) {
            key_file_path = argv[++i];
        } else {
            print_usage();
            return EXIT_FAILURE;
        }
    }

    // if para Verificar que todos los argumentos esten presentes
    if (!input_file_path || !output_file_path || threads <= 0 || !key_file_path) {
        print_usage();
        return EXIT_FAILURE;
    }

    // if para Abrir archivos para obtener descriptores
    input_fd = open(input_file_path, O_RDONLY);
    if (input_fd < 0) {
        perror("Error al abrir archivo de entrada");
        return EXIT_FAILURE;
    }

    output_fd = open(output_file_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (output_fd < 0) {
        perror("Error al abrir archivo de salida");
        close(input_fd);
        return EXIT_FAILURE;
    }

    key_fd = open(key_file_path, O_RDONLY);
    if (key_fd < 0) {
        perror("Error al abrir archivo de clave");
        close(input_fd);
        close(output_fd);
        return EXIT_FAILURE;
    }

    // imput size para Comprobar tamaños de los archivos  en el sistema
    off_t input_size = lseek(input_fd, 0, SEEK_END);
    if (input_size == -1) {
        perror("Error al obtener tamaño del archivo de entrada");
        close(input_fd);
        close(output_fd);
        close(key_fd);
        return EXIT_FAILURE;
    }
    lseek(input_fd, 0, SEEK_SET); // para Regresar al inicio del archivo y ver,...

    off_t key_size = lseek(key_fd, 0, SEEK_END);
    if (key_size == -1) {
        perror("Error al obtener tamaño del archivo de clave");
        close(input_fd);
        close(output_fd);
        close(key_fd);
        return EXIT_FAILURE;
    }
    lseek(key_fd, 0, SEEK_SET); // para Regresar al inicio del archivo y ver...

    printf("Tamaño del archivo de entrada: %ld bytes\n", input_size);
    printf("Tamaño del archivo de clave: %ld bytes\n", key_size);

    if (key_size == 0) {
        printf("El archivo de clave está vacío\n");
        close(input_fd);
        close(output_fd);
        close(key_fd);
        return EXIT_FAILURE;
    }

    // para hacer la Llamada al sistema
    long result = syscall(SYS_MY_DECRYPT, input_fd, output_fd, threads, key_fd);

    if (result == 0) {
        printf("Desencriptación exitosa.\n");
    } else {
        printf("Error en la desencriptación: %s (Código: %ld)\n", strerror(errno), result);
        close(input_fd);
        close(output_fd);
        close(key_fd);
        return EXIT_FAILURE;
    }

    // close para Cerrar archivos
    close(input_fd);
    close(output_fd);
    close(key_fd);

    return EXIT_SUCCESS;
}

