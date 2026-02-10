#include <linux/module.h>   /* Necesario para todos los módulos de kernel */
#include <linux/kernel.h>   /* Necesario para funciones del kernel */
#include <linux/init.h>     /* Necesario para macros de inicio y salida */
#include <linux/sched.h>    /* Para acceder a current (información del proceso) */
#include <linux/mm.h>       /* Para acceder a información de memoria (si_meminfo) */

/* Información del módulo */
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Daniel Abraham Gálvez Solorzano - 202203361");
MODULE_DESCRIPTION("Modulo que muestra info del proceso y memoria RAM");
MODULE_VERSION("1.0");

/* Función de inicio del módulo */
static int __init modulo_inicio(void) {
    /* Estructura para almacenar información de memoria */
    struct sysinfo inf; 

    /* 1. Obtener información de memoria */
    si_meminfo(&inf);

    printk(KERN_INFO "---------------------------------------------------\n");
    printk(KERN_INFO "Practica 2: Modulo cargado exitosamente.\n");

    /* 2. Mostrar quién cargó el módulo 
       'current' es una macro que apunta al 'task_struct' del proceso actual */
    printk(KERN_INFO "--- Informacion del Usuario ---\n");
    printk(KERN_INFO "Comando que ejecuto la carga: [%s]\n", current->comm);
    printk(KERN_INFO "PID del proceso: %d\n", current->pid);
    /* current_uid() devuelve una estructura, usamos .val para ver el numero */
    printk(KERN_INFO "User ID (UID): %d\n", current_uid().val);

    /* 3. Mostrar información de RAM 
       La memoria se mide en 'páginas', hay que multiplicar por el tamaño de página 
       y dividir para obtener MB */
    printk(KERN_INFO "--- Informacion de Memoria ---\n");
    printk(KERN_INFO "Memoria Total: %lu MB\n", 
        (inf.totalram * inf.mem_unit) / 1024 / 1024);
    printk(KERN_INFO "Memoria Libre: %lu MB\n", 
        (inf.freeram * inf.mem_unit) / 1024 / 1024);
    
    printk(KERN_INFO "---------------------------------------------------\n");

    return 0;
}

/* Función de salida del módulo */
static void __exit modulo_salida(void) {
    printk(KERN_INFO "Practica 2: Modulo descargado. ¡Hasta luego!\n");
}

/* Macros para indicar las funciones de inicio y salida del módulo */
module_init(modulo_inicio);
module_exit(modulo_salida);