#!/bin/bash

# ==============================================================================
# Script Interactivo de Pruebas - EDR Kernel Project (V5 Navegable)
# ==============================================================================

# 1. CONFIGURACIÓN DE ESTILO Y COLORES
BLUE='\033[1;34m'
CYAN='\033[1;36m'
GREEN='\033[1;32m'
RED='\033[1;31m'
YELLOW='\033[1;33m'
WHITE='\033[1;37m'
RESET='\033[0m'

# 2. MANEJO SEGURO DE INTERRUPCIONES
trap 'echo -e "\n[INTERRUPCIÓN] Ctrl+C detectado. Deteniendo procesos y saliendo..."; killall devorador 2>/dev/null; exit 1' SIGINT

# 3. COMPILACIÓN DE LA HERRAMIENTA DE ESTRÉS
if [ ! -f ./devorador ]; then
    echo -e "${CYAN}[INFO] Compilando herramienta de estrés de memoria...${RESET}"
    cat << 'EOF' > devorador.c
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    long mb = 1000; if(argc > 1) mb = atoi(argv[1]);
    printf("[INFO] Asignando %ld MB de memoria...\n", mb);
    long bytes = mb * 1024 * 1024;
    char *ptr = malloc(bytes);
    if(!ptr) { printf("[ERR] Error de asignación (OOM)\n"); return 1; }

    for(long i = 0; i < bytes; i += 4096) { ptr[i] = 1; }

    printf("[OK] RAM retenida. Generando Page Faults masivos...\n");
    while(1) {
        // ATAQUE EN RÁFAGA: Toca 20,000 páginas lo más rápido posible
        for(int j = 0; j < 20000; j++) {
            long random_page = (rand() % (bytes / 4096)) * 4096;
            ptr[random_page] = 2;
        }
        // PAUSA MÍNIMA: 1 milisegundo para que el Daemon EDR y la CPU no se congelen
        usleep(1000);
    }
    return 0;
}
EOF
    if ! gcc devorador.c -o devorador 2>/dev/null; then
        echo -e "${RED}[ERR] Fallo al compilar devorador.c. Verifique gcc instalado.${RESET}"
        exit 1
    fi
fi

# 4. FUNCIONES AUXILIARES DE INTERFAZ
print_separator() {
    echo -e "${BLUE}--------------------------------------------------------${RESET}"
}

print_header() {
    clear
    echo -e "${BLUE}========================================================${RESET}"
    echo -e "${CYAN}       SIMULADOR DE ATAQUES EDR - MENÚ PRINCIPAL       ${RESET}"
    echo -e "${BLUE}========================================================${RESET}"
}

wait_enter() {
    read -rp "Presione Enter para continuar... "
}

# 5. BUCLE DEL MENÚ PRINCIPAL
while true; do
    print_header
    echo -e "  ${GREEN}[1]${RESET} Probar Caso 1: Escaneo (Crear/Modificar/Inyectar)"
    echo -e "  ${RED}[2]${RESET} Probar Caso 2: Degradación Severa (RAM > 50% + Fallos)"
    echo -e "  ${YELLOW}[3]${RESET} Probar Caso 3: Anomalía Persistente (Consumo constante)"
    print_separator
    echo -e "  ${BLUE}[D]${RESET} Limpiar procesos huérfanos manualmente"
    echo -e "  ${WHITE}[S]${RESET} Salir de la herramienta"
    echo -e "${BLUE}========================================================${RESET}"

    read -rp "Seleccione una opción: " opt
    echo

    case $opt in
        1)
            while true; do
                clear
                echo -e "${CYAN}--- CASO 1: MANIPULACIÓN DE ARCHIVOS ---${RESET}"
                echo "  [A] Crear archivo limpio (Alerta LOW)"
                echo "  [B] Modificar archivo en monitor_dir"
                echo "  [C] Inyectar archivo desde biblioteca/"
                echo "  [R] Regresar al menú principal"
                print_separator
                read -rp "Seleccione acción: " subopt
                echo

                case $subopt in
                    A|a)
                        fname="archivo_limpio_$(date +%S).txt"
                        echo "Prueba" > "monitor_dir/$fname"
                        echo -e "${GREEN}[OK] Archivo creado:${RESET} monitor_dir/$fname"
                        wait_enter
                        ;;
                    B|b)
                        archivos_disponibles=()
                        for arch in monitor_dir/*; do
                            [ -e "$arch" ] || continue
                            if grep -q "\"./$arch\"" ./output_data/quarantine.json 2>/dev/null; then continue; fi
                            archivos_disponibles+=("$arch")
                        done

                        if [ ${#archivos_disponibles[@]} -eq 0 ]; then
                            echo -e "${RED}[ERR] No hay archivos disponibles o todos están en cuarentena.${RESET}"
                            wait_enter
                        else
                            echo -e "${YELLOW}Archivos disponibles (Acceso Permitido):${RESET}"
                            for i in "${!archivos_disponibles[@]}"; do
                                echo "  $((i+1))) ${archivos_disponibles[$i]}"
                            done
                            echo "  0) Cancelar"
                            read -rp "Seleccione número: " num
                            if [[ $num =~ ^[0-9]+$ ]] && [ "$num" -gt 0 ] && [ "$num" -le "${#archivos_disponibles[@]}" ]; then
                                idx=$((num-1))
                                echo " " >> "${archivos_disponibles[$idx]}"
                                echo -e "${GREEN}[OK] Modificado:${RESET} ${archivos_disponibles[$idx]}"
                            else
                                echo -e "${YELLOW}[AVISO] Operación cancelada o entrada inválida.${RESET}"
                            fi
                            wait_enter
                        fi
                        ;;
                    C|c)
                        echo -e "${YELLOW}Seleccione severidad:${RESET}"
                        echo "  [1] HIGH"
                        echo "  [2] MEDIUM"
                        echo "  [3] LOW"
                        echo "  [0] Cancelar"
                        read -rp "Opción: " sev_num
                        echo

                        case $sev_num in
                            1) sev="HIGH" ;;
                            2) sev="MEDIUM" ;;
                            3) sev="LOW" ;;
                            0) echo -e "${YELLOW}[AVISO] Cancelado.${RESET}"; wait_enter; continue ;;
                            *) echo -e "${RED}[ERR] Opción inválida.${RESET}"; wait_enter; continue ;;
                        esac

                        vfiles=()
                        for f in "biblioteca/$sev"/*; do
                            [ -e "$f" ] && vfiles+=("$f")
                        done

                        if [ ${#vfiles[@]} -eq 0 ]; then
                            echo -e "${RED}[ERR] No hay archivos en biblioteca/$sev/${RESET}"
                            wait_enter
                            continue
                        fi

                        echo -e "${YELLOW}Archivos en biblioteca/$sev/:${RESET}"
                        for i in "${!vfiles[@]}"; do
                            echo "  $((i+1))) ${vfiles[$i]}"
                        done
                        echo "  0) Cancelar"
                        read -rp "Seleccione número: " file_num
                        if [[ $file_num =~ ^[0-9]+$ ]] && [ "$file_num" -gt 0 ] && [ "$file_num" -le "${#vfiles[@]}" ]; then
                            idx=$((file_num-1))
                            cp "${vfiles[$idx]}" monitor_dir/
                            echo -e "${RED}[ALERTA] Archivo inyectado:${RESET} ${vfiles[$idx]}"
                        else
                            echo -e "${YELLOW}[AVISO] Operación cancelada o entrada inválida.${RESET}"
                        fi
                        wait_enter
                        ;;
                    R|r) break ;;
                    *) echo -e "${RED}[ERR] Opción no válida.${RESET}"; wait_enter ;;
                esac
            done
            ;;
        2|3)
            case $opt in
                2) label="DEGRADACIÓN SEVERA (> 50% RAM)" ;;
                3) label="ANOMALÍA PERSISTENTE (20% por 3 ciclos)" ;;
            esac
            clear
            echo -e "${RED}--- CASO $opt: $label ---${RESET}"
            read -rp "¿Cuántos MB deseas consumir(se recomienda 4000-6000 mb)? (o 'R' para regresar): " mb
            echo

            if [[ "${mb,,}" == "r" ]]; then
                echo -e "${YELLOW}[AVISO] Regresando al menú principal...${RESET}"
                sleep 1
                continue
            elif [[ $mb =~ ^[0-9]+$ ]]; then
                echo -e "${GREEN}[>] Lanzando proceso devorador...${RESET}"
                ./devorador "$mb" &
                read -rp "[!] Presione Enter en cuanto vea la alerta en dmesg para detenerlo: " dummy
                killall devorador 2>/dev/null
                echo -e "${GREEN}[OK] Proceso detenido. RAM recuperada.${RESET}"
                wait_enter
            else
                echo -e "${RED}[ERR] Valor inválido. Debe ser un número entero.${RESET}"
                sleep 1
            fi
            ;;
        D|d)
            killall devorador 2>/dev/null
            echo -e "${GREEN}[OK] Limpieza forzada ejecutada.${RESET}"
            wait_enter
            ;;
        S|s)
            killall devorador 2>/dev/null
            echo -e "${WHITE}Saliendo. ¡Éxitos en tu día!${RESET}"
            exit 0
            ;;
        *)
            echo -e "${RED}[ERR] Opción no válida.${RESET}"
            sleep 1
            ;;
    esac
done
