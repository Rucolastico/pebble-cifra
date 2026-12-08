#!/usr/bin/env python3
"""Banner de la tienda (720×320) con escenas de vistas/tienda2/."""
from PIL import Image, ImageDraw, ImageFont
import os

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
ESC = os.path.join(RAIZ, 'vistas', 'tienda2')
F = '/usr/share/fonts/ibm-plex-sans-fonts/IBMPlexSans-'
W, H = 720, 320
FONDO, BISEL, CLARO, TENUE = (16, 16, 18), (46, 46, 50), (242, 242, 242), (150, 150, 156)

img = Image.new('RGB', (W, H), FONDO)
d = ImageDraw.Draw(img)


def reloj(nombre, x, y, escala=1.0):
    p = Image.open(os.path.join(ESC, nombre + '.png')).convert('RGB')
    p = p.resize((round(p.width * escala), round(p.height * escala)), Image.NEAREST)
    m = round(12 * escala)
    d.rounded_rectangle((x - m, y - m, x + p.width + m, y + p.height + m), radius=round(26 * escala), fill=BISEL)
    img.paste(p, (x, y))


# dos relojes lado a lado a la derecha
reloj('1', 318, 60, 0.88)
reloj('5', 520, 60, 0.88)

titulo = ImageFont.truetype(F + 'Bold.otf', 64)
sub = ImageFont.truetype(F + 'SemiBold.otf', 21)
chico = ImageFont.truetype(F + 'Regular.otf', 16)
d.text((34, 92), 'CIFRA', font=titulo, fill=CLARO)
d.text((36, 172), 'The hour, as one', font=sub, fill=CLARO)
d.text((36, 199), 'giant block', font=sub, fill=CLARO)
d.text((36, 244), 'Watchface for Pebble Time 2', font=chico, fill=TENUE)
img.save(os.path.join(RAIZ, 'tienda', 'banner.png'))
print('tienda/banner.png')
