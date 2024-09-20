#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <errno.h> // el include Para usar errno y dar mensajes de error específicos en el sistema.

#define SYS_MY_ENCRYPT 551 // define úmero de syscall asignado en syscall_64.tbl

void print_usage() {
    printf("Usage: encrypt_app -p <input_file> -o <output_file> -j <threads> -k <key_file>\n");
}

// cleaunp Función para cerrar los descriptores de archivos
void cleanup(int input_fd, int output_fd, int key_fd) {
    if (input_fd >= 0) close(input_fd);
    if (output_fd >= 0) close(output_fd);
    if (key_fd >= 0) close(key_fd);
}

// bloque para Función principal
int main(int argc, char *argv[]) {
    char *input_file = NULL, *output_file = NULL, *key_file = NULL;
    int threads = 0;
    int input_fd = -1, output_fd = -1, key_fd = -1;

    // for Procesar argumentos de línea de comandos
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            input_file = argv[++i];
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            output_file = argv[++i];
        } else if (strcmp(argv[i], "-j") == 0 && i + 1 < argc) {
            threads = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-k") == 0 && i + 1 < argc) {
            key_file = argv[++i];
        } else {
            print_usage();
            return EXIT_FAILURE;
        }
    }

    // aqui para Validar que todos los argumentos estén presentes
    if (!input_file || !output_file || threads <= 0 || !key_file) {
        print_usage();
        return EXIT_FAILURE;
    }

    // los print para Mostrar los parámetros ingresados
    printf("Input file: %s\n", input_file);
    printf("Output file: %s\n", output_file);
    printf("Threads: %d\n", threads);
    printf("Key file: %s\n", key_file);

    // bloque para Abrir los archivos
    if ((input_fd = open(input_file, O_RDONLY)) < 0) {
        perror("Error opening input file");
        return EXIT_FAILURE;
    }

    if ((output_fd = open(output_file, O_WRONLY | O_CREAT | O_TRUNC, 0666)) < 0) {
        perror("Error opening output file");
        cleanup(input_fd, output_fd, key_fd);
        return EXIT_FAILURE;
    }

    if ((key_fd = open(key_file, O_RDONLY)) < 0) {
        perror("Error opening key file");
        cleanup(input_fd, output_fd, key_fd);
        return EXIT_FAILURE;
    }

    // long para  hacer la Llamada a la syscall
    long result = syscall(SYS_MY_ENCRYPT, input_fd, output_fd, threads, key_fd);

    // if para Verificar resultado de la syscall
    if (result == 0) {
        printf("Encriptacion Exitosa.\n");
    } else {
        fprintf(stderr, "Encryption failed: %s\n", strerror(errno));
        cleanup(input_fd, output_fd, key_fd);
        return EXIT_FAILURE;
    }

    // para Cerrar archivos antes de salir
    cleanup(input_fd, output_fd, key_fd);
    return EXIT_SUCCESS;
}
