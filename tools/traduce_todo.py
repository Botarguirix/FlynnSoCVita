"""Traduce el juego entero. Uso: traduce_todo.py CARPETA plan.pkl SALIDA [ini fin]   (ini-fin: solo ese rango de direcciones)
1. Calcula que registros devuelve cada funcion fuera de lo normal (hasta que no cambia).  2. Escribe el C en trozos, en paralelo."""
import sys, os, re, pickle, collections, time, glob
from multiprocessing import Pool
import censo, x86c
from censo import usodef, vivos
from x86c import Fn, Unimpl, num, R32
SAVED = ('ebx', 'esi', 'edi', 'ebp')
EXTRA = {'ecx'} | {'xmm%d' % i for i in range(8)} | set(SAVED)
def ini(folder, ents, viv, done, fpr=None, pur={}):
    global VIV0, FPR, PUR; VIV0 = viv; FPR = fpr; PUR = pur
    censo.ini(folder); T = censo.T; T.entries = ents; T.viv = viv; T.dev = {}; T.done = done
def sin_guardar(f):
    """registros de los que se conservan que la funcion cambia y no repone: son un resultado"""
    pops = {o for m, o, n in f.ins.values() if m == 'pop'} | ({'ebp'} if any(m == 'leave' for m, o, n in f.ins.values()) else set())
    if f.calls & {0x1dac109, 0x1dac140}: return set()     # _EH_prolog3 / _EH_epilog3 guardan y reponen todo
    w = set()
    for a in f.ins: w |= usodef(f, a)[1]
    for m, o, n in f.ins.values():
        if m in ('add', 'sub', 'and', 'or', 'inc', 'dec', 'xchg', 'shl', 'shr'): w |= {x for x in f.split(o)[:1] if x in SAVED}
    return {r for r in SAVED if r in w and r not in pops}
def dev1(x):
    """con lo que se espera que devuelva va, que se espera de las funciones a las que llama"""
    va, dev, fpc = x
    if va in x86c.PROPIA: return va, {}, set(), va == 0x1d7e720, None, False
    f = Fn(censo.T, va); UD = {}; censo.T.fpret = set(fpc)
    for a in f.ins:
        u, d = usodef(f, a); mn, ops, nx = f.ins[a]
        if mn == 'call' and not (ops.startswith('0x') and num(ops) in x86c.RTL): d = {'eax', 'edx'} | (set() if ops.startswith('0x') else {'ecx'} | {'xmm%d' % i for i in range(8)})
        if mn == 'ret': u = u | set(dev)
        UD[a] = (u, d)
    inn = {a: set(UD[a][0]) for a in f.ins}; pred = collections.defaultdict(list)
    for a, s in f.succ.items():
        for t in s: pred[t].append(a)
    W = collections.deque(reversed(f.order))
    while W:
        a = W.popleft(); o = set()
        for t in f.succ[a]: o |= inn[t]
        n = UD[a][0] | (o - UD[a][1])
        if n != inn[a]: inn[a] = n; W.extend(pred[a])
    out = collections.defaultdict(set)
    for a, (mn, ops, nx) in f.ins.items():
        if ops.startswith('0x') and mn == 'call' and num(ops) not in x86c.RTL: out[num(ops)] |= {r for r in inn.get(nx, ()) if r in EXTRA}
        elif ops.startswith('0x') and mn == 'jmp' and not f.succ[a]: out[num(ops)] |= set(dev)
    try: f.depth(); e = None
    except Unimpl as x: e = str(x)
    return va, {k: v for k, v in out.items() if v}, sin_guardar(f), f.dev80, e or (f.falta and 'falta un valor en %x' % f.falta), bool([1 for a in f.ins if f.ins[a][0] == 'call' and not f.ins[a][1].startswith('0x')])
def pur1(va):
    """cuanto retira de la pila la funcion al volver, y a donde salta para terminar; None si no se sabe"""
    if va in x86c.PROPIA or va in x86c.GANCHO or va in x86c.RTL or va >= x86c.CRT0 and va != 0x1d7d853: return va, None, ()
    f = Fn(censo.T, va); r = set(); s = set()
    for a, (mn, ops, nx) in f.ins.items():
        if mn == 'ret': r.add(num(ops) if ops else 0)
        elif mn == 'jmp' and not f.succ[a]:
            if not ops.startswith('0x'): return va, None, ()
            s.add(num(ops))
        elif mn == 'xchg' and 'esp' in ops: return va, None, ()
    return va, r, tuple(s)
def purgas(F, pool):
    R = {va: (r, s) for va, r, s in pool.imap_unordered(pur1, F, 64)}; P = {}
    while 1:
        n = 0
        for v, (r, s) in R.items():
            if r is None or v in P or any(t not in P for t in s): continue
            q = r | {P[t] for t in s}
            if len(q) == 1: P[v] = q.pop(); n += 1
            else: R[v] = (None, ())
        if not n: return P
def trozo(x):
    i, vs, dev, outdir = x; T = censo.T; T.dev = dev; T.fpret = FPR; T.viv = dict(VIV0); T.pur = PUR
    for v, r in dev.items():        # lo que devuelve tambien se pasa: puede salir sin haberlo tocado
        T.viv[v] = tuple(sorted(set(T.viv.get(v, ())) | set(r) - {'ecx', 'edx'}))
    ok = []; bad = {}; code = []; X = set(); P = set(); tr = {}
    for va in vs:
        if va in x86c.PROPIA: ok.append((va, int(va in FPR), -1)); code.append('uint64_t F_%x(uint32_t esp,uint32_t ecx,uint32_t edx){%s}\n' % (va, x86c.PROPIA[va])); continue
        try: f = Fn(T, va); c = f.code()
        except Unimpl as e: bad[va] = str(e); continue
        except Exception as e: bad[va] = 'EXC ' + repr(e)[:90]; continue
        fp = int(va in FPR); ok.append((va, fp, PUR.get(va, -1))); code.append(c)
        if f.trampas: tr[va] = f.trampas
        P |= set(re.findall(r'\b([FX]_[0-9a-f]+)\(', c))
    t = '#include "x86rt.h"\n' + ''.join('uint64_t %s(uint32_t,uint32_t,uint32_t);\n' % p for p in sorted(P)) + '\n'.join(code); n = '%s/t%04d.c' % (outdir, i)
    open(n + '.n', 'w').write(t)
    return ok, bad, P, tr
def main():
    folder, plan, outdir = sys.argv[1:4]; rng = [int(x, 16) for x in sys.argv[4:6]] or [0, 1 << 32]; t0 = time.time(); p = pickle.load(open(plan, 'rb')); F = p['F']; Fs = set(F)
    T = x86c.Tr(folder); ents = set(T.entries) | Fs; viv = {v: tuple(r) for v, r in p['viv'].items() if r}; os.makedirs(outdir, exist_ok=True)
    cache = os.path.dirname(outdir.rstrip('/')) + '/dev.pkl'
    if os.path.exists(cache) and os.path.getmtime(cache) > os.path.getmtime(plan) and os.path.getmtime(cache) > max(os.path.getmtime(m) for m in (x86c.__file__, censo.__file__)): dev = pickle.load(open(cache, 'rb'))
    else:
        FP = {0x1d7e720}; llam = collections.defaultdict(set); malfp = {}
        for v in F:
            for t in p['calls'][v]: llam[t].add(v)
        dev = collections.defaultdict(set); nog = {}; esp = collections.defaultdict(set)
        with Pool(7, ini, (folder, ents, viv, {})) as pool:
            W = set(F); n = 0
            while W and n < 60:
                nue = set()
                for va, o, ng, fp, e, ind in pool.imap_unordered(dev1, [(v, tuple(dev[v]), tuple(t for t in list(p['calls'][v]) + p['saltos'].get(v, []) if t in FP)) for v in sorted(W)], 64):
                    nog[va] = ng; malfp.pop(va, 0)
                    if e: malfp[va] = e
                    if fp and va not in FP: FP.add(va); nue |= llam[va]
                    for t, r in o.items(): esp[t] |= r
                for t, r in esp.items():
                    if t not in Fs: continue
                    r = {x for x in r if x not in SAVED or x in nog.get(t, ())}
                    if not r <= dev[t]: dev[t] |= r; nue.add(t)
                W = nue; n += 1; print('vuelta %d: %d por rehacer, %.0f s' % (n, len(W), time.time() - t0)); sys.stdout.flush()
        dev = {k: tuple(sorted(v)) for k, v in dev.items() if v}; dev[-1] = FP
        with Pool(7, ini, (folder, ents, viv, {})) as pool: dev[-2] = purgas(F, pool)
        print('retiran una cantidad fija', len(dev[-2]), 'de', len(F)); print('devuelven double %d; pila x87 dudosa %d %s' % (len(FP), len(malfp), [(hex(k), v) for k, v in malfp.items() if k < x86c.CRT0])); pickle.dump(dev, open(cache, 'wb'))
    FP = dev.pop(-1); PU = dev.pop(-2); print('reciben %d, devuelven %d: %s' % (len(viv), len(dev), collections.Counter(r for v in dev.values() for r in v)))
    todo = [v for v in F if rng[0] <= v < rng[1] and v not in x86c.RTL]; mal = {}; tram = {}
    done = {v: 1 for v in F if v not in x86c.RTL}; trz = []; cur = []; k = 0; ok = []; P = set()
    for v in todo:
        cur.append(v); k += p['n'][v]
        if k > 12000: trz.append(cur); cur = []; k = 0
    if cur: trz.append(cur)
    with Pool(7, ini, (folder, ents, viv, done, FP, PU)) as pool:
        for o, b, q, tr in pool.imap_unordered(trozo, [(i, vs, dev, outdir) for i, vs in enumerate(trz)]): ok += o; mal.update(b); P |= q; tram.update(tr)
    if mal:         # las que han fallado pasan a externas
        r = re.compile(r'\bF_(%s)\b' % '|'.join('%x' % v for v in mal))
        for i in range(len(trz)):
            n = '%s/t%04d.c' % (outdir, i); t = open(n + '.n').read(); u = r.sub(r'X_\1', t)
            open(n + '.n', 'w').write(u) if u != t else None
        P = {r.sub(r'X_\1', q) for q in P}
    for i in range(len(trz)):
        n = '%s/t%04d.c' % (outdir, i)
        if os.path.exists(n) and open(n).read() == open(n + '.n').read(): os.remove(n + '.n')
        else: os.replace(n + '.n', n)
    for f in glob.glob(outdir + '/t[0-9]*.c'):
        if int(os.path.basename(f)[1:-2]) >= len(trz): os.remove(f)
    msk = lambda v: sum(1 << (8 + int(r[3:]) if r[0] == 'x' else R32.index(r)) for r in dev.get(v, ())); ok.sort()
    nom = T.name
    open(outdir + '/tabla.c', 'w').write('#include "x86rt.h"\n' + ''.join('uint64_t F_%x(uint32_t,uint32_t,uint32_t);\n' % v for v, _, _ in ok) + 'const x_ent x_tab[]={\n' + ''.join('{0x%xu,F_%x,"%s",0x%x,%d,%d},\n' % (v, v, nom.get(v, ''), msk(v), fp, pu) for v, fp, pu in ok) + '};\nconst int x_ntab=%d;\n' % len(ok))
    X = sorted(int(q[2:], 16) for q in P if q[0] == 'X')
    open(outdir + '/externas.c', 'w').write('#include "x86rt.h"\n' + ''.join('uint64_t X_%x(uint32_t s,uint32_t c,uint32_t d){return x_extern(0x%xu,s,c,d);}\n' % (v, v) for v in X))
    pickle.dump((ok, [(nom.get(v, ''), msk(v)) for v, _, _ in ok], sorted(P)), open(outdir + '/tabla.pkl', 'wb')); pickle.dump((mal, tram), open(outdir + '/mal.pkl', 'wb'))
    if tram: print('con paradas %d: %s' % (len(tram), collections.Counter(w for t in tram.values() for a, w in t).most_common(60)))
    print('traducidas %d de %d, instrucciones %d, externas %d, trozos %d, %.0f s' % (len(ok), len(todo), sum(p['n'][v] for v, _, _ in ok), len(X), len(trz), time.time() - t0))
    print(collections.Counter(re.sub(r'[0-9a-f]{6,}', '*', e) for e in mal.values()).most_common(45))
if __name__ == '__main__': main()
