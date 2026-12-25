# Viabilidad: Flynn: Son of Crimson en PS Vita (24-12-2026)

🖥️ medido en PC · ⚠️ estimación · 📄 documentación. **Nada se ha ejecutado todavía, ni en Vita3K ni en la consola.**

## Copia analizada
| Dato | Valor |
|---|---|
| Tienda | Steam, App ID 737520, build 7784974, depósito 737521 (manifiesto 4804198257279979508) |
| Versión | 1.1.0.0, ejecutable del 26-11-2021 |
| ¿Legal? | Instalada por Steam; `steam_api.dll` con firma válida de Valve; sin archivos de crack y sin sección de protección en el `.exe`. Sin señales de piratería |

| Archivo | Bytes | SHA-256 |
|---|---|---|
| `Flynn Son of Crimson.exe` | 32 029 696 | `AE2FF96A96EAA0E98DDF9B040C1551E554B1BD52EBF89BFF86B7C16501D1CDE8` |
| `data.win` | 78 593 754 | `1BA1193C4D18E4C26EF652C894F9E51C8303BC1684434EBB08DF3F153DF9E732` |
| `audiogroup1.dat` | 211 945 789 | `74876FA7CB92DE4E9629750FB62BC3F7218DAD3502FE65ED670F1BBCA55779C6` |
| `audiogroup2.dat` | 3 921 615 | `891E554957F687DE278527C57F10A4D9243893162F0092CC860482765568045B` |
| `audiogroup3.dat` | 762 776 | `38CA596A698E5C01292C507CE5C2BDF16FB947A8D1E876A91E6F64A11515299F` |
| `steam_api.dll` | 239 392 | `44ABD6CF539F2A45F749762CDD92A47C15F49E7848361EF49DFE3591E20DC428` |

## El juego en números 🖥️
| Dato | Valor |
|---|---|
| Motor | GameMaker Studio 2 (formato 17, con secuencias y curvas: serie 2.3), **YYC**: `data.win` no trae `CODE`, `VARI` ni `FUNC` |
| Lógica | x86 de 32 bits. 23,0 MiB de código del juego (~5,7 millones de instrucciones) y 2,7 MiB de motor |
| Nombres | **Se conservan 7141 funciones `gml_*` con su dirección** (3285 eventos, 2843 de instancias de sala, 342 scripts, 336 de sala, 335 globales) |
| API gráfica | Direct3D 11, 2D por lotes |
| Imagen | Ventana 960×540, vista 480×270 ampliada ×2 en 338 salas: encaja en 960×544 con 2 líneas negras arriba y abajo |
| Ritmo | 60 pasos por segundo |
| Contenido | 343 salas, 875 objetos, 2479 sprites, 86 caminos, 25 fuentes |
| Objetos colocados por sala | Media 60, máximo 546 (`rm_citadel_reach_3`) |
| Shaders | 6: paleta (3 variantes), luces, grises y filtro CRT |
| Texturas | 50 páginas: 1868 MiB sin comprimir, 467 MiB en DXT5 |
| Audio | 273 sonidos, casi todos Ogg Vorbis. Música: 202 MiB. Cinco efectos a 96 kHz |
| Extensión | `display_mouse_lock.dll` (sujeta el ratón): se anula |
| Idiomas | 8 archivos de texto (`LATAM` incluido) |

Comparación del código del juego y su motor: Momodora 7,8 MiB (✅ 60 fps en casi todo), **Flynn 25,7 MiB**, Rivals of Aether 83,7 MiB (no llega a 60 en combates de 4).

## Caminos
| Camino | Trabajo | Riesgo | Juicio |
|---|---|---|---|
| **A. Motor propio + funciones del juego traducidas de x86 a C** (Momodora) | Alto | Medio-alto | **Recomendado** |
| B. Traducir el `.exe` entero (Rivals) | Alto | Alto: el motor de Windows traducido es lo que más pesó en Momodora | Reserva |
| C. YoYo Loader | Bajo | Necesita una versión de Android; no he encontrado ninguna | Descartado salvo que aparezca |
| D. Rehacer la lógica a mano | Enorme | No sería el mismo juego | Descartado |

**Riesgo propio de A:** las estructuras internas de esta versión (2.3) no son las de Momodora (1.4) ni Rivals (2.2). Hay que
deducirlas del ejecutable. En los documentos leídos no hay otro port de YYC 2.3.

## Dibujo: vitaGL
- Encaja con un juego 2D por lotes y es lo que usan los ports GameMaker anteriores.
- vkvita no aplica: el juego no usa Vulkan, y es GPL-3.0 y experimental 📄.
- sceGxm directo: solo si las medidas demuestran que vitaGL no cabe en el tiempo de frame.
- Precisión: baja para color; media para coordenadas; alta solo en la comparación de la paleta (falló en Momodora).

## Presupuesto (500/222 MHz, 60 fps = 16,7 ms)
| Recurso | Previsión | Límite | ¿Justo? |
|---|---|---|---|
| CPU | Primera zona, traducido y aligerado: ~10–11 ms de hilo principal a 333 MHz, ~7–11 a 500 ⚠️ (medido en PC y escalado; ver H5 del roadmap). Reparto objetivo: lógica ≤ 9 ms, dibujo ≤ 5 ms ⚠️ | 16,7 ms | **Sí, es el riesgo principal** [CPU-bound] |
| GPU | 4–8 ms ⚠️; sospechosos: luces y filtro CRT | 16,7 ms | A vigilar |
| RAM | 200–270 MiB ⚠️ (código 26, datos 40–60, vitaGL ~50, objetos y sonido el resto) | 381 MiB | Holgado **solo si** las texturas (608 MiB sin comprimir) y la música (~212 MiB) no se cargan enteras, como hace el original |
| VRAM | Páginas enteras en DXT5: mediana 70, máximo **102 MiB** 🖥️, sin contar superficies (~15–20 ⚠️) ni lo que se crea por código | 112 MiB | **Sí** [VMEM-bound] |
| Audio | Mezcla y descompresión en otro núcleo; < 1 ms en el principal ⚠️ | 1 ms | No |

- El cálculo por sala suma 54 MiB de páginas fijas (jugador, interfaz, efectos, enemigos…) y las de los objetos, fondos y baldosas colocados.
- Salida para la VRAM: lo realmente usado por los elementos colocados no pasa de 13,2 MiB por sala 🖥️. Se guardarán trozos de página en vez de páginas de 4096×4096 enteras.
- Núcleos: 0 lógica, 1 envío del dibujo, 2 sonido y carga, 3 tareas en segundo plano (con CapUnlocker).

## Medido en la consola (25-12-2026, Vita 75, 444/222 MHz)
Primera zona a 60, 8–11 ms de trabajo del juego por frame, gráfica ~5–8 ms. La condición para seguir se cumple en esta zona; faltan las salas pesadas y los jefes. Detalle en [ROADMAP.md](ROADMAP.md), H7.

## Qué se podrá publicar
| Pieza | ¿Pública? |
|---|---|
| Motor, herramientas y documentos propios | Sí |
| VPK con la lógica del juego traducida | **No**, solo uso personal |
| Convertidor: cada persona genera su VPK en su PC desde su copia de Steam | Sí |
| Arte, música, textos o portada del juego | **No** |

## Condición para seguir
Antes de traducirlo todo: unas pocas funciones pesadas (`obj_player`, `obj_new_lighting`, `obj_GUI`) y medir sus milisegundos **en una Vita real**.
Vita3K comprueba que el juego se comporta bien, pero su velocidad no dice nada de la consola.

## Documentación consultada (24-12-2026) 📄
- vitaGL: exige `libshacccg.suprx`; `HAVE_SHADER_CACHE` guarda shaders compilados. DMR: hasta 381 MiB con `sceAppMgrGrowMemory`, probado solo en 3.65. CapUnlocker: cuarto núcleo.
- psp2-tooling: medición avanzada; pide Linux y módulos de DevKit 3.65. No hace falta para empezar.
- Vita3K: última compilación, 4736 (24-12-2026).
- **No se pudo leer** la wiki de HENkaku ni psdevwiki (bloquean el acceso automático): las cifras de hardware salen de `_VitaComun/HARDWARE_VITA.md`.
