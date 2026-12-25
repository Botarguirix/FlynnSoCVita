"""Une la tabla de las carpetas traducidas para la Vita, en ensamblador (el compilador tarda minutos con la version en C).
Uso: junta_vita.py BASE SALIDA.S carpeta...   F_x es la funcion; X_x, el mismo salto; lo que falta va a x_extern."""
import sys, pickle
B, S, D = sys.argv[1], sys.argv[2], sys.argv[3:]; F = {}; P = set()
for d in D:
    ok, x, p = pickle.load(open('%s/%s/tabla.pkl' % (B, d), 'rb')); P |= set(p)
    for (v, fp, pu), (n, m) in zip(ok, x): F[v] = (m, fp, pu)
R = {int(q[2:], 16) for q in P}; t = ['.syntax unified', '.cpu cortex-a9', '.thumb', '.text']
f = lambda n: t.append('.global %s\n.type %s,%%function\n.thumb_func\n%s:' % (n, n, n))
for v in sorted(R | set(F)):
    if v in F: f('X_%x' % v); t.append(' b.w F_%x' % v)
    else: f('X_%x' % v); f('F_%x' % v); t.append(' mov r3,r2\n mov r2,r1\n mov r1,r0\n movw r0,#%d\n movt r0,#%d\n b.w x_extern' % (v & 65535, v >> 16))
t += ['.section .rodata', '.align 2', '.global x_ntab', 'x_ntab: .word %d' % len(F), '.global x_tab', 'x_tab:'] + ['.word 0x%x,F_%x,0,0x%x,%d,%d' % (v, v, *F[v]) for v in sorted(F)]
open(S, 'w').write('\n'.join(t) + '\n'); print(len(F), 'funciones;', len(R - set(F)), 'sin traducir')
