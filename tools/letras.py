"""Prepara las letras alternativas del menu MODS a partir de tipos de letra libres (OFL) y de las medidas del juego.
Uso: letras.py data.win CARPETA_TTF SALIDA    -> SALIDA/letras/NN.dxt (imagen 1024 de ancho), NN.dat (sitio de cada signo) y lista.txt
Cada signo ocupa como mucho lo mismo que el original: los textos nunca se salen de su sitio. Los signos que el tipo no tiene se copian del juego
(por eso el resultado es del usuario y no se publica)."""
import sys, os, io, struct, glob, subprocess, tempfile
from PIL import Image, ImageFont, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from letras_info import Win
K = 2; AN = 1024; JUEGO = (14, 15, 16, 17, 18, 19); PAG = 13      # pagina de las letras japonesas: 4096x4096, se usa su sitio
def pagina(w, n): p = w.lista('TXTR')[n]; q = next(w.u(p + 4 * i) for i in range(1, 7) if w.d[w.u(p + 4 * i):w.u(p + 4 * i) + 4] == b'\x89PNG'); return Image.open(io.BytesIO(w.d[q:])).convert('RGBA')
def mide(ft, c): b = ft.getbbox(c, anchor='ls'); return b, ft.getlength(c)
def falta(ft, c, nada): return c != ' ' and (ft.getmask(c).getbbox() is None or bytes(ft.getmask(c)) == nada)
def una(w, L, hoja, ttf, sal, num):
    mu = os.path.getsize(ttf); X = Y = 1; fila = 0; H = 2048; im = Image.new('L', (AN, H)); datos = []; falt = 0
    for n in JUEGO:
        f = L[n]; tx, ty = f['tpag'][0], f['tpag'][1]; S = f['signos']
        def caja(c): x, y, a, h, s, o = S[ord(c)]; return hoja.crop((tx + x, ty + y, tx + x + a, ty + y + h)).getchannel('A').getbbox()
        cm = caja('H') or caja('A'); base, alto = cm[3], cm[3] - cm[1]                   # linea de apoyo y alto de las mayusculas del original
        t = 4
        while t < 90 and -mide(ImageFont.truetype(ttf, t + 1), 'H')[0][1] <= alto * K + (1 if alto < 7 else 0): t += 1
        ft = ImageFont.truetype(ttf, t); nada = bytes(ft.getmask('\uffff')); sig = []
        for c, (x, y, a, h, s, o) in sorted(S.items()):
            ch = chr(c); ce = Image.new('L', (max(1, s * K + 8), h * K + 8)); av = s * K
            if not a or not h: ox = oy = 0; ce = Image.new('L', (1, 1))
            elif falta(ft, ch, nada) or c > 0x24f: falt += 1; g = hoja.crop((tx + x, ty + y, tx + x + a, ty + y + h)).getchannel('A').resize((a * K, h * K), 0); ce = Image.new('L', (a * K, h * K)); ce.paste(g); ox, oy = o * K, 0
            else:
                b, av = mide(ft, ch); G = Image.new('L', (max(1, b[2] - b[0] + 2), (h + 8) * K)); ImageDraw.Draw(G).text((1 - b[0], (base + 4) * K), ch, font=ft, fill=255, anchor='ls'); fx = min(1, s * K / av) if av else 1
                if fx < 1: G = G.resize((max(1, round(G.width * fx)), G.height), Image.LANCZOS)
                av = min(av, s * K); ce = G; ox, oy = round((b[0] - 1) * fx), -4 * K
            bb = ce.getbbox() or (0, 0, 1, 1); ce = ce.crop((bb[0], -oy, bb[2], max(bb[3], 1 - oy))); ox += bb[0]     # el motor no tiene desplazamiento vertical por signo: la imagen empieza siempre arriba de la linea
            if X + ce.width + 2 > AN: X = 1; Y += fila + 2; fila = 0
            im.paste(ce, (X, Y)); sig.append((c, X, Y, ce.width, ce.height, av, ox, 0)); X += ce.width + 2; fila = max(fila, ce.height)
        datos.append((n, sig))
    alt = 1024 if Y + fila <= 1024 else 2048; assert Y + fila <= 2048, (ttf, Y); im = im.crop((0, 0, AN, alt)); return im, alt, datos, falt, Y + fila
if __name__ == '__main__':
    w = Win(sys.argv[1]); L = w.letras(); hoja = pagina(w, 15); sal = sys.argv[3] + '/letras'; os.makedirs(sal, exist_ok=True); nom = []; bi = tempfile.mkdtemp() + '/dxt5'
    subprocess.run(['gcc', '-O3', '-w', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'dxt5.c'), '-o', bi, '-lm'], check=True)
    for i, t in enumerate(sorted(glob.glob(sys.argv[2] + '/*.ttf'))):
        im, alt, datos, falt, uso = una(w, L, hoja, t, sal, i + 1); fx, fy = 4096 // AN, 4096 // alt; b = struct.pack('<4sHHHH', b'LETR', AN, alt, len(datos), 0)
        for n, sig in datos:
            b += struct.pack('<HHff', n, len(sig), 1 / (K * fx), 1 / (K * fy))
            for c, x, y, a, h, av, ox, oy in sig: b += struct.pack('<H7h', c, x * fx, y * fy, a * fx, h * fy, round(av * fx), round(ox * fx), round(oy * fy))
        open('%s/%d.dat' % (sal, i + 1), 'wb').write(b); R = Image.merge("RGBA", [Image.new("L", im.size, 255)] * 3 + [im]); q = subprocess.run([bi, str(AN), str(alt)], input=R.tobytes(), capture_output=True); assert len(q.stdout) == AN * alt, (len(q.stdout), q.stderr[:200])
        open('%s/%d.dxt' % (sal, i + 1), 'wb').write(q.stdout); open('%s/%d.a8' % (sal, i + 1), 'wb').write(im.tobytes()) if len(sys.argv) > 4 else 0
        nom.append(os.path.basename(t)[:-4]); print(i + 1, nom[-1], 'alto', alt, 'usado', uso, 'copiados del juego', falt)
    p = w.lista('TXTR')[PAG]; q = next(w.u(p + 4 * i) for i in range(1, 7) if w.d[w.u(p + 4 * i):w.u(p + 4 * i) + 4] == b'\x89PNG'); open(sal + '/firma.bin', 'wb').write(w.d[q + 33:q + 97]) if len(sys.argv) > 4 else 0
    open(sal + '/lista.txt', 'w').write('\n'.join(nom) + '\n')
