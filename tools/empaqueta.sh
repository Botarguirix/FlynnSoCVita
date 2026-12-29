#!/bin/bash
# Hace el VPK (Git Bash o WSL). Uso: empaqueta.sh NOMBRE EBOOT [SALIDA]. Lleva el juego traducido: es de uso propio, NO se publica.
# param.sfo se toma de sce_sys/ al lado del eboot o, si no esta, del Vita3K de pruebas.
# Imagenes propias: las que haya en imagenes_propias/ (o $IMAGENES) con los nombres icon0.png (128x128), pic0.png (960x544),
# bg.png (840x500) y startup.png (280x158) sustituyen a las del port; de otro tamano se recortan por el centro.
# Todo va comprimido: el instalador del agente rechaza (-4) los VPK con alguna pieza guardada sin comprimir, y vita-pack-vpk hace eso con los PNG pequenos.
set -e; P=$(cd "$(dirname "$0")/.." && { pwd -W 2>/dev/null || pwd; }); PY="py -3.12"; command -v py > /dev/null || PY=python3; I=${IMAGENES:-$P/imagenes_propias}
$PY -I - "$P" "$1" "$2" "${3:-$P/build}" "$I" <<'P'
import sys, zipfile, os, io
p, n, e, s, propias = sys.argv[1:]; A = p + '/recursos/sce_sys/'; T = (2026, 12, 25, 10, 0, 0)
sfo = os.path.join(os.path.dirname(e), 'sce_sys/param.sfo'); sfo = sfo if os.path.exists(sfo) else p + '/work/vita3k/fs/ux0/app/FLYN00001/sce_sys/param.sfo'
L = [('sce_sys/param.sfo', sfo), ('eboot.bin', e)]
L += [('sce_sys/' + f, A + f) for f in ('icon0.png', 'pic0.png', 'livearea/contents/bg.png', 'livearea/contents/startup.png', 'livearea/contents/template.xml')]
if os.path.exists(os.path.join(os.path.dirname(e), 'carga.raw')): L.append(('carga.raw', os.path.join(os.path.dirname(e), 'carga.raw')))  # pantalla de carga (tools/arte.py)
L += [(f, p + '/recursos/' + f) for f in ('mando.png', 'mando_inicio.png')]  # la Vita que sale al elegir mando (tools/mando.py)
TAM = {'icon0.png': (128, 128), 'pic0.png': (960, 544), 'bg.png': (840, 500), 'startup.png': (280, 158)}; usadas = []
def propia(f):  # a su tamano y en PNG de 8 bits con paleta de 256, lo que pide la consola
    from PIL import Image, ImageOps
    im = ImageOps.fit(Image.open(f).convert('RGBA'), TAM[os.path.basename(f)], Image.LANCZOS); fondo = Image.new('RGBA', im.size, (0, 0, 0, 255)); fondo.alpha_composite(im)
    q = fondo.convert('RGB').quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG); c = q.getpalette()[:768]; q.putpalette(c + [0] * (768 - len(c)))
    b = io.BytesIO(); q.save(b, 'PNG', optimize=True); return b.getvalue()
with zipfile.ZipFile(f'{s}/{n}.vpk', 'w') as z:
    for a, f in L:
        g = os.path.join(propias, os.path.basename(a))
        if os.path.basename(a) in TAM and os.path.isfile(g): datos = propia(g); usadas.append(os.path.basename(a))
        else: datos = open(f, 'rb').read()
        z.writestr(zipfile.ZipInfo(a, T), datos, zipfile.ZIP_DEFLATED, 9)
if usadas: print('imagenes propias:', ', '.join(usadas))
print(n, os.path.getsize(f'{s}/{n}.vpk'))
P
