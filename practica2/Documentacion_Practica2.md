

1. en el decryp_app.c 
debemos de tener todos los include siguientes 





#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/syscall.h>
#include <errno.h>


#define SYS_MY_DECRYPT 552 // define para el Número de syscall para my_decrypt



2. En el encrypt_app.c
es  necesario tambien incluir lo siguiente 


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <errno.h> // el include Para usar errno y dar mensajes de error específicos en el sistema.

#define SYS_MY_ENCRYPT 551 // define úmero de syscall asignado en syscall_64.tbl



3.   en el sys.c
es necesario lo siguiente 

#include <linux/syscalls_usac.h>

#include <linux/slab.h>     // manejo de la memoria  en el sistema
#include <linux/kthread.h>  // crear  hilos  en el sistema
#include <linux/delay.h> // 
#include <linux/mutex.h>



4. en syscalls:usac.h

se define  los siguientes

#ifndef _LINUX_SYSCALLS_USAC_H
#define _LINUX_SYSCALLS_USAC_H

#include <linux/types.h>  // include para los tipos de datos básicos  size_t y ssize_t
#include <linux/syscalls.h>  // include para  la infraestructura de llamadas al sistema

asmlinkage long sys_my_decrypt(int input_fd, int output_fd, int threads, int key_fd);
asmlinkage long sys_my_encrypt(int input_fd, int output_fd, int threads, int key_fd);
#endif  


5.  en syscall_64.tbl
asignamos los codigos de errores para el sistema

548     64      get_time                sys_get_time
549     64      tiempo_actividad        sys_tiempo_actividad
550     64      ultimos_logs            sys_ultimos_logs
551	64	my_encrypt		sys_my_encrypt 
552	64	my_decrypt		sys_my_decrypt








Problemas o Errores:

No se instalaron el kernel solo los modulos , por lo tanto no aparecio el grub.
Error en sintaxis no estaban las comas.
error con Make, el inconveniete se estaba debido a sintaxis incorrecta en la definicon de metodos en sys.c