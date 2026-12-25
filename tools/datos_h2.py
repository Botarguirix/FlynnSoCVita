"""Prepara los datos de la medida H2 a partir de la copia del usuario: datos.bin (datos del .exe y reubicaciones) y casos.txt.
Uso: datos_h2.py juego.exe CARPETA_C SALIDA [casos_por_funcion]. Lo generado contiene datos del juego: nunca al repositorio."""
import collections, glob, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pe32 import PE32
A, B = 0x1dba000, 0x23ca000
pe = PE32(sys.argv[1]); src, out = sys.argv[2:4]; N = int(sys.argv[4]) if len(sys.argv) > 4 else 4
img = bytearray(B - A)
for n, v, vs, ro, rs in pe.secs:
    if A <= v < B: k = min(rs, B - v); img[v - A:v - A + k] = pe.d[ro:ro + k]
rel = []
for r in pe.relocs():
    if A <= r < B and A <= struct.unpack_from('<I', img, r - A)[0] < B: rel.append(r - A)
ids = [int(x, 16) for x in open(src + '/ids.txt').read().split()]
os.makedirs(out, exist_ok=True)
with open(out + '/datos.bin', 'wb') as h: h.write(struct.pack('<II', len(rel), len(ids)) + struct.pack('<%dI' % len(rel), *rel) + struct.pack('<%dI' % len(ids), *ids) + img)
F = collections.OrderedDict()
for f in sorted(glob.glob(src + '/casos_*.txt')):
    for l in open(f): F.setdefault(l.split(' ', 1)[0], []).append(l)
L = []
for nm, c in F.items():
    c.sort(key=lambda l: -int(l.split()[6]))                       # los que mas llaman al motor primero
    s = c[:N // 2] + c[N // 2::max(1, (len(c) - N // 2) // max(1, N - N // 2))][:N - N // 2]; L += list(dict.fromkeys(s))
open(out + '/casos.txt', 'w', newline='\n').writelines(L)
print('reubicaciones %d, funciones %d, casos %d' % (len(rel), len(F), len(L)))
