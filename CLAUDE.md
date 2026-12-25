# Flynn: Son of Crimson → PS Vita

Hablar en **español**, sin tecnicismos. El usuario dice qué quiere y qué ve; la IA hace la ingeniería y maneja las herramientas.
Leer primero [docs/ROADMAP.md](docs/ROADMAP.md); cifras y riesgos en [docs/VIABILIDAD.md](docs/VIABILIDAD.md).

## Reglas básicas (leer enteras al empezar)
- [20_REGLAS_BASICAS.md](https://github.com/Botarguirix/VitaComun4Claude/blob/main/conocimiento/20_REGLAS_BASICAS.md), en el repositorio VitaComun4Claude.
- Copia de este PC: ruta y avisos en `CLAUDE.local.md` (no va al repositorio). No actualizarla ni pisarla sin permiso.
- Guías que aplican: 09 (errores), 12 (Momodora, YYC), 16 (convertidor), 06 (pruebas y Vita3K), `guias/RENDIMIENTO_60FPS.md`, `guias/TURNOS_DE_VITAS.md`.

## Juego
- Steam, App ID 737520, build 7784974, versión 1.1.0.0. SHA-256 en `docs/VIABILIDAD.md`. Solo se lee; nunca se modifica la carpeta de Steam.
- GameMaker Studio 2.3 **YYC**: `data.win` no trae la lógica; está en el `.exe` (x86 de 32 bits) con los nombres `gml_*`.
- Ruta **aprobada por el usuario (24-12-2026)**: motor propio + funciones del juego traducidas a C, dibujo con vitaGL, **60 FPS** (55–60 es aceptable; en salas imposibles, dibujo a 45 o 30 con la lógica a 60; usuario, 25-12-2026).
- Copiar código del motor de otros proyectos (Rusted Moss, Disc Room): preguntado, **sin respuesta**. No hacerlo hasta que lo autorice.

## Prioridades del usuario
1. Jugabilidad: controles, daño, choques y ritmo iguales al original. No se recortan.
2. Port completo **primero en Vita3K**, después en la consola.
3. Vita3K propio en `work/vita3k/` (`emu/`, `fs/`, `config.yml`). Nunca usar ni modificar el de otro proyecto; cerrar solo los procesos lanzados aquí.

## Carpetas
- `src/` código propio · `tools/` herramientas · `docs/` documentos.
- `work/` y `build/`: datos del juego y todo lo derivado de él (código traducido, texturas, volcados). **Nunca en git ni en un VPK público.**
- No tocar otros proyectos. Lo útil para otros se añade a `_VitaComun` sin cambiar lo que escribieron otros.

## En cada build
- Límites: RAM < 381 MiB, VRAM < 112 MiB, audio < 1 ms por frame. Informar de los tres y de la carga de cada núcleo.
- Instalar, capturar y contar en una o dos frases qué se ve y si cumple. Decir siempre si fue en Vita3K o en la consola.
- «Funciona» solo se dice de lo visto en la Vita. La velocidad de Vita3K o del PC no cuenta como medida.
- Relojes 500/222 MHz: los sube el usuario (avisar de calor y desgaste). Anotar los de cada medida.
- Registros con `[CPU-bound]`, `[GPU-bound]`, `[VMEM-bound]`, `[RAM-bound]` o `[bandwidth-bound]` y la causa.
- Ante un fallo: diagnóstico, arreglo y nueva prueba, en ese orden.

## Consolas
- Autorizadas: 73, 74, 75, 76 y 79. Antes de usar una: mirar las reservas, reservarla y comprobar que no hay otro cliente. Soltarla al terminar.
- Direcciones y datos de consolas solo en archivos locales, nunca en el repositorio.
- `ur0:tai/config.txt` no se toca sin permiso.

## Pedir permiso antes de
Descargar (nombre, origen y tamaño) · commit, push o release · publicar cualquier cosa.
