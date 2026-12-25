"""Mide si el banco detecta errores: mete fallos en lineas ya recorridas y comprueba que aparezcan diferencias (WSL).
Un solo programa con todos los fallos, activados de uno en uno con MUT=n; cada uno solo se prueba en funciones que pasan por el.
Uso: mutantes.py CARPETA_C cuantos semilla [semillas_del_banco]"""
import collections, glob, os, random, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(sys.argv[1]); n = int(sys.argv[2]); rnd = random.Random(int(sys.argv[3])); NS = sys.argv[4] if len(sys.argv) > 4 else '12'
cov = 0
for f in glob.glob('cov_*.bin'): cov |= int.from_bytes(open(f, 'rb').read(), 'little')
cov = cov.to_bytes(0x1900000, 'little'); os.makedirs('../mut', exist_ok=True)
M = [(r'r=a\+b;', 'r=a-b;'), (r'r=a-b;', 'r=a+b;'), (r'b=0x\w+u;uint32_t r=a&b;', 'b=0;uint32_t r=a&b;'), (r'if\(zf\)goto', 'if(!zf)goto'), (r'if\(!zf\)goto', 'if(zf)goto'),
     (r'if\(cf\)goto', 'if(!cf)goto'), (r'MD\((.*?)\)=x(\d)\.d\[0\];', r'MD(\1)=1.5-x\2.d[0];'), (r'^(e[abcd]x)=M32\((.*)\);$', r'\1=M32(\2)^1;'), (r'^M32\((.*)\)=(e[abcds][xi]);$', r'M32(\1)=\2^1;')]
F = {f: open(f).read().split('\n') for f in rnd.sample(sorted(glob.glob('t[0-9]*.c')), 7)}; C = collections.defaultdict(list)
for f, L in F.items():
    on = False
    for i, l in enumerate(L):
        m = re.search(r'CV\(0x([0-9a-f]+)u\)', l)
        if m: on = cov[int(m.group(1), 16) - 0x400000]
        if on and not m and 'esp' not in l:
            for k, (a, b) in enumerate(M):
                if re.search(a, l): C[k].append((f, i, re.sub(a, b, l, count=1)))
sel = []
for j in range(n):
    k = j % len(M)
    if C[k]: x = C[k].pop(rnd.randrange(len(C[k]))); sel.append((k,) + x)
desc = {}
for j, (k, f, i, new) in enumerate(sel):
    if j and any(s[1:3] == (f, i) for s in sel[:j]): continue
    desc[j] = (f, i, F[f][i], new); F[f][i] = '{g_hit[%d]=1;if(g_mut==%d){%s}else{%s}}' % (j, j, new, F[f][i])
def sh(c, **e): return subprocess.run(c, shell=True, capture_output=True, text=True, errors='replace', env={**os.environ, **e})
def comp(f):
    L = F[f]; j = next(i for i, l in enumerate(L) if l.startswith('#include')); L.insert(j + 1, 'extern uint8_t g_hit[];extern int g_mut;')
    open('../mut/' + f, 'w').write('\n'.join(L))
    return sh('gcc -m32 -msse2 -mfpmath=sse -ffp-contract=off -fno-strict-aliasing -fno-pie -DX_IMAGEN_FIJA -DX_COBERTURA -w -I. -O1 -c ../mut/%s -o ../mut/%s.o' % (f, f[:-2])).stderr
with ThreadPoolExecutor(7) as ex: e = ''.join(ex.map(comp, list(F)))
objs = ['../mut/%s.o' % f[:-2] for f in F] + [o for o in glob.glob('o32/*.o') if os.path.basename(o)[:-2] + '.c' not in F]
e += sh('gcc -m32 -no-pie %s -o ../mut/b -lm' % ' '.join(objs)).stderr
if e: sys.exit(e[:1500])
def go(c, **e):
    d = '../mut/d%d' % (abs(hash(c + str(e))) % 10**9); os.makedirs(d, exist_ok=True)
    r = sh('cd %s && ln -sf ../../out/raices.txt ../../out/ids.txt . && timeout 60 ../b ../../juego.exe raices.txt 0 %s %s; cd .. && rm -rf %s' % (d, NS, c, os.path.basename(d)), **e); return r.stdout
with ThreadPoolExecutor(7) as ex: base = ''.join(ex.map(lambda p: go('%d 7' % p), range(7)))
print('sin fallos puestos: %d diferencias' % len(re.findall('^DIF', base, re.M)))
hit = collections.defaultdict(list)
for j, nm in re.findall(r'^PASA (\d+) (\S+)', base, re.M): hit[int(j)].append(nm)
def one(j):
    fs = hit[j]; fs = sorted(fs)[:1] + rnd.sample(fs, min(5, len(fs)))
    q = sum(len(re.findall('^DIF', go('0 1 ' + nm, MUT=str(j)), re.M)) for nm in dict.fromkeys(fs)); return j, q
with ThreadPoolExecutor(7) as ex: R = list(ex.map(one, [j for j in desc if hit[j]]))
print('puestos %d, recorridos %d, detectados %d' % (len(desc), len(R), sum(q > 0 for j, q in R)))
for j, q in R:
    if not q: f, i, a, b = desc[j]; print('ESCAPA %s:%d (%d func) %s  ->  %s' % (f, i + 1, len(hit[j]), a[:100], b[:100]))
