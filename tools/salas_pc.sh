#!/bin/bash
# Recorre salas en el PC en varios procesos cortos a la vez (en el PC las texturas no se sueltan: cada proceso, pocas salas).
# Uso, en WSL: salas_pc.sh MODO CARPETA [PROCESOS]     MODO: solo (traducido) u orig.  BIN=carpeta de ~/flynn/r; TOUR=opciones; SALAS="..."; TANDA=salas por proceso
M=$1; D=~/flynn/r/$2; N=${3:-5}; B=~/flynn; rm -rf $D; mkdir -p $D; export VER=0 B D TOUR BIN; [ $M = solo ] && export SOLO=1
SALAS=${SALAS:-$(seq 0 342 | grep -vxE "7|8")}
una() { mkdir -p $D/$1/guardar; cd $D/$1; TOUR="salas=$2 ${TOUR:-foto=80}" timeout -k 2 ${LIMITE:-90} $B/r/${BIN:-mods}/arranque $B/juego.exe $B/juego $PWD/guardar 9999999 9999999 > log.txt 2>&1; echo "rc $?" >> log.txt; }; export -f una
echo $SALAS | tr ' ' '\n' | xargs -n${TANDA:-9} | tr ' ' ',' | awk '{print NR, $1}' | xargs -P$N -L1 bash -c 'una $0 $1'
echo "salas hechas: $(grep -ahE "^\[recorrido\] [0-9]+/" $D/*/log.txt | wc -l)"; tail -qn1 $D/*/log.txt | sort | uniq -c
