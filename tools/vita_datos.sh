#!/bin/bash
# Sube a la consola reservada los datos convertidos del juego que aun no esten con su tamano (~700 MB, ~25 min). Uso, en WSL:
#   vita_datos.sh LANZADOR_DEL_AGENTE [CARPETA_DE_DATOS]     Los datos derivan del juego: solo para consolas propias.
AG=$1; D=${2:-$(cd "$(dirname "$0")/.." && pwd)/work/vita3k/fs/ux0/data/flynn}
a() { timeout ${T:-90} bash "$AG" "$@" 2>&1 | sed -E 's/[0-9]{1,3}(\.[0-9]{1,3}){3}/<ip>/g'; }
for d in "" /tex /sombras /letras /guardar; do a fs mkdir ux0:data/flynn$d | grep -oE '"status":"[a-z_]+"' | head -1; done
for sub in . sombras letras tex; do
  L=$(a fs list --limit 500 --human ux0:data/flynn$([ $sub = . ] || echo /$sub))
  for f in $(cd "$D/$sub"; ls -S -r); do
    [ -f "$D/$sub/$f" ] || continue
    case $f in huella*|tour.txt|ordenes.txt|sinmods|registro.txt|tope.txt|pulsa.txt|verboso|dibujos|sinrecorte|sinespera|doble|mudo|pasos) continue;; esac
    n=$(stat -c%s "$D/$sub/$f"); echo "$L" | grep -q "^$f.* $n B" && continue
    p=$([ $sub = . ] && echo $f || echo $sub/$f); s=$(date +%s)
    for intento in 1 2 3 4; do
      out=$(T=900 a fs upload --yes --overwrite --skip-hash "$D/$p" ux0:data/flynn/$p)
      echo "$out" | grep -q '"complete":true' && break
      echo "reintento $intento $p: $(echo "$out" | grep -oE 'UNKNOWN_CA|"name":"[a-z_]+"|timed out' | head -1)"; sleep 20; a session connect | tail -c 60
    done
    echo "$out" | grep -q '"complete":true' || { echo "FALLO $p $(echo "$out" | tail -c 300)"; exit 1; }
    echo "OK $p $n $(( $(date +%s)-s ))s"
  done
done
echo SUBIDA_TERMINADA
