# Flynn: Son of Crimson PSVITA 0.2.0-alpha

**ULTRA IA VIBECODED!** Port nativo de *Flynn: Son of Crimson* para PS Vita, hecho con IA (Claude).

⚠️ **No hay VPK para descargar.** Llevaría el juego traducido. Aquí está el **convertidor**: genera tu VPK desde tu propia copia de Steam. No apoya la piratería, y lo que genera es solo para ti.

## Qué cambia
- **Sin el parón de más de un segundo en las peleas.** El peor medido baja de 1,3 s a 0,1 s.
- **Controles nuevos:** L lanza magia (LT) y R usa el poder carmesí (RT). En la pantalla y el panel trasero, la izquierda cambia de magia (LB) y la derecha de arma (RB).
- **Al elegir mando sale una PS Vita**, como única opción, también en Opciones.
- **Los gráficos ocupan 36 MB en vez de 468.**
- Dos de las cinco salas lentas van ya a 60.
- La partida se guarda sin parar el juego y resiste un corte a mitad de guardado.
- Imágenes nuevas en LiveArea y pantalla de carga con la versión del juego.

## Si vienes de la 0.1.0
Repite la conversión. En la Vita, borra `ux0:data/flynn/tex/`, copia los datos nuevos e instala el VPK. Tu partida (`guardar/`) no se toca.

## Cómo se usa
1. Necesitas Windows con WSL (Ubuntu), VitaSDK y el juego de Steam (App ID 737520, **build 7784974, versión 1.1.0.0**; se comprueba por SHA-256).
2. Descomprime `FlynnSoCVita-0.2.0-alpha-convertidor.zip` y haz doble clic en `CONVERTIR.bat`. Tarda alrededor de una hora. Si falta algo, dice qué instalar.
3. De `build/montado/`: copia lo que hay dentro de `datos/` a `ux0:data/flynn/` e instala `flynn.vpk` con VitaShell.

La Vita necesita HENkaku/HENlo, `libshacccg.suprx`, [DMR](https://github.com/GrapheneCt/DMR), [CapUnlocker](https://github.com/GrapheneCt/CapUnlocker) y espacio para los datos.

## Problemas conocidos
- Los botones L y R de la consola aún no se han comprobado pulsándolos a mano: si alguno no responde, avisa.
- 3 salas muy cargadas van algo más lentas (46–52 fps a 444 MHz).
- Una Vita se quedó colgada una vez al guardar con una versión de pruebas anterior. Se cambió el guardado y no se ha repetido.
- **Nadie ha jugado aún la partida entera a mano**, ni ha probado el táctil con el dedo: las pruebas son automáticas.

## English
Native PS Vita port, AI-made. **There is no VPK to download**, because it would contain the translated game. This is the **converter**: it builds your own VPK from your own Steam copy (App ID 737520, build 7784974, checked by SHA-256). You need Windows with WSL (Ubuntu) and VitaSDK. Unzip, double-click `CONVERTIR.bat`, copy `datos/` to `ux0:data/flynn/` and install `flynn.vpk`.

**New:** the 1.3 s freeze during fights is down to 0.1 s; L casts magic and R uses the crimson power, while the touch screen and rear pad switch magic (left) and weapon (right); graphics take 36 MB instead of 468; safer background saving; new LiveArea art. **Coming from 0.1.0:** convert again, delete `ux0:data/flynn/tex/` on the Vita, then copy the new data. **Known issues:** 3 very busy rooms run at 46–52 fps, the physical L and R buttons have not been checked by hand yet, and nobody has played the whole game by hand yet.
