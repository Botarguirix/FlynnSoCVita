#!/bin/bash
# El juego traducido no puede llevar escrituras que exijan datos alineados (vst1.64 [r0:64]...): la Vita se cierra y Vita3K no lo nota. Uso: comprueba_vita.sh [elf]
export PATH=~/vitasdk/bin:$PATH; n=$(arm-vita-eabi-objdump -d --no-show-raw-insn ${1:-$HOME/flynn/vita/flynn.elf} | awk '/^[0-9a-f]+ </{f=$2} /:(64|128|256)\]/{if (f ~ /[FO]_[0-9a-f]+/) n++} END{print n+0}')
echo "accesos alineados en el codigo del juego: $n"; [ "$n" = 0 ]
