#!/usr/bin/env python3
"""Arma vistas/cifra_promo.gif (o cifra_promo_en.gif con «en») con las escenas de
herramientas/promo.sh."""
from PIL import Image, ImageDraw, ImageFont
import os
import sys

EN = len(sys.argv) > 1 and sys.argv[1] == 'en'

AQUI = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vistas')
F = '/usr/share/fonts/ibm-plex-sans-fonts/IBMPlexSans-'
titulo = ImageFont.truetype(F + 'Bold.otf', 34)
texto = ImageFont.truetype(F + 'SemiBold.otf', 24)
chico = ImageFont.truetype(F + 'Regular.otf', 17)

W, H = 520, 640
FONDO, BISEL, CLARO, TENUE = (18, 18, 20), (44, 44, 48), (240, 240, 240), (150, 150, 155)
ESC = 2

# (escena, leyenda, ms)
GUION = [
    ('01', 'La hora, en bloque gigante', 900),
    ('02', 'La hora, en bloque gigante', 650),
    ('03', 'La hora, en bloque gigante', 650),
    ('04', 'La hora, en bloque gigante', 650),
    ('05', 'La hora, en bloque gigante', 900),
    ('06', 'Fecha y clima, en español', 1600),
    ('07', 'Actual, máxima y mínima', 1600),
    ('08', 'El número se llena con tus pasos', 1700),
    ('09', '…o con la batería', 1500),
    ('10', 'Hasta cuatro renglones a tu gusto', 1900),
    ('11', 'Tus notificaciones pendientes', 1700),
    ('12', 'Avisos de lluvia y de batería', 1900),
    ('13', 'Se acomoda a la timeline', 1700),
    ('14', 'Tus colores', 800),
    ('15', 'Tus colores', 800),
    ('16', 'Tus colores', 800),
    ('17', 'Tus colores', 1000),
    ('18', 'Sin teléfono, los minutos se atenúan', 1700),
    ('01', None, 2600),
]
INGLES = {
    'La hora, en bloque gigante': 'The hour, as one giant block',
    'Fecha y clima, en español': 'Date and weather at a glance',
    'Actual, máxima y mínima': 'Current, high and low',
    'El número se llena con tus pasos': 'The number fills with your steps',
    '…o con la batería': '…or with your battery',
    'Hasta cuatro renglones a tu gusto': 'Up to four lines, your pick',
    'Tus notificaciones pendientes': 'Your pending notifications',
    'Avisos de lluvia y de batería': 'Rain and battery alerts',
    'Se acomoda a la timeline': 'Makes room for the timeline',
    'Tus colores': 'Your colors',
    'Sin teléfono, los minutos se atenúan': 'Phone gone? The minutes dim',
}
if EN:
    GUION = [(e, INGLES[l] if l else None, ms) for e, l, ms in GUION]
PIE = (('Watchface for Pebble Time 2', 'Fully configurable · weather, health and alerts') if EN
       else ('Carátula para Pebble Time 2', 'Todo configurable · fecha y clima en español'))


def lamina(escena, leyenda):
    img = Image.new('RGB', (W, H), FONDO)
    d = ImageDraw.Draw(img)
    d.text((W // 2, 34), 'CIFRA', font=titulo, fill=CLARO, anchor='mm')
    reloj = Image.open(os.path.join(AQUI, 'promo_en' if EN else 'promo', escena + '.png')).convert('RGB')
    reloj = reloj.resize((reloj.width * ESC, reloj.height * ESC), Image.NEAREST)
    x, y = (W - reloj.width) // 2, 72
    d.rounded_rectangle((x - 18, y - 18, x + reloj.width + 18, y + reloj.height + 18),
                        radius=34, fill=BISEL)
    img.paste(reloj, (x, y))
    pie = y + reloj.height + 18
    if leyenda:
        d.text((W // 2, pie + 42), leyenda, font=texto, fill=CLARO, anchor='mm')
    else:
        d.text((W // 2, pie + 34), PIE[0], font=texto, fill=CLARO, anchor='mm')
        d.text((W // 2, pie + 66), PIE[1], font=chico,
               fill=TENUE, anchor='mm')
    return img


cuadros, tiempos = [], []
previa = None
for escena, leyenda, ms in GUION:
    actual = lamina(escena, leyenda)
    # fundido corto, salvo entre horas o colores seguidos (corte seco)
    if previa is not None and not (leyenda and leyenda == previa[1]):
        for a in (0.33, 0.66):
            cuadros.append(Image.blend(previa[0], actual, a))
            tiempos.append(60)
    cuadros.append(actual)
    tiempos.append(ms)
    previa = (actual, leyenda)

pal = [c.quantize(colors=128, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
       for c in cuadros]
salida = os.path.join(AQUI, 'cifra_promo_en.gif' if EN else 'cifra_promo.gif')
pal[0].save(salida, save_all=True, append_images=pal[1:], duration=tiempos, loop=0,
            optimize=True, disposal=1)
print(salida, len(cuadros), 'cuadros', sum(tiempos) / 1000, 's',
      os.path.getsize(salida) // 1024, 'KB')
