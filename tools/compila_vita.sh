#!/bin/bash
# Compila para Vita el C del juego entero (solo lo cambiado). Uso, en WSL: compila_vita.sh [procesos]. Salida: ~/flynn/vita/*.o. Deriva del juego: no se publica.
P=$(cd "$(dirname "$0")" && pwd); export PATH=~/vitasdk/bin:$PATH; cd ~/flynn; mkdir -p vita
export OPT="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -mthumb -O2 -ffp-contract=off -fno-strict-aliasing -fno-tree-vectorize -ffunction-sections -w -I$P -DX_TODO -DTRADUCIDO"
C=$(cat $P/x86rt.h <(echo "${OPT/"-I$P "/}") | md5sum) # sin la carpeta: moverla no obliga a repetir
{ for d in c m g; do for f in todo/$d/t[0-9]*.c; do o=vita/$d$(basename $f .c); h=$( (cat $f; echo "$C") | md5sum | cut -c1-32); [ "$(cat $o.md5 2>/dev/null)" = $h ] && [ -f $o.o ] || echo "$(stat -c%s $f) $f $o $h"; done; done; } | sort -rn | cut -d' ' -f2- > vita/lista.txt # los grandes primero
echo "por compilar: $(wc -l < vita/lista.txt)"
# los de mas de 2,5 MB son funciones enormes de datos que corren una vez: con -O2 tardan 20 minutos
xargs -r -P${1:-6} -L1 bash -c '[ $(stat -c%s $0) -gt 2500000 ] && OPT="$OPT -O1"; arm-vita-eabi-gcc $OPT -c $0 -o $1.t.o 2>$1.err && mv $1.t.o $1.o && echo $2 > $1.md5 || { echo "FALLO $0"; head -3 $1.err; }' < vita/lista.txt
echo "hechos: $(ls vita/*.o | wc -l)"
