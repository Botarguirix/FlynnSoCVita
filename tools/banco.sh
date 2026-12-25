#!/bin/bash
# Compila solo lo que ha cambiado y ejecuta el banco en partes paralelas (WSL).
# Uso: banco.sh CARPETA_C semilla_ini semilla_fin [funcion]
P="$(cd "$(dirname "$0")" && pwd)"; cd "$1" || exit 1; mkdir -p o32
cmp -s "$P/x86rt.h" x86rt.h || { cp "$P/x86rt.h" .; rm -f o32/*.o; }
cmp -s "$P/banco.c" banco.c && cmp -s "$P/motor_falso.h" motor_falso.h || { cp "$P/banco.c" "$P/motor_falso.h" .; rm -f o32/banco.o; }
F="-m32 -msse2 -mfpmath=sse -ffp-contract=off -fno-strict-aliasing -fno-pie -DX_IMAGEN_FIJA -DX_COBERTURA -w"
export F
ls *.c | xargs -P6 -I{} bash -c 'o=o32/$(basename {} .c).o; h=$(md5sum < {}); [ -f $o ] && [ "$(cat $o.md5 2>/dev/null)" = "$h" ] || { gcc $F -O1 -c {} -o $o 2>&1 | head -20; [ ${PIPESTATUS[0]} = 0 ] && echo "$h" > $o.md5; }'
gcc -m32 -no-pie o32/*.o -o banco -lm || exit 1
N=6; rm -f cov_*.bin
for i in $(seq 0 $((N-1))); do timeout 100 ./banco ../juego.exe raices.txt $2 $3 $i $N $4 > r$i.txt 2>&1 || echo "PARTE $i salio con codigo $?" >> r$i.txt & done; wait
grep -hE '^(PARTE|mmap|tls)' r?.txt
echo "--- diferencias por tipo"; grep -h '^DIF' r?.txt | sed 's/.*: \([a-z ]*\) fin.*/\1/' | sort | uniq -c
python3 - <<'Q'
import glob
c=None
for f in glob.glob('cov_*.bin'):
    b=int.from_bytes(open(f,'rb').read(),'little'); c=b if c is None else c|b
if c is not None: print('cobertura: %d de %s bloques'%(bin(c).count('1'),open('bloques.txt').read()))
Q
