#!/bin/bash
echo "=== Verificación de Entorno de Compilación ==="
echo "[1] Versión de GCC:"
gcc --version | head -n 1
echo "[2] Versión de Make:"
make --version | head -n 1
echo "[3] Versión de Flex:"
flex --version | head -n 1
echo "[4] Versión de Bison:"
bison --version | head -n 1
echo "[5] Versión de GDB:"
gdb --version | head -n 1
echo "[6] Versión de Strace:"
strace -V 2>&1 | head -n 1
echo "[7] Bibliotecas de Desarrollo:"
dpkg -l | grep -E "libncurses-dev|libssl-dev|libelf-dev" | awk '{print $2, $3}'
echo "============================================="
echo "Si ves las versiones arriba, tu entorno está listo."