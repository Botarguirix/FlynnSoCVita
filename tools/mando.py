"""recursos/mando.png y mando_inicio.png: una PS Vita generica (sin marcas) en pixel art, con el estilo de los mandos del juego, para la pantalla «Controller layout» y Opciones.
Dibujo propio, sin nada del juego. Mide 180x180, como los del juego. Uso: python -I tools/mando.py"""
import os
from PIL import Image, ImageDraw
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'recursos', 'mando.png')
N, G0, G1, G2, G3, G4, LU = (0, 0, 0), (22, 20, 20), (32, 30, 31), (42, 40, 41), (58, 52, 54), (78, 70, 72), (128, 114, 114)
im = Image.new('RGBA', (180, 180), (0, 0, 0, 0)); d = ImageDraw.Draw(im); px = im.load()
X0, Y0, X1, Y1 = 17, 57, 162, 122; CX = 89.5
def cap(a, r, c): d.rounded_rectangle(a, radius=r, fill=c)
def sim(f): f(lambda x: x); f(lambda x: int(2 * CX) - x)  # lo mismo a los dos lados
def par(s, x0, y0, x1, y1): a, b = s(x0), s(x1); return (min(a, b), y0, max(a, b), y1)
# gatillos, por detras del cuerpo
def gat(s): cap(par(s, 27, 53, 58, 64), 4, N); cap(par(s, 28, 54, 57, 63), 3, G3); d.line([(s(31), 54), (s(54), 54)], fill=LU); d.line([(s(29), 56), (s(56), 56)], fill=G4)
sim(gat)
# cuerpo: borde negro, cara y brillos arriba y a los lados
cap((X0, Y0, X1, Y1), 31, N); cap((X0 + 1, Y0 + 1, X1 - 1, Y1 - 1), 30, G4); cap((X0 + 2, Y0 + 2, X1 - 2, Y1 - 1), 30, G3); cap((X0 + 3, Y0 + 4, X1 - 3, Y1 - 2), 29, G2); cap((X0 + 5, Y0 + 9, X1 - 5, Y1 - 3), 26, G1)
d.line((48, Y0 + 1, 131, Y0 + 1), fill=LU); d.line((52, Y1 - 2, 127, Y1 - 2), fill=G0); d.line((60, Y1 - 3, 119, Y1 - 3), fill=G4)
def lado(s):  # reflejo de los extremos
    for i, (x, y) in enumerate(((20, 80), (20, 81), (20, 82), (21, 76), (21, 77), (21, 78), (21, 79), (22, 73), (22, 74), (22, 75), (23, 71), (23, 72), (24, 69), (24, 70), (25, 68), (26, 66), (26, 67), (27, 65), (28, 64), (29, 63))): px[s(x), y] = LU + (255,)
sim(lado)
# pantalla con el mismo brillo azul que el panel del mando de PlayStation del juego
cap((50, 62, 129, 114), 3, N); d.rectangle((52, 64, 127, 112), fill=(18, 18, 24)); d.line((51, 63, 128, 63), fill=G3); d.line((51, 66, 51, 109), fill=LU); d.line((128, 66, 128, 109), fill=LU)
for y, m, c in ((64, 2, (20, 60, 150)), (64, 12, (0, 130, 230)), (64, 24, (0, 200, 250)), (65, 6, (16, 50, 140)), (65, 17, (0, 120, 220)), (65, 28, (0, 170, 240)), (66, 11, (16, 44, 120)), (66, 22, (10, 90, 190)), (67, 17, (18, 36, 100)), (67, 28, (14, 60, 150)), (68, 23, (18, 30, 80)), (69, 29, (18, 26, 62))): d.line((52 + m, y, 127 - m, y), fill=c)
for y in range(74, 109, 4):
    for x in range(56 + (y // 4 % 2) * 2, 125, 4): px[x, y] = (34, 32, 42, 255)
d.line((112, 111, 127, 96), fill=(28, 28, 38)); d.line((108, 111, 127, 92), fill=(28, 28, 38))
# cruceta
d.ellipse((24, 65, 46, 87), fill=G0); d.ellipse((25, 66, 45, 86), fill=G1)
for a in ((33, 67, 37, 74), (33, 78, 37, 85), (26, 74, 33, 78), (37, 74, 44, 78)): d.rectangle(a, fill=N)
for a in ((34, 68, 36, 73), (34, 79, 36, 84), (27, 75, 32, 77), (38, 75, 43, 77)): d.rectangle(a, fill=G3); d.line((a[0], a[1], a[2], a[1]), fill=G4)
# botones, con los colores del juego
d.ellipse((133, 65, 155, 87), fill=G0); d.ellipse((134, 66, 154, 86), fill=G1)
def bot(x, y, c, p):
    d.ellipse((x - 3, y - 3, x + 3, y + 3), fill=N); d.rectangle((x - 2, y - 2, x + 2, y + 2), fill=G3)
    for i, j in p: px[x + i, y + j] = c + (255,)
AN = [(i, j) for i in (-1, 0, 1) for j in (-1, 0, 1) if i or j]
bot(144, 69, (60, 190, 90), [(0, -1), (-1, 0), (1, 0), (-1, 1), (0, 1), (1, 1)]); bot(137, 76, (240, 120, 190), AN); bot(151, 76, (235, 40, 50), [p for p in AN if abs(p[0]) + abs(p[1]) == 1] + [(-1, -1), (1, 1)]); bot(144, 83, (60, 170, 240), [(0, 0), (-1, -1), (1, 1), (-1, 1), (1, -1)])
# palancas
def pal(s): x = s(37); d.ellipse((x - 9, 90, x + 9, 108), fill=G0); d.ellipse((x - 7, 91, x + 7, 105), fill=N); d.ellipse((x - 6, 91, x + 6, 103), fill=G4); d.ellipse((x - 5, 92, x + 5, 102), fill=G2); d.arc((x - 5, 92, x + 5, 102), 190, 300, fill=LU)
sim(pal)
# boton de inicio (redondo, sin marca), select y start
d.ellipse((37, 111, 43, 116), fill=N); d.rectangle((39, 112, 41, 114), fill=LU)
for x in (134, 141): d.rectangle((x, 111, x + 4, 113), fill=N); d.line((x + 1, 112, x + 3, 112), fill=LU)
# contorno blanco de un punto, como los del juego
a = im.getchannel('A').load(); B = [(x, y) for y in range(1, 179) for x in range(1, 179) if not a[x, y] and (a[x - 1, y] or a[x + 1, y] or a[x, y - 1] or a[x, y + 1])]
for p in B: px[p] = (255, 255, 255, 255)
im.save(OUT, optimize=True)
z = Image.new('RGBA', (480, 270), (0, 0, 0, 0)); z.paste(im, (150, 145 - 90)); z.save(OUT.replace('mando.png', 'mando_inicio.png'), optimize=True)  # la del inicio ocupa la pantalla entera
