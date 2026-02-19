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
