#!/bin/bash
# Este script cumple el opcional de reportes automaticos

ARCHIVO_SALIDA="reporte_procesos.txt"

echo "======================================" > $ARCHIVO_SALIDA
echo "  REPORTE AUTOMATICO DE PROCESOS" >> $ARCHIVO_SALIDA
echo "  Fecha: $(date)" >> $ARCHIVO_SALIDA
echo "======================================" >> $ARCHIVO_SALIDA
echo "" >> $ARCHIVO_SALIDA

# Consultaremos el PID 1 (init), 2 (kthreadd) y nuestro propio shell ($$)
PIDS_A_CONSULTAR="1 2 $$"

echo "-> Consultando los siguientes PIDs: $PIDS_A_CONSULTAR"
./test_info_array $PIDS_A_CONSULTAR >> $ARCHIVO_SALIDA

echo "¡Reporte generado exitosamente en '$ARCHIVO_SALIDA'!"
cat $ARCHIVO_SALIDA