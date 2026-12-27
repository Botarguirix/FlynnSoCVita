#!/bin/bash
# Traduce y compila (para PC) el juego entero. Uso, en WSL y tras desensamblar.sh: juego_entero.sh
# CENSO=1 rehace la lista de funciones (~2 min); SINPLAN=1 aprovecha la seleccion ya hecha. Todo lo generado deriva del juego: no se publica.
P=$(cd "$(dirname "$0")" && pwd); cd ~/flynn || exit 1; mkdir -p todo
paso() { local s=$1; shift; python3 "$@" > todo/$s.txt 2>&1 || { echo "FALLO $s"; tail -3 todo/$s.txt; exit 1; }; tail -2 todo/$s.txt | cut -c1-300; }
[ -n "$CENSO" ] || [ ! -f todo/censo.pkl ] && paso censo $P/censo.py . todo/censo.pkl
[ -n "$SINPLAN" ] || paso plan $P/plan_todo.py . todo/censo.pkl todo/plan.pkl
paso tr_m $P/traduce_todo.py . todo/plan.pkl todo/m 1b0b7f0 1d77000
paso tr_c $P/traduce_todo.py . todo/plan.pkl todo/c 1d77000 1db9000
paso tr_g $P/traduce_todo.py . todo/plan.pkl todo/g 0 1b0b7f0
[ -n "$SOLOC" ] && exit 0 # para la Vita no hace falta la version de PC
cd todo && bash $P/compila_todo.sh m c g
