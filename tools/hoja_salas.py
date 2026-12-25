"""Junta las fotos de las salas (sNNN.ppm) en una hoja con su numero. Uso: hoja_salas.py CARPETA SALIDA.png [COLUMNAS] [DESDE] [HASTA]"""
import sys, os, glob
from PIL import Image, ImageDraw
c, sal = sys.argv[1:3]; n = int(sys.argv[3]) if len(sys.argv) > 3 else 10; a, b = (int(sys.argv[4]), int(sys.argv[5])) if len(sys.argv) > 5 else (0, 999)
f = sorted((x for x in glob.glob(c + '/**/s*.ppm', recursive=True) if a <= int(os.path.basename(x)[1:4]) <= b), key=os.path.basename); w, h = 192, 108
H = Image.new('RGB', (n * w, -(-len(f) // n) * (h + 10))); d = ImageDraw.Draw(H)
for i, x in enumerate(f): X, Y = i % n * w, i // n * (h + 10); H.paste(Image.open(x).resize((w, h)), (X, Y + 10)); d.text((X + 2, Y - 1), os.path.basename(x)[1:4], fill=(255, 255, 0))
H.save(sal); print(len(f), 'salas')
