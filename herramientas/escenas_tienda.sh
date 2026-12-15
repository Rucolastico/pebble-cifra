#!/bin/bash
# Escenas de la tienda (capturas y GIF), en inglés, en vistas/tienda2/.
set -uo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
mkdir -p vistas/tienda2
N="0x000000 0xFFFFFF 0xFFFFFF 0x55AAFF"; L="s_aj.idioma = 2; s_notif = 0; s_bat_tel = 80; s_bateria = 80;"
v() { SALIDA="tienda2/$1" DEMO_COLORES="$N" DEMO_CODIGO="$L s_pasos = $2;" DEMO_RENGLONES="$3" DEMO_DIA=2 \
        herramientas/vista.sh "${@:4}" >/dev/null || echo "falló $1"; echo "$1"; }
v 1 4900 "0,0,0,0" 14 53 0 0 off 1 0     # llenado por pasos
v 2 2000 "0,0,0,0" 8 15 0 0 off 1 0
v 3 6900 "0,0,0,0" 9 42 0 0 off 1 0
v 4 6300 "0,0,0,0" 12 7 0 0 off 1 0
v 5 4500 "6,5,1,2" 14 53 0 0 off 1 1     # renglones y aviso de lluvia
v 6 4100 "5,0,0,0" 14 53 0 0 on 1 1      # aviso de la timeline
v 7 4500 "6,5,1,2" 10 25 0 0 off 1 1
v 8 5230 "0,0,0,0" 14 53 0 0 off 0 0     # clásica
