#!/bin/bash
# Hace el VPK de prueba (Git Bash). Uso: empaqueta.sh NOMBRE EBOOT. Lleva el juego traducido: es de uso propio, NO se publica.
# Todo va comprimido: el instalador del agente rechaza (-4) los VPK con alguna pieza guardada sin comprimir, y vita-pack-vpk hace eso con los PNG pequenos.
set -e; P=$(cd "$(dirname "$0")/.." && pwd -W); py -3.12 -I - "$P" "$1" "$2" <<'P'
import sys, zipfile, os
p, n, e = sys.argv[1:]; A = p + '/recursos/sce_sys/'; T = (2026, 12, 25, 10, 0, 0)
L = [('sce_sys/param.sfo', p + '/work/vita3k/fs/ux0/app/FLYN00001/sce_sys/param.sfo'), ('eboot.bin', e)]
L += [('sce_sys/' + f, A + f) for f in ('icon0.png', 'pic0.png', 'livearea/contents/bg.png', 'livearea/contents/startup.png', 'livearea/contents/template.xml')]
with zipfile.ZipFile(f'{p}/build/{n}.vpk', 'w') as z:
    for a, f in L: z.writestr(zipfile.ZipInfo(a, T), open(f, 'rb').read(), zipfile.ZIP_DEFLATED, 9)
print(n, os.path.getsize(f'{p}/build/{n}.vpk'))
P
