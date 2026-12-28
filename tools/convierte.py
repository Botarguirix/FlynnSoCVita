"""Prepara para la Vita la copia del usuario. Uso: convierte.py CARPETA_DEL_JUEGO SALIDA [--sin-texturas]
Solo lee la carpeta del juego. Todo lo que genera contiene datos del juego: nunca al repositorio ni a un VPK publico."""
import io, os, shutil, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI)
from pe32 import PE32
u = lambda b, o: struct.unpack_from('<I', b, o)[0]
A, B = 0x1dba000, 0x23ca000

def ejecutable(exe, sal):
    """datos del .exe (sin su codigo), punteros por recolocar, funciones de Windows que pide y zona de las tareas"""
    pe = PE32(exe); img = bytearray(B - A); d = pe.d
    for n, v, vs, ro, rs in pe.secs:
        if A <= v < B: k = min(rs, B - v); img[v - A:v - A + k] = d[ro:ro + k]
    rel = [r - A for r in pe.relocs() if A <= r < B and A <= u(img, r - A) < B]
    h = u(d, 0x3c) + 24; g = lambda va: u(img, va - A); txt = lambda va: bytes(img[va - A:img.index(b'\0', va - A)])
    imp = []; q = 0x400000 + u(d, h + 96 + 8)
    while g(q + 12):
        nom, iat = 0x400000 + (g(q) or g(q + 16)), 0x400000 + g(q + 16); k = 0
        while g(nom + 4 * k):
            t = g(nom + 4 * k); imp.append((iat + 4 * k - A, b'#%d' % (t & 0xffff) if t >> 31 else txt(0x400000 + t + 2))); k += 1
        q += 20
    t = 0x400000 + u(d, h + 96 + 72); tls = [g(t) - A, g(t + 4) - g(t), g(t + 16), g(t + 8) - A]
    with open(sal, 'wb') as f:
        f.write(struct.pack('<8I', 0x31594c46, len(rel), len(imp), 0x400000 + u(d, h + 16), *tls)); f.write(d[:1024]); f.write(struct.pack('<%dI' % len(rel), *rel))
        for a, n in imp: f.write(struct.pack('<I60s', a, n[:59]))
        f.write(img)
    print('exe: %d punteros, %d funciones de Windows, %.1f MiB' % (len(rel), len(imp), len(img) / 2**20))

def trozos(d):
    o = 8
    while o < len(d): yield d[o:o + 4], o + 8, u(d, o + 4); o += 8 + u(d, o + 4)

def texturas(d, sal, hacer):
    """data.win sin las imagenes: en su sitio queda la cabecera del PNG y una ficha con el numero de pagina"""
    T = {t: (o, n) for t, o, n in trozos(d)}; o, n = T[b'TXTR']; k = u(d, o); P = struct.unpack_from('<%dI' % k, d, o + 4)
    r = bytearray(d[:min(u(d, p + 8) for p in P)]); png = []
    for i, p in enumerate(P):
        a = u(d, p + 8); b = a + 8
        while d[b + 4:b + 8] != b'IEND': b += 12 + struct.unpack_from('>I', d, b)[0]
        png.append(d[a:b + 12]); struct.pack_into('<I', r, p + 8, len(r)); r += d[a:a + 33] + b'FLYT' + struct.pack('<I', i) + bytes(87)
    struct.pack_into('<I', r, o - 4, len(r) - o)
    oa, na = T[b'AUDO']; dif = len(r) - (oa - 8); r += d[oa - 8:oa + na]
    for i in range(u(d, oa)): q = oa + 4 + 4 * i + dif; struct.pack_into('<I', r, q, u(r, q) + dif)
    struct.pack_into('<I', r, 4, len(r) - 8); open(sal + '/data.win', 'wb').write(r); print('data.win: %.1f -> %.1f MiB' % (len(d) / 2**20, len(r) / 2**20))
    s = lambda p: d[p:d.index(b'\0', p)]; o, n = T[b'SHDR']; os.makedirs(sal + '/sombras', exist_ok=True)
    for i, p in enumerate(struct.unpack_from('<%dI' % u(d, o), d, o + 4)): open(sal + '/sombras/%d.frag' % i, 'wb').write(s(u(d, p + 12)))
    if not hacer: return
    from PIL import Image
    Image.MAX_IMAGE_PIXELS = None; os.makedirs(sal + '/tex', exist_ok=True); tm = tempfile.mkdtemp(); bi = tm + '/dxt5'; la = tm + '/lamina'
    for x in (bi, la): subprocess.run(['gcc', '-O3', '-w', AQUI + '/' + os.path.basename(x) + '.c', '-o', x, '-lm'], check=True)
    def una(i):
        im = Image.open(io.BytesIO(png[i])).convert('RGBA'); q = subprocess.run([bi, str(im.width), str(im.height)], input=im.tobytes(), capture_output=True, check=True)
        l = subprocess.run([la, str(im.width), str(im.height)], input=q.stdout, capture_output=True, check=True).stdout; open(sal + '/tex/%d.laz' % i, 'wb').write(l); return im.size, q.stderr.split()
    with ThreadPoolExecutor(int(os.environ.get('P', 3))) as ex:
        R = list(ex.map(una, range(k)))
    print('texturas: %d paginas, %.0f MiB; bloques fieles %.1f%%' % (k, sum(a * b for (a, b), _ in R) / 2**20, 100 * sum(int(e[0]) for _, e in R) / sum(int(e[1]) for _, e in R)))

def musica(d, sal):
    """audiogroup1.dat con una ficha por cancion; las canciones se leen de musica.dat, que es el archivo original"""
    o = 16; k = u(d, o); P = struct.unpack_from('<%dI' % k, d, o + 4); r = bytearray(d[:o + 4 + 4 * k])
    for i, p in enumerate(P):
        n = u(d, p); struct.pack_into('<I', r, o + 4 + 4 * i, len(r)); r += d[p:p + 4]
        if n > 4096: r += b'FLYNMUS1' + struct.pack('<I', p + 4) + bytes(20)
        else: r += d[p + 4:p + 4 + n] + bytes(-n % 4)
    struct.pack_into('<I', r, 4, len(r) - 8); struct.pack_into('<I', r, 12, len(r) - 16); open(sal + '/audiogroup1.dat', 'wb').write(r); print('musica: %.1f -> %.3f MiB en memoria' % (len(d) / 2**20, len(r) / 2**20))

if __name__ == '__main__':
    J, sal = sys.argv[1:3]; os.makedirs(sal, exist_ok=True); lee = lambda n: open(os.path.join(J, n), 'rb').read()
    ejecutable(os.path.join(J, 'Flynn Son of Crimson.exe') if os.path.exists(os.path.join(J, 'Flynn Son of Crimson.exe')) else os.path.join(J, '..', 'juego.exe'), sal + '/datos.bin')
    texturas(lee('data.win'), sal, '--sin-texturas' not in sys.argv); musica(lee('audiogroup1.dat'), sal)
    mu = sal + '/musica.dat'  # una copia cortada a medias no vale
    if not os.path.exists(mu) or os.path.getsize(mu) != os.path.getsize(os.path.join(J, 'audiogroup1.dat')): shutil.copyfile(os.path.join(J, 'audiogroup1.dat'), sal + '/musica.dat')
    for n in os.listdir(J):
        if n.endswith('.ini') or n in ('audiogroup2.dat', 'audiogroup3.dat'): shutil.copyfile(os.path.join(J, n), os.path.join(sal, n))
