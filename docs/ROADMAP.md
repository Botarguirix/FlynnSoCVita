# Flynn: Son of Crimson PS Vita — Roadmap

✅ visto en la Vita · 🖥️ solo en PC (o Vita3K, indicándolo) · ⬜ pendiente · ⚠️ estimación

**Ahora:** todas las salas se recorren en PC y Vita3K; menú MODS, táctil y logros hechos. En la consola real solo se ha visto la primera zona (H7). Siguiente: recorrido y MODS en la consola (H8) y jugarlo a mano.
Cifras: [VIABILIDAD.md](VIABILIDAD.md). Reglas: [../CLAUDE.md](../CLAUDE.md).

**Objetivo de velocidad (usuario, 25-12-2026):** 55–60 fps es aceptable. En salas imposibles, dibujo a 45 o 30 con la lógica a 60.

## Decisiones pendientes del usuario
| Decisión | Propuesta |
|---|---|
| Medir velocidad pronto en una Vita | Sí, una sola prueba corta (H2); el resto, en Vita3K |
| Reutilizar el motor GameMaker de otro proyecto propio | Copiarlo aquí sin modificar el original |

## Hitos
| # | Hito | Se da por hecho cuando | Estado |
|---|---|---|---|
| H0 | Viabilidad | Informe con números | 🖥️ |
| H1 | Traductor | Las funciones de prueba dan en PC lo mismo que las originales | 🖥️ (ver H1) |
| H2 | Medida de velocidad | ms de esas funciones en una Vita, con sus relojes anotados. **Aquí se decide si se sigue** | ✅ medido; decisión pendiente (ver H2) |
| H3 | Título en PC | Menú dibujado y navegable sobre la capa propia | 🖥️ con el código original (ver H3) |
| H3b | Título en PC, traducido | Todo el juego traducido a C, con los mismos frames que el original | 🖥️ (ver H3b) |
| H4 | Primera zona en PC | Moverse, saltar, atacar, morir, guardar y continuar | 🖥️ hecho, igual que el original: atacar, morir, reaparecer, guardar (archivos idénticos) y cargar |
| H5 | Vita3K propio | Arranca en `work/vita3k/` con título y primera zona | 🖥️ Vita3K (ver H5) |
| H6 | Juego completo en Vita3K | Todas las zonas, jefes, mejoras y final, sin cierres | 🖥️ todas las salas, todos los jefes y el final, sin cierres, también en la Vita (ver «Historia y jefes»); falta la partida seguida, a mano |
| H7 | Primera zona en la Vita | Captura, RAM, VRAM, audio y carga por núcleo | ✅ con botones grabados (ver H7) |
| H8 | 60 fps en la Vita | Salas pesadas y jefes medidos | 🟠 en parte: jefes a 60; 5 salas quedan en 48–52 fps a 444 MHz (ver «Lo siguiente») |
| H9 | Juego completo en la Vita | Partida entera jugada por una persona | ⬜ |
| H10 | Acabado | Menú MODS con fuentes, idiomas, portada | 🖥️ hecho en PC y Vita3K; falta verlo en la consola |
| H11 | Publicar | Motor + convertidor, sin nada del juego, probado desde cero | 🖥️ `CONVERTIR.bat` y `tools/haz_publico.py`; notas en [PUBLICAR.md](PUBLICAR.md) |

## H1: qué está comprobado (24-12-2026, solo en PC)
Lote: 433 funciones del juego (jugador, interfaz, luces y scripts) y las 190 que llaman; todas se traducen.

| Prueba | Resultado |
|---|---|
| Función original contra traducida, motor simulado (110 semillas nuevas) | 47 601 comparaciones, **0 diferencias**; otras 29 (`wrap`) sin comparar por tiempo agotado |
| De ellas, terminan con normalidad | 31 327; el resto se corta en el mismo punto en las dos versiones |
| Funciones que terminan alguna vez | 398 de 433 |
| Código recorrido | 17 779 de 26 484 bloques (67 %) |
| Instrucción contra procesador real | 589 formas, 235 200 casos, 0 fallos; condiciones de salto y `fild`: 200 512, 0 fallos |
| Errores puestos a propósito | Detecta 49 de 77 |

Límites:
- Un 33 % de los bloques no se ha ejecutado, y los 28 errores que escaparon no se han revisado uno a uno.
- El motor es simulado: faltan los valores y el orden reales del juego.
- Se ha probado el C compilado para PC, no el compilado para la Vita.
- Se ignora el campo auxiliar de los valores numéricos: el juego copia ahí restos de memoria sin significado.

Compilado para Vita (`-O2`): 2,98 MiB, 1,47 veces el original. `-Os` solo ahorra un 2 % (muestra de 2 archivos); se queda `-O2`. Todo el juego: ~26 MiB ⚠️.

Repetir (en WSL): `tools/banco.sh CARPETA_C 0 40`, `tools/fuzz_x86.py CARPETA SALIDA 400`, `tools/mutantes.py CARPETA_C 90 1 40`.

## H2: velocidad en la Vita (24-12-2026, Vita 76, PCH-1101)
Relojes al medir: **CPU 333**, bus 222, GPU 41, xbar 111 (no estaban subidos a 500).

| Medida | Resultado |
|---|---|
| Resultados iguales a los del PC | **1467 de 1467** casos, 382 funciones ✅ |
| Coste por operación del motor (leer una variable, llamar a una función…) | 1,56 µs; de ellos ~0,97 son lógica del juego y el resto, motor simulado |
| A 500 MHz | 1,0–1,6 µs ⚠️ (depende de cuánto limite la memoria) |
| Vita a 333 frente a este PC, mismo código | 34 veces más lenta |
| Ejemplos | Dibujo de luces 0,20 ms · caja de ataque 0,22 ms · paso del jugador 0,04 ms (casos simulados) |

- Objetivo de 9 ms para la lógica: caben **~5 800–8 700 operaciones por frame** ⚠️. No se sabe cuántas hace el juego: es el dato que falta. [CPU-bound]
- El motor también se tradujo (quedan fuera las simuladas y las de Windows). La comparación en PC incluye esas partes: 10 380 casos, 0 diferencias.
- Fallo encontrado y corregido: las funciones matemáticas de Windows (seno, coseno…) perdían su valor al traducir la llamada.
- Cargar textos y configuración cuesta 5–11 ms por función: hacerlo en las pantallas de carga.
- Uso de la prueba: RAM 51 MiB, VRAM 2 MiB, núcleos 0/1/2/3: 6/57/31/31 % (toda la consola). Sin audio. No representa al juego.
- Repetir: `tools/banco.sh` con `EXPORTA=1`, `tools/datos_h2.py`, `tools/vpk_h2.sh`, `tools/vita_h2.sh`.

## H3: motor (24-12-2026, solo en PC)
Reparto: el núcleo (objetos, choques, textos, salas) saldrá traducido de la copia del usuario; `src/plataforma/` es propio y sustituye a Windows.

| Archivo | Qué sustituye |
|---|---|
| `win32.c` | Memoria, archivos, reloj, ventana, idioma, mando |
| `hilos.c` | Tareas paralelas, por turnos y siempre en el mismo orden |
| `d3d.c` | Direct3D: guarda lo que el juego pide dibujar |
| `raster.c` | Dibujo provisional del PC; en la Vita irá vitaGL |

- Visto en el PC, con el código **original** sobre esta capa: logos, idioma, mando, título, menús, escena inicial, primera zona (andar, saltar, daño, muerte y reaparición), guardar, continuar y mapa.
- **Sin comprobar:** ataque, sonido (se procesa, pero no se oye), los sombreadores propios del juego (se pintan sin su efecto) y el resto de zonas.
- 18–23 órdenes de dibujo por frame en la primera zona.

Medidas que condicionan el port:
| Qué | Medida en PC | Consecuencia |
|---|---|---|
| Tiempo del hilo principal | ~0,2–0,3 ms por frame, primera zona | ~7–10 ms en la Vita ⚠️ (×34 a 333 MHz). Justo para el objetivo de 9 ms; casi todo es motor, no lógica. Zonas pesadas sin medir [CPU-bound] |
| Sonido (tareas aparte) | ~un tercio del tiempo total | No cumple < 1 ms por frame: mezclador propio en otro núcleo |
| Texturas | 22 páginas, **608 MiB** sin comprimir | No caben: convertir y cargar por zonas [RAM-bound] [VMEM-bound] |
| Música | El juego carga entero `audiogroup1.dat` (~212 MiB) | Leerla del disco poco a poco [RAM-bound] |

- Fallos de la capa encontrados y corregidos: temporizadores que el juego no cierra (se paraba en el frame 249) y barras de ruta sin convertir (no guardaba, aunque decía «Saved»).
- Repetir (en WSL): `PULSA=100:A:5:2400 F=2600 C=200 bash tools/arranque.sh`. Capturas en `work/h3/`.

## H3b: el juego entero traducido (24-12-2026, solo en PC)
Traducidas 28 589 funciones (4,76 millones de instrucciones): 15 717 del juego, 10 343 del motor y 2 529 de la biblioteca de Microsoft. Quedan 0 pendientes.

| Prueba | Resultado |
|---|---|
| 11 partidas, original contra traducido **con el código original bloqueado** | 41 311 frames, **0 diferencias** en lo que se manda dibujar |
| Partidas guardadas al final de cada una | Iguales byte a byte |
| Llamadas al código original | 0 |

- Partidas: una nueva de 6000 frames, una continuada, una de menús y ocho con botones al azar. Todas en el inicio del juego y la primera zona.
- Se compara lo que el juego manda dibujar, no el sonido. No se ha probado en Vita ni en Vita3K.
- 33 funciones de la biblioteca tienen partes sin traducir. Son para procesadores más modernos que el anunciado, para un modo de cálculo que el juego no activa o para errores graves. Si se llegara a una, el programa se para y lo dice.

Medidas que condicionan el port:
| Qué | Medida en PC | Consecuencia |
|---|---|---|
| Velocidad del traducido | ~1,4 veces más lento que el original | Hay margen por recuperar en el traductor |
| Hilo principal | ~0,42 ms por frame, primera zona (el original, ~0,31) | **~14 ms en la Vita a 333 MHz; ~9–14 a 500** ⚠️. Por encima del objetivo de 9 ms. Más de la mitad es motor; la lógica del juego, ~9 % [CPU-bound] |
| Sonido y demás tareas | ~la mitad del tiempo total | Confirma el mezclador propio |
| Tamaño del código para Vita | **~29 MiB** ⚠️ (muestra de 26 archivos de 342, `-O2`) | Cabe |

- Repetir (en WSL): `tools/juego_entero.sh`; después `tools/arranque.sh orig`, `SOLO=1 tools/arranque.sh solo m c g` y `tools/pares.sh largo sigue menus azar1 … azar8`. Si algo difiere, `tools/biseca.py` busca la función culpable.

## H5: Vita3K propio y motor aligerado (24-12-2026, solo en Vita3K y PC)
Visto en Vita3K: logos, distribución de mando, título, escena inicial y primera zona (andar, saltar, daño, lianas, muerte y reaparición), con música. Captura: `work/h5/partida_vita3k.png`.

| Prueba | Resultado |
|---|---|
| Partida de 3600 frames en Vita3K contra el PC | 3601 frames, **0 distintos** en lo que se manda dibujar |
| Imagen contra el PC (antes de aligerar) | 96–100 % de píxeles iguales; el resto, compresión de texturas |
| 11 partidas en PC, aligerado contra original | 41 311 frames, **0 distintos**, con comprobaciones y sin ellas |
| Mezclador propio contra el del juego | Mismos bits en todas las mezclas de 6 partidas |

Qué se ha aligerado:
| Cambio | Efecto |
|---|---|
| Traductor | Funciones muy usadas: 105 → 43, 255 → 119 y 121 → 85 instrucciones |
| Espera al siguiente frame | Se quitan ~100 vueltas por frame mirando el reloj; el reloj queda igual |
| Mezclador de sonido | Escrito a mano |
| Música | Se descomprime por adelantado en otro núcleo |
| Orden del código | Las ~2200 funciones que se usan jugando van juntas (627, en casi cada frame) |

- **En PC, el traducido pasa de 1,4 veces a ~1,05 veces el tiempo del original.** Hilo principal en la Vita: ~10–11 ms a 333 MHz y ~7–11 a 500 ⚠️ (estimado; antes ~14 y ~9–14). [CPU-bound]
- Vita3K, cifras que **no** valen como velocidad de la consola: parte del juego ~3,3 ms (antes ~4,3); mezcla 0,1 ms en el núcleo del juego y música 0,36 ms en otro. Media de 20 ms por frame: algunos tardan el doble y se oyen pequeños huecos.
- Memoria: montones 105 MiB, código 26 MiB, datos fijos 13 MiB; páginas de textura en uso 70 MiB. Falta el total de RAM y VRAM: Vita3K no lo da. Tampoco la carga por núcleo.
- Fallos corregidos: lectura de música que pisaba la pila, filtro de imagen borroso, accesos a memoria mal alineados y una función que no devolvía la posición de la pila al terminar saltando a otra.
- **Sin comprobar:** ataque, sonido oído por una persona, sombreadores propios del juego y resto de zonas.
- Aviso para repetir: probar en PC con `X=-DX_VER` **y** sin él; el último fallo solo se veía sin comprobaciones.
- Repetir: `tools/compila_vita.sh` (~30 min), `tools/enlaza_vita.sh`, `tools/vita3k.ps1`. En PC: `REUSA=1 tools/pares.sh …`; lista de funciones usadas con `USADAS=150` en `arranque`.

## H7: primera zona en la Vita (25-12-2026, Vita 75, PCH-1101, 3.74)
Probado con botones grabados (3600 frames: logos, menús, escena inicial, poblado y primera zona, muerte y reaparición). **Nadie lo ha jugado a mano todavía.**

| Qué | Resultado |
|---|---|
| Igual que en PC | ✅ 3601 frames, **0 distintos** en lo que se manda dibujar (dos partidas seguidas y con la versión final) |
| Velocidad jugando | ✅ 60 a la vista: 0 imágenes repetidas en casi todos los tramos de 100; el 95 % de los frames en ≤ 16,74 ms |
| Cargas | Parones al cambiar de escena: ~0,1, ~0,6, ~1,3 y ~0,16 s (y el arranque) |
| Picos | Frames de 30–45 ms entre el 2500 y el 3600 (tareas de sonido del juego, `1ba7f60`); el colchón de 3 imágenes los tapa [CPU-bound] |
| RAM | ≈ 256 MiB reservados ⚠️ (estimado: quedan 109 libres de usuario); límite 381 |
| Gráfica (VRAM) | Sistema: 4 MiB libres de 112; dentro de vitaGL quedan 11 libres. Cumple, **justo**. La reserva de 24 MiB de RAM de vitaGL llega a 0 libres: vigilar en zonas grandes [VMEM-bound] |
| Audio | 0,8 ms en el núcleo del juego (cumple); descomprimir cuesta además ~3 ms en otro núcleo |
| Núcleos 0/1/2/3 | 55–64 / 15–24 / 3 / 15–48 % |
| Relojes | **444/222/222/166** (los que pone el juego; con 500, que suben a mano, habrá más margen; más calor y desgaste) |

Lo que hubo que arreglar para llegar aquí:
- Las tareas del juego son hilos reales de la consola (cambiar de pila a mano la cerraba).
- Recorte de píxeles invisibles y sombreador sin descarte: de ~32 a ~17 ms en el nivel [GPU-bound]. Solo cambian bordes de 1 punto en los logotipos.
- Registro escrito desde otro núcleo, sonidos descomprimidos con la biblioteca de la consola y efectos visuales preparados al arrancar (la primera niebla paraba 0,37 s).
- Falsa alarma resuelta: las partidas «distintas» eran porque la prueba arrancaba con la partida guardada de la anterior. Ahora las pruebas guardan en `guardar_pruebas/` y nunca tocan `guardar/`.

Repetir: `tools/vita_datos.sh` (subir datos), `tools/vita_juego.sh` (lanzar, capturar y bajar el registro), `tools/volcado.py` (leer un cierre).

## H6 y H10: salas, MODS, táctil y logros (25-12-2026)
| Qué | Estado |
|---|---|
| Recorrido de salas con mono, original contra traducido | 🖥️ PC: 341 de 343 salas, 0 diferencias reales en lo que se manda dibujar. Repetida una muestra de 24 tras los arreglos: igual |
| Recorrido completo en Vita3K | 🖥️ Vita3K: **334 de 334 de un tirón**, sin cierres y con las fotos revisadas; memoria estable (montones 102–117 MiB) |
| Recorrido en la consola | ✅ Vita 76 (n5, 444/222/222/166): **334 de 334 sin cierres**. 318 ✅ · 8 ⚠️ · 8 🟠 · 9 ⬜ (con 9 sin medir de arranque). Lista en `docs/SALAS.md` |
| Menú MODS (título y pausa): 15 letras, 6 colores, táctil, panel trasero, iconos, fps, zonas, trucos, logros | ✅ Vita 73: abre desde el título, cambia letra y color y vuelve (toques grabados, fotos del propio juego). El resto, 🖥️ PC y Vita3K |
| Táctil: menús, marcador, LB/RB en pantalla y panel trasero | 🖥️ PC con toques simulados. ⬜ con dedos |
| Logros de Steam (22, con imagen y aviso) en el menú del juego; se conservan al volver a abrir | 🖥️ PC; ✅ aviso visto en la Vita 73 |
| Dibujo a 45 o 30 con lógica a 60, por sala | 🖥️ Vita3K: baja solo y vuelve a 60 al cambiar de sala. ✅ Vita 73: baja solo, pero en las salas pesadas no basta (ver abajo) |

Fallos encontrados con el recorrido y arreglados:
| Síntoma | Causa | Arreglo |
|---|---|---|
| ~20 salas negras | Matriz girada en los sombreadores de luz y paleta | `matriz()` en `d3d.h` |
| Dibujos corruptos tras muchas salas (Vita3K) | No había hueco de 16 MB para leer una página y se pintaba basura [RAM-bound] | Lectura por tiras de 1 MiB, directa a la memoria gráfica |
| 4 s por imagen en Aquaras (sala 176 y siguientes) | La sala usa más de 72 MB de páginas y se releían en cada frame [VMEM-bound] | Cajones fijos de 16 MiB (4 en VRAM, 4 en memoria normal); una página en uso nunca se suelta |
| Sin memoria tras 332 salas; 77 lienzos acumulados | El juego pierde los lienzos de luces al salir de algunas salas [RAM-bound] | Se reciclan los de salas anteriores sin uso durante 5 s (quedan ~9) |
| Fotos de prueba de 7 s | Se escribían a trozos de 3 KB | Media resolución y de un golpe |
| Cierre con error al salir | El juego destruye partes de Windows que aquí no existen | Salida propia |

### Historia y jefes (27-12-2026, PC y Vita3K; sin consola)
Un jugador automático (`jefe=N` en `src/plataforma/recorrido.c`) empieza con la historia sin hacer, persigue y ataca. Ayudas: vida infinita, armas dadas, el jefe pierde un 5 % cada 2 s y el último golpe se da de cerca. Las mismas pulsaciones van al programa original y al traducido, y se compara cada imagen.

| Prueba | Resultado |
|---|---|
| Bora, Kravios, Xellios, Imbra y Zealock (sus dos formas), dragón de Rozia, huida con Dex | 41 552 imágenes; victorias y cambios de sala en la misma imagen que el original |
| Final | Tras Zealock pasa solo a la pantalla de fin y al menú |
| Morir, reaparecer, guardar y cargar | Igual; los tres archivos de guardado, idénticos byte a byte |
| Pausa, inventario y combate al azar (3 zonas, 9 000 imágenes cada una) | 0 distintas |
| Las 343 salas, con todo desbloqueado y con la historia sin hacer | 52 960 imágenes, sin cierres |

- En unas 100 imágenes la comparación avisa de diferencias: son huecos sin uso de los datos de dibujo, con restos de memoria. Mirado en 7 de ellas, de rachas distintas: foto idéntica píxel a píxel.
- La primera pulsación en el título solo adelanta el rótulo: el original hace lo mismo.
- No cubre: la partida seguida de principio a fin, ni puertas y objetos que dependen de lo hecho antes.

### Montar desde cero (27-12-2026)
`tools/montar.sh` en una carpeta personal vacía, solo con los archivos del repositorio y VitaSDK: 102 archivos de datos idénticos a los de trabajo y arranca en Vita3K. Destapó un fallo: el planificador no analizaba dos funciones escritas a mano (`1d7896b`, `1d787e8`) y quien las llamaba no les pasaba el número. En la copia de trabajo no se veía porque el plan era anterior. Arreglado (`PROPIA_VIV` en `tools/x86c.py`): 28 575 funciones generadas, 0 distintas. Para no repetir 30 min, 333 de los 342 compilados se copiaron de la copia de trabajo tras comprobar que su código era idéntico.

### Salas pesadas [CPU-bound] (✅ medido en la Vita 73, 444 MHz, con combate)
Tiempo del juego por imagen, en ms (para ir a 60 hacen falta 16,6):

| Sala | n6 | n7: piezas nativas | n8: además, pintar en el núcleo 2 |
|---|---|---|---|
| 36 | 19,6 | 19,5 | 18,5 |
| 40 | 21,6 | 21,4 | 20,6 |
| 78 | 22,8 | 22,2 | 19,1 |
| 146 | 19,0 | 18,3 | **16,2** |
| 155 | 22,5 | 21,5 | 19,9 |
| 170 | 21,5 | 20,5 | 18,2 |
| 171 | 20,6 | 19,5 | 17,3 |
| 217 | 21,4 | 20,7 | 18,7 |
| 225 | 20,9 | 19,5 | 18,0 |
| 255 | 23,4 | 22,2 | 20,7 |
| 263 | 24,5 | 22,5 | 20,9 |

(Media de los tramos de 100 imágenes de cada sala sin el primero; en la 36 y la 155 incluye parones de carga.)
- **Piezas nativas** (`src/plataforma/nativas.c`): buscar una variable, asignar y comparar valores, y el árbol de choques. Hacían miles de llamadas por imagen. Comparadas con las originales con los datos reales del juego: más de 20 millones de llamadas en 4 salas, 0 diferencias.
- **Salto directo a las funciones** (`x_dispatch`, `src/vita/main.c`): una tabla con una casilla por cada 16 bytes del ejecutable; había entre 10 000 y 17 000 llamadas por imagen.
- **Pintar en otro núcleo** (`src/vita/cola.c`): el juego apunta cada dibujo y el núcleo 2 lo pasa a la gráfica en el mismo orden. Se espera a que acabe antes de presentar: no añade retraso.
- **A 45 y 30**: los eventos de dibujo se ejecutan, pero el motor no prepara los dibujos que no se van a ver. La partida no cambia (posición, estado y cámara iguales en 5 salas).
- Saltarse la fase de dibujo entera ❌: lleva lógica dentro; Flynn acaba en otra posición (probado en 5 salas). No hacerlo.
- Juntar en memoria las funciones usadas en todas las salas (n6): solo ~1 %.
- n10: otras cuatro piezas nativas (`1b9dd30`, `1bdeda0`, `1b54540`, `1c91d60`), 0 diferencias en 11 millones de llamadas. En el PC apenas se nota: ~8 % en la sala 170, nada en la 255 y la 263. Sin medir en la consola.
- Lo que queda está repartido: ninguna función pasa del 4 %. La mezcla de sonido (0,6–1 ms) en otro núcleo no se ha hecho: el código traducido comparte variables y no puede correr en dos núcleos a la vez; habría que rehacer el mezclador entero. A 500 MHz se espera ~11 % menos ⚠️ (sin medir).

## Salas y objetos que hay que medir
| Qué | Por qué |
|---|---|
| `rm_citadel_reach_3` | 546 objetos y 20 000 píxeles de ancho |
| `rm_aquaras_4` y `rm_aquaras_6` | La mayor VRAM (102 y 90 MiB) y 286–360 objetos |
| `rm_zealocks_citadel_3` | 94 MiB de VRAM |
| `obj_new_lighting` | Luces: posible límite de GPU |
| `obj_GUI`, `obj_player` | Código grande, probablemente activo en cada paso |

### Lentitud jugando a mano y conversaciones (27-12-2026, Vita 75, 444 MHz)
- Dos registros de partidas jugadas a mano (Vitas 73 y 75) tenían ratos de 20 a 43 ms que los recorridos no vieron. [CPU-bound]: pintar solo 3 ms.
- **Causa ✅:** el cuadro de texto. El juego pide unas 240 letras por imagen y por cada una el motor recorría la frase dos veces, pedía y soltaba memoria y echaba un cerrojo.
- **Arreglo (n12):** buscar la letra de un recorrido (`1b582d0`, `1b5b310`, `1b5b170`), letras sueltas ya hechas y compartidas (`1b24120`, `1b23390`) y soltar textos sin cerrojo (`401a30`).

| Conversación de la sala 139 | n10 | n11 | n12 |
|---|---|---|---|
| ms por imagen (dos tramos de 100) | 22,8 / 24,9 | 19,7 / 21,0 | **16,7 / 17,7** |

- Comprobado: 0 diferencias en 145 000 letras del juego y 180 000 al azar (1 a 4 bytes). Con la n12 en el PC: 30 000 imágenes de menús y mono, 10 776 de conversaciones y las 343 salas, iguales al original.
- **Sonido:** en combate no cumple 1 ms siempre. n14: tono, volumen y paso a 16 bits más rápidos (61 millones de muestras y 150 000 mezclas al azar idénticas en el PC; la rama de la consola, cotejada en Vita3K con la n15).

| Pelea | n12: media · tramos > 1 ms | n14: media · tramos > 1 ms |
|---|---|---|
| Sala 152 | 0,97 ms · 21 de 51 | 0,81 ms · 13 de 46 |
| Sala 235 | 0,93 ms · 21 de 51 | 0,87 ms · 17 de 46 |

- **Jefes en la Vita ✅:** Bora, Kravios, Xellios, Imbra, Zealock (dos formas) y la pantalla de fin, sin cierres. Media de 17,7 a 18,7 ms por paso del juego. **Ojo:** eso es la velocidad de la lógica; en esas peleas el regulador dejó el dibujo a 45 o 30 imágenes y no volvía a subir hasta salir de la sala.
- **Lentitud tras ganar (28–36 ms unos segundos), causa ✅:** no son las cuentas de las monedas, sino su sonido. El juego volvía a descomprimir el mismo efecto cada vez que sonaba (272 esperas por 100 imágenes, ~11 ms cada una, 21 ms de descompresión por imagen). [CPU-bound] En el resto del juego pasaba 20–50 veces por 100 imágenes.
- **Arreglo (n16, ✅ en la Vita 75):** los efectos de hasta 1,5 MiB se descomprimen una vez y se guardan (tope 10 MiB, `src/vita/musica.c`; `sincortos` lo quita). El regulador vuelve a subir a 45 y 60 tras 3 s con tiempo de sobra; si sale mal, espera cada vez más.
- **Salas pesadas:** casi igual que la n8 (18,5–21,3 ms); la 40 sube a 60.

## Lo siguiente
**Medido con la n16 (Vita 75, 444/222, 27-12-2026) ✅**

| | n14 | n16 |
|---|---|---|
| Jefes 152 y 235: imágenes repetidas por cada 100 refrescos | ~50 en media pelea | 0, salvo al cargar |
| Tras ganar (monedas), trabajo del juego | 22–28 ms | 8–11 ms |
| Sonido en el núcleo del juego | 0,81–0,87 ms | 0,15 ms |
| Salas pesadas, velocidad de la lógica | 47–54 fps en 9 | 48–52 en 5 (36, 78, 155, 255, 263) y 54–57 en otras 5 (170, 171, 217, 225, 284) |

### Parones, salas lentas y controles (n17 a n23, 27 y 28-12-2026)
**Medido con la n20 en la Vita 79 (444/222/222/166) ✅** Las medidas de la 0.1.0 son de la Vita 75, mismos relojes.

| | 0.1.0 | n20 |
|---|---|---|
| Peor parón, pelea de la sala 152 | 1303 ms | 100 ms |
| Peor parón, pelea de la sala 235 | 175 ms | 54 ms |
| Peor parón, conversación de la 139 (n17, Vita 75) | 1310 ms | 54 ms |
| Sala 36, media por paso | 20,2 ms | **16,7** |
| Sala 155 | 19,4 ms | **16,8** |
| Sala 78 / 255 / 263 | 19,1 / 19,4 / 21,0 ms | 19,4 / 20,0 / 21,6: sin mejora [CPU-bound] |
| Sala 40 y 146 | 16,7 ms | 16,7 |
| Salas 170, 171, 217, 225 y 284 | 17,4–18,0 ms | 17,7–18,4 |

- **Láminas (gráficos) comprimidas** (`tools/lamina.c`, `src/vita/laz.h`): 468 MB → 36 MB, ya en el orden interno de la gráfica. 21 láminas de 8 salas comparadas con las de antes: idénticas.
- **Carga por adelantado**: al entrar en una sala se cargan las láminas que se sabe que usa (`src/vita/laminas.h`, sacado de recorrer las 333 salas).
- La 36 y la 155 no eran lentas: era el parón de carga dentro de la media.
- **Guardar en otro hilo** (`src/plataforma/guarda.h`): se escribe en un archivo aparte y se cambia al final, así un corte no estropea la partida. En el PC, 4000 operaciones al azar con cortes simulados, 0 pérdidas.
- **Efectos de sonido nuevos**: se abren en el núcleo 1.
- **Vigilante** (solo en pruebas): si el juego lleva 40 s parado (eran 12: saltaba en Vita3K con el PC cargado), apunta dónde y se cierra.
- **Una Vita colgada (75) con la n18**, al guardar tras un jefe. Causa sin demostrar. Desde la n19 se guarda solo con llamadas del sistema y no se ha repetido (Vita 79 y Vita3K).
- **Afinado con perfil (PGO), n21 ❌**: 0 % de mejora en la Vita (263: 21,8 ms; 255: 20,3) y 3 MB más de memoria. Descartado. La primera n21 se cerraba al arrancar en la Vita y no en Vita3K: el compilador supuso datos alineados. `tools/comprueba_vita.sh` lo vigila desde ahora en el convertidor.
- **Controles (pedido por el usuario, n22)**: L = LT (lanzar magia), R = RT (poder carmesí); pantalla y panel trasero, izquierda = LB (cambiar magia) y derecha = RB (cambiar arma). Toques simulados en Vita3K ✅: cada toque cambia una vez. LT simulado lanza la magia en Vita3K ✅; RT, solo visto en la lista de controles del juego (el poder no estaba desbloqueado) ⚠️. **L y R físicos ⬜**: las pulsaciones simuladas del agente llegan solo a veces a la consola y no sirven para comprobarlo; hace falta pulsarlos a mano.

- **Elegir mando (pedido por el usuario, n23)**: al empezar y en Opciones > Controles sale una PS Vita genérica dibujada para el port (`tools/mando.py`), como única opción y sin flechas. Pantalla del inicio vista en la Vita 73 ✅; la de Opciones, en Vita3K.
- **Convertidor desde una carpeta vacía, versión final (n23)** ✅ (28-12-2026): los 102 archivos de datos y el programa, idénticos a los de trabajo; solo cambia el espaciado del texto de carga. Se cortó dos veces a medias y siguió bien. La compilación se tomó de una copia anterior con el mismo código (comprobado por huella), así que no se ha medido el tiempo total. Una música cortada a medias ya se detecta y se vuelve a copiar.

Queda:
1. Salas 78, 255 y 263 a 46–52 pasos por segundo [CPU-bound]: el trabajo está repartido, ninguna función pasa del 4 %. A 500 MHz se esperan ~58, ~56 y ~52 ⚠️ (cálculo, sin medir).
2. Un tirón de 100 ms en la pelea de la 152.
3. La mezcla pasa a veces de 1 ms por imagen (máx. 1,35), fuera del núcleo del juego.
4. A mano: L y R, táctil con el dedo y la partida seguida. Relojes a 500, si el usuario los sube.
5. Dos VPK, de jugar y de pruebas (guía 29 de VitaComun4Claude), y conversión de datos en la propia Vita (guía 24).

### Salas con medida antigua, repetidas (28-12-2026)
Vita 73, 444/222/222/166, programa del mismo tamaño que la n23, unos 10 s por sala (antes 2). 23 salas, sin cierres. Registro en `work/medida73/`.

- A 60 (16,7–16,8 ms): 9, 17, 37, 57, 58, 159, 266, 268, 322, 324. La 319 (pausa), la 317 y la 333, también salvo un parón (0,2, 0,6 y 0,4 s) al cambiar de sala.
- 55–58 fps: 279, 280, 281, 282, 283, 285, 290, 293 (bosque y pantano `_s`).
- 14 (créditos): media 53,6 ms contando el paso al título; unas 87 imágenes muy lentas (≈3–4 fps) ⚠️ (cálculo). Peor, 499 ms.
- 65: media 19,5 ms (≈55 fps sin contar un parón de 0,9 s); salta a la sala 9.
- Con las de n20 (78, 170, 171, 217, 225, 255, 263, 284): 313 de 334 a 60, 3 a 60 con un parón, 18 por debajo.

### Créditos lentos: arreglados y medidos en la Vita 75 (29-12-2026)
- Causa: la sala 14 mandaba dibujar unos 2500 textos por imagen, casi todos fuera de la pantalla.
- Arreglo en `src/plataforma/mods.c` (`creditos_ini`): solo en ese suceso, draw_text y draw_text_colour se saltan lo que no se ve. PC: 41 imágenes idénticas. Vita3K: trabajo del juego de 32 a 7 ms; 1601 imágenes del arranque iguales.
- Programa `build/flynn_n24.vpk`, instalado en la Vita 75 (444/222/222/166), 1491 imágenes de créditos sin cierres: antes unos 3–4 fps; ahora 60 casi todo (100 por encima de 17,6 ms), media 18,2 ms contando parones de 0,2–0,7 s al cargar imágenes, y un tramo corto al principio a unos 50 fps. Visto en el registro, no en pantalla.
- **Publicado en la 0.2.2-alpha** (`caf3491`, zip `1a92b5fa…03274`, autorizado por el usuario). Convertido desde una carpeta vacía: 102 datos idénticos; en Vita3K, 1601 imágenes iguales. Sin atajos nativos, el juego trabaja en los créditos ~15 ms en Vita3K (7 con ellos) ⚠️: en consola probablemente no llegue a 60; sin medir.

### v1.00 publicada (29-12-2026)
Release normal (no preliminar), solo el convertidor, por decisión del usuario; código `68b6437`, zip `f7ed3105…f8692`. Del paquete de la 0.2.2-alpha (el probado desde cero) solo cambian el número de versión y los documentos; no se repitió la conversión. Sigue pendiente: partida entera a mano, L, R y táctil en consola, y medir sin atajos.

## Reglas 35 y 36 de VitaComun4Claude (herramienta y release, 28-12-2026)

Comparado con la 0.2.0-alpha publicada.

- ✅ La herramienta (convertidor) va adjunta a la release, comprueba el juego por SHA-256 y convierte en el PC de cada uno.
- ✅ No hay VPK público porque llevaría el juego traducido; lo dicen el README y las notas.
- 🖥️ Admite imágenes propias para la LiveArea (carpeta `imagenes_propias/`, ignorada por git).
- 🖥️ El VPK personal queda en `build/personal/` y `LEEME.txt` dice qué lleva. Lo ya convertido en `build/montado/` se aprovecha.
- 🖥️ Probado el 28-12-2026 con el convertidor entero en una copia con los datos ya convertidos y dos imágenes propias: frente a la n23 solo cambian esas dos y la pantalla de carga (el espaciado del texto, ya conocido). No se ha instalado en Vita ni en Vita3K. Publicado en la 0.2.1-alpha.
- 🖥️ **Atajos nativos fuera del repositorio** (decisión del usuario, 28-12-2026): `nativas.c` está ahora en `local/` (ignorada por git). La herramienta lo usa si existe y, si no, compila sin él y lo avisa. Conversión desde cero sin él: 102 datos idénticos; en Vita3K, 1601 imágenes iguales a las de la n23. Sin medir la velocidad sin atajos en consola. **Publicado en la 0.2.1-alpha** (`dad72da`) y retiradas las descargas de la 0.1.0 y la 0.2.0 (autorizado por el usuario). El historial de git y las etiquetas `v0.1.0-alpha` y `v0.2.0-alpha` (con el código que GitHub adjunta solo) todavía lo llevan.
- ⚠️ `src/vita/laminas.h` está publicado: es una lista de números (qué láminas usa cada sala) sacada de recorrer el juego. La regla 35 no deja subir tablas sacadas de sus gráficos. **El usuario decidió dejarla (28-12-2026):** excepción solo para esta tabla.

## Consolas
Autorizadas por el usuario: 73, 74, 75, 76 y 79. Reservar antes de usar.
A 24-12-2026: 73 y 75 ocupadas por otros proyectos; la 74 no está en la lista de reservas; la 79 figuraba el 22-12 sin DMR ni CapUnlocker.

## Builds
| Fecha | VPK (SHA-256) | RAM pico | VRAM pico | Audio | Núcleos 0/1/2/3 | fps | Relojes | Dónde se vio |
|---|---|---|---|---|---|---|---|---|
| 24-12-2026 | Medida H2 (`c3d4edfb…8a6c45`) | 51 MiB | 2 MiB | — | 6/57/31/31 % | — | 333/222/41 | Vita 76: barra verde, sin juego |
| 24-12-2026 | H5, solo `eboot.bin` (`650f7046…4c1333`) | montones 105 MiB | texturas 70 MiB | mezcla 0,1 ms (no es consola) | — | no cuenta | Vita3K | Vita3K: título y primera zona |
| 25-12-2026 | H7s (`193abe57…9a358a`), no publicable | ≈256 MiB ⚠️ | ≤108 de 112 MiB | 0,8 ms (+3 en otro núcleo) | 64/24/3/48 % máx. | 60 (parones al cargar) | 444/222/222/166 | Vita 75: primera zona |
| 25-12-2026 | n5 (`ce368c64…1e8543`), no publicable | ≈321 MiB ⚠️ (quedan 43 libres de usuario) | ≤108 de 112 MiB | 0,5 ms de media; 2 de 378 tramos por encima de 1 ms, al cargar (máx. 4) | media 66/12/3/28 % · máx. 100/61/4/84 % | 60 en casi todas las salas; 40–50 en 11 | 444/222/222/166 | Vita 76: 334 salas. Vita 73: título, MODS y zonas |
| 25-12-2026 | n6 (`d2dfb325…5f74`), no publicable | igual que n5 | igual | igual | — | salas pesadas ~1 % mejor | 444/222/222/166 | Vita 73. En Vita3K, 1601 imágenes iguales al original |
| 25-12-2026 | n9 (`f5a4ce9f…83ef`), no publicable | ≈330 MiB ⚠️ (quedan 34 libres de usuario) | ≤108 de 112 MiB ⚠️ | 0,46 ms de media; 2 de 378 tramos por encima de 1 ms, al cargar (máx. 3,6) | media 46/12/21/22 % · máx. 100/59/42/65 % | 60 en casi todas; 44–54 en 10 | 444/222/222/166 | Vita 73: 334 salas sin cierres, zonas, título y MODS. Vita3K: 334 salas y 1601 imágenes iguales al original (n8) |
| 27-12-2026 | n10 (`abd74bea…dbc1c2`), no publicable | sin medir | sin medir | sin medir | sin medir | sin medir | — | **Solo Vita3K, sin consola**: 343 salas y todos los jefes hasta el final sin cierres; 1601 imágenes iguales al original |
| 27-12-2026 | n11 (`a4d078a6…bc7c3a`), no publicable | sin medir | sin medir | sin medir | sin medir | sin medir | — | **Solo Vita3K**: n10 + textos más rápidos; conversación de la 139 y rancho vistos; 10 776 imágenes iguales al original en el PC |
| 27-12-2026 | n14 (`370e6cf8…0ce675`), no publicable | ≈330 MiB ⚠️ (quedan 34 libres de usuario) | ≤111 de 112 MiB ⚠️ | en combate 0,81–0,87 ms de media; 30 de 92 tramos por encima de 1 ms (máx. 1,65) | en jefes, media 58/26/14/22 % · máx. 94/78/36/60 % | lógica: 60 en casi todas, 47–54 en 9 salas, jefes ~56; el dibujo baja a 45/30 en esas salas y peleas | 444/222/222/166 | Vita 75: conversación, jefes 152 y 235 y 12 salas pesadas (los demás jefes, final y partida nueva, con n12 y n13). Vita3K: 1601 imágenes iguales al original |
| 27-12-2026 | n15 (`955446c0…0c1b52`), no publicable | sin medir | sin medir | sin medir en consola | sin medir | sin medir | — | Solo Vita3K: 1601 imágenes iguales al original y autoprueba de sonido correcta |
| 27-12-2026 | n16 (`af38657e…97124f`), no publicable | ≈331 MiB ⚠️ (quedan 33 libres de usuario) | ≤111 de 112 MiB ⚠️ | en jefes, núcleo del juego 0,15 ms (máx. 0,29); la mezcla, en el núcleo 1, 0,72 ms (máx. 1,38) | en jefes, media 48/15/17/24 % · máx. 72/51/28/62 % | jefes 152 y 235 a **60 imágenes reales**; 5 salas a 48–52 | 444/222/222/166 | Vita 75: conversación, dos jefes y 12 salas pesadas; autoprueba de sonido igual que en el PC. Vita3K: 1601 imágenes iguales |
| 27-12-2026 | **0.1.0-alpha** (`d4be1662…49682b`), hecho por el convertidor público desde cero; no publicable | igual que n16 | igual | igual | igual | igual | 444/222/222/166 | Vita 75: las mismas pruebas que la n16. Vita3K: 1601 imágenes iguales. Cambian 9 de 342 piezas respecto a la n16: la copia de trabajo usaba un plan anterior al arreglo de `PROPIA_VIV` |
| 27-12-2026 | n20 (`0dd7fa60…85d06`), no publicable | ≈330 MiB ⚠️ (quedan 34 libres de usuario) | ≤110 de 112 MiB ⚠️ | núcleo del juego 0,11–0,15 ms (máx. 0,27); mezcla en el núcleo 1, 0,51–0,71 ms (máx. 1,35) | jefes, media 52/16/17/24 % · máx. 75/51/20/67 %; salas pesadas, 87/16/23/26 % · máx. 100/31/43/62 % | jefes 152 y 235 a 60; 3 salas a 46–52 | 444/222/222/166 | Vita 79: dos jefes y 12 salas pesadas, sin cierres. Vita3K: 1601 imágenes iguales |
| 27-12-2026 | n21, con PGO; descartada | 3 MiB más que la n20 | igual | igual | salas pesadas, 87/16/23/24 % | sin mejora | 444/222/222/166 | Vita 79: 12 salas pesadas. Vita3K: 1601 imágenes iguales |
| 27-12-2026 | n22: n20 + controles nuevos, sin PGO; no publicable | sin medir | sin medir | sin medir | sin medir | sin medir | — | **Solo Vita3K**: 1601 imágenes iguales; toques comprobados |
| 28-12-2026 | n23 (`12d71d1b…b2a0f5`): n22 + elegir mando; no publicable | ≈330 MiB ⚠️ (quedan 34 libres de usuario) | ≤109 de 112 MiB ⚠️ | en el jefe 152, núcleo del juego 0,15 ms (máx. 0,21); mezcla en el núcleo 1, 0,70 ms (máx. 1,13) | jefe 152, media 49/17/18/21 % · máx. 62/48/19/39 % | jefe 152 a 60 (16,71 ms; un tirón de 99,5) | 444/222/222/166 | Vita 73: elegir mando y jefe 152 hasta vencerlo. Vita3K: 1601 imágenes iguales y el mismo jefe |
| 28-12-2026 | **0.2.0-alpha** (release pública, solo el convertidor; `0a422fbf…012cb`), código `050c37f`; no publicable el VPK | igual que n23 | igual | igual | igual | igual | 444/222/222/166 | El zip publicado, probado desde una carpeta vacía: 102 datos y el programa idénticos a los de la n23 |
| 28-12-2026 | **0.2.1-alpha** (release pública, solo el convertidor; `57ff55c9…a9271`), código `dad72da`, sin atajos nativos | sin medir | sin medir | sin medir | sin medir | sin medir | — | No probada en consola. El código del zip es el de la conversión desde cero probada en el PC; en Vita3K, 1601 imágenes iguales a las de la n23 |

## Recortes (desactivables)
Ninguno.
