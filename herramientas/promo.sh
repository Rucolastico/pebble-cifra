#!/bin/bash
# Genera las escenas del GIF promocional en vistas/promo/ (o vistas/promo_en/
# con días en inglés: herramientas/promo.sh en).
set -uo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
NEGRO="0x000000 0xFFFFFF 0xFFFFFF 0x55AAFF"
LIMPIO="s_bat_tel = 80; s_bateria = 80; s_notif = 0;"
DIR=promo; ID=0
[ "${1:-}" = en ] && DIR=promo_en && ID=2
mkdir -p "vistas/$DIR"
e() {  # nombre, colores, código, renglones, args de vista.sh…
  local n=$1 c=$2 cod=$3 r=$4; shift 4
  SALIDA="$DIR/$n" DEMO_COLORES="$c" DEMO_CODIGO="$cod s_aj.idioma = $ID;" DEMO_RENGLONES="$r" herramientas/vista.sh "$@" >/dev/null || echo "falló $n"
  echo "$n"
}
# la hora en bloque
e 01 "$NEGRO" "$LIMPIO" "0,0,0,0" 10 8 0 3 off 0 0
e 02 "$NEGRO" "$LIMPIO" "0,0,0,0" 1 15 0 3 off 0 0
e 03 "$NEGRO" "$LIMPIO" "0,0,0,0" 4 42 0 3 off 0 0
e 04 "$NEGRO" "$LIMPIO" "0,0,0,0" 7 30 0 3 off 0 0
e 05 "$NEGRO" "$LIMPIO" "0,0,0,0" 11 59 0 3 off 0 0
# fecha y clima
e 06 "$NEGRO" "$LIMPIO" "0,0,0,0" 9 41 0 0 off 0 0
e 07 "$NEGRO" "$LIMPIO" "0,0,0,0" 9 41 0 2 off 0 0
# llenado
e 08 "$NEGRO" "$LIMPIO" "0,0,0,0" 9 41 0 0 off 1 0
e 09 "$NEGRO" "$LIMPIO s_aj.color_relleno = GColorMalachite;" "0,0,0,0" 9 41 0 0 off 3 0
# renglones
e 10 "$NEGRO" "$LIMPIO" "5,1,2,3" 9 41 0 0 off 0 0
e 11 "$NEGRO" "s_bateria = 80; s_notif = 3; s_bat_tel = 80;" "7,1,0,0" 9 41 0 0 off 0 0
# avisos (lluvia y batería del teléfono)
e 12 "$NEGRO" "s_bateria = 80; s_notif = 0; s_bat_tel = 12;" "0,0,0,0" 9 41 0 0 off 0 1
# timeline
e 13 "$NEGRO" "s_bateria = 80; s_notif = 3; s_bat_tel = 80;" "7,1,0,0" 9 41 0 0 on 0 0
# colores
e 14 "0xFFFFFF 0x000000 0x000000 0x55AAFF" "$LIMPIO" "0,0,0,0" 6 20 0 0 off 0 0
e 15 "0x000055 0x55FFFF 0xFFFFFF 0x55AAFF" "$LIMPIO" "0,0,0,0" 6 20 0 0 off 0 0
e 16 "0x000000 0xFFAA00 0xFFFFFF 0x55AAFF" "$LIMPIO" "0,0,0,0" 6 20 0 0 off 0 0
e 17 "0x550000 0xFFAAAA 0xFFFFFF 0x55AAFF" "$LIMPIO s_aj.color_relleno = GColorRed;" "0,0,0,0" 6 20 0 0 off 3 0
# sin teléfono: minutos atenuados
DEMO_DESCONECTADO=1 e 18 "$NEGRO" "$LIMPIO" "0,0,0,0" 10 8 0 0 off 0 0
# icono de la tienda
e icono "$NEGRO" "$LIMPIO" "0,0,0,0" 10 8 0 0 off 1 0
