"""Lee del data.win las letras del juego: pagina, sitio, medidas y signos. Lo usan letras.py y las pruebas."""
import struct
class Win:
    def __init__(s, ruta):
        s.d = open(ruta, 'rb').read(); s.c = {}; p = 8
        while p < len(s.d): n = s.d[p:p + 4].decode(); l = s.u(p + 4); s.c[n] = (p + 8, l); p += 8 + l
    def u(s, p): return struct.unpack_from('<I', s.d, p)[0]
    def h(s, p, n): return struct.unpack_from('<%dh' % n, s.d, p)
    def txt(s, p): return s.d[p:s.d.index(b'\0', p)].decode('utf8', 'replace')
    def lista(s, n): p = s.c[n][0]; return [s.u(p + 4 + 4 * i) for i in range(s.u(p))]
    def letras(s):
        r = []
        for p in s.lista('FONT'):
            f = dict(nombre=s.txt(s.u(p)), familia=s.txt(s.u(p + 4)), pos=p, tpag=s.h(s.u(p + 28), 11), signos={}); q = p + 40
            while not (0 < s.u(q) < 30000 and s.u(q + 4) == q + 4 + 4 * s.u(q)): q += 4
            for i in range(s.u(q)): g = s.u(q + 4 + 4 * i); f['signos'][struct.unpack_from('<H', s.d, g)[0]] = s.h(g + 2, 6)
            r.append(f)
        return r
if __name__ == '__main__':
    import sys, collections; w = Win(sys.argv[1]); T = [w.h(p, 11) for p in w.lista('TPAG')]; L = w.letras(); uso = collections.Counter(t[10] for t in T); fu = collections.defaultdict(list)
    for i, f in enumerate(L): fu[f['tpag'][10]].append(i); print(i, f['nombre'], 'pag', f['tpag'][10], f['tpag'][:4], len(f['signos']), 'alto', max(g[3] for g in f['signos'].values()))
    for p, l in fu.items(): print('pagina', p, 'letras', l, 'otras piezas', uso[p] - len(l))
