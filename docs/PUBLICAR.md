# Flynn: Son of Crimson PSVITA 0.1.0-alpha

**ULTRA IA VIBECODED!** Port nativo de *Flynn: Son of Crimson* para PS Vita, hecho con IA (Claude). Primera versión pública.

⚠️ **No hay VPK para descargar.** Llevaría el juego traducido. Aquí está el **convertidor**: genera tu VPK desde tu propia copia de Steam. No apoya la piratería, y lo que genera es solo para ti.

## Cómo se usa
1. Necesitas Windows con WSL (Ubuntu), VitaSDK y el juego de Steam (App ID 737520, **build 7784974, versión 1.1.0.0**; se comprueba por SHA-256).
2. Descomprime `FlynnSoCVita-0.1.0-alpha-convertidor.zip` y haz doble clic en `CONVERTIR.bat`. Tarda alrededor de una hora. Si falta algo, dice qué instalar.
3. De `build/montado/`: copia lo que hay dentro de `datos/` a `ux0:data/flynn/` e instala `flynn.vpk` con VitaShell.

La Vita necesita HENkaku/HENlo, `libshacccg.suprx`, [DMR](https://github.com/GrapheneCt/DMR), [CapUnlocker](https://github.com/GrapheneCt/CapUnlocker) y unos 800 MB libres.

## Qué trae
- Juego completo, controles adaptados, pantalla táctil y panel trasero.
- Menú MODS: 15 tipos de letra, colores, imágenes por segundo, ir a una zona, trucos y los 22 logros. Todo sale de tu copia del juego.

## Medido en una PS Vita real (444/222 MHz)
- Con el VPK que genera este convertidor: una conversación, dos jefes y las 12 salas más pesadas, sin cierres. Los dos jefes van a 60 fps; 5 salas muy cargadas bajan a 48–52.
- Con versiones anteriores: las 334 salas y todos los jefes hasta el final, sin cierres y a 60 fps en casi todo.
- Memoria: unos 331 de 381 MiB. Gráfica: hasta 111 de 112 MiB.

## Problemas conocidos
- Parones de hasta 1,3 s al cargar algunos gráficos, alguna vez en mitad de una pelea.
- **Nadie ha jugado aún la partida entera a mano**, ni ha probado el táctil con el dedo: las pruebas son automáticas.
- El convertidor se ha probado desde una carpeta vacía, pero en un PC que ya tenía WSL y VitaSDK.

## English
Native PS Vita port, AI-made. **There is no VPK to download**, because it would contain the translated game. This is the **converter**: it builds your own VPK from your own Steam copy (App ID 737520, build 7784974, checked by SHA-256). You need Windows with WSL (Ubuntu) and VitaSDK. Unzip, double-click `CONVERTIR.bat`, wait about an hour, copy the contents of `build/montado/datos/` to `ux0:data/flynn/` and install `flynn.vpk`. The result is for personal use only. Mostly 60 fps at 444 MHz; 5 busy rooms drop to 48–52. A full manual playthrough is still pending.
