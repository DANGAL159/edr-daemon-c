#!/bin/bash

# ==============================================================================
# Script de Limpieza Total (Hard Reset) - EDR Kernel Project
# ==============================================================================

# 1. CONFIGURACIÓN DE ESTILO Y MARCADORES
CYAN='\033[1;36m'
YELLOW='\033[1;33m'
GREEN='\033[1;32m'
RESET='\033[0m'

STEP="${YELLOW}[STEP]${RESET}"
OK="${GREEN}[OK]${RESET}"
INFO="${CYAN}[INFO]${RESET}"

# 2. ENCABEZADO
echo -e "${CYAN}========================================================${RESET}"
echo -e "${CYAN}  PROTOCOLO DE LIMPIEZA TOTAL (RESET EDR)              ${RESET}"
echo -e "${CYAN}========================================================${RESET}"

# 3. EJECUCIÓN SECUENCIAL
echo -e "\n${STEP} 1/5: Deteniendo procesos en ejecución..."
sudo killall edr_daemon edr_backend devorador 2>/dev/null
echo -e "   ${OK} Procesos detenidos."
sleep 1

echo -e "${STEP} 2/5: Liberando referencias en memoria del Kernel..."
if [ -f "./output_data/quarantine.json" ] && [ -f "./manage_quarantine" ]; then
    grep '"ruta"' ./output_data/quarantine.json | awk -F'"' '{print $4}' | while read -r filepath; do
        if [ -n "$filepath" ]; then
            echo -e "   ${INFO} Liberando: $filepath"
            ./manage_quarantine "$filepath" > /dev/null 2>&1
        fi
    done
else
    echo -e "   ${INFO} No hay archivo de cuarentena o herramienta no encontrada. Omitiendo."
fi
echo -e "   ${OK} Referencias de Kernel liberadas."

echo -e "${STEP} 3/5: Eliminando historiales, logs y archivos escaneados..."
rm -f ./output_data/*
rm -f ./monitor_dir/*
echo -e "   ${OK} Directorios output_data/ y monitor_dir/ vaciados."

echo -e "${STEP} 4/5: Purgando memoria SWAP (requiere sudo)..."
sudo swapoff -a
sudo swapon -a
echo -e "   ${OK} SWAP reactivada y vaciada."

echo -e "${STEP} 5/5: Liberando cachés del sistema operativo..."
sudo sync; echo 3 | sudo tee /proc/sys/vm/drop_caches > /dev/null
echo -e "   ${OK} PageCache, dEntries e Inodes purgados."

# 4. PIE DE SCRIPT
echo -e "\n${CYAN}========================================================${RESET}"
echo -e "${GREEN}  LIMPIEZA COMPLETADA. SISTEMA LISTO PARA NUEVA PRUEBA.${RESET}"
echo -e "${CYAN}========================================================${RESET}"
