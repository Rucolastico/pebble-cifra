#!/usr/bin/env python3
"""Maquetas de opciones para la 1 (solo dibujo, no toca la carátula)."""
from PIL import Image, ImageDraw
import os

W, H, M, R, B = 200, 228, 2, 8, 40  # pantalla, margen, radio, grosor de trazo
BLANCO, NEGRO = (255, 255, 255), (0, 0, 0)
G = {'0': ['111', '101', '101', '101', '111'], '1': ['010', '110', '010', '010', '111'],
     '2': ['111', '001', '111', '100', '111'], '5': ['111', '100', '111', '001', '111'],
     '9': ['111', '101', '111', '001', '111'], 'D': ['110', '101', '101', '101', '110'],
     'O': ['111', '101', '101', '101', '111'], 'M': ['101', '111', '111', '101', '101'],
     ' ': ['0', '0', '0', '0', '0'], '^': ['11', '11', '00', '00', '00']}
NUBE = ['10100', '01011', '10111', '01111', '00000']


def filas(d, f, x, y, c):
    for i, fila in enumerate(f):
        for k, b in enumerate(fila):
            if b == '1':
                d.rectangle((x + k * c, y + i * c, x + (k + 1) * c - 1, y + (i + 1) * c - 1), fill=BLANCO)


def ancho(t, c, icono=False):
    return (6 * c if icono else 0) + sum((len(G[ch][0]) + 1) * c for ch in t) - c


def texto(d, t, cx, y, c, icono=False):
    x = cx - ancho(t, c, icono) // 2
    if icono:
        filas(d, NUBE, x, y, c)
        x += 6 * c
    for ch in t:
        filas(d, G[ch], x, y, c)
        x += (len(G[ch][0]) + 1) * c


def textos(d, cx, a, b):
    """Minutos y dos renglones repartidos parejo entre a y b."""
    hm, hr = 35, 15 * 2 + 3
    h = (b - a - hm - hr) // 3
    texto(d, '15', cx, a + h, 7)
    texto(d, 'DOM 29', cx, a + h + hm + h, 3)
    texto(d, '19^', cx, a + h + hm + h + 18, 3, icono=True)


def pantalla():
    im = Image.new('RGB', (W, H), NEGRO)
    return im, ImageDraw.Draw(im)


def bloque(d, x0, y0, x1, y1):
    d.rounded_rectangle((x0, y0, x1 - 1, y1 - 1), radius=R, fill=BLANCO)


def actual():
    im, d = pantalla()
    bloque(d, M, M, M + 48, H - M)
    texto(d, '15', M + 48 + 12 + 38, 58, 7)
    texto(d, 'DOM 29', 110, 140, 3)
    texto(d, '19^', 110, 158, 3, icono=True)
    return im


def opcion1():
    # bandera arriba, palo a la derecha y base a todo lo ancho
    im, d = pantalla()
    palo = W - M - B
    bloque(d, palo, M, W - M, H - M)                 # palo
    bloque(d, palo - 58, M, palo + B, M + B)         # bandera
    bloque(d, M, H - M - B, W - M, H - M)            # base
    textos(d, palo // 2, M + B, H - M - B)
    return im


def opcion2():
    # palo ancho al centro; minutos a la izquierda, renglones a la derecha
    im, d = pantalla()
    x0, x1 = 76, 124
    bloque(d, x0, M, x1, H - M)
    texto(d, '15', x0 // 2, (H - 35) // 2 - 30, 7)
    cx = (x1 + W) // 2
    texto(d, 'DOM 29', cx, (H - 33) // 2 + 30, 3)
    texto(d, '19^', cx, (H - 33) // 2 + 48, 3, icono=True)
    return im


def opcion3():
    # el palo de 40 px y el texto flotando en el hueco de la derecha
    im, d = pantalla()
    bloque(d, M, M, M + B, H - M)
    textos(d, (M + B + W) // 2, 0, H)
    return im


if __name__ == '__main__':
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vistas', 'uno')
    os.makedirs(out, exist_ok=True)
    ims = [actual(), opcion1(), opcion2(), opcion3()]
    hoja = Image.new('RGB', (4 * (W + 12) - 12, H), (90, 90, 90))
    for k, im in enumerate(ims):
        im.save(os.path.join(out, f'{k}.png'))
        hoja.paste(im, (k * (W + 12), 0))
    hoja.resize((hoja.width * 2, H * 2), Image.NEAREST).save(os.path.join(out, 'opciones.png'))


def minutos_grandes(c):
    """La 1 en su lugar (48 px) y los minutos con cuadritos de c px."""
    im, d = pantalla()
    bloque(d, M, M, M + 48, H - M)
    cx = (M + 48 + W) // 2
    hm, hr = 5 * c, 15 * 2 + 3
    h = (H - hm - hr) // 3
    texto(d, '15', cx, h, c)
    texto(d, 'DOM 29', cx, h + hm + h, 3)
    texto(d, '19^', cx, h + hm + h + 18, 3, icono=True)
    return im


def hoja_minutos():
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vistas', 'uno')
    ims = [actual()] + [minutos_grandes(c) for c in (10, 13, 16)]
    hoja = Image.new('RGB', (4 * (W + 12) - 12, H), (90, 90, 90))
    for k, im in enumerate(ims):
        hoja.paste(im, (k * (W + 12), 0))
    hoja.resize((hoja.width * 2, H * 2), Image.NEAREST).save(os.path.join(out, 'minutos_grandes.png'))
