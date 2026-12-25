"""Compara dos recorridos hechos con salas_pc.sh (huella de cada imagen). Uso, en ~/flynn/r: salas_compara.py CARPETA_ORIG CARPETA_SOLO"""
import sys, glob, os, re
A, B = sys.argv[1:]; tot = mal = 0
for d in sorted(glob.glob(A + '/[0-9]*'), key=lambda x: int(os.path.basename(x))):
    n = os.path.basename(d); h = [[l.split() for l in open('%s/%s/huella.txt' % (x, n)) if len(l.split()) == 2] for x in (A, B)]
    r = [open('%s/%s/log.txt' % (x, n), errors='replace').read() for x in (A, B)]; k = min(map(len, h)); dif = [i for i in range(k) if h[0][i] != h[1][i]]; tot += k; mal += len(dif)
    sal = re.search(r'salas=(\S+)', r[1]); s = [re.findall(r'sala (\d+)', x) for x in r]; ult = [x.strip().split('\n')[-1] for x in r]
    if dif or len(h[0]) != len(h[1]) or ult != ['rc 0'] * 2: print('tanda %s: imagenes %d/%d, distintas %d desde %s; salas %s/%s; %s' % (n, len(h[0]), len(h[1]), len(dif), dif[:1], s[0][-1:], s[1][-1:], ult))
print('imagenes comparadas %d, distintas %d' % (tot, mal))
