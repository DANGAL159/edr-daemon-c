<div align="center">
    <img src="https://upload.wikimedia.org/wikipedia/commons/4/4a/Usac_logo.png" width="150" alt="Logo USAC">
    <br><br>
    <strong>UNIVERSIDAD DE SAN CARLOS DE GUATEMALA</strong><br>
    FACULTAD DE INGENIERÍA<br>
    ESCUELA DE CIENCIAS Y SISTEMAS<br>
    SISTEMAS OPERATIVOS 2<br>
    <br><br><br><br><br><br>
    <h1>PRÁCTICA 3</h1>
    <h2>Instalación y verificación de herramientas de compilación</h2>
    <br><br><br><br><br><br>
    <strong>Daniel Abraham Gálvez Solorzano</strong><br>
    Carnet: 202203361<br>
    <br>
    <strong>Auxiliar:</strong> Javier Alejandro Avila Flores <br>
    <br><br><br><br>
    Guatemala, 19 de febrero de 2026
</div>

<div style="page-break-after: always;"></div>

# Manual Técnico: Compilación del Kernel Linux

## Resumen Ejecutivo
El presente informe documenta el procedimiento técnico para la preparación de un entorno de desarrollo en GNU/Linux, enfocado en la compilación de software a bajo nivel. Se detalla la instalación y verificación de herramientas esenciales como GCC, make, GDB y librerías de desarrollo en C. El proceso culmina con la descarga, configuración, personalización y compilación exitosa del código fuente del kernel Linux (versión 6.12.69), comprobando la aplicación de los cambios mediante comandos de diagnóstico del sistema.

## Descripción del Proyecto
Para poder analizar, modificar y recompilar componentes del sistema operativo, es estrictamente necesario contar con un entorno de desarrollo correctamente configurado. Este proyecto consiste en habilitar dicho entorno instalando los compiladores y utilidades requeridas, para posteriormente someter el sistema a una prueba de estrés real: la compilación completa de un kernel Linux personalizado desde su código fuente. Esto permite comprender la estrecha relación funcional que existe entre las herramientas de construcción de software y el núcleo del sistema.

## Objetivos

### Objetivo General
Instalar y verificar las herramientas GCC, make, GDB y librerías de desarrollo en Linux Mint, comprobando su funcionamiento mediante la compilación del kernel Linux..

### Objetivos Específicos
* Instalar GCC, make, GDB y las correspondientes librerías de desarrollo de C.
* Descargar el código fuente del kernel Linux y ejecutar el proceso de configuración sin errores.
* Deshabilitar la verificación de firmas criptográficas para los módulos durante la compilación.
* Modificar la variable `EXTRAVERSION` del `Makefile` principal para estampar el nombre y número de carnet en el kernel.
* Automatizar parte del proceso de verificación mediante la creación de un script en Bash (Opcional).

## Aspectos Técnicos

### Entorno de Desarrollo
* **Sistema Operativo Base:** Linux Mint (Distribución basada en Debian).
* **Versión del Kernel Objetivo:** `linux-6.12.69`.
* **Herramientas de Construcción:** GCC (compilador), make (gestor de construcción), GDB (depurador).
* **Paquetes de Desarrollo:** `build-essential`, `libncurses-dev`, `flex`, `bison`, `libssl-dev`, `libelf-dev`.

## Desarrollo de la Práctica

### Fase 1: Preparación del Entorno

Primero, instalaremos los compiladores y librerías necesarios.

1. Abre tu terminal y ejecuta el siguiente comando para instalar todo de una vez:
```bash
sudo apt update
sudo apt install gcc make gdb build-essential libncurses-dev flex bison libssl-dev libelf-dev bc dwarves -y

```
![alt text](/Practica3/Manual/images/image-1.png)

2. Crear un script en Bash para verificar que todas las herramientas están instaladas correctamente.
Crea un archivo llamado `verificar_entorno.sh`:

```bash
nano verificar_entorno.sh

```

Pega este código dentro:
```bash
#!/bin/bash
echo "=== Verificación de Entorno de Compilación ==="
echo "[1] Versión de GCC:"
gcc --version | head -n 1
echo "[2] Versión de Make:"
make --version | head -n 1
echo "[3] Versión de GDB:"
gdb --version | head -n 1
echo "============================================="
echo "Si ves las versiones arriba, tu entorno está listo."

```


Guárdalo, dale permisos de ejecución y córrelo:
```bash
chmod +x verificar_entorno.sh
./verificar_entorno.sh

```

![alt text](/Practica3/Manual/images/image-2.png)

---

### Fase 2: Descarga del Kernel 6.12.69

Descargaremos la versión específica que indicaste.

1. Descarga el código fuente usando `wget`:


```bash
wget https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.12.69.tar.xz

```


2. Descomprime el archivo (esto tomará un par de minutos):
```bash
tar -xvf linux-6.12.69.tar.xz

```


3. Ingresa a la carpeta del código fuente:
```bash
cd linux-6.12.69

```


---

### Fase 3: Modificación y Configuración

Aquí es donde modificamos el kernel.

1. 
Modificar el Makefile:
Abre el archivo `Makefile` principal:


```bash
nano Makefile

```


En las primeras líneas, verás variables como `VERSION`, `PATCHLEVEL`, `SUBLEVEL` y `EXTRAVERSION`. Modifica `EXTRAVERSION` para que tenga tu nombre y carnet (sin espacios):
```makefile
VERSION = 6
PATCHLEVEL = 12
SUBLEVEL = 69
EXTRAVERSION = -DanielGalvez-202203361

```
Guarda y sal del editor (`Ctrl+O`, `Enter`, `Ctrl+X`). 

![alt text](/Practica3/Manual/images/image-3.png)


2. Configuración del Kernel:
Para no compilar miles de drivers que tu máquina virtual no necesita, copiaremos la configuración actual y usaremos `localmodconfig`:


```bash
cp /boot/config-$(uname -r) .config
make localmodconfig

```

*(Si te hace preguntas durante `localmodconfig`, simplemente mantén presionada la tecla **Enter** para aceptar las opciones por defecto).*


3. Deshabilitar verificación de firmas:
El kernel moderno requiere firmas criptográficas que no tenemos. Desactívalas con estos comandos (ejecútalos uno por uno):

```bash
scripts/config --disable SYSTEM_TRUSTED_KEYS
scripts/config --disable SYSTEM_REVOCATION_KEYS
scripts/config --disable DEBUG_INFO_BTF

```

---

### Fase 4: Compilación 

Esta es la parte crítica.

Usaremos el comando `time` al compilar. Esto medirá exactamente cuánto tardó el proceso usando todos tus núcleos (`-j$(nproc)`) ya que compilar con un solo núcleo (`-j1`) tomaría teóricamente 2 o 3 veces más tiempo en comparación con el uso multiproceso.

1. Inicia la compilación del kernel (Asegúrate de tener al menos 20GB libres en tu disco virtual):
```bash
time make -j$(nproc)

```

![alt text](/Practica3/Manual/images/image-4.png)



---

### Fase 5: Instalación y Verificación

Una vez compilado, hay que instalar los módulos y el núcleo en el sistema.

1. Instala los módulos:
```bash
sudo make modules_install

```


2. Instala el kernel compilado:
```bash
sudo make install

```

*(Este comando automáticamente copiará los archivos a `/boot` y actualizará el GRUB).*


3. Reinicia tu máquina virtual:

```bash
sudo reboot

```

4. Cuando el sistema vuelva a iniciar, abre la terminal y verifica tu obra maestra:

```bash
uname -r

```


Debería imprimir: `6.12.69-Daniel-202203361`.

![alt text](/Practica3/Manual/images/image-5.png)

