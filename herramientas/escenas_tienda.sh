#!/bin/bash
# Escenas de la tienda (capturas y GIF), en inglés, en vistas/tienda2/.
set -uo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
mkdir -p vistas/tienda2
N="0x000000 0xFFFFFF 0xFFFFFF 0xFFAA00"; L="s_aj.idioma = 2; s_notif = 0; s_bat_tel = 80; s_bateria = 80;"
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

# GIF: todas las horas con fecha y clima, y luego las 10:25 sumando ajustes
mkdir -p vistas/gif_tienda
g() { SALIDA="gif_tienda/$1" DEMO_COLORES="$N" DEMO_CODIGO="$L s_pasos = 4500;" DEMO_RENGLONES="$2" DEMO_DIA=2 \
        herramientas/vista.sh "${@:3}" >/dev/null || echo "falló gif $1"; echo "gif $1"; }
n=0
for hm in "1 15" "2 53" "3 27" "4 42" "5 8" "6 20" "7 30" "8 15" "9 42" "10 25" "11 15" "12 7"; do
  n=$((n + 1)); g "$(printf 'a%02d' $n)" "0,0,0,0" $hm 0 0 off 0 0
done
SALIDA=gif_tienda/b0 DEMO_COLORES="$N" DEMO_CODIGO="$L s_aj.fecha = false;" DEMO_RENGLONES="0,0,0,0" \
  herramientas/vista.sh 10 25 0 3 off 0 0 >/dev/null || echo "falló gif b0"   # solo la hora
g b1 "0,0,0,0" 10 25 0 0 off 1 0      # + llenado
g b2 "6,0,0,0" 10 25 0 0 off 1 0      # + máxima y mínima
g b3 "6,5,0,0" 10 25 0 0 off 1 0      # + humedad
g b4 "6,5,1,0" 10 25 0 0 off 1 0      # + pasos
g b5 "6,5,1,2" 10 25 0 0 off 1 0      # + frecuencia cardiaca
g b6 "6,5,1,2" 10 25 0 0 off 1 1      # + aviso de lluvia
