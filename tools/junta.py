"""Une la tabla de varias carpetas traducidas (motor, juego, biblioteca). Uso: junta.py BASE carpeta... -> BASE/junta.o"""
import sys, os, pickle, subprocess, hashlib
B, D = sys.argv[1], sys.argv[2:]; F = {}; P = set()
for d in D:
    ok, x, p = pickle.load(open('%s/%s/tabla.pkl' % (B, d), 'rb')); P |= set(p)
    for (v, fp, pu), (n, m) in zip(ok, x): F[v] = (n, m, fp, pu)
R = {int(q[2:], 16) for q in P} | set(F); t = '#include "x86rt.h"\n'
t += ''.join('uint64_t F_%x(uint32_t,uint32_t,uint32_t);\n' % v for v in sorted(F)) + 'const x_ent x_tab[]={\n' + ''.join('{0x%xu,F_%x,"%s",0x%x,%d,%d},\n' % (v, v, *F[v]) for v in sorted(F)) + '};\nconst int x_ntab=%d;\n' % len(F)
for v in sorted(R):
    if v in F: t += 'uint64_t X_%x(uint32_t,uint32_t,uint32_t)__attribute__((alias("Y_%x")));uint64_t Y_%x(uint32_t s,uint32_t c,uint32_t d){return F_%x(s,c,d);}\n' % (v, v, v, v)
    else:
        for l in 'XF': t += 'uint64_t %s_%x(uint32_t s,uint32_t c,uint32_t d){return x_extern(0x%xu,s,c,d);}\n' % (l, v, v)
h = hashlib.md5(t.encode()).hexdigest()
if not (os.path.exists(B + '/junta.md5') and open(B + '/junta.md5').read() == h):
    open(B + '/junta.c', 'w').write(t); subprocess.check_call('gcc -m32 -O1 -w -fno-pie -DX_TODO -DX_IMAGEN_FIJA -I%s -c %s/junta.c -o %s/junta.o' % (os.path.dirname(os.path.abspath(__file__)), B, B), shell=True); open(B + '/junta.md5', 'w').write(h)
print(len(F), len(R - set(F)))
