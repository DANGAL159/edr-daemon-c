#ifndef _LINUX_SYSCALLS_USAC_H
#define _LINUX_SYSCALLS_USAC_H

#include <linux/types.h>  // include para los tipos de datos básicos  size_t y ssize_t
#include <linux/syscalls.h>  // include para  la infraestructura de llamadas al sistema

asmlinkage long sys_my_decrypt(int input_fd, int output_fd, int threads, int key_fd);
asmlinkage long sys_my_encrypt(int input_fd, int output_fd, int threads, int key_fd);
#endif  
