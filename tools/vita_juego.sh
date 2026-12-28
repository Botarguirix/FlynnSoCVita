#!/bin/bash
# Lanza el juego en la consola reservada con botones grabados, saca capturas y baja el registro. Uso, en WSL:
#   vita_juego.sh LANZADOR_DEL_AGENTE CARPETA_SALIDA FRAMES [huellas] [guion_de_botones]
# FOTOS=N: el juego guarda una foto cada N frames (vale si falla la captura del agente). CADA=segundos entre capturas (8). SINESPERA=1: sin esperar al refresco, para medir lo que cuesta un frame.
# No toca nada si la consola tiene otra aplicacion abierta.
AG=$1; O=$2; F=$3; H=$4; G=${5:-100:A:5:2400,2500:RIGHT:400,2540:A:12:5900,2560:X:5:5900,2920:RIGHT:5900}
mkdir -p "$O"; V=ux0:data/flynn
a() { timeout ${T:-60} bash "$AG" "$@" 2>&1 | sed -E 's/[0-9]{1,3}(\.[0-9]{1,3}){3}/<ip>/g'; }
# "app running" es mas ligero que "system snapshot" (que a veces se atasca); si no contesta, tampoco se toca nada
libre() { local r; r=$(a app running); echo "$r" | grep -q '"entry_count":0,"complete":true'; }
libre || { echo "la consola tiene algo abierto o no contesta: no toco nada"; exit 1; }
# cada prueba empieza sin partida guardada (la de pruebas; la de verdad, en guardar/, no se toca)
a fs list --limit 100 --human $V | grep -qE '^guardar_pruebas[[:space:]]' && a fs trash --yes $V/guardar_pruebas | tail -c 80
printf '%s %s' "$F" "${FOTOS:-0}" > "$O/tope.txt"; printf '%s' "$G" > "$O/pulsa.txt"; printf 'x' > "$O/huellas"
for f in tope.txt pulsa.txt; do a fs upload --yes --overwrite "$O/$f" $V/$f | grep -q '"complete":true' || { echo "no sube $f"; exit 1; }; done
L=$(a fs list --limit 100 --human $V)
if [ "$H" = huellas ]; then echo "$L" | grep -qE '^huellas[[:space:]]' || a fs upload --yes "$O/huellas" $V/huellas | tail -c 80
else echo "$L" | grep -qE '^huellas[[:space:]]' && a fs move --yes $V/huellas $V/huellas_off_$(date +%H%M%S) | tail -c 80; fi
if [ -n "$SINESPERA" ]; then echo "$L" | grep -qE '^sinespera[[:space:]]' || a fs upload --yes "$O/huellas" $V/sinespera | tail -c 80
else echo "$L" | grep -qE '^sinespera[[:space:]]' && a fs move --yes $V/sinespera $V/sinespera_off_$(date +%H%M%S) | tail -c 80; fi
# TOUR="salas=9-342 quieto=20 mono=90": recorrido por las salas; ORDENES="150:sala 13;...": ordenes de prueba
for p in "tour.txt:$TOUR" "ordenes.txt:$ORDENES"; do f=${p%%:*}; c=${p#*:}; [ -n "$c" ] || { echo "$L" | grep -qE "^$f[[:space:]]" && a fs trash --yes $V/$f | tail -c 80; continue; }
  [ $f = tour.txt ] && c="$c vez=$(date +%s)" # el agente no vuelve a subir un archivo identico a otro anterior, aunque ya se borrara
  printf '%s' "$c" > "$O/$f"; a fs upload --yes --overwrite "$O/$f" $V/$f | grep -q '"complete":true' || { echo "no sube $f"; exit 1; }; done
a screen on | tail -c 100; echo
a app launch FLYN00001 | tail -c 200; echo; t0=$(date +%s); n=0
# sigue abierto mientras sea la aplicacion delantera; si se cierra mal, la consola la deja colgada: se nota porque deja un volcado
volcados() { a fs list --limit 40 --sort-by modified --order desc --human ux0:data | grep -oE '^psp2core[^ ]+' | sort; }
V0=$(volcados)
while :; do sleep ${CADA:-8}; n=$((n+1)); R=$(a app running); echo "$R" | grep -q '"status":"ok"' && ! echo "$R" | grep -q FLYN00001 && break
  nuevo=$(comm -13 <(echo "$V0") <(volcados)); [ -n "$nuevo" ] && { echo "SE HA CERRADO MAL: $nuevo"; a fs download "ux0:data/$(echo "$nuevo" | head -1)" "$O/core.psp2dmp" | tail -c 80; a app close FLYN00001 | tail -c 80; break; }
  T=30 a screen capture --output "$O/cap$(printf %02d $n).jpg" | tail -c 60; echo " t=$(( $(date +%s)-t0 ))s"
  [ $(( $(date +%s)-t0 )) -gt ${TOPE_S:-400} ] && { echo "SIN TERMINAR: la cierro"; a app close FLYN00001 | tail -c 100; break; }; done
echo "duracion $(( $(date +%s)-t0 )) s"
# se retiran los archivos de prueba: si no, al abrir el juego a mano se jugaria solo
for f in tour.txt ordenes.txt pulsa.txt tope.txt huellas verhuella sinespera; do a fs list --limit 100 --human $V | grep -qE "^$f[[:space:]]" && a fs trash --yes $V/$f | grep -q '"status":"ok"' || true; done
a fs list --limit 100 --human $V | grep -E "registro|huella"
for f in registro.txt $([ "$H" = huellas ] && echo huella.txt); do rm -f "$O/$f"; a fs download $V/$f "$O/$f" | tail -c 80; echo; done
ls -l "$O" | tail -n +2 | awk '{print $5, $9}' | head -40
