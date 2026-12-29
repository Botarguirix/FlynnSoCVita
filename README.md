# Flynn: Son of Crimson PSVITA

**ULTRA IA VIBECODED!**

[Español](#español) · [English](#english)

![Mapa de controles de PS Vita / PS Vita control map](docs/controls.png)

## Español

Port nativo de *Flynn: Son of Crimson* para PS Vita. No es un emulador: el programa del juego se traduce a la consola y un motor propio se encarga del dibujo, el sonido y los mandos. **Los datos salen de tu propia copia de Steam.**

**Versión 0.2.2-alpha** · Title ID `FLYN00001` · Estado: las 334 salas y pantallas recorridas en una PS Vita real sin cierres, casi todas a 60 fps con 444 MHz. En 3 salas muy cargadas baja a 46–52 fps y va algo más lento. Esas cifras son de una versión con atajos nativos que **no están en el repositorio**: la que genera el convertidor va sin ellos, las salas cargadas irán algo más lentas y no se ha medido en la consola. Falta jugarlo entero a mano. Detalle en [docs/SALAS.md](docs/SALAS.md)

### 🤖 Proyecto 100 % "vibecoded"

Todo (código, herramientas, pruebas y documentación) lo ha escrito una IA. El usuario dirige, prueba en la Vita real y dice qué ve. Puede haber errores que nadie ha revisado a mano.

| Modelo de IA | Uso |
|---|---|
| **Claude Opus 5.6** (Anthropic) | Modelo principal: diseño, traductor, motor, pruebas y documentación |
| **Claude Sonnet 5.6** (Anthropic) | Parte del desarrollo |

Herramienta: Claude Code.

### ⚠️ Aviso legal

- **Este proyecto NO apoya, promueve ni facilita la piratería.** Necesitas tu propia copia legal del juego en Steam.
- El repositorio **no incluye nada del juego**: ni programa, gráficos, música, textos, logros ni sus imágenes.
- El VPK que se genera lleva el juego traducido a partir de tu copia: es **solo para uso personal** y no se comparte.
- Proyecto de fans sin ánimo de lucro, sin relación con los autores del juego, Valve ni Sony.

### Versión de Steam necesaria

| Dato | Valor |
|---|---|
| Juego | *Flynn: Son of Crimson*, Steam, App ID **737520** |
| Build probada | **7784974** (versión 1.1.0.0) |
| `Flynn Son of Crimson.exe` | 32 029 696 bytes · SHA-256 `AE2FF96A96EAA0E98DDF9B040C1551E554B1BD52EBF89BFF86B7C16501D1CDE8` |
| `data.win` | 78 593 754 bytes · SHA-256 `1BA1193C4D18E4C26EF652C894F9E51C8303BC1684434EBB08DF3F153DF9E732` |

```powershell
Get-FileHash "Flynn Son of Crimson.exe" -Algorithm SHA256
```

### Requisitos

- PS Vita con HENkaku/HENlo, VitaShell y `libshacccg.suprx`.
- Plugins [DMR](https://github.com/GrapheneCt/DMR) (más memoria) y [CapUnlocker](https://github.com/GrapheneCt/CapUnlocker) (cuarto núcleo).
- Unos 350 MB libres.
- Relojes: el juego pone 444/222. Subir a 500 MHz es decisión tuya: más margen, más calor y más desgaste.

### Instalación

1. Descarga `FlynnSoCVita-…-convertidor.zip` de [Releases](https://github.com/Botarguirix/FlynnSoCVita/releases) y descomprímelo.
   No hay VPK para descargar: llevaría el juego traducido, así que lo genera cada uno con su copia.
2. Doble clic en **`CONVERTIR.bat`**. Busca el juego en Steam, comprueba la versión y deja en `build/personal/` el `flynn.vpk`, la carpeta `datos/` y un `LEEME.txt`. Requisitos en «Compilar».
3. Copia lo que hay dentro de `datos/` a `ux0:data/flynn/` e instala el VPK con VitaShell.
4. Abre el juego. Las partidas se guardan en `ux0:data/flynn/guardar/`.
5. **Si vienes de la 0.1.0:** repite la conversión y copia los datos otra vez; antes, borra de la Vita la carpeta `ux0:data/flynn/tex/` (los gráficos ocupan ahora 36 MB en vez de 468). La carpeta `guardar/` no se toca.

### Controles

| Botón | Acción |
|---|---|
| Cruceta / stick izquierdo | Moverse |
| ✕ | Saltar |
| □ | Atacar |
| ○ | Rodar |
| △ | Curarse |
| **L** (LT del mando) | Lanzar magia |
| **R** (RT del mando) | Poder carmesí |
| **LB**: mitad izquierda de la pantalla (parte baja), o panel trasero izquierdo | Cambiar de magia |
| **RB**: mitad derecha de la pantalla (parte baja), o panel trasero derecho | Cambiar de arma |
| Tocar el marcador, el icono de magia o el de arma | Curarse, cambiar magia, cambiar arma |
| SELECT / START | Inventario / menú |

- En los menús basta con **tocar la opción**.
- Al elegir mando solo sale la PS Vita. El juego llama L2 y R2 a los botones L y R de la consola, y L1 y R1 a los táctiles.
- Los botones se cambian en el propio juego: *Options > Controls > Controller*.
- La imagen se rehace con `python tools/make_controls.py`.

### Menú MODS

Está en el título y en la pausa, con el mismo aspecto que los menús del juego.

| Opción | Qué hace |
|---|---|
| Letra | La original o 15 tipos libres |
| Color de la letra | 6 colores |
| Pantalla táctil / Panel trasero | Activar o desactivar cada uno |
| Botones dibujados | PlayStation o Xbox |
| Imágenes por segundo | Automático, 60, 45 o 30. **La lógica va siempre a 60**: el juego no se ralentiza |
| Ir a una zona | Saltar a cualquier zona y sala |
| Trucos | Vida infinita, desbloquear todo, rellenar |
| Logros | Los 22 logros de Steam, con su imagen, guardados en la consola |

En *Automático*, una sala que no llega a 55 se dibuja a 45 o a 30, y vuelve a 60 en cuanto sobra tiempo.

### Compilar

En WSL (Ubuntu), con [VitaSDK](https://vitasdk.org/), sus bibliotecas vitaGL, vitaShaRK, mathneon, libvorbis y libogg, `gcc` y Python 3 con Pillow. Es lo que usa `CONVERTIR.bat`; no instala nada por su cuenta y, si falta algo, dice qué:

```bash
sudo apt install gcc binutils python3 python3-pil git cmake curl
./vdpm vitaGL vitaShaRK libmathneon SceShaccCgExt libvorbis libogg   # en la carpeta vdpm, tras instalar VitaSDK
```

A mano, una sola orden hace todo, desde tu copia de Steam hasta el VPK y los datos:

```bash
tools/montar.sh "/mnt/c/Program Files (x86)/Steam/steamapps/common/Flynn Son of Crimson"
```

- Tarda alrededor de una hora y deja en `build/personal/` el archivo `flynn.vpk` y la carpeta `datos/`, que se copia a `ux0:data/flynn/`.
- Primero comprueba que está todo y que tu copia es la build 7784974. Si se corta, se repite: solo rehace lo que falta.
- `LETRAS=recursos/letras` añade los tipos de letra del menú MODS (`CONVERTIR.bat` lo hace solo). `VGL=carpeta` indica dónde están las bibliotecas si no están en VitaSDK.
- Imágenes propias en la pantalla de inicio de la Vita (opcional): crea la carpeta `imagenes_propias/` con `icon0.png` (128×128), `pic0.png` (960×544), `bg.png` (840×500) o `startup.png` (280×158), las que quieras, y repite la orden. De otro tamaño se recortan por el centro.
- `LEEME.txt` dice qué lleva el VPK.
- El resultado lleva el juego traducido: es **solo para ti**. No lo compartas.

Las comprobaciones están en [docs/ROADMAP.md](docs/ROADMAP.md).

### Créditos

*Flynn: Son of Crimson* es de sus autores y su editora. Gracias a VitaSDK, vitaGL y vitaShaRK (Rinnegatamante), libvorbis/libogg (Xiph.Org) y a los autores de los tipos de letra (licencia OFL).

### Documentación

[Roadmap](docs/ROADMAP.md) · [Viabilidad](docs/VIABILIDAD.md) · [Salas](docs/SALAS.md) · [Notas de versión](docs/PUBLICAR.md)

## English

Native PS Vita port of *Flynn: Son of Crimson*. Not an emulator: the game's program is translated for the console and a custom engine handles graphics, sound and input. **All data comes from your own Steam copy.**

**Version 0.2.2-alpha** · Status: all 334 rooms and screens visited on a real PS Vita without crashes, almost all at 60 fps at 444 MHz. 3 very busy rooms drop to 46–52 fps and the game slows down there. Those figures come from a build with native shortcuts that are **not in this repository**: the converter builds without them, so busy rooms will be somewhat slower (not measured on a console). A full manual playthrough is still pending. See [docs/SALAS.md](docs/SALAS.md)

**100% "vibecoded":** all code, tools, tests and docs were written by AI (**Claude Opus 5.6**, main model, and **Claude Sonnet 5.6**, both by Anthropic, through Claude Code). The user directs and tests on real hardware. Expect bugs nobody has reviewed by hand.

**Legal:** this project does NOT support piracy. You need your own legal Steam copy. The repository contains nothing from the game. The VPK you build contains the game translated from your copy: personal use only, do not share it. Non-profit fan project, not affiliated with the game's authors, Valve or Sony.

**Required version:** Steam App ID 737520, build 7784974 (1.1.0.0). Hashes in the Spanish table above.

**Requirements:** HENkaku/HENlo, VitaShell, `libshacccg.suprx`, DMR, CapUnlocker, about 350 MB free. The game sets 444/222 MHz; raising it to 500 is up to you (more heat and wear).

**Controls:** D-pad/left stick move · ✕ jump · □ attack · ○ roll · △ heal · L (LT) cast magic · R (RT) crimson power · lower-left of the screen or left rear pad = LB (switch magic) · lower-right or right rear pad = RB (switch weapon) · tap the HUD to heal or switch · tap menu entries · SELECT inventory · START menu.

**Easy way:** download `FlynnSoCVita-…-convertidor.zip` from [Releases](https://github.com/Botarguirix/FlynnSoCVita/releases), unzip it and double-click `CONVERTIR.bat`. There is no VPK to download, because it would contain the translated game: everyone builds their own from their own copy.

**Build by hand:** in WSL, with VitaSDK (vitaGL, vitaShaRK, mathneon, libvorbis, libogg), gcc and Python 3 with Pillow, run `tools/montar.sh "GAME FOLDER"`. It takes about an hour and leaves `flynn.vpk` and `datos/` (copy it to `ux0:data/flynn/`) in `build/personal/`, with a `LEEME.txt` that lists what the VPK contains. Optional custom LiveArea images go in `imagenes_propias/` (`icon0.png` 128×128, `pic0.png` 960×544, `bg.png` 840×500, `startup.png` 280×158).

**MODS menu** (title and pause): font, text colour, touch screen, rear touchpad, button icons, frame rate (Auto/60/45/30, game logic always at 60), go to a zone, cheats, and the 22 Steam achievements stored locally.
