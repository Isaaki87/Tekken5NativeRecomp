# Tekken 5 Native Recomp

Recompilación nativa estática (AOT) de Tekken 5 PAL (SCES_532.02) para PC. **Fase F4: primera versión jugable en Windows.** `tekken5` es el juego, con ventana, sonido, mandos y tarjeta de memoria; `t5run` es la ejecución de referencia, sin ventana. Solo el juego principal: Devil Within y Arcade History quedan fuera de la v0.1.0.

No contiene datos del juego. Cada usuario aporta su propio disco; la ISO, los módulos extraídos y el código generado están excluidos de Git.

## Compilar

Clang, CMake 3.28 o posterior, Ninja y Python 3. En Windows, además, las bibliotecas de Visual Studio Build Tools.

```
python tools/fetch_deps.py
cmake -S external/ps2-web-recomp -B build/ps2wr -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang
cmake --build build/ps2wr --target eerecomp
cmake -S . -B build/win -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DT5_EERECOMP=<ruta completa de eerecomp>
cmake --build build/win
ctest --test-dir build/win
```

## Usar

```
t5disc verify <iso> --full          identifica el disco
t5disc extract <iso> private/image  prepara el análisis (contenido protegido)
python tools/inventory.py private/image <iso>
```

## Jugar

`tekken5.exe` abre su propio menú la primera vez: se elige la ISO, se comprueba que es la edición PAL compatible y se juega. No hace falta extraer nada a mano ni un lanzador. La ISO nunca se modifica.

| Tecla o botón | Efecto |
|---|---|
| F1; en el mando, L3 + R3, Select + Start durante un segundo o el botón guía | Menú de configuración, con el juego en pausa |
| F11 o Alt+Intro | Ventana / pantalla completa |
| F12 | Captura en `user/capturas` |

Todo el menú se maneja con el mando, también elegir la ISO y salir. Configuración (`tekken5.ini`), tarjeta de memoria, capturas, registros y medidas van en la carpeta `user`, junto al ejecutable, o en la de `--user-dir`.

- **Modo de vídeo**: PAL 50 Hz, PAL 60 Hz o progresivo 525p a 60 Hz. Los tres son del propio Tekken 5 y aquí se recuerdan. No tiene progresivo a 50 Hz.
- **16:9**: elegir ese formato en el menú y PANORÁMICO en OPCIONES, AJUSTES DE PANTALLA, del juego.
- **Imagen**: pantalla completa a 720p, 900p, 1080p o la del escritorio; resolución interna de x1 a x8, aparte; escalado FSR 1, Lanczos o bilineal; nitidez RCAS; FXAA. Los perfiles Ahorro, Equilibrado y Calidad son puntos de partida, no prestaciones.
- **Monitor y registro**: el monitor en pantalla es opcional. `user/registros` guarda siempre los segundos con VBlanks tardíos, imagen parada o cortes de sonido.
- **Arranque rápido**: pulsa START por el usuario en cuanto StarBlade lo admite. `--fast-boot 0` o el menú recuperan el arranque original.
- **Diagnóstico**: `--diag <carpeta>` escribe `summary.json`, `frames.csv`, `presents.csv` y `seconds.csv`.

`tools/private_kit.py` monta una carpeta portable para uso propio. No se puede distribuir: el programa está compilado a partir del código del juego.

## Ejecutar el juego recompilado

Hace falta el contenido extraído con `t5disc`. IronGS necesita además `external/glslang` (`archives` en `deps.lock.json`; `fetch_deps.py` no lo descarga).

```
build/ps2wr/eerecomp private/image/main_image.elf --out generated/ee
cmake -S host -B build/host -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DPS2_GENERATED=<ruta completa de generated/ee> -DCOREGS_GLSLANG_SHA256=<tool_sha256 de deps.lock.json>
cmake --build build/host --target t5run
python tools/reference_run.py run build/host/t5run tests/scenarios/story_fight.txt private/ref1 --boot private/image/SCES_532.02.elf --image private/image/main_image.elf --disc <iso> --frames 3000 --gs irongs
python tools/reference_run.py compare private/ref1 private/ref2
```

`cmake --build build/host --target tekken5` compila la versión jugable. Solo se ofrece en Windows (`T5_PLAY`) y necesita IronGS y VU1 compilado (`T5_VU1_GENERATED`).

`-DT5_IRONGS=OFF` deja solo el GS por software, que sirve de diagnóstico. `-DT5_VU1_GENERATED=<carpeta de vurecomp>` usa VU1 compilado; sin ella, VU1 va en el intérprete de referencia. `-DT5_VU0_GENERATED=<carpeta de vurecomp --vu0>` hace lo mismo con los cuatro de VU0 (`data/vu0_recipe*.txt`); `PS2_VU0_CHECK=1` los compara con el intérprete en cada llamada. `-DT5_ISA_VARIANTS=OFF` deja solo la variante SSE2. `-DT5_COP2=reference|check` usa la aritmética COP2 escalar o compara las dos.

| Opción de `t5run` | Efecto |
|---|---|
| `--threads 1\|ee-gs\|ee-vu\|ee-vu-gs` | Reparto en hilos. El resultado es idéntico |
| `--isa auto\|sse2\|sse41\|avx2\|ee=<isa>,vu1=<isa>` | Variante del código traducido. Pedir una que la CPU no puede ejecutar es un error |
| `--mark <fotograma>` | Mide desde ahí hasta el final |
| `--video pal50\|pal60\|525p` | Modo de vídeo del juego |
| `--pace 50` | Ritmo PAL |
| `--final-state 1` | Huella del estado final |
| `--osd-language <n>` | Idioma de la consola. Es una entrada del juego: cambia los ciclos |
| `--press-file <archivo>` | Pulsaciones, una por línea, como las de `tests/scenarios` |
| `--save-state <fotograma>:<archivo>`, `--load-state <archivo>` | Estado, para reproducir un fallo tardío |

Variables de comprobación: `PS2_VU_CHECK=1` (VU1 contra el intérprete), `PS2_VIF_CHECK=1` (UNPACK), `PS2_VU_RECORD=<carpeta>` (graba los microprogramas que faltan).

Los dos ejecutables ponen `COREGS_CORE2_PATCH_BITS=0` y `COREGS_CORE2_CLEAR_WHOLE=0` si no están definidas: son interruptores de IronGS sin documentar; `docs/ARQUITECTURA.md` explica por qué.

`T5_SIMD=scalar|sse41|avx2` fuerza la variante de los kernels de `src/simd`.

Documentación: `docs/ARQUITECTURA.md`, `docs/ESPECIFICACION_NUMERICA.md`. Licencias: `LICENSE`, `NOTICE`.

## README e ilustraciones

Los cinco README dicen lo mismo en el mismo orden. `python tests/readmes.py` comprueba estructura, cifras, enlaces, imágenes y textos alternativos.

Las ilustraciones de `docs/assets/readme` no se retocan a mano: las dibuja `python tools/art/readme_art.py [nombre…]`, sin dependencias. `tools/art/iron_art.py` es la
biblioteca reutilizable: alfabeto, acero, circuitos, discos, pantallas, chips y paletas. Este proyecto usa la roja; `use("blue")` cambia a la azul, y otro proyecto puede añadir la suya en `GLOWS`.

**Pendiente para el próximo empaquetado** (la 1.0.0 publicada lleva los README anteriores y no cambia):

- `tools/make_release.py` copia los README a la raíz del zip y a la carpeta de la versión, pero no sus imágenes. Hay que añadir `docs/assets/readme/*.svg` con esa misma ruta en los dos sitios.
- Después, pasar `python tests/readmes.py <carpeta del paquete extraído>`: falla si falta una imagen.
- En cada versión, cambiar el número en `download` y `badge-version` de `tools/art/readme_art.py`, volver a dibujarlos y actualizar los textos de los README.
