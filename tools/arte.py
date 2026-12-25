"""Icono y portada propios (dibujo original: una gema carmesi sobre montanias). Nada sale del juego. Uso: arte.py CARPETA_FUENTES"""
import sys, os, random
from PIL import Image, ImageDraw, ImageFont
F = sys.argv[1]; AQ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'recursos', 'sce_sys'); TIT = F + '/Pixelify Sans.ttf'
def cielo(w, h):
    im = Image.new('RGB', (w, h)); d = ImageDraw.Draw(im); C = [(28, 16, 48), (52, 22, 66), (92, 28, 78), (150, 38, 78), (214, 70, 80)]
    for i, c in enumerate(C): d.rectangle([0, h * i // 6, w, h], fill=c)
    random.seed(7)
    for _ in range(w * h // 400): x, y = random.randrange(w), random.randrange(h // 2); d.point((x, y), fill=(240, 200, 220))
    for base, col, paso in ((.62, (70, 28, 74), 34), (.76, (42, 18, 54), 22), (.9, (20, 10, 32), 12)):
        x, y, p = 0, h * base, [(0, h)]
        while x <= w + paso: p.append((x, y + random.uniform(-.13, .1) * h)); x += paso * w / 240
        d.polygon(p + [(w, h)], fill=col)
    return im
def gema(d, x, y, r):
    P = lambda a: [(x + u * r, y + v * r) for u, v in a]
    d.polygon(P([(0, -1.35), (.8, -.35), (0, 1.35), (-.8, -.35)]), fill=(20, 6, 20)); r *= .88
    d.polygon(P([(0, -1.35), (.8, -.35), (0, -.1), (-.8, -.35)]), fill=(255, 120, 130)); d.polygon(P([(0, -1.35), (0, -.1), (-.8, -.35)]), fill=(255, 190, 190))
    d.polygon(P([(-.8, -.35), (0, -.1), (0, 1.35)]), fill=(226, 26, 52)); d.polygon(P([(.8, -.35), (0, -.1), (0, 1.35)]), fill=(140, 10, 44))
def texto(d, x, y, t, tam, col=(255, 255, 255)):
    f = ImageFont.truetype(TIT, tam); b = max(1, tam // 14); d.text((x, y), t, font=f, fill=col, anchor='mm', stroke_width=b, stroke_fill=(24, 8, 28))
def guarda(im, n, col=255): im.convert('RGB').quantize(col, dither=0).save(os.path.join(AQ, n), optimize=True)
def hace(w, h, e, n, dib): im = cielo(w // e, h // e).resize((w, h), 0); d = ImageDraw.Draw(im); dib(d); guarda(im, n)
hace(128, 128, 2, 'icon0.png', lambda d: (gema(d, 64, 48, 32), texto(d, 64, 108, 'FLYNN', 30)))
hace(960, 544, 4, 'pic0.png', lambda d: (gema(d, 480, 200, 96), texto(d, 480, 390, 'FLYNN: Son of Crimson', 72), texto(d, 480, 450, 'PS Vita port', 32, (255, 170, 170))))
hace(840, 500, 4, 'livearea/contents/bg.png', lambda d: (gema(d, 420, 130, 70), texto(d, 420, 268, 'FLYNN', 84), texto(d, 420, 326, 'Son of Crimson', 38, (255, 170, 170))))
hace(280, 158, 2, 'livearea/contents/startup.png', lambda d: (gema(d, 50, 74, 30), texto(d, 172, 78, 'Jugar', 52)))
open(os.path.join(AQ, 'livearea/contents/template.xml'), 'w').write('<?xml version="1.0" encoding="utf-8"?>\n<livearea style="a1" format-ver="01.00" content-rev="1">\n  <livearea-background><image>bg.png</image></livearea-background>\n  <gate><startup-image>startup.png</startup-image></gate>\n</livearea>\n')
