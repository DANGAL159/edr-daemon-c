# USACLinux

Como parte del desarrollo de USAC Linux, se ha elaborado esta guia con el fin de poder instruir a los interesados en poder hacer uso de esta distribución de linux ligera, de la Universidad de San Carlos de Guatemala.

## Paquetes y dependencias

Debido a muchos factores del kernel y demora al momento de empezar la compilación es necesario instalar los siguientes paquetes de la siguiente forma:

```bash
sudo apt install build-essential libncurses-dev bison flex libssl-dev libelf-dev fakeroot dwarves
```

En donde:

1. **build-essential:** Herramientas básicas para compilar software (compilador, enlazador, etc.).

2. **libncurses-dev:** Biblioteca para crear interfaces de texto en la terminal.

3. **bison:** Generador de analizadores sintácticos, útil para crear compiladores.

4. **flex:** Generador de analizadores léxicos, identifica patrones de texto.

5. **libssl-dev:** Bibliotecas para desarrollar aplicaciones que usan criptografía SSL/TLS.

6. **libelf-dev:** Herramientas para trabajar con archivos ejecutables y binarios en formato ELF.

7. **fakeroot:** Simula permisos de root al crear paquetes sin ser superusuario.

8. **dwarves:** Herramientas para analizar información de depuración en binarios.

## Código fuente del kernel

Para poder proceder con la compilación de nuestro Kernel es necesario descargar la ultima versión de éste para poder manipularlos y editarlos.

Podemos descargarlo en [Kernel.org](https://www.kernel.org/)

![kernel](./imgs/kernel.png)

Es necesario instalar la opcion tarball, con el siguiente comando:

```bash
wget https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.6.45.tar.xz
```

Esto descargara la carpeta linux-6.6.45, la cual tendremos que descomprimir con el siguiente comando:

```bash
tar -xf linux-6.6.45.tar.xz
```

## Preparar el kernel

Si tan solo descomprimieramos el codigo del kernel y lo compilaramos, la espera de esta compilación duraria un tiempo bastante elevado por lo que no se requiere llegar a esta acción, ya que podemos preparar nuestro kernel de tal manera que podamos compilar unica y exclusivamente los modulos y archivos que nuestro kernel necesita y todos los demas, ignorarlos para que se reduzca el tiempo de espera.

Los pasos para realizar estas configuraciones son:

- Ingresamos a la carpeta que hemos descomprimido.

  ```bash
  cd linux-6.6.45
  ```

- Necesitamos crear una configuración de nuestro kernel en un archivo .config, pero para no escribir este desde cero, podemos copiar la configuración de nuestro sistema Linux actual, con el siguiente comando:

  ```bash
  cp -v /boot/config-$(uname -r) .config
  ```

  Cabe destacar que al copiar esta configuración, se copian muchos modulos de drivers y controladores que nuestro kernel no necesita compilar ya que el sistema actal ya los ha compilado, por lo que debemos editar nuestro archivo `.config` con el siguiente comando:

  ```bash
    make localmodconfig
  ```

  Adicionalmente debemos quitar/ignorar algunas llaves privadas de nuestro archivo `.config`:

  ```bash
  scripts/config --disable SYSTEM_TRUSTED_KEYS
  scripts/config --disable SYSTEM_REVOCATION_KEYS
  scripts/config --set-str CONFIG_SYSTEM_TRUSTED_KEYS ""
  scripts/config --set-str CONFIG_SYSTEM_REVOCATION_KEYS ""

  ```

  > ⚠️ **Advertencia**: Tener en cuenta que al hacer esto, nuestro kernel funcionará únicamente en nuestra máquina local.

## Compilación

Una vez que tengamos preparado nuestro kernel unicamente con lo que necesitamos, podemos compilarlo con el siguiente comando:

```bash
# n: Es el número de nucleos con el que queremos compilar
fakeroot make -jn         donde    n  es la cantidad de nucleos de nuestra maquina.
```

Y automáticamente empezara a compilar nuestro kernel por lo que tendremos que esperar en lo que este finaliza.

![Compilacion del kernel](./imgs/compilacion.png)

Una vez finalice de compilar nuestro kernel, podemos comprobar si nuestra compilación ha sido exitosa con el siguiente comando

```bash
echo $?
```

Si la respuesta de este comando es '**0**', quiere decir que nuestro kernel ha compilado satisfactoriamente, y podemos proceder a instalarlo.

![Compilacion exitosa](./imgs/c-satisfact.png)

## Instalación del Kernel

Para instalar nuestro kernel debemos antes instalar todos los modulos de éste:

```bash
sudo make modules_install
```

![Instalación de modulos del kernel](./imgs/mods.png)

Y ya que tengamos los modulos instalados procedemos a instalar el kernel como tal

```bash
sudo make install
```

## Iniciar con Kernel nuevo

Al estar trabajando de manera virtual en una maquina virtual, la opcion de seleccion de sistema operativo esta desactivada por defecto en la version 22 de Linux Mint, es por ello que debemos configurar el GRUB de nuestro sistema, para poder seleccionar el sistema que recientemente instalamos.

### GRUB

```bash
sudo apt update
sudo add-apt-repository ppa:danielrichter2007/grub-customizer
sudo apt update
sudo apt install grub-customizer
```

Estos comandos nos instalaran la herramienta grub-customizer, la cual nos ayuda a configurar nuestro GRUB de manera gráfica y sencilla, por lo que luego de instalar esta herramienta, podemos ejecutarla con el siguienet comando:

```bash
sudo grub-customizer
```

<div style="display: flex; gap: 10px;">
    <img alt="Configuracion 1" src="./imgs/grub1.png" style="max-width: 50%; height: auto;">
    <img alt="Configuracion 2" src="./imgs/grub2.png" style="max-width: 50%; height: auto;">
</div>

Una vez hecho esto, nuestro sistema iniciara el grub por lo que podremos seleccionar el sistema a utilizar. Y para aplicar todas estas configuraciones procedemos a reiniciar nuestro sistema con:

```bash
sudo reboot
```

Y al iniciar nuevamente aparece el siguiente menu:

![grub](./imgs/grub.png)

Simplemente seleccionamos la version del kernel que hemos instalado `(linux-6.6.45)` y presionamos enter.

Al ingresar al sistema y ejecutar el comando:

```bash
# Comando para visualizar la version de kernel que se esta utilizando
uname rs
```

![Version kernel](./imgs/version1.png)

Observamos que la version es justamente la que hemos instalado por lo que hemos conseguido un satisfactorio al compilar, instalar y utilizar nuestro kernel.

## Nombre del sistema

Si deseamos configurar un nombre personalizado para nuestra nueva distribución de linux y que este aparezca al utilizar el comando `uname -rs`, realizamos lo siguiente.

- Ubicamos el archivo que se encuentra en `linux-6.6.45/include/linux/uts.h` y accedemos a esta carpeta con `cd`

- Utilizamos el comando **nano**, para editar el archivo, o el editor de nuestra preferencia como **vim**, u otro.
  ```bash
  nano uts.h
  ```
- Dentro del archivo ubicamos la instruccion: `UTS_SYSNAME`, y ahi modificamos su valor para colocar el de nuestra elección.

  ![Nombre del sistema](./imgs/name.png)

- Al agregar estas configuraciones presionamos `CTRL + O`, para guardar el archivo y lo cerramos.

## Mensaje de bienvenida

Ademas de cambiar el nombre de nuestro sistema, tambien podemos configurar un mensaje de bienvenida personalizado de nuestro sistema, para ellos debemos seguir los siguientes pasos:

- Ubicamos el archivo que se encuentra en `linux-6.6.45/init/main.c` y accedemos a esta carpeta con `cd`

- En este caso utilizamos nano para editar el archivo

  ```bash
  nano main.c
  ```

- Al ingresar a la edición de este archivo mediante nano presionamos la combinacion de teclas `CTRL + W`, para buscar una línea en específico, e ingresamos

  ```c
  start_kernel(void)
  ```

  > Esto buscara la funcion de inicio del kernel en el archivo main.c

- Una vez ubiquemos esta función debemos agregar las siguientes directivas para agregar un mensaje

  ```c
  void start_kernel(void)
  {
      char *command_line;
      char *after_deshes;

      // Aqui podemos agregar nuestro mensaje de bienvenida con printk
      printk("Bienvenido al funcionamiento de USACLinux!\n");
      printk("Nombre: Geremias lópez Suruy\n");
      printk("Carnet: 200313184\n");

      // Código del modulo main.c

  }
  ```

  ![Mensaje de bienvenida](./imgs/msg.png)

- Al agregar estas configuraciones presionamos `CTRL + O`, para guardar el archivo y lo cerramos.

## Aplicar Cambios

Una vez que hemos personalizado el nombre del sistema y un mensaje de bienvenida es necesario que procedamos a compilar e instalar nuevamente nuestro kernel para que se apliquen dichos cambios:

```bash
# Compilamos el kernel, recordando que 'n', es el numero de nucleos.
fakeroot make -jn

# AL finalizar la compilacion colocamos
echo $?

# Instalamos los modulos y el kernel
sudo make modules_install
sudo make install

# Reiniciamos el sistema
sudo reboot
```

Al reiniciar nuestro sistema podemos comprobar nuestro cambios exitosamente al ingresar estos comandos

```bash
# Verificar nombre del sistema
uname -rs

# Verificar el mensaje de bienvenida
dmesg | grep "USACLinux"
dmesg | grep -E "200313184|Geremias"
```

![Confirmar cambios](./imgs/confirm-changes.png)

## Llamadas al sistema personalizadas

Las llamadas al sistema (system calls) son interfaces que permiten a los programas de usuario interactuar con el núcleo del sistema operativo (kernel). A través de estas llamadas, los programas pueden realizar operaciones básicas como leer o escribir archivos, crear procesos, asignar memoria, y comunicarse con dispositivos de hardware. En resumen, son los mecanismos que los programas usan para solicitar servicios del sistema operativo, asegurando que las operaciones críticas se ejecuten de manera segura y controlada.

Para este caso, procederemos a implementar tres llamadas al sistema personalizadas:

- **get_current_time:** Esta llamada nos permitira obtener la hora actual en segundos

- **get_uptime:** Esta llamada nos permitira obtener el tiempo de actividad en el sistema.

- **get_five_logs:** Esta llamada nos permitira recuperas los ultimos 5 logs del kernel.

### Agregar syscalls al sistema

- Para poder escribir nuestras syscalls en nuestro sistema debemos ingresar a la siguiente carpeta:

  ```bash
  cd linux-6.6.45/kernel/
  ```

- Y luego procedemos a editar el archivo `sys.c`

  ```bash
  nano sys.c
  ```

- Dentro del archivo nos ubicamos en el final del archivo dejando presionados las teclas `CTRL + V`. e ingresamos lo siguiente:

  ```c
  // Librerías a importar
  #include <linux/timekeeping.h>
  #include <linux/printk.h>
  #include <linux/slab.h>

  // Codigo de sys.c

  // Syscalls
  SYSCALL_DEFINE0(get_current_time) {
      struct timespec64 ts64;
      ktime_get_real_ts64(&ts64);
      return ts64.tv_sec;
  }

  SYSCALL_DEFINE0(get_uptime) {
      struct timespec64 ts64;
      ktime_get_boottime_ts64(&ts64);
      return ts64.tv_sec;
  }

  SYSCALL_DEFINE2(get_five_logs, char *, buffer, size_t, size) {
      struct kmsg_dump_iter iter;
      char *log_buf;
      size_t len = 0;
      size_t ret;

      if (size < 1)
          return -EINVAL;

      log_buf = kmalloc(size, GFP_KERNEL);
      if (!log_buf)
          return -ENOMEM;

      kmsg_dump_rewind(&iter);

      while (kmsg_dump_get_line(&iter, true, log_buf + len, size - len, &ret)) {
          len += ret;
          if (len >= size || ret == 0)
              break;
      }

      if (copy_to_user(buffer, log_buf, len)) {
          kfree(log_buf);
          return -EFAULT;
      }

      kfree(log_buf);
      return len;
  }
  ```

  ![Syscalls](./imgs/syscall.png)

- Luego guardamos los cambios con `CTRL + 0`, y cerramos el archivo.

### Agregar declaraciones de las syscalls

Una vez que hayamos creado las syscalls debemos agregar las declaraciones en el sistema:

```bash
cd linux-6.6.45/include/linux/
```

- Ubicados en esta carpeta editamos el archivo `syscalls.h`

  ```bash
  nano syscalls.h
  ```

- Nos ubicamos hasta el final del archivo y agregamos las siguientes declaraciones:

  ```c
  // Codigo de syscalls.h
  asmlinkage long sys_get_current_time(void);
  asmlinkage long sys_get_uptime(void);
  asmlinkage long sys_get_five_logs(char *buffer, size_t size);
  ```

  ![Delaraciones](./imgs/declara.png)

### Agregar definiciones de las syscalls

Por ultimo es necesario agregar las definiciones de nuestras llamadas al sistema, en nuestro sistema

```bash
cd linux-6.6.45/arch/x86/entry/syscalls/
```

- Ubicados en esta carpeta editaremos el archivo `syscall_64.tbl`

  ```bash
  nano syscall_64.tbl
  ```

- Nos ubicamos hasta el final del archivo y agregamos las siguientes definiciones:

  ```c
  548 64 get_current_time sys_get_current_time
  549 64 get_uptime sys_get_uptime
  550 64 get_five_logs sys_get_five_logs
  ```

  ![Definiciones](./imgs/definiciones.png)

## Agregar cambios

Hemos realizado todo el proceso para crear nuestras llamadas al sistema personalizadas, por lo cual ahora debemos hacer el mismo proceso para que se apliquen estas modificaciones en nuestro sistema, las cuales son, compilar e instalar nuestro kernel:

```bash
# Compilamos el kernel, recordando que 'n', es el numero de nucleos.
fakeroot make -jn

# AL finalizar la compilacion colocamos
echo $?

# Instalamos los modulos y el kernel
sudo make modules_install
sudo make install

# Reiniciamos el sistema
sudo reboot
```

## Programa de espacio de usuario

Para poder comprobar nuestras syscalls crearemos un programa basico para hacer llamada a cada una de las llamadas que hemos creado, por lo cual realizaremos los siguientes pasos:

- En el directorio actual ejecutamos

  ```bash
  nano api_user.c
  ```

- Una vez dentro de este archivo escribimos lo siguiente

  ```c
  #include <stdio.h>
  #include <unistd.h>
  #include <sys/syscall.h>
  #include <linux/kernel.h>
  #include <errno.h>
  #include <string.h>

  #define SYS_GET_CURRENT_TIME 548
  #define SYS_GET_UPTIME 549
  #define SYS_GET_FIVE_LOGS 550

  void print_error(const char *syscall_name) {
      fprintf(stderr, "Error during syscall %s: %s\n", syscall_name, strerror(errno));
  }

  int main() {
      char buffer[1024];
      long current_time = syscall(SYS_GET_CURRENT_TIME);
      long uptime = syscall(SYS_GET_UPTIME);
      long log_size = syscall(SYS_GET_FIVE_LOGS, buffer, sizeof(buffer));

      if (current_time == -1) {
          print_error("SYS_GET_CURRENT_TIME");
          return 1;
      }

      if (uptime == -1) {
          print_error("SYS_GET_UPTIME");
          return 1;
      }

      if (log_size == -1) {
          print_error("SYS_GET_FIVE_LOGS");
          return 1;
      }

      printf("Current time: %ld seconds since the epoch\n", current_time);
      printf("Uptime: %ld seconds since last reboot\n", uptime);
      printf("Last 5 kernel logs:\n%.*s\n", (int)log_size, buffer);

      return 0;
  }
  ```

  ![Aplicacion de usuario](./imgs/user.png)

- Guardamos el archivo y lo cerramos y luego ejecutamos lo siguiente:

  ```bash
  gcc api_user.c -o api_user
  ```

- Por ultimo ejecutamos el programa

  ```bash
  ./api_user
  ```

  ![API](./imgs/api.png)

> ✅ De esta manera podemos concluir una configuración basica e intuitiva en nuestro kernel.

## Errores durante el proceso ❌

Durante todo el proceso de compilación es muy frecuente que se llegue a topar con distintos errores, ya sea errores por compilación, por creacion de syscalls, mal escritura de variables y structs, sin embargo aqui en este apartado pretendo identificar los errores que surgieron en este lapso, para evitar cualquier tipo de error para aquellos quienes deseen implementar dicho sistema:

### Mal escritura de variables

Tiende a ser uno de los errores mas basicos, pero mas frecuentes y mas faciles de solucionar si se tuviera un editor intuitivo y eficiente, sin embargo no es el caso, es por eso que a lo largo de la compilación del kernel surgio el siguiente error, por utilizar el simbolo de `$`, en vez de `&`:

![Error 1](./imgs/err1.png)

### Advertencia sobre nombre de funciones

![Error 2](./imgs/err2.png)

Este error surgio al momento de compilar el kernel por tercera vez en donde ya se hacia modificacion y creacion de las syscalls, para este caso tuve el error de escribir mal el nombre de una funcion en las definiciones de llamadas a funciones. Su solución fue simplemente poner el nombre correcto de la tercer syscall la cual era la que estaba incorrecta, especificamente aca:

![Lugar del error](./imgs/err3.png)

Se corrigio por esto:

![Solucion](./imgs/definiciones.png)

El detalle en este error radica en que no se mencionaba en que lugar ocurria el error, simplemente lanzaba una advertencia pero la compilación se detenia, entonces se sugiere a todos verificar muy bien y detalladamente la escritura de las funciones.

### Librerias no existentes

Otro error con el cual tuve que lidiar fue al momento de utilizar librerias que no eran parte del kernel como tal, es por eso que estas arrojaban un error, y basicamente la solucion a esto, fue investigar y leer sobre las librerias que si estan disponibles dentro del sistema y que cumplan la misma funcionalidad.

![Error 4](./imgs/err4.png)

Para este caso en concreto la libreria `<linux/uptime.h>`, no pertenece directamente al sistema del kernel es por eso que en vez de esta, use otra libreria que si es parte del kernel, la cual es `<linux/uaccess>`

### Configuracion del kernel actual al nuevo kernel

Para este caso no es un error en concreto como tal ya que el kernel sigue compilando, unicamente hago mencion sobre esto, ya que al momento de utilizar este comando:

```bash
cp -v /boot/config-$(uname -r) .config
```

El cual recordamos que sirve para copiar la configuracion de nuestro kernel actual, al que queremos compilar, cometi un error al momento de escribir el comando colocando algo como esto:

```bash
cp /boot/config-$(uname -r) .config
```

Sin la bandera -v, lo que provoco que el sistema elevara drasticamente el tiempo de compilación sin ningun resultado optimo, es por eso que se agrega en este apartado para hacer mención de escribir los comandos adecuadamente.
