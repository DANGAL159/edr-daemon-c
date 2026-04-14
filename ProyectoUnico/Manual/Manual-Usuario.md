# Manual de Usuario: Sistema EDR (Endpoint Detection and Response)

## 1. Introducción
Bienvenido al Sistema EDR de Monitoreo a nivel Kernel. Esta plataforma ha sido diseñada para auditar, detectar y mitigar amenazas cibernéticas en entornos Linux en tiempo real. Como operador, usted interactuará con un Dashboard centralizado que traduce la telemetría compleja del núcleo del sistema (Ring-0) en alertas procesables y controles de contención.



## 2. Puesta en Marcha (Arranque del Sistema)
Para que el Dashboard muestre datos, los motores del EDR deben estar activos en el servidor anfitrión (Debian/Ubuntu).

1. Abra una terminal en su servidor y navegue al directorio del proyecto:
   ```bash
   cd ~/EDR_Project
   ```
2. Inicie el Motor de Monitoreo (Daemon) en segundo plano:
   ```bash
   ./edr_daemon &
   ```
3. Inicie el Servidor de Comunicaciones (API REST) con privilegios de administrador:
   ```bash
   sudo ./edr_backend
   ```
   *(El servidor HTTP quedará escuchando en el puerto 5000).*

![Backend y Daemon corriendo](/ProyectoUnico/Manual/images/corriendo-backend-daemon.png)



## 3. Acceso a la Plataforma Web
Abra el archivo `index.html` en cualquier navegador web moderno (se recomienda Google Chrome o Firefox).

### 3.1. Autenticación (PAM)
El sistema está protegido por la autenticación nativa de Linux. 
* **USER_ID**: Su nombre de usuario de Linux.
* **PASSKEY**: Su contraseña del sistema operativo.

### 3.2. Roles y Permisos
Dependiendo de su grupo en el sistema operativo, la interfaz se adaptará:
* **Administradores (`admin_user`)**: Tienen control total. Pueden aislar archivos, liberar la cuarentena, pausar el escáner y consultar procesos específicos.

![Vista de Administrador](/ProyectoUnico/Manual/images/vista-admin.png)

* **Usuarios Comunes (`common_user`)**: Tienen acceso de solo lectura. Pueden ver las métricas y alertas, pero los botones de contención estarán bloqueados o invisibles.

![Vista de Usuario Común](/ProyectoUnico/Manual/images/vista-user.png)



## 4. Guía de Interfaz (Panel de Control Cyber-Defense)

### 4.1. Telemetría y Salud del Sistema
En la parte superior izquierda, encontrará tres paneles vitales:
* **Memoria Física**: Gráfica en tiempo real del uso de la RAM y la entrada en memoria SWAP (disco).
* **Paginación Virtual**: Muestra las páginas de memoria activas e inactivas.
* **Kernel Page Faults**: Un monitor crítico. 
  * Los **Fallos Menores (Verde)** son normales. 
  * Un pico en los **Fallos Mayores (Rojo)** indica que el sistema se está quedando sin RAM y está utilizando el disco duro intensivamente, posible síntoma de un ataque de degradación.

### 4.2. Monitor de Archivos (VFS Scan)
En la parte inferior, la tabla muestra los archivos depositados en el área de monitoreo.
* **[OK_LOW]**: Archivos limpios y seguros.
* **[MOD_MEDIUM]**: Archivos que han sido modificados (alteración de Hash).
* **[THREAT_HIGH]**: Archivo malicioso detectado en la lista negra.
* **Aislamiento Manual**: Como administrador, presione el botón `[AISLAR]` junto a un archivo sospechoso. Confirme la acción en el modal de seguridad para que el Kernel bloquee el acceso al archivo instantáneamente.

![Panel de contención y aislamiento](/ProyectoUnico/Manual/images/contencion.png)

### 4.3. Cárcel del Kernel y Alertas
En la columna derecha:
* **Celdas de Cuarentena**: Muestra los archivos actualmente bloqueados por el Kernel. Para restaurar el acceso a un archivo, presione `[LIBERAR]` y apruebe la autorización de seguridad.

![Modal de liberación de cuarentena](/ProyectoUnico/Manual/images/liberacion.png)

* **Security Logs**: Historial en tiempo real de los eventos capturados por el EDR.

### 4.4. Controles Avanzados (Solo Admin)
En la barra superior:
* **SYS_SCAN_ENGINE**: Permite apagar `[OFFLINE]` o encender `[ONLINE]` el escáner de archivos en caso de mantenimiento.
* **PID_SCAN**: Ingrese el ID de un proceso (ej. 1) y presione `[EJECUTAR]`. Se abrirá una tarjeta con información detallada extraída directamente del Kernel (RAM asignada, Estado, Tiempo de CPU).

![Vista de análisis por PID](/ProyectoUnico/Manual/images/vista-pid.png)



## 5. Simulador de Amenazas (Auditoría)
Para comprobar el funcionamiento de las alarmas (Kernel Panics), el sistema incluye un simulador de estrés integrado.

1. Abra una nueva terminal en su servidor y ejecute:
   ```bash
   ./test_estres.sh
   ```
2. **Caso 1 (Manipulación de Archivos)**: Permite inyectar virus de prueba desde la "biblioteca" al área de monitoreo para ver cómo el Dashboard los detecta y aísla.
3. **Caso 2 (Degradación Severa)**: Simula un malware que devora la RAM y genera Fallos de Página masivos. La consola web lanzará una alerta roja cuando se supere el 50% de uso.
4. **Caso 3 (Anomalía Persistente)**: Simula un proceso que consume el 20% de la RAM de forma constante durante más de 6 segundos.

![Alertas durante Casos 2 y 3](/ProyectoUnico/Manual/images/caso2-3.png)

* *Nota: Presione "ENTER" en la consola para detener cualquier ataque en progreso.*



## 6. Mantenimiento y Reinicio
Si desea limpiar la plataforma para una nueva demostración:
1. Cierre el Dashboard.
2. En la terminal de su servidor, ejecute el script de purga:
   ```bash
   ./reset_edr.sh
   ```
3. Este script detendrá los motores, liberará la RAM del Kernel de los archivos en cuarentena, vaciará la memoria SWAP y eliminará los historiales de forma segura.
