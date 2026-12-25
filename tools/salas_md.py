"""docs/SALAS.md a partir del registro de un recorrido. Uso: salas_md.py data.win registro.txt SALIDA.md "donde se midio" [otro_registro ...]
Si una sala sale en varios registros gana el ultimo. De data.win solo se leen los nombres de las salas."""
import sys, struct, re
w = open(sys.argv[1], 'rb').read(); out, donde = sys.argv[3], sys.argv[4]; p = 8; nom = []
while p < len(w):
    n, l = w[p:p+4], struct.unpack_from('<I', w, p+4)[0]
    if n == b'ROOM':
        c = struct.unpack_from('<I', w, p+8)[0]
        for q in struct.unpack_from('<%dI' % c, w, p+12): s = struct.unpack_from('<I', w, q)[0]; nom.append(w[s:w.index(b'\0', s)].decode())
    p += 8 + l
R = re.compile(r'\[recorrido\] \d+/\d+ sala (\d+)( \(se fue\))?: carga (\d+) ms, media ([\d.]+) ms, peor ([\d.]+) ms.*?(\d+)>17\.6, (\d+)>25 de (\d+)')
M = {}; ult = {}
for f in [sys.argv[2]] + sys.argv[5:]:
    for x in open(f, encoding='utf8', errors='replace'):
        r = R.search(x)
        if r: k = int(r[1]); ult.pop(k, 0); M[k] = [r[2]] + [float(v) for v in r.groups()[2:]]
        r = re.match(r'ritmo: sala (\d+) a (\d+)', x)
        if r: ult[int(r[1])] = int(r[2])
T = [0, 0, 0, 0]; F = []
for k, n in enumerate(nom):
    if k not in M: F.append(f'| {k} | `{n}` | ⬜ | | | | |'); T[3] += 1; continue
    s, c, m, pe, a, b, de = M[k]; fps = min(60, 1000 / m); e = 0 if fps >= 55 else 1 if fps >= 43 else 2; T[e] += 1
    F.append(f"| {k} | `{n}` | {('✅', '⚠️', '🟠')[e]} | {c:.0f} | {fps:.0f} | {pe:.0f} | {'salta a otra sala sola' if s else ''} |")
open(out, 'w', encoding='utf8', newline='\n').write(f"""# Salas de Flynn: Son of Crimson en PS Vita

Generado con `tools/salas_md.py`. Medido en: **{donde}**. Un jugador automático entra en cada sala, espera y pulsa botones al azar unos 2 segundos.
Es una medida corta: no sustituye a jugar la sala entera.

✅ 55–60 fps · ⚠️ 43–54 · 🟠 menos de 43 · ⬜ sin medir (las 9 primeras son de arranque y pruebas del propio juego)

**Resumen: {T[0]} ✅ · {T[1]} ⚠️ · {T[2]} 🟠 · {T[3]} ⬜**, de {len(nom)}.

| Nº | Sala | Estado | Carga (ms) | fps medios | Peor imagen (ms) | Notas |
|---|---|---|---|---|---|---|
""" + '\n'.join(F) + '\n'); print(T)
