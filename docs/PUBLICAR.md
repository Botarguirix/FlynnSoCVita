# Flynn: Son of Crimson PSVITA 0.2.1-alpha

**ULTRA IA VIBECODED!** Port nativo de *Flynn: Son of Crimson* para PS Vita, hecho con IA (Claude).

⚠️ **No hay VPK para descargar.** Llevaría el juego traducido. Aquí está el **convertidor**: genera tu VPK desde tu propia copia de Steam. No apoya la piratería, y lo que genera es solo para ti.

## Qué cambia
- **El convertidor ya no lleva los atajos nativos.** Las salas muy cargadas pueden ir algo más lentas que en la 0.2.0; no se ha medido en la consola.
- El VPK queda en `build/personal/` y el `LEEME.txt` dice qué lleva.
- Puedes poner tus propias imágenes de la LiveArea en `imagenes_propias/`.

## Si vienes de la 0.1.0 o la 0.2.0
Repite la conversión. En la Vita, borra `ux0:data/flynn/tex/`, copia los datos nuevos e instala el VPK. Tu partida (`guardar/`) no se toca.

## Cómo se usa
1. Necesitas Windows con WSL (Ubuntu), VitaSDK y el juego de Steam (App ID 737520, **build 7784974, versión 1.1.0.0**; se comprueba por SHA-256).
2. Descomprime `FlynnSoCVita-0.2.1-alpha-convertidor.zip` y haz doble clic en `CONVERTIR.bat`. Tarda alrededor de una hora. Si falta algo, dice qué instalar.
3. De `build/personal/`: copia lo que hay dentro de `datos/` a `ux0:data/flynn/` e instala `flynn.vpk` con VitaShell.

La Vita necesita HENkaku/HENlo, `libshacccg.suprx`, [DMR](https://github.com/GrapheneCt/DMR), [CapUnlocker](https://github.com/GrapheneCt/CapUnlocker) y espacio para los datos.

## Problemas conocidos
- Los botones L y R de la consola aún no se han comprobado pulsándolos a mano: si alguno no responde, avisa.
- Las salas muy cargadas van más lentas: con atajos nativos, 3 iban a 46–52 fps a 444 MHz; sin ellos no se ha medido.
- Una Vita se quedó colgada una vez al guardar con una versión de pruebas anterior. Se cambió el guardado y no se ha repetido.
- **Nadie ha jugado aún la partida entera a mano**, ni ha probado el táctil con el dedo: las pruebas son automáticas.

## English
Native PS Vita port, AI-made. **There is no VPK to download**, because it would contain the translated game. This is the **converter**: it builds your own VPK from your own Steam copy (App ID 737520, build 7784974, checked by SHA-256). You need Windows with WSL (Ubuntu) and VitaSDK. Unzip, double-click `CONVERTIR.bat`, copy `datos/` to `ux0:data/flynn/` and install `flynn.vpk`.

**New:** the converter no longer includes the native shortcuts, so very busy rooms may be somewhat slower (not measured on a console); the VPK is left in `build/personal/` with a `LEEME.txt` listing its contents; optional custom LiveArea images. **Coming from an earlier version:** convert again, delete `ux0:data/flynn/tex/` on the Vita, then copy the new data. **Known issues:** very busy rooms run slower (not measured without the shortcuts), the physical L and R buttons have not been checked by hand yet, and nobody has played the whole game by hand yet.
