#!/bin/bash
# X=-DX_VER compila con comprobaciones (pila y direcciones alineadas).
# Compila el C traducido para el PC (WSL), solo lo que ha cambiado. Uso: compila_todo.sh CARPETA_C [carpeta_C...]
P=$(cd "$(dirname "$0")" && pwd)
for d in "$@"; do mkdir -p $d/o; for f in $d/*.c; do m=$( (cat $f $P/x86rt.h; echo "$X") | md5sum | cut -c1-32); o=$d/o/$(basename $f .c); [ "$(cat $o.md5 2>/dev/null)" = $m ] && [ -f $o.o ] || echo "$f $o $m"; done
  for o in $d/o/*.o; do [ -f $o ] && [ ! -f $d/$(basename $o .o).c ] && rm -f $o ${o%.o}.md5; done; done | xargs -r -P7 -L1 sh -c 'timeout 600 gcc -m32 -O1 -msse2 -mfpmath=sse -fno-pie -falign-functions=16 -fno-strict-aliasing -fno-math-errno -ffp-contract=off -w -DX_TODO -DX_IMAGEN_FIJA -I'$P' '"$X"' $([ $(stat -c%s $0) -gt 3500000 ] && echo -O0) -c $0 -o $1.o && echo $2 > $1.md5 || echo "FALLO $0"'
