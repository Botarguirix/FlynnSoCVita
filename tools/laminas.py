"""Junta que laminas de dibujos usa cada sala, de uno o varios registros de recorridos (lineas "laminas de la sala N: ..."), y escribe src/vita/laminas.h.
Uso: laminas.py REGISTRO...   Se suma a lo que ya hubiera; "10=HEX" fija una sala (la 10, la del arranque, la ensucian los recorridos); solo son numeros de sala y de lamina."""
import os, re, sys
H = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'vita', 'laminas.h'); T = {}
old = open(H).read(); v = re.findall(r'0x([0-9a-f]+)', old[old.index('{'):]) if '{' in old else []
for i, x in enumerate(v): T[i] = int(x, 16)
for f in sys.argv[1:]:
    if re.fullmatch(r'\d+=[0-9a-f]+', f): T[int(f.split('=')[0])] = int(f.split('=')[1], 16); continue
    for s, m in re.findall(r'laminas de la sala (\d+): ([0-9a-f]{16})', open(f, encoding='utf8', errors='replace').read()): T[int(s)] = T.get(int(s), 0) | int(m, 16)
n = max(T) + 1; L = ['0x%x' % T.get(i, 0) for i in range(n)]
t = '/* Laminas de dibujos que usa cada sala (un bit por lamina). Sale de los recorridos con tools/laminas.py */\nstatic const uint64_t LAMINAS[] = {\n' + '\n'.join('    ' + ' '.join(x + ',' for x in L[i:i + 8]) for i in range(0, n, 8)) + '\n};\n'
open(H, 'w', newline='').write(t); print(sum(1 for x in T.values() if x), 'salas con laminas; mas cargada:', max(bin(x).count('1') for x in T.values()))
