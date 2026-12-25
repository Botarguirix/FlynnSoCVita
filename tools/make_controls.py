"""docs/controls.png: mapa de controles de Flynn en PS Vita (espanol / ingles). Dibujo propio, sin arte del juego.
Uso: python -I tools/make_controls.py   (la forma de la consola sigue la plantilla de _VitaComun)"""
import os
from PIL import Image, ImageDraw, ImageFont
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'docs', 'controls.png')
W, H = 1800, 1120
BG, INK, SUB, LINE = (246, 238, 241), (48, 18, 38), (104, 66, 84), (190, 40, 70)
BODY, EDGE, DARK, SCR = (44, 28, 48), (120, 92, 116), (20, 12, 24), (84, 26, 60)
P = 'C:/Windows/Fonts/'
def F(n, b=False): return ImageFont.truetype(P + ('segoeuib.ttf' if b else 'segoeui.ttf'), n)
def Y(n): return ImageFont.truetype(P + 'seguisym.ttf', n)
im = Image.new('RGB', (W, H), BG); d = ImageDraw.Draw(im)
d.text((70, 50), 'Flynn: Son of Crimson', font=F(54, True), fill=INK)
d.text((70, 122), 'PS VITA  •  CONTROLES / CONTROLS', font=F(26), fill=SUB)
d.text((W - 70, 85), 'v0.1', font=F(28, True), fill=INK, anchor='rm')
for x in (380, 1220): d.rounded_rectangle((x, 275, x + 200, 320), radius=22, fill=EDGE)
d.rounded_rectangle((330, 300, 1470, 825), radius=190, fill=BODY, outline=EDGE, width=4)
d.rounded_rectangle((570, 345, 1230, 755), radius=22, fill=DARK, outline=EDGE, width=3)
X0, Y0, X1, Y1 = 590, 365, 1210, 715
d.rounded_rectangle((X0, Y0, X1, Y1), radius=12, fill=SCR)
def zona(a, t, c):
    d.rounded_rectangle(a, radius=8, fill=c, outline=(255, 170, 180), width=2)
    for i, s in enumerate(t): d.text(((a[0] + a[2]) / 2, (a[1] + a[3]) / 2 + (i - (len(t) - 1) / 2) * 25), s, font=F(20, i == 0), fill='white', anchor='mm')
zona((598, 373, 780, 440), ['Marcador', 'Curar / Heal'], (120, 34, 74)); zona((930, 373, 1062, 440), ['Magia', 'L'], (120, 34, 74)); zona((1070, 373, 1202, 440), ['Arma', 'R'], (120, 34, 74))
d.text((900, 505), 'PANTALLA TÁCTIL / TOUCH SCREEN', font=F(23, True), fill='white', anchor='mm')
d.text((900, 540), 'Menús: toca la opción / Menus: tap the entry', font=F(20), fill=(255, 190, 200), anchor='mm')
zona((598, 590, 795, 707), ['L2', 'Lanzar magia', 'Cast magic'], (150, 36, 70)); zona((802, 590, 998, 707), ['L2 + R2', 'A la vez', 'Both'], (170, 44, 74)); zona((1005, 590, 1202, 707), ['R2', 'Poder carmesí', 'Crimson power'], (150, 36, 70))
d.text((900, 736), 'PS VITA', font=F(20), fill=(230, 215, 225), anchor='mm')
d.rounded_rectangle((427, 395, 473, 525), radius=6, fill=DARK, outline=EDGE, width=2); d.rounded_rectangle((385, 437, 515, 483), radius=6, fill=DARK, outline=EDGE, width=2)
for cx in (450, 1350): d.ellipse((cx - 46, 598, cx + 46, 690), fill=DARK, outline=EDGE, width=3); d.ellipse((cx - 30, 614, cx + 30, 674), fill=BODY, outline=EDGE, width=2)
C = {'t': (1350, 402, (70, 170, 140), '△'), 's': (1285, 465, (205, 100, 180), '□'), 'o': (1415, 465, (225, 80, 80), '○'), 'x': (1350, 528, (90, 130, 225), '✕')}
for x, y, c, s in C.values(): d.ellipse((x - 29, y - 29, x + 29, y + 29), fill=DARK, outline=EDGE, width=3); d.text((x, y + 1), s, font=Y(32), fill=c, anchor='mm')
for x, t in ((1305, 'SELECT'), (1390, 'START')): d.rounded_rectangle((x - 28, 735, x + 28, 749), radius=7, fill=EDGE); d.text((x, 770), t, font=F(14), fill=(230, 215, 225), anchor='mm')
def eti(x, y, t, s=None, a='l', k=None):
    f = F(27, True); w = d.textlength(t, font=f) + (40 if k else 0); x0 = x if a == 'l' else x - w
    if k: d.text((x0 + 14, y + 17), C[k][3], font=Y(28), fill=C[k][2], anchor='mm'); x0 += 40
    d.text((x0, y), t, font=f, fill=INK)
    if s: d.text((x if a == 'l' else x - d.textlength(s, font=F(23)), y + 38), s, font=F(23), fill=SUB)
def lin(*p): d.line(p, fill=LINE, width=3)
eti(330, 213, 'L  ·  Cambiar magia / Switch magic'); lin((480, 255), (480, 290))
eti(1470, 213, 'R  ·  Cambiar arma / Switch weapon', None, 'r'); lin((1320, 255), (1320, 290))
eti(55, 345, 'Cruceta / D-pad', 'Mover / Move'); lin((60, 425), (350, 440), (385, 460))
eti(55, 560, 'Stick izq. / L-stick', 'Mover / Move'); lin((60, 640), (350, 640), (404, 646))
eti(1510, 330, 'Curar / Heal', None, k='t'); lin((1379, 395), (1460, 350), (1500, 350))
eti(1510, 450, 'Rodar / Roll', None, k='o'); lin((1444, 467), (1500, 470))
eti(1510, 570, 'Saltar / Jump', None, k='x'); lin((1379, 535), (1460, 590), (1500, 590))
eti(1110, 850, 'Atacar / Attack', None, 'r', k='s'); lin((1256, 465), (1243, 465), (1243, 870), (1120, 870))
eti(1290, 850, 'SELECT · Inventario / Inventory'); lin((1305, 782), (1305, 845))
eti(1290, 900, 'START · Menú / Menu'); lin((1390, 782), (1390, 830), (1740, 830), (1740, 918), (1580, 918))
eti(55, 850, 'Panel trasero / Rear touchpad', 'Izquierda = L2 (magia)  ·  Derecha = R2 (poder carmesí)')
d.text((55, 925), 'Left half = L2 (magic)  ·  Right half = R2 (crimson power)', font=F(23), fill=SUB)
d.rounded_rectangle((40, 985, W - 40, 1090), radius=18, fill=BODY)
d.text((W / 2, 1018), 'MODS (título y pausa / title and pause):  letra · color · táctil · panel trasero · iconos · fps · ir a una zona · trucos · logros', font=F(24, True), fill='white', anchor='mm')
d.text((W / 2, 1058), 'Los botones se reasignan en / Buttons can be remapped in:  Options > Controls > Controller', font=F(22), fill=(255, 190, 200), anchor='mm')
im.save(OUT, optimize=True)
