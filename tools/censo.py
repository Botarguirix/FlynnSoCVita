"""Censo de todas las funciones del .exe, en paralelo. Uso: censo.py CARPETA SALIDA.pkl
Parte de las funciones gml, la entrada, las llamadas directas y los punteros a codigo con relocalizacion."""
import sys, os, re, pickle, bisect, collections, time, struct
from multiprocessing import Pool
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import x86c
from x86c import Tr, Fn, Unimpl, num, REG

T = None
def ini(folder):
    global T; T = Tr(folder); T.done = {}; T.xabi = set(); T.chkstk = set(); T.inl = {}

SAVED = ('ebx', 'esi', 'edi', 'ebp')
def regs_de(fn, s):
    o = set()
    for w in re.findall(r'xmm\d|\w+', s):
        if w in REG: o.add(REG[w][0])
        elif w.startswith('xmm'): o.add(w)
    return o - {'esp'}
MOVS = ('mov', 'lea', 'movzx', 'movsx', 'cvtt', 'cvts', 'movs', 'movd', 'movq', 'mova', 'movu', 'sqrt', 'pshu', 'pop')
def usodef(fn, a):
    mn, ops, nx = fn.ins[a]; o = fn.split(ops) if ops else []
    if mn in ('lock', 'rep', 'repz', 'repnz', 'repe', 'repne'):
        if mn != 'lock': return ({'ecx', 'edi'} | ({'esi'} if 'movs' in ops or 'cmps' in ops else {'eax'}), {'ecx', 'edi'} | ({'esi'} if 'movs' in ops or 'cmps' in ops else set()))
        return regs_de(fn, ops), set()
    if mn == 'call' and ops.startswith('0x') and num(ops) in x86c.RTL: return set(x86c.RTL[num(ops)][1]), set(x86c.RTL[num(ops)][2])
    if mn == 'mov' and o[0] == o[-1]: return set(), set()
    if mn == 'lea' and o[1] in ('[%s+0x0]' % o[0], '[%s+%s*1+0x0]' % (o[0], 'eiz')): return set(), set()
    if mn == 'call': return regs_de(fn, ops) if not ops.startswith('0x') else set(), {'eax', 'ecx', 'edx'}
    if mn == 'ret' or not o: return ({'eax'} if mn in ('cdq', 'cwde', 'sahf') else set()), ({'edx'} if mn == 'cdq' else set())
    if mn == 'push':        # guardar un registro no es usarlo, salvo que la funcion nunca lo recupere: entonces es un argumento
        if o[0] in SAVED and not hasattr(fn, 'recup'): fn.recup = {q for m, q, n in fn.ins.values() if m == 'pop'} | ({'ebp'} if any(m == 'leave' for m, q, n in fn.ins.values()) else set())
        return (set() if o[0] in SAVED and o[0] in fn.recup else regs_de(fn, ops)), set()
    if mn in ('xor', 'sub', 'xorps', 'xorpd', 'pxor') and len(o) == 2 and o[0] == o[1]: return set(), regs_de(fn, o[0])
    if mn == 'or' and o[1] == '0xffffffff' or mn == 'and' and o[1] == '0x0':
        if o[0] in x86c.R32: return set(), regs_de(fn, o[0])
    if mn in ('sbb',) and o[0] == o[1]: return set(), regs_de(fn, o[0])
    if mn == 'pop': return set(), regs_de(fn, o[0])
    dst = o[0]
    if mn[:4] in MOVS or mn[:3] in ('mov', 'lea') or mn.startswith('cvt'):
        u = set()
        for x in o[1:]: u |= regs_de(fn, x)
        full = '[' not in dst and (dst in x86c.R32 or dst.startswith('xmm')) and mn not in ('movhpd', 'movlpd', 'movlps', 'movhps')
        if '[' in dst: u |= regs_de(fn, dst)
        return u, (regs_de(fn, dst) if full else set())
    if mn.startswith('set'): return (regs_de(fn, dst) if '[' in dst else set()), set()
    u = regs_de(fn, ops)
    if mn in ('mul', 'imul', 'div', 'idiv') and len(o) == 1: u |= {'eax'} | ({'edx'} if 'div' in mn else set()); return u, {'eax', 'edx'}
    return u, set()

def vivos(fn):
    """registros que la funcion lee antes de escribirlos, aparte de ecx y edx"""
    UD = {a: usodef(fn, a) for a in fn.ins}; inn = {a: set(UD[a][0]) for a in fn.ins}; pred = collections.defaultdict(list)
    for a, s in fn.succ.items():
        for t in s: pred[t].append(a)
    W = collections.deque(reversed(fn.order))
    while W:
        a = W.popleft(); o = set()
        for t in fn.succ[a]: o |= inn[t]
        n = UD[a][0] | (o - UD[a][1])
        if n != inn[a]: inn[a] = n; W.extend(pred[a])
    return inn[fn.va] - {'ecx', 'edx'}

def uno(va):
    if va in x86c.PROPIA: return va, None, 'propia'
    try: f = Fn(T, va)
    except Unimpl as e: return va, None, str(e)
    except Exception as e: return va, None, 'EXC ' + repr(e)[:80]
    imm = set()
    for a, (mn, ops, nx) in f.ins.items():
        if mn in ('push', 'mov') and '0x' in ops:
            v = ops.split(',')[-1].strip().split()[-1]
            if v.startswith('0x') and '[' not in v:
                v = num(v)
                if T.pe.intext(v) and T.isreloc(a, nx, v): imm.add(v)
    tab = []
    for a, t in f.sw.items(): tab.append((num(re.search(r'\+(0x[0-9a-f]+)\]', f.ins[a][1]).group(1)), len(t)))
    fpr = 0
    try:
        f.depth(); fpr = int(any(f.ins[a][0] == 'ret' and f.fp.get(a, 0) >= 1 for a in f.ins))
    except Unimpl: fpr = -1
    jm = [num(o) for a, (m, o, n) in f.ins.items() if m == 'jmp' and o.startswith('0x')]
    return va, dict(calls=sorted(f.calls), imm=sorted(imm), tab=tab, n=len(f.ins), lo=f.order[0], hi=max(f.ins[a][2] for a in f.ins),
                    viv=sorted(vivos(f)), fp=fpr, jmp=sorted(set(jm)), pops=sorted(f.pops), ins=f.order), None

def main():
    folder, out = sys.argv[1:3]; t0 = time.time(); ini(folder); pe = T.pe
    x = pe.d; h = struct.unpack_from('<I', x, 0x3c)[0]; ent = pe.base + struct.unpack_from('<I', x, h + 40)[0]
    text = [s for s in pe.secs if s[0] == '.text'][0]
    datos = {}   # sitio -> destino, punteros a codigo guardados en datos
    for r in T.rel:
        v = pe.u32(r)
        if pe.intext(v) and not pe.intext(r): datos[r] = v
    print('punteros a codigo en datos', len(datos)); sys.stdout.flush()
    R = {}; mal = {}; pend = set(T.gml.values()) | {ent}; dentro = bytearray(0x1a00000)
    pool = Pool(7, ini, (folder,))
    def ronda(P):
        while P:
            nue = set()
            for va, r, e in pool.imap_unordered(uno, sorted(P), 32):
                if r is None: mal[va] = e; continue
                for a in r.pop('ins'): dentro[a - 0x400000] = 1
                R[va] = r; nue.update(r['calls']); nue.update(r['imm'])
            P = {v for v in nue if v not in R and v not in mal and pe.intext(v)}
            print('  %d funciones, %d nuevas, %.0f s' % (len(R), len(P), time.time() - t0)); sys.stdout.flush()
    ronda(pend)
    for vuelta in range(6):
        entab = set(T_ + 4 * i for r in R.values() for T_, n in r['tab'] for i in range(n))
        c = {v for s, v in datos.items() if s not in entab and v not in R and v not in mal and not dentro[v - 0x400000]}
        if not c: break
        print('punteros nuevos', len(c)); ronda(c)
    ini_ = sorted(R); etiq = {v for s, v in datos.items() if dentro[v - 0x400000] and v not in R}
    pickle.dump(dict(R=R, mal=mal, datos=datos, etiq=etiq), open(out, 'wb'))
    print('funciones %d, instrucciones %d, mal %d, etiquetas apuntadas %d' % (len(R), sum(r['n'] for r in R.values()), len(mal), len(etiq)))
    print(collections.Counter(re.sub(r'[0-9a-f]{6,}', '*', e) for e in mal.values()).most_common(12))
    cr = lambda v: 'gml' if v < 0x1b0b7f0 else 'motor' if v < x86c.CRT0 else 'crt'
    print(collections.Counter(cr(v) for v in R), collections.Counter({k: sum(r['n'] for v, r in R.items() if cr(v) == k) for k in ('gml', 'motor', 'crt')}))
    print('registros raros', {k: collections.Counter(' '.join(r['viv']) for v, r in R.items() if cr(v) == k and r['viv']).most_common(12) for k in ('gml', 'motor', 'crt')})
    print('x87 desigual', sum(r['fp'] < 0 for r in R.values()))
if __name__ == '__main__': main()
