#!/bin/bash
# Desensambla .text en tramos paralelos. Se ejecuta en WSL. Uso: desensamblar.sh EXE DESTINO
# Todo lo que genera deriva del juego: queda fuera del repositorio.
set -e
EXE="$1"; OUT="$2"; mkdir -p "$OUT"; cp -n "$EXE" "$OUT/juego.exe"; cd "$OUT"
LO=$((0x401000)); HI=$((0x401000 + $(objdump -h juego.exe | awk '$2==".text"{print "0x"$3}')))
N=6; P=$(( (HI-LO)/N + 1 ))
for i in $(seq 0 $((N-1))); do
  A=$((LO+i*P)); B=$((A+P+32)); [ $B -gt $HI ] && B=$HI
  objdump -d -M intel --no-show-raw-insn --start-address=$A --stop-address=$B juego.exe | grep -E '^ +[0-9a-f]+:' > dis$i.txt &
done; wait
ls -la dis*.txt | awk '{print $5,$9}'
