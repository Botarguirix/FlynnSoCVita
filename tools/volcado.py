#!/usr/bin/env python3
# Lee un volcado de cierre de la PS Vita (psp2core-*.psp2dmp) y dice que hilo fallo, donde y en que funcion.
# Uso: volcado.py volcado.psp2dmp [programa.elf [ruta_de_arm-vita-eabi-nm]]   (formato segun el proyecto vita-parse-core)
import sys, gzip, struct, subprocess, bisect
d = open(sys.argv[1], 'rb').read()
if d[:2] == b'\x1f\x8b': d = gzip.decompress(d)
u = lambda b, o: struct.unpack_from('<I', b, o)[0]
texto = lambda b, o: b[o:b.index(b'\0', o)].decode('latin1')
ph, ps, pn = u(d, 0x1c), struct.unpack_from('<H', d, 0x2a)[0], struct.unpack_from('<H', d, 0x2c)[0]
notas, mem = {}, []
for i in range(pn):
    tipo, off, va, _, tam = struct.unpack_from('<5I', d, ph + i * ps)
    if tipo == 1: mem.append((va, d[off:off + tam]))
    if tipo != 4: continue
    o = off
    while o < off + tam:
        nn, nd, _ = struct.unpack_from('<3I', d, o); o += 12
        nombre = d[o:o + nn].rstrip(b'\0').decode(); o += (nn + 3) & ~3
        notas[nombre] = d[o:o + nd]; o += (nd + 3) & ~3
mods = []; m = notas['MODULE_INFO']; o = 8
for _ in range(u(m, 4)):
    n = u(m, o + 0x4c); nombre = texto(m, o + 0x24); o2 = o + 0x50
    for s in range(n): mods.append((u(m, o2 + 8), u(m, o2 + 12), nombre, s)); o2 += 0x14
    o = o2 + 0x10
hilos = {}; t = notas['THREAD_INFO']; o = 8
for _ in range(u(t, 4)):
    sz = u(t, o); hilos[u(t, o + 4)] = (texto(t, o + 8), u(t, o + 0x74), u(t, o + 0x9c)); o += sz
regs = {}; r = notas['THREAD_REG_INFO']; o = 8
for _ in range(u(r, 4)):
    sz = u(r, o); regs[u(r, o + 4)] = [u(r, o + 8 + 4 * x) for x in range(16)]; o += sz
ELF_BASE = 0x81000000
base = next((a for a, n_, nombre, s in mods if s == 0 and a and nombre.lower().startswith(('flynn', 'eboot'))), None)
syms = []
if len(sys.argv) > 2:
    nm = sys.argv[3] if len(sys.argv) > 3 else 'arm-vita-eabi-nm'
    for l in subprocess.run([nm, '-n', sys.argv[2]], capture_output=True, text=True).stdout.split('\n'):
        p = l.split()
        if len(p) == 3 and p[1] in 'tTwW' and not p[2].startswith('$'): syms.append((int(p[0], 16), p[2]))
dirs = [s[0] for s in syms]
def donde(a):
    for ini, tam, nombre, s in mods:
        if ini <= a < ini + tam:
            x = '%s seg%d +0x%x' % (nombre, s, a - ini)
            if ini == base and s == 0 and syms:
                v = ELF_BASE + a - ini; i = bisect.bisect_right(dirs, v) - 1
                if i >= 0: x += ' = %s+0x%x (elf %x)' % (syms[i][1], v - dirs[i], v)
            return x
    return ''
print('modulo del juego en', hex(base) if base else '?', '| nombres:', sorted({m_[2] for m_ in mods})[:40])
for uid, (nombre, motivo, pc) in hilos.items():
    g = regs.get(uid)
    print('hilo %x %-24s motivo %x pc %08x %s' % (uid, nombre, motivo, pc, donde(pc)))
    if not motivo or not g: continue
    print('  ' + ' '.join('%s=%08x' % (n_, v) for n_, v in zip(['r%d' % i for i in range(13)] + ['sp', 'lr', 'pc'], g)))
    print('  pc:', donde(g[15]), '\n  lr:', donde(g[14]))
    for va, b in mem:
        if va <= g[13] < va + len(b):
            k = 0
            for off in range(g[13] - va, len(b) - 3, 4):
                v = u(b, off); w = donde(v)
                if v & 1 and 'seg0' in w: print('  pila', w); k += 1
                if k > 25: break
