#!/bin/bash
# Lo que ejecuta CONVERTIR.bat: busca el juego en Steam, llama a montar.sh y deja todo listo para copiar. Uso, en WSL: convertir.sh [CARPETA_DEL_JUEGO]
# No descarga ni instala nada: si falta algo, dice que orden escribir. Registro: build/convertir.log
P=$(cd "$(dirname "$0")/.." && pwd); mkdir -p "$P/build"; exec > >(tee "$P/build/convertir.log") 2>&1
N="Flynn Son of Crimson"; J=$1; case "$J" in ?:*) J=$(wslpath -u "$J");; esac
if [ -z "$J" ]; then # la carpeta de Steam y las bibliotecas que tenga en otros discos
  for d in /mnt/?; do for s in "$d/Program Files (x86)/Steam" "$d/Steam" "$d/SteamLibrary"; do
    [ -f "$s/steamapps/common/$N/data.win" ] && J="$s/steamapps/common/$N"
    [ -f "$s/steamapps/libraryfolders.vdf" ] && while IFS= read -r l; do
      l=$(wslpath -u "${l//\\\\/\\}" 2> /dev/null); [ -f "$l/steamapps/common/$N/data.win" ] && J="$l/steamapps/common/$N"
    done < <(tr -d '\r' < "$s/steamapps/libraryfolders.vdf" | sed -n 's/.*"path"[^"]*"\(.*\)"/\1/p')
  done; done
fi
if [ ! -f "$J/data.win" ]; then
  read -rp "No encuentro el juego. Pega aqui su carpeta (Steam > Administrar > Ver archivos locales): " J; J=${J//\"/}; case "$J" in ?:*) J=$(wslpath -u "$J");; esac
fi
echo "Juego: $J"; echo "Tarda alrededor de una hora la primera vez. Si se corta, vuelve a abrirlo: sigue donde estaba."
[ -z "$LETRAS" ] && [ -d "$P/recursos/letras" ] && export LETRAS=$P/recursos/letras
[ -z "$VITASDK" ] && [ ! -e ~/vitasdk ] && [ -d /usr/local/vitasdk ] && export VITASDK=/usr/local/vitasdk # sitio normal de vdpm
if ! bash "$P/tools/montar.sh" "$J" "$P/build/montado"; then
  echo; echo "No se ha podido terminar. Lo que falte se instala desde Ubuntu:"
  echo "  sudo apt install gcc binutils python3 python3-pil git cmake curl"
  echo "  VitaSDK y sus bibliotecas: https://vitasdk.org (despues, en la carpeta vdpm: ./vdpm vitaGL vitaShaRK libmathneon SceShaccCgExt libvorbis libogg)"
  exit 1
fi
rm -rf "$P/build/montado/app"
printf '%s\r\n' "Flynn: Son of Crimson para PS Vita, hecho desde tu copia. SOLO PARA TI: no lo compartas." "" \
  "1. Copia TODO lo que hay dentro de 'datos' a ux0:data/flynn/ en la Vita." "2. Instala flynn.vpk con VitaShell." \
  "3. La Vita necesita libshacccg.suprx y los plugins DMR y CapUnlocker." "4. Abre el juego. El menu MODS esta en el titulo y en la pausa." "" \
  "SHA-256 de flynn.vpk: $(sha256sum "$P/build/montado/flynn.vpk" | cut -c1-64)" > "$P/build/montado/LEEME.txt"
echo; echo "HECHO. Mira build/montado: flynn.vpk, datos y LEEME.txt"
