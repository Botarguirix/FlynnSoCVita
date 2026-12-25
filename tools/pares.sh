#!/bin/bash
# Compara el juego original con el traducido (original bloqueado) en varias partidas. Uso, en WSL: pares.sh [escenario...]
# BIN=carpeta: otro ejecutable traducido. REUSA=1: aprovecha las huellas del original ya guardadas. LIMITE=segundos por partida.
# Necesita ~/flynn/r/orig y ~/flynn/r/solo ya compilados con arranque.sh. Compara la huella de cada frame y las partidas guardadas.
B=~/flynn; cd $B/r; export VER=1
azar() { python3 - $1 $2 $3 <<'P'
import random,sys
s,a,b=map(int,sys.argv[1:]); r=random.Random(s); f=a; o=[]
while f<b:
    d=r.choice([3,6,12,30,60]); o.append('%d:%s:%d'%(f,r.choices(['RIGHT','LEFT','UP','DOWN','A','B','X','Y','RT','LT','LB','RB','START'],[30,10,5,5,20,8,15,8,4,2,2,2,1])[0],d)); f+=r.choice([2,5,9,20])
print(','.join(o))
P
}
corre() { # escenario modo
  local e=$1 m=$2 d=p_$1_$2 F G K; case $e in
    largo) F=6000; K=100:A:5:2400,2500:RIGHT:400,2540:A:12:5900,2560:X:5:5900,2920:RIGHT:5900;;
    sigue) F=4000; G=g1; K=100:A:5:1500,1520:RIGHT:900,1540:A:10:3900,1550:X:5:3900,2500:LEFT:300,2900:RIGHT:900;;
    azar*) F=3600; G=g1; [ $((${e#azar} % 2)) = 1 ] && G=; K=100:A:5:2000,$(azar ${e#azar} 1200 3550);;
    menus) F=2500; K=$(azar 77 60 2450 | sed 's/RIGHT/DOWN/g;s/LEFT/UP/g');; esac
  rm -rf $d; mkdir -p $d; [ -n "$G" ] && cp -r $B/$G $d/guardar || mkdir -p $d/guardar; cd $d
  [ $m = solo ] && export SOLO=1 || unset SOLO; local b=$m; [ $m = solo ] && b=${BIN:-solo}; PULSA=$K timeout -k 2 ${LIMITE:-100} ../$b/arranque $B/juego.exe $B/juego $PWD/guardar $F 99999 > log.txt 2>&1; echo $? > rc; }
for e in "${@:-largo}"; do ([ -n "$REUSA" ] && [ -f p_${e}_orig/huella.txt ] || corre $e orig) & (corre $e solo) & wait
python3 - $e <<'P'
import sys,os,hashlib
e=sys.argv[1]; H=[]; G=[]
for m in ('orig','solo'):
    d='p_%s_%s'%(e,m); H.append(dict(l.split() for l in open(d+'/huella.txt') if len(l.split())==2)); g={}
    for r,_,fs in os.walk(d+'/guardar'):
        for f in fs: g[os.path.relpath(os.path.join(r,f),d)]=hashlib.md5(open(os.path.join(r,f),'rb').read()).hexdigest()
    G.append(g)
a,b=H; k=[f for f in a if f in b]; x=[int(f) for f in k if a[f]!=b[f]]
print('%-7s orig %d frames (rc %s), traducido %d (rc %s); distintos %d %s; huellas unicas %d; partidas guardadas %s (%d)'%(e,len(a),open('p_%s_orig/rc'%e).read().strip(),len(b),open('p_%s_solo/rc'%e).read().strip(),len(x),x[:5],len(set(a.values())),'iguales' if G[0]==G[1] else 'DISTINTAS',len(G[0])))
P
grep -aE "^(FALTA|PARADA|SENAL|longjmp|SIN HACER|EXCEPCION|funciones)" p_${e}_solo/log.txt | sort | uniq -c | head -4; done
