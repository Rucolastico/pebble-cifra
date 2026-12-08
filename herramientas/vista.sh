#!/bin/bash
# Uso: herramientas/vista.sh HORA MIN [MODO 0|1] [VISTA 0-3] [quickview on|off] [RELLENO 0-4] [EXTRAS 0|1]
# Compila con hora y datos fijos y deja la captura en vistas/.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
C=src/c/main.c; P=emery
cp "$C" "$C.orig"
trap 'mv "$C.orig" "$C"' EXIT
sed -i "1i #define DEMO_HORA $1\n#define DEMO_MIN $2\n#define DEMO_MODO ${3:-0}\n#define DEMO_VISTA ${4:-0}" "$C"
# opcionales por entorno: DEMO_NOTIF=n, DEMO_RENGLONES="7,1,0,0"
# DEMO_COLORES="0x000000 0xFFFFFF 0xFFFFFF 0x55AAFF" (fondo, número, texto, llenado)
if [ -n "${DEMO_COLORES:-}" ]; then
  read -r cf cn ct cr <<<"$DEMO_COLORES"
  sed -i "1i #define DEMO_FONDO $cf\n#define DEMO_NUMERO $cn\n#define DEMO_TEXTO $ct\n#define DEMO_COLOR_RELLENO $cr" "$C"
fi
# DEMO_CODIGO="s_bat_tel = 80;" se ejecuta al final de los datos de demostración
[ -n "${DEMO_CODIGO:-}" ] && sed -i "1i #define DEMO_CODIGO $DEMO_CODIGO" "$C"
[ -n "${DEMO_DESCONECTADO:-}" ] && sed -i "1i #define DEMO_DESCONECTADO 1" "$C"
[ -n "${DEMO_DIA:-}" ] && sed -i "1i #define DEMO_DIA $DEMO_DIA" "$C"
[ -n "${DEMO_NOTIF:-}" ] && sed -i "1i #define DEMO_NOTIF $DEMO_NOTIF" "$C"
[ -n "${DEMO_RENGLONES:-}" ] && sed -i "1i #define DEMO_RENGLONES $DEMO_RENGLONES" "$C"
if [ -n "${6:-}" ]; then sed -i "1i #define DEMO_RELLENO $6\n#define DEMO_EXTRAS ${7:-0}" "$C"; fi
pebble clean >/dev/null 2>&1
pebble build >vistas/vista.log 2>&1 || { grep -E "error" vistas/vista.log; exit 1; }
pebble install --emulator "$P" >/dev/null 2>&1
pebble emu-set-timeline-quick-view --emulator "$P" "${5:-off}" >/dev/null 2>&1 || true
sleep 2
mkdir -p vistas
f="vistas/${SALIDA:-f2_n${DEMO_NOTIF:-x}_$1$2_m${3:-0}_v${4:-0}_${5:-off}_r${6:-x}_e${7:-x}}.png"
pebble screenshot --emulator "$P" --no-open "$f" >/dev/null 2>&1
echo "$f"
