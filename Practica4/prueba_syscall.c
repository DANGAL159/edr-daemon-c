#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h>

#define SYS_GETPID_COUNT 463 // Número asignado en syscall_64.tbl

int main() {
    printf("Obteniendo mi PID normal: %d\n", getpid());
    
    long contador = syscall(SYS_GETPID_COUNT);
    
    if (contador >= 0) {
        printf("¡Exito! La syscall personalizada leyo el contador global: %ld\n", contador);
    } else {
        printf("Error al llamar a la syscall personalizada.\n");
    }
    return 0;
}
