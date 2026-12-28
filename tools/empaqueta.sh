#!/bin/bash
# Hace el VPK (Git Bash o WSL). Uso: empaqueta.sh NOMBRE EBOOT [SALIDA]. Lleva el juego traducido: es de uso propio, NO se publica.
# param.sfo se toma de sce_sys/ al lado del eboot o, si no esta, del Vita3K de pruebas.
# Todo va comprimido: el instalador del agente rechaza (-4) los VPK con alguna pieza guardada sin comprimir, y vita-pack-vpk hace eso con los PNG pequenos.
set -e; P=$(cd "$(dirname "$0")/.." && { pwd -W 2>/dev/null || pwd; }); PY="py -3.12"; command -v py > /dev/null || PY=python3; $PY -I - "$P" "$1" "$2" "${3:-$P/build}" <<'P'
import sys, zipfile, os
p, n, e, s = sys.argv[1:]; A = p + '/recursos/sce_sys/'; T = (2026, 12, 25, 10, 0, 0)
sfo = os.path.join(os.path.dirname(e), 'sce_sys/param.sfo'); sfo = sfo if os.path.exists(sfo) else p + '/work/vita3k/fs/ux0/app/FLYN00001/sce_sys/param.sfo'
L = [('sce_sys/param.sfo', sfo), ('eboot.bin', e)]
L += [('sce_sys/' + f, A + f) for f in ('icon0.png', 'pic0.png', 'livearea/contents/bg.png', 'livearea/contents/startup.png', 'livearea/contents/template.xml')]
if os.path.exists(os.path.join(os.path.dirname(e), 'carga.raw')): L.append(('carga.raw', os.path.join(os.path.dirname(e), 'carga.raw')))  # pantalla de carga (tools/arte.py)
L += [(f, p + '/recursos/' + f) for f in ('mando.png', 'mando_inicio.png')]  # la Vita que sale al elegir mando (tools/mando.py)
with zipfile.ZipFile(f'{s}/{n}.vpk', 'w') as z:
    for a, f in L: z.writestr(zipfile.ZipInfo(a, T), open(f, 'rb').read(), zipfile.ZIP_DEFLATED, 9)
print(n, os.path.getsize(f'{s}/{n}.vpk'))
P
