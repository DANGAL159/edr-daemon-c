
Descripción del proyecto
Este proyecto consiste en la edicion y compilacion del Kernel de Linux, para agregar dos syscalls que permitan a un usuario la encriptacion y desencriptacion del texto en un archivo .txt por medio de la encriptacion de tipo XOR.

Conceptos usados en la Practica

Hilos
Un hilo es una secuencia de tareas encadenadas pequeña que puede ser ejecutada por un sistema operativos. Basicamente, es una tarea que puede ser ejecutada al mismo tiempo que otra tarea.

Multithreading
Esta es una tecnica que permite al CPU aumentar el rendimiento del núcleo de un procesador sin alterar la frecuencia. En esta tecnica, el procesador puede realizar varias tareas de forma simultanea, donde cada hilo seria una hebra conectada a un proceso que forma parte del programa individual. El objetivo de utilizar esta tecnica es optimizar el CPU al reducir los tiempo de espera entre procesos. En el multithreading ademas los hilos tambien comparten los mismos recursos de un mismo proceso. En este es comun utilizar tecnicas de sincronización como Mutex o Semáforos para garantizar que los hilos se realicen en un orden especifico y así obtener el resultado que deseamos.

Cifrado XOR
Este es un algoritmo de cifrado basado en el operador binario XOR, en este se puede cifrar una cadena de texto aplicando el operador de bit XOR sobre cada uno de los caracteres haciendo uso de un clave y para descifrar la salida, solo hay que aplicar nuevamente el operador XOR con la misma clave.

Manual
Trabajar con el Kernel de Linux es un proceso complejo y desafiante, sobretodo si no se tiene conocimiento alguno del mismo, es por esto que en este documento se busca dar una guia sobre como realizar una syscall para la encriptacion y desencriptacion del contenido de archivos de texto.

a continuacion describo lo necesario para poder realizar dicha practica.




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