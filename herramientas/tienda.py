#!/usr/bin/env python3
"""Capturas, GIF e iconos de la tienda a partir de vistas/promo_en/
(correr antes: herramientas/promo.sh en)."""
from PIL import Image, ImageDraw
import os, shutil

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
ESC = os.path.join(RAIZ, 'vistas', 'promo_en')
OUT = os.path.join(RAIZ, 'tienda')
CAP = os.path.join(OUT, 'capturas')
os.makedirs(CAP, exist_ok=True)

# capturas fijas, con horas distintas (escenas de herramientas/escenas_tienda.sh);
# el nombre empieza por la plataforma, como pide la tienda
for f in os.listdir(CAP):
    if f.endswith('.png'):
        os.remove(os.path.join(CAP, f))
ESC2 = os.path.join(RAIZ, 'vistas', 'tienda2')
for n, (esc, nombre) in enumerate([('1', 'clasica'), ('2', 'llenado'), ('3', 'renglones'),
                                   ('5', 'minutos-grandes'), ('6', 'colores')], 1):
    shutil.copy(os.path.join(ESC2, esc + '.png'), os.path.join(CAP, f'emery_{n}_{nombre}.png'))

# GIF a tamaño real, sin leyendas
orden = [('01', 900), ('03', 700), ('05', 900), ('06', 1400), ('08', 1400), ('09', 1200),
         ('10', 1500), ('11', 1300), ('12', 1500), ('13', 1400), ('14', 800), ('15', 800),
         ('16', 800), ('17', 900), ('18', 1300)]
cuadros = [Image.open(os.path.join(ESC, e + '.png')).convert('RGB') for e, _ in orden]
pal = [c.quantize(colors=64, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE) for c in cuadros]
pal[0].save(os.path.join(CAP, 'emery_animado.gif'), save_all=True, append_images=pal[1:],
            duration=[ms for _, ms in orden], loop=0, optimize=True)

# iconos en color: la carátula completa (10:08 con llenado) dentro de un bisel
# oscuro; la escena «icono» sale de promo.sh
base = Image.open(os.path.join(ESC, 'icono.png')).convert('RGB')
for lado in (80, 144):
    ic = Image.new('RGBA', (lado, lado), (0, 0, 0, 0))
    d = ImageDraw.Draw(ic)
    d.rounded_rectangle((0, 0, lado - 1, lado - 1), radius=lado // 5, fill=(28, 28, 32, 255))
    alto = round(lado * 0.84)
    ancho = round(alto * base.width / base.height)
    pant = base.resize((ancho, alto), Image.LANCZOS)
    ic.paste(pant, ((lado - ancho) // 2, (lado - alto) // 2))
    ic.save(os.path.join(OUT, f'icono-{lado}.png'))
print('listo')
