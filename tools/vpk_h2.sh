#!/bin/bash
# Compila la medida H2 para la Vita (Git Bash). Solo recompila lo cambiado. El VPK lleva datos del juego: nunca publicarlo.
set -e; cd "$(dirname "$0")/.."; export PATH=/c/vitasdk/bin:$PATH; W=work/h2; mkdir -p $W/o build
cp tools/x86rt.h tools/motor_falso.h src/medida_h2.c $W/c/
export F="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -mthumb -O2 -ffp-contract=off -fno-strict-aliasing -fno-tree-vectorize -w -I."
cd $W/c; ls *.c | xargs -P5 -I{} bash -c 'o=../o/$(basename {} .c).o; h=$(cat {} x86rt.h $([ {} = medida_h2.c ] && echo motor_falso.h) | md5sum); [ -f $o ] && [ "$(cat $o.md5 2>/dev/null)" = "$h" ] || { arm-vita-eabi-gcc $F -c {} -o $o && echo "$h" > $o.md5 && echo "compilado {}"; }'
cd ..; arm-vita-eabi-gcc -Wl,-q o/*.o -o h2.elf -lm -lSceDisplay_stub -lSceCtrl_stub -lSceSysmem_stub -lSceProcessmgr_stub -lScePower_stub -lSceLibKernel_stub
arm-vita-eabi-strip -g h2.elf -o h2s.elf; vita-elf-create h2s.elf h2.velf; vita-make-fself -c h2.velf eboot.bin
vita-mksfoex -s TITLE_ID=FLYNMED01 "Flynn medida H2" param.sfo
vita-pack-vpk -s param.sfo -b eboot.bin -a datos.bin=datos.bin -a casos.txt=casos.txt ../../build/flynn_medida_h2.vpk
arm-vita-eabi-size h2.elf; ls -l ../../build/*.vpk; sha256sum ../../build/flynn_medida_h2.vpk
