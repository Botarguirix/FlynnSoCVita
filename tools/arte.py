"""Icono, LiveArea y pantalla de carga a partir de recursos/arte (imagenes elegidas por el usuario).
Uso: arte.py                          -> recursos/sce_sys (PNG de 8 bits con paleta de 256, lo que pide la consola)
     arte.py carga VERSION SALIDA     -> pantalla de carga 960x544 en RGBA sin comprimir, con la version del juego escrita"""
import os, sys
from PIL import Image, ImageDraw, ImageFont
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'recursos'); A = lambda n: Image.open('%s/arte/%s.png' % (R, n)).convert('RGBA'); Z = Image.LANCZOS
def guarda(im, n):
    q = im.convert('RGB').quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG); p = q.getpalette()[:768]; q.putpalette(p + [0] * (768 - len(p)))
    f = '%s/sce_sys/%s.png' % (R, n); q.save(f, optimize=True); i = Image.open(f); assert i.mode == 'P' and len(i.getpalette()) == 768 and 'transparency' not in i.info; print(n, i.size, os.path.getsize(f))
def tapa(im, w, h, cx=.5, cy=.5):
    e = max(w / im.width, h / im.height); im = im.resize((round(im.width * e), round(im.height * e)), Z); x = round((im.width - w) * cx); y = round((im.height - h) * cy); return im.crop((x, y, x + w, y + h))
def carga(version, sal):
    im = A('carga').resize((960, 544), Z); d = ImageDraw.Draw(im); f = lambda t: ImageFont.truetype(R + '/letras/Pixelify Sans.ttf', t)
    for x, y, t, n in ((28, 478, 'Cargando… / Loading…', 26), (28, 512, version, 18)): d.text((x, y), t, font=f(n), fill=(255, 255, 255, 255), stroke_width=2, stroke_fill=(20, 16, 44, 255))
    im.putalpha(255); open(sal, 'wb').write(im.tobytes())
def main():
    if sys.argv[1:2] == ['carga']: return carga(sys.argv[2], sys.argv[3])
    ic = Image.new('RGBA', (128, 128), (40, 28, 92, 255)); ic.alpha_composite(A('icono').resize((128, 128), Z)); guarda(ic, 'icon0'); guarda(tapa(A('portada'), 960, 544), 'pic0')
    # fondo 840x500: la puerta tapa el centro (280-560, 139-297) y los botones de la consola la franja de arriba; el logo va abajo a la izquierda y Flynn queda a la derecha
    b = tapa(A('fondo'), 840, 500, 1); l = A('logo'); l = l.resize((330, round(l.height * 330 / l.width)), Z); b.alpha_composite(l, (16, 335)); guarda(b, 'livearea/contents/bg')
    # puerta 280x158: el boton "Iniciar" tapa de 121 a 153, asi que lo importante va arriba
    p = A('portada').crop((290, 90, 724, 335)).resize((280, 158), Z); guarda(p, 'livearea/contents/startup')
main()
