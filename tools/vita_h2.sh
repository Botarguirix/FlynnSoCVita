#!/bin/bash
# Sube, instala y ejecuta la medida H2 en la consola reservada (Git Bash). Uso: vita_h2.sh LANZADOR_WSL VPK CARPETA_RESULTADOS
export MSYS_NO_PATHCONV=1; A="$1"; V="$(cygpath -am "$2")"; R="$(cygpath -am "$3")"; mkdir -p "$3"
w() { echo "/mnt/$(echo "${1:0:1}" | tr A-Z a-z)${1:2}"; }; a() { wsl.exe -e bash -lc "timeout ${T:-60} $A $*" 2>/dev/null; }
N=h2-$(date +%H%M%S).vpk
a system snapshot | grep -q '"foreground":{"kind":"none"' || { echo "la consola tiene algo abierto: no toco nada"; exit 1; }
T=110 a fs upload --yes "$(w "$V")" ux0:data/flynn/$N | tail -c 200; echo; a fs list ux0:data/flynn | grep -q "$N" || { echo "la subida no ha llegado"; exit 1; }
T=110 a app install --yes ux0:data/flynn/$N --timeout 100 | tail -c 200; echo
a app launch FLYNMED01 | tail -c 200; echo
