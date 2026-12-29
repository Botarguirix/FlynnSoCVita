# Punto de control (28-12-2026)

- **Versión:** 0.2.0-alpha (n23); la publicación se anota en ROADMAP. Cifras y siguiente paso: «Lo siguiente» en [ROADMAP.md](ROADMAP.md).
- **Publicar:** se sube la versión en `tools/enlaza_vita.sh` (`APP_VER`) y las notas en [PUBLICAR.md](PUBLICAR.md); se guarda en git; `python tools/haz_publico.py VERSION`; se prueba el zip desde una carpeta vacía; etiqueta y release. **Nunca se adjunta el VPK.**
- **Probar:** Vita3K con `tools/vita3k.ps1`; consola con `tools/vita_juego.sh`, tras reservarla. Archivos de prueba en `ux0:data/flynn/`: `tour.txt`, `pulsa.txt`, `tope.txt`, `pruebamezcla`, `sincortos`, `sinmods`. Se borran al terminar.
- **Cambio de cuenta (28-12-2026):** sin reservas de consola ni procesos abiertos. Sin guardar en git: la herramienta del VPK (regla 35), la salida de `nativas.c` a `local/` (0.2.1-alpha, lista para publicar) y un arreglo del jugador automático de pruebas (`src/plataforma/recorrido.c`).
- **Sin hacer:** partida entera a mano, táctil con el dedo, VPK de pruebas separado, conversión de datos en la propia Vita.
