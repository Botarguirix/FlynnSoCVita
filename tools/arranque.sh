#!/bin/bash
# Compila y arranca el banco del motor en WSL. Uso: arranque.sh NOMBRE [CARPETA_C...]   (sin carpetas: codigo original)
# Variables: PULSA, F (frames), C (captura cada), T (segundos), VER, PERFIL, DIBUJOS, TRAD, NOTRAD, EXTERNAS, G (partida guardada de la que partir)
P=$(cd "$(dirname "$0")/.." && pwd); N=$1; shift; B=~/flynn; J="/mnt/c/Program Files (x86)/Steam/steamapps/common/Flynn Son of Crimson"
[ -f $B/juego/data.win ] || { mkdir -p $B/juego; cp "$J"/*.win "$J"/*.dat "$J"/*.ini $B/juego/; }
mkdir -p $B/r/$N; cd $B/r/$N; O=; D=; for d in "$@"; do O="$O $(ls $B/todo/$d/o/t[0-9]*.o)"; D="-DTRADUCIDO -DX_TODO"; done
# el indice (junta.o) cuesta mas de un minuto: solo si cambio algun trozo o la lista de carpetas
nueva=$(ls -t $B/todo/junta.txt $O $P/tools/junta.py 2>/dev/null | head -1); [ "$nueva" = "$B/todo/junta.txt" ] && [ "$(cat $B/todo/junta.txt 2>/dev/null)" = "$*" ] && LISTA=1
[ -n "$D" ] && [ -z "$LISTA" ] && { python3 $P/tools/junta.py $B/todo "$@" > /dev/null || { echo "FALLO junta.py"; exit 1; }; echo "$*" > $B/todo/junta.txt; }; [ -n "$D" ] && O="$O $B/todo/junta.o"
# solo se recompila lo cambiado, en paralelo; con [SOLOCOMP=1] no se arranca
Q="-m32 -O2 -g -msse2 $X -mfpmath=sse -no-pie -fno-pie -fno-strict-aliasing -w $D -DX_IMAGEN_FIJA -I$P/tools -I$P/src/plataforma"; OB=$B/r/obj_$(echo "$Q" | md5sum | cut -c1-8); mkdir -p $OB; : > gcc.txt; LI=
NU=$(ls -t $P/src/plataforma/*.h $P/tools/*.h | head -1); for f in $P/tools/arranque.c $P/src/plataforma/{win32,d3d,raster,hilos,comun,gml,recorrido,mods,letra}.c $([ -n "$D" ] && echo $P/src/plataforma/{gancho,mezcla}.c $(ls $P/local/nativas.c 2>/dev/null)); do n=$OB/$(basename $f .c).o; LI="$LI $n"; [ $n -nt $f ] && [ $n -nt $NU ] || { rm -f $n; gcc $Q -c $f -o $n >> gcc.txt 2>&1 & }; done; wait
gcc -m32 -no-pie $LI $O -Wl,-Ttext-segment=0x10000000 -o arranque -lm -lpthread >> gcc.txt 2>&1 || { grep -E "error|undefined" gcc.txt | head; exit 1; }; [ -n "$SOLOCOMP" ] && exit 0
rm -rf guardar; if [ -n "$G" ]; then cp -r $B/$G guardar; else mkdir guardar; fi; rm -f f*.ppm
VER=${VER:-1} time timeout -k 2 ${T:-30} ./arranque $B/juego.exe ${JUEGO:-$B/juego} $PWD/guardar ${F:-120} ${C:-9999} > log.txt 2>&1; echo "salida $?"; grep -avE "^(Texture|textura|  entrada|sombreador|GetProc|LoadLib|LLAMADAS)" log.txt | tail -${L:-12} | cut -c1-300
if grep -aq ^PILAC log.txt; then echo "funciones C:" $(addr2line -f -e arranque $(grep -a ^PILAC log.txt | head -1 | cut -d' ' -f2-) | grep -vE '^/|^\?|:\?|^(main|llama|call_x86|puente)' | uniq | head -${LF:-24}); fi
