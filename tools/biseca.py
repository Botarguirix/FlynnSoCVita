"""Busca la primera funcion traducida que hace distinto al juego. Uso (en ~/flynn/r/NOMBRE, ya compilado): biseca.py REF FRAMES [ini fin]
Compara la huella de cada frame con la de ../REF; parte el rango de direcciones por la mitad."""
import sys, os, subprocess, pickle, shutil
from concurrent.futures import ThreadPoolExecutor
ref, F = sys.argv[1], int(sys.argv[2]); B = os.path.expanduser('~/flynn'); H = dict(l.split() for l in open('../%s/huella.txt' % ref) if len(l.split()) == 2); N = [0]
def bien(a, b, k=0):
    N[0] += 1; d = 'bis%d' % k; shutil.rmtree(d, ignore_errors=True); os.makedirs(d + '/g'); G = os.environ.get('G')
    if G: shutil.copytree(B + '/' + G, d + '/g', dirs_exist_ok=True)
    try: r = subprocess.run(['timeout', '-k', '1', '20', '../arranque', B + '/juego.exe', B + '/juego', os.path.abspath(d) + '/g', str(F), '99999'], cwd=d, env=dict(os.environ, TRAD='%x-%x' % (a, b)), stdout=open(d + '/log.txt', 'w'), stderr=subprocess.STDOUT)
    except Exception as e: return False
    if r.returncode: return False
    h = dict(l.split() for l in open(d + '/huella.txt') if len(l.split()) == 2)
    return all(H.get(k_) == v for k_, v in h.items()) and len(h) > F - 2
import re
t = sorted(int(m, 16) for m in subprocess.run("nm arranque | grep -oE ' F_[0-9a-f]+$' | cut -c4-", shell=True, capture_output=True, text=True).stdout.split())
lo, hi = [int(x, 16) for x in sys.argv[3:5]] or [t[0], t[-1] + 1]; t = [v for v in t if lo <= v < hi] + [hi]
if bien(lo, hi): print('rango entero bien'); sys.exit()
K = 4; a, b = 0, len(t) - 1       # [lo, t[a]) bien; [lo, t[b]) mal
with ThreadPoolExecutor(K) as ex:
    while b - a > 1:
        c = sorted({a + (b - a) * i // (K + 1) for i in range(1, K + 1)} - {a, b}); r = list(ex.map(lambda i: bien(lo, t[c[i]], i), range(len(c))))
        for i, ok in enumerate(r):
            if not ok: b = c[i]; break
            a = c[i]
print('culpable F_%x (pruebas %d); sola: %s' % (t[a], N[0], 'bien' if bien(t[a], t[a] + 1) else 'falla'))
