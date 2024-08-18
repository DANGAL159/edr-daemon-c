#include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#define SYSCALL_system_time_activity 549

#define BUFFER_SIZE 1024
#define SYSCALL_last_five_logs 550



int main(){

 long current_time;
 struct tm *local_time;
 long get_time = syscall(548);
 char buffer[BUFFER_SIZE];
 ssize_t bytes_copied;

if (get_time == -1){
printf("Fallo %d \n",errno);
perror("Descripcion");
}
else
{
printf("Tiempo actual en segundos: %ld segundos \n ",get_time);
};

    current_time = syscall(SYSCALL_system_time_activity);

        if (current_time == -1) {
        perror("syscall");
        return 1;
    }
    
  printf("Tiempo de actividad : %ld\n", current_time);
   bytes_copied = syscall(SYSCALL_last_five_logs, buffer, BUFFER_SIZE);

    if (bytes_copied < 0) {
        perror("Error en la llamada al sistema getlogskernelss");
        return errno;
    }

    printf("Últimos 5 registros de logs  logs :\n");
    printf("%.*s", (int)bytes_copied, buffer);

return 0;
}
