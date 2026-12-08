#!/bin/bash
# Escenas de la tienda y del banner, en inglés, en vistas/tienda2/.
set -uo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
mkdir -p vistas/tienda2
N="0x000000 0xFFFFFF 0xFFFFFF 0x55AAFF"; L="s_aj.idioma = 2; s_notif = 0; s_bat_tel = 80;"
v() { SALIDA="tienda2/$1" DEMO_COLORES="$2" DEMO_CODIGO="$3" DEMO_RENGLONES="$4" DEMO_DIA=2 \
        herramientas/vista.sh "${@:5}" >/dev/null || echo "falló $1"; echo "$1"; }
v 1 "$N" "$L" "0,0,0,0" 10 8 0 0 off 0 0                              # clásica
v 2 "$N" "$L" "0,0,0,0" 4 42 0 0 off 1 0                              # llenado por pasos
v 3 "$N" "$L" "5,1,2,0" 7 30 0 0 off 0 0                              # renglones
v 5 "0x000000 0xFFAA00 0xFFFFFF 0x55AAFF" "$L" "0,0,0,0" 1 15 0 0 off 0 0   # minutos grandes
v 6 "0x000055 0x55FFFF 0xFFFFFF 0x55AAFF" "$L" "0,0,0,0" 6 20 0 0 off 0 0   # colores
