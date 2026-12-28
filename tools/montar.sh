#!/bin/bash
# Hace el juego para la Vita, de principio a fin, desde tu copia de Steam. Uso, en WSL:
#   tools/montar.sh "CARPETA_DEL_JUEGO" [SALIDA]      SALIDA: flynn.vpk y datos/ (se copia a ux0:data/flynn). Por defecto, build/montado
# Variables: VITASDK (~/vitasdk) · VGL carpeta con lib/ e include/ de vitaGL, vitaShaRK, mathneon y vorbis ($VITASDK/arm-vita-eabi)
#   LETRAS carpeta con tipos de letra .ttf para el menu MODS (opcional) · N compilaciones a la vez (6)
# Se puede repetir: solo rehace lo que falta. El resultado lleva el juego traducido: es de uso propio, NO se publica.
P=$(cd "$(dirname "$0")/.." && pwd); T=$P/tools; J=$1; S=${2:-$P/build/montado}; B=~/flynn; V=~/vitasdk; mal() { echo "FALTA: $*"; F=1; }; F=
[ -n "$VITASDK" ] && [ ! -e $V ] && ln -s "$VITASDK" $V; L=${VGL:-$V/arm-vita-eabi}
[ -f "$J/Flynn Son of Crimson.exe" ] && [ -f "$J/data.win" ] || mal "la carpeta del juego: $J"
[ -x $V/bin/arm-vita-eabi-gcc ] || mal "VitaSDK en $V"
for x in gcc objdump python3; do command -v $x > /dev/null || mal "el programa $x"; done
python3 -c 'from PIL import Image' 2> /dev/null || mal "Pillow para Python (python3-pil)"
for x in vitaGL vitashark mathneon SceShaccCgExt vorbisfile vorbis ogg; do [ -f "$L/lib/lib$x.a" ] || mal "la biblioteca lib$x.a en $L/lib"; done
[ -n "$F" ] && exit 1
cmp() { [ "$(sha256sum "$1" | cut -c1-64)" = "$2" ] || { echo "$(basename "$1") no es el de la build 7784974 (1.1.0.0): no vale"; exit 1; }; }
cmp "$J/Flynn Son of Crimson.exe" ae2ff96a96eaa0e98ddf9b040c1551e554b1bd52ebf89bff86b7c16501d1cde8
VER="Steam 1.1.0.0 (build 7784974)" # la version admitida: numero para la pantalla de carga y SHA-256
cmp "$J/data.win" 1ba1193c4d18e4c26ef652c894f9e51c8303bc1684434ebb08df3f153df9e732
paso() { local n=$1 t=$(date +%s); shift; echo "== $n"; "$@" > $B/montar_$n.txt 2>&1 || { echo "FALLO en $n:"; tail -5 $B/montar_$n.txt; exit 1; }; echo "   $(( $(date +%s)-t )) s"; }
mkdir -p $B; ln -sfn "$P" $B/port; T=$B/port/tools # por este enlace, la carpeta puede llevar espacios en el nombre
set -o pipefail; mkdir -p $B/vgl $B/vita "$S/datos" "$S/app"
cp -u "$L"/lib/lib{vitaGL,vitashark,mathneon,SceShaccCgExt,vorbisfile,vorbis,ogg}.a $B/vgl/; cp -u "$L"/include/vitaGL.h $B/vgl/; cp -ru "$L"/include/{vorbis,ogg} $B/vgl/
[ -f $B/dis5.txt ] || paso desmontar bash $T/desensamblar.sh "$J/Flynn Son of Crimson.exe" $B
# lo ya traducido vale mientras no cambien estas herramientas
H=$(cat $T/{x86c,censo,plan_todo,traduce_todo}.py | md5sum); [ "$(cat $B/todo/hecho.md5 2>/dev/null)" = "$H" ] || { rm -f $B/todo/censo.pkl; SOLOC=1 paso traducir bash $T/juego_entero.sh; echo "$H" > $B/todo/hecho.md5; }
paso compilar bash $T/compila_vita.sh ${N:-6}; grep -q FALLO $B/montar_compilar.txt && { grep FALLO $B/montar_compilar.txt | head; exit 1; }
cp -u $T/usadas.txt $B/vita/usadas.txt; paso unir bash $T/enlaza_vita.sh "$S/app"
paso comprobar bash $T/comprueba_vita.sh; paso arte python3 $T/arte.py carga "$VER" "$S/app/carga.raw"; paso empaquetar bash $T/empaqueta.sh flynn "$S/app/eboot.bin" "$S"
# la 0.1.0 dejaba las laminas sin comprimir (.dxt): si no estan las nuevas (.laz) se rehacen los datos
[ -f "$S/datos/musica.dat" ] && [ -f "$S/datos/datos.bin" ] && ls "$S"/datos/tex/*.laz > /dev/null 2>&1 || paso datos python3 $T/convierte.py "$J" "$S/datos"
for f in "$S"/datos/tex/*.dxt; do [ -f "${f%.dxt}.laz" ] && rm "$f"; done
[ -n "$LETRAS" ] && [ ! -f "$S/datos/letras/lista.txt" ] && paso letras python3 $T/letras.py "$J/data.win" "$LETRAS" "$S/datos"
echo "LISTO: $S/flynn.vpk y $S/datos ($(du -sm "$S/datos" | cut -f1) MB)"
