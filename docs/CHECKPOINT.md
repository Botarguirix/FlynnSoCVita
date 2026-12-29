# Punto de control (29-12-2026)

- **Versión:** publicada la 0.2.1-alpha (solo el convertidor, sin atajos nativos); descargas 0.1.0 y 0.2.0 retiradas. El historial y las etiquetas antiguas aún llevan `nativas.c` (ahora en `local/`). Cifras en [ROADMAP.md](ROADMAP.md).
- **Dónde quedó:** créditos (sala 14) arreglados: `creditos_ini` en `src/plataforma/mods.c`. Programa `build/flynn_n24.vpk`, instalado en la Vita 75.
- **Probado:** PC (41 imágenes idénticas), Vita3K (1601 iguales a la n23) y Vita 75 por el registro: de 3–4 fps a 60 casi todo, con parones de 0,2–0,7 s al cargar imágenes. Falta mirarlos en pantalla. La Vita 73 sigue con la versión anterior.
- **Siguiente paso:** decidir con el usuario si se guarda y publica; opcional, precargar las imágenes de los créditos para quitar los parones.
- **Sin guardar en git:** `docs/ROADMAP.md`, `docs/CHECKPOINT.md`, `mods.c`, `mods.h`, `main.c`, `arranque.c`. Sin permiso para commit, push ni release.
- **Consolas y procesos:** ninguna consola reservada por Flynn y ningún proceso abierto.
- **Otras lentas (medidas en Vita):** 263 (46 fps), 255 (50), 78 (52); 65, 170, 171, 217, 225, 279–285, 290 y 293 (54–58).

- **Publicar:** se sube la versión en `tools/enlaza_vita.sh` (`APP_VER`) y las notas en [PUBLICAR.md](PUBLICAR.md); se guarda en git; `python tools/haz_publico.py VERSION`; se prueba el zip desde una carpeta vacía; etiqueta y release. **Nunca se adjunta el VPK.**
- **Probar:** Vita3K con `tools/vita3k.ps1`; consola con `tools/vita_juego.sh`, tras reservarla. Archivos de prueba en `ux0:data/flynn/`: `tour.txt`, `pulsa.txt`, `tope.txt`, `pruebamezcla`, `sincortos`, `sinmods`. Se borran al terminar.
- **Sin hacer:** partida entera a mano, táctil con el dedo, VPK de pruebas separado, conversión de datos en la propia Vita.
