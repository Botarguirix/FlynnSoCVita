# Flynn: Son of Crimson PSVITA 1.00

**ULTRA IA VIBECODED!** Port nativo de *Flynn: Son of Crimson* para PS Vita, hecho con IA (Claude).

⚠️ **No hay VPK para descargar.** Llevaría el juego traducido. Aquí está el **convertidor**: genera tu VPK desde tu propia copia de Steam. No apoya la piratería, y lo que genera es solo para ti.

## Qué cambia
- Primera versión sin la marca de prueba. El juego es el mismo que en la 0.2.2-alpha.
- **Créditos:** ya no se dibuja el texto que queda fuera de la pantalla. En una Vita a 444 MHz, una versión con atajos nativos pasó de unos 3–4 fps a 60 casi todo el recorrido, con parones de menos de un segundo al cargar imágenes. **Lo que genera el convertidor va sin atajos:** en Vita3K trabaja el doble en los créditos, así que mejorará mucho pero probablemente sin llegar a 60. No se ha medido en la consola.

## Si vienes de una versión anterior
Repite la conversión e instala el VPK. Desde la 0.1.0 o la 0.2.0, borra además `ux0:data/flynn/tex/` en la Vita y copia los datos nuevos. Tu partida (`guardar/`) no se toca.

## Cómo se usa
1. Necesitas Windows con WSL (Ubuntu), VitaSDK y el juego de Steam (App ID 737520, **build 7784974, versión 1.1.0.0**; se comprueba por SHA-256).
2. Descomprime `FlynnSoCVita-1.00-convertidor.zip` y haz doble clic en `CONVERTIR.bat`. Tarda alrededor de una hora. Si falta algo, dice qué instalar.
3. De `build/personal/`: copia lo que hay dentro de `datos/` a `ux0:data/flynn/` e instala `flynn.vpk` con VitaShell.

La Vita necesita HENkaku/HENlo, `libshacccg.suprx`, [DMR](https://github.com/GrapheneCt/DMR), [CapUnlocker](https://github.com/GrapheneCt/CapUnlocker) y espacio para los datos.

## Problemas conocidos
- Los botones L y R de la consola aún no se han comprobado pulsándolos a mano: si alguno no responde, avisa.
- Las salas muy cargadas van más lentas: con atajos nativos, 3 iban a 46–52 fps a 444 MHz; sin ellos no se ha medido.
- Una Vita se quedó colgada una vez al guardar con una versión de pruebas anterior. Se cambió el guardado y no se ha repetido.
- **Nadie ha jugado aún la partida entera a mano**, ni ha probado el táctil con el dedo: las pruebas son automáticas.

## English
Native PS Vita port, AI-made. **There is no VPK to download**, because it would contain the translated game. This is the **converter**: it builds your own VPK from your own Steam copy (App ID 737520, build 7784974, checked by SHA-256). You need Windows with WSL (Ubuntu) and VitaSDK. Unzip, double-click `CONVERTIR.bat`, copy `datos/` to `ux0:data/flynn/` and install `flynn.vpk`.

**New:** first release without the alpha tag; same game as 0.2.2-alpha. Off-screen text is no longer drawn in the end credits. On a console, a build with native shortcuts went from about 3–4 fps to 60 for most of their length. The converter builds without those shortcuts: much better than before, but probably below 60 (not measured on a console). **Coming from an earlier version:** convert again and install the VPK; from 0.1.0 or 0.2.0, also delete `ux0:data/flynn/tex/` and copy the new data. **Known issues:** very busy rooms run slower (not measured without the shortcuts), the physical L and R buttons have not been checked by hand yet, and nobody has played the whole game by hand yet.
