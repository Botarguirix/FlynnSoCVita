#!/bin/bash
# Une el juego traducido con la capa de la Vita y hace el paquete. Uso, en WSL: enlaza_vita.sh DESTINO. El resultado deriva del juego: no se publica.
set -e; P=$(cd "$(dirname "$0")/.." && pwd); V=~/vitasdk; export PATH=$V/bin:$PATH; O="$(cd "$1" && pwd)"; cd ~/flynn; mkdir -p vita/capa
F="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -mthumb -O2 -ffp-contract=off -fno-strict-aliasing -w -D_GNU_SOURCE -DX_TODO -DTRADUCIDO -I$P/tools -I$P/src/plataforma -Ivgl"
for f in $P/src/plataforma/{win32,hilos,d3d,comun,gancho,nativas,mezcla,gml,recorrido,mods,letra}.c $P/src/vita/*.c; do n=vita/capa/$(basename $f .c); arm-vita-eabi-gcc $F -c $f -o $n.o & done; wait
python3 $P/tools/junta_vita.py todo vita/junta.S m c g; arm-vita-eabi-gcc -c vita/junta.S -o vita/capa/junta.o
# las funciones que se usan jugando (vita/usadas.txt, sale de arranque.c con X_COBERTURA) van juntas: menos esperas a la memoria
U=; if [ -f vita/usadas.txt ]; then { echo ".text : {"; sed 's/.*/ *(.text.F_& .text.O_&)/' vita/usadas.txt; echo "}"; } > vita/orden.txt; U=-Wl,--section-ordering-file=vita/orden.txt; fi
arm-vita-eabi-gcc $U -Wl,--wrap=__sfp -Wl,-q -Wl,--pic-veneer -Wl,-z,nocopyreloc -o vita/flynn.elf vita/capa/*.o $(ls vita/[cmg]t*.o | grep -v '\.t\.o') -Lvgl -Wl,--start-group -lvorbisfile -lvorbis -logg -lvitaGL -lvitashark -lSceShaccCgExt -lSceShaccCg_stub -lmathneon -lSceGxm_stub -lSceDisplay_stub -lSceAppMgr_stub -lSceAppUtil_stub -lSceKernelDmacMgr_stub -lSceCommonDialog_stub -lSceRtc_stub -ltaihen_stub -lSceCtrl_stub -lSceTouch_stub -lScePower_stub -lSceAudio_stub -lSceSysmem_stub -lSceProcessmgr_stub -lSceLibKernel_stub -lSceKernelThreadMgr_stub -lpthread -lstdc++ -lm -lc -Wl,--end-group 2>&1 | grep -E "undefined|error|multiple" | sort | uniq -c | head -40
arm-vita-eabi-size vita/flynn.elf; arm-vita-eabi-strip -g vita/flynn.elf -o vita/flynn_s.elf; vita-elf-create vita/flynn_s.elf vita/flynn.velf > /dev/null; vita-make-fself -c vita/flynn.velf vita/eboot.bin
vita-mksfoex -s TITLE_ID=FLYN00001 -d ATTRIBUTE2=12 "Flynn: Son of Crimson" vita/param.sfo; ls -la vita/flynn.elf vita/eboot.bin; mkdir -p "$O/sce_sys"; cp vita/eboot.bin "$O"/; cp vita/param.sfo "$O/sce_sys/"
