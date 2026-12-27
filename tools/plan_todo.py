"""Elige las funciones reales del censo y mira que registros reciben y devuelven fuera de lo normal. Uso: plan_todo.py CARPETA censo.pkl plan.pkl"""
import sys, pickle, collections, time, struct
from multiprocessing import Pool
import censo, x86c
from censo import usodef, vivos
from x86c import Fn, num
def ini(folder, ents):
    censo.ini(folder); censo.T.entries = ents
def real(v):
    """un puntero a algo que lee [ebp+n] sin prepararlo es un trozo de limpieza de excepciones; lo demas son funciones"""
    try: f = Fn(censo.T, v)
    except Exception: return False
    W = [v]; vis = set()
    while W:
        a = W.pop()
        if a in vis or a not in f.ins: continue
        vis.add(a); mn, ops, nx = f.ins[a]
        if (mn, ops) in (('pop', 'ebp'), ('or', 'ebp,0xffffffff'), ('and', 'ebp,0x0')) or mn == 'call' and ops in ('0x1d796e0', '0x1dac109', '0x1dac140') or mn in ('mov', 'lea', 'xor') and ops.startswith('ebp,') and ops.count('ebp') == (2 if mn == 'xor' else 1): continue
        if 'ebp' in ops and mn != 'push' or '[ebp' in ops or mn == 'leave': return False
        W += f.succ[a]
    return True
def tras(va):
    """registros vivos justo despues de cada llamada directa"""
    if va in x86c.PROPIA: return va, x86c.PROPIA_VIV.get(va, []), 4, [], [], []
    T = censo.T; f = Fn(T, va); UD = {a: usodef(f, a) for a in f.ins}; inn = {a: set(UD[a][0]) for a in f.ins}; pred = collections.defaultdict(list)
    for a in f.ins:
        if f.ins[a][0] == 'call' and not (f.ins[a][1].startswith('0x') and num(f.ins[a][1]) in x86c.RTL): UD[a] = (UD[a][0], {'eax', 'edx'})
    for a, s in f.succ.items():
        for t in s: pred[t].append(a)
    W = collections.deque(reversed(f.order))
    while W:
        a = W.popleft(); o = set()
        for t in f.succ[a]: o |= inn[t]
        n = UD[a][0] | (o - UD[a][1])
        if n != inn[a]: inn[a] = n; W.extend(pred[a])
    out = []
    for a, (mn, ops, nx) in f.ins.items():
        if mn == 'call' and ops.startswith('0x'):
            r = {x for x in inn.get(nx, ()) if x == 'ecx' or x.startswith('xmm')}
            if r: out.append((num(ops), a, tuple(sorted(r))))
    return va, sorted(vivos(f)), len(f.ins), out, sorted(f.calls), sorted({num(f.ins[a][1]) for a in f.ins if f.ins[a][0] == 'jmp' and f.ins[a][1].startswith('0x') and not f.succ[a]})
def main():
    folder, c, out = sys.argv[1:4]; t0 = time.time(); c = pickle.load(open(c, 'rb')); R = c['R']; T = x86c.Tr(folder)
    h = struct.unpack_from('<I', T.pe.d, 0x3c)[0]; ent = T.pe.base + struct.unpack_from('<I', T.pe.d, h + 40)[0]
    W = list(T.gml.values()) + [ent]; n0 = len(W)
    W += [v for s, v in c['datos'].items() if v in R and 'ebp' not in R[v]['viv'] and v not in T.gml.values.__self__.values()] if False else [v for s, v in c['datos'].items() if v in R and 'ebp' not in R[v]['viv']]
    x = sorted({v for v in set(c['datos'].values()) | {y for r in R.values() for y in r['imm']} if v in R and 'ebp' in R[v]['viv']})
    with Pool(7, ini, (folder, set(T.entries))) as p: y = p.map(real, x, 256)
    x = [v for v, r in zip(x, y) if r]; print('punteros a funciones con ebp', len(x)); EB = set(x); W += [v for v in x if v in set(c['datos'].values())]
    W += [v for v in x86c.PROPIA]
    F = set()
    while W:
        v = W.pop()
        if v in F or v not in R and v not in x86c.PROPIA: continue
        F.add(v)
        if v in x86c.PROPIA: continue
        W += R[v]['calls'] + [x for x in R[v]['imm'] if x in R and ('ebp' not in R[x]['viv'] or x in EB)]
    cr = lambda v: 'gml' if v < 0x1b0b7f0 else 'motor' if v < x86c.CRT0 else 'crt'
    print('reales', len(F), {k: (sum(cr(v) == k for v in F), sum(R[v]['n'] for v in F if cr(v) == k and v in R)) for k in ('gml', 'motor', 'crt')}, 'mal', len([1 for v in c['mal'] if v in set(x for f in F if f in R for x in R[f]['calls'])])); sys.stdout.flush()
    ents = set(T.entries) | F; viv = {}; ret = collections.defaultdict(collections.Counter); nn = {}; sit = collections.defaultdict(list); calls = {}; saltos = {}
    with Pool(7, ini, (folder, ents)) as p:
        for va, v, n, o, k, sa in p.imap_unordered(tras, sorted(F), 64):
            viv[va] = v; nn[va] = n; calls[va] = k; saltos[va] = sa
            for t, a, r in o:
                for x in r: ret[t][x] += 1
                sit[t].append(a)
    pickle.dump(dict(F=sorted(F), viv=viv, n=nn, ret={k: dict(v) for k, v in ret.items()}, calls=calls, saltos=saltos), open(out, 'wb'))
    print('%.0f s' % (time.time() - t0))
    for k in ('motor', 'crt', 'gml'): print('RECIBEN', k, [(hex(v), ' '.join(viv[v]), nn[v]) for v in sorted(F) if cr(v) == k and viv[v]][:70], len([1 for v in F if cr(v) == k and viv[v]]))
    for t, k in sorted(ret.items()): print('TRAS %x %s %s' % (t, dict(k), ['%x' % a for a in sit[t][:3]]))
if __name__ == '__main__': main()
