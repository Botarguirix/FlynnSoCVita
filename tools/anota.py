"""Resume que hace una funcion gml_* del ejecutable: variables, constantes, textos, saltos y llamadas, en orden. Solo para consultar en local (deriva del juego).
Uso, en ~/flynn: anota.py PATRON...   Necesita img.bin (el .exe en memoria), gm/gml.txt y gm/motor.txt (tools/nombres_gml.py)."""
import re, sys, struct, bisect, subprocess
x = open('img.bin', 'rb').read(); B = 0x400000; U = lambda a: struct.unpack_from('<I', x, a - B)[0]
def cad(v):
    if not 0x1dba000 <= v < B + len(x): return
    q = x[v - B:x.find(b'\0', v - B)]
    if 0 < len(q) < 90 and re.fullmatch(rb'[\x20-\x7e]+', q): return q.decode()
g = sorted((int(a, 16), n.strip()) for a, n in (l.split(' ', 1) for l in open('gm/gml.txt'))); A = [a for a, _ in g]
m = {int(a, 16): '@' + n.strip() for a, n in (l.split(' ', 1) for l in open('gm/motor.txt'))}; m.update({a: n.replace('gml_Script_', '') for a, n in g})
var = {}; a = 0x20945f4
while cad(U(a)) and 0x18000 < U(a + 4) < 0x1a000: a -= 8
a += 8
while cad(U(a)) and 0x18000 < U(a + 4) < 0x1a000: var[U(a + 4)] = cad(U(a)); a += 8
bi = {}; a = 0x209bc8c
while cad(U(a)): a -= 8
a += 8
while cad(U(a)): bi[a + 4] = cad(U(a)); a += 8
T = {i: l.split(' ')[1].strip() for f in ('objetos', 'salas') for i, l in enumerate(open('gm/%s.txt' % f)) if f == 'x'}
def anota(a, e):
    o = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i386', '-M', 'intel', '--no-show-raw-insn', '--adjust-vma=0x400000', '--start-address=%d' % a, '--stop-address=%d' % e, 'img.bin'], capture_output=True, text=True).stdout
    L = []; dest = set()
    for l in o.split('\n')[7:]:
        p = l.strip().split('\t');
        if len(p) > 1: L.append((int(p[0].rstrip(':'), 16), p[1].strip()))
    for v, i in L:
        q = re.match(r'j\w+ +0x([0-9a-f]+)', i)
        if q: dest.add(int(q[1], 16))
    r = []; glob = 0
    for v, i in L:
        if v in dest: r.append('\n%x:' % v)
        if 'ds:0x2158448' in i: glob = 1
        q = re.match(r'(j\w+) +0x([0-9a-f]+)', i)
        if q: r.append('[%s %s]' % q.groups()); continue
        if i.startswith('ret'): r.append('RET\n')
        for h in re.findall(r'0x([0-9a-f]+)', i):
            c = int(h, 16)
            if c in var: r.append(('global.' if glob else '.') + var[c]); glob = 0
            elif c in bi: r.append('$' + bi[c])
            elif c in m and c != a: r.append('<%s>' % m[c])
            elif 'xmm' in i and 0x1dba000 <= c < 0x2051000:
                d = struct.unpack_from('<d', x, c - B)[0] if 'sd' in i or 'mm0,Q' in i else struct.unpack_from('<f', x, c - B)[0]; r.append('%g' % d)
            elif i.startswith(('mov', 'push')) and cad(c) and not cad(c).startswith(('gml_', 'trying to', 'index out')): r.append(repr(cad(c)))
            elif re.match(r'mov +DWORD PTR \[.*\],0x(3f|40|c0|bf)[0-9a-f]{6}$', i): r.append('#%g' % struct.unpack('<d', struct.pack('<II', 0, c))[0])
        q = re.match(r'(cmp|push|mov) +(.*),0x([0-9a-f]{1,4})$', i)
        if i.startswith('push   0x') and int(i[9:], 16) < 0x1000: r.append('p%d' % int(i[9:], 16))
        elif i.startswith(('comisd', 'ucomisd')): r.append('CMP')
    s = ' '.join(r); return re.sub(r'(\n[0-9a-f]+:\s*)+(?=\n)', '\n', s)
if __name__ == '__main__':
    for pat in sys.argv[1:]:
        for a, n in g:
            if re.search(pat, n): i = bisect.bisect_right(A, a); print('##', hex(a), n); print(anota(a, A[i] if i < len(A) else a + 4000))
