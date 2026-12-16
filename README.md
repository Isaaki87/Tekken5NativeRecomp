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
| F1, o el botón guía del mando | Menú de configuración, con el juego en pausa |
| F11 o Alt+Intro | Ventana / pantalla completa |
| F12 | Captura en `user/capturas` |

Configuración (`tekken5.ini`), tarjeta de memoria, capturas y medidas van en la carpeta `user`, junto al ejecutable, o en la de `--user-dir`.

- **60 Hz y 16:9 son opciones del propio Tekken 5**: OPCIONES, AJUSTES DE PANTALLA. El juego no guarda la de 60 Hz en la tarjeta. Para 16:9, elegir también ese formato en F1.
- **Arranque rápido**: pulsa START por el usuario en cuanto StarBlade lo admite. `--fast-boot 0` o el menú recuperan el arranque original.
- **Diagnóstico**: `--diag <carpeta>` escribe `summary.json`, `frames.csv`, `presents.csv` y `seconds.csv`.

`tekken5 --help` da las demás opciones, que son de prueba.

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

`-DT5_IRONGS=OFF` deja solo el GS por software, que sirve de diagnóstico. `-DT5_VU1_GENERATED=<carpeta de vurecomp>` usa VU1 compilado; sin ella, VU1 va en el intérprete de referencia. `-DT5_ISA_VARIANTS=OFF` deja solo la variante SSE2. `-DT5_COP2=reference|check` usa la aritmética COP2 escalar o compara las dos.

| Opción de `t5run` | Efecto |
|---|---|
| `--threads 1\|ee-gs\|ee-vu\|ee-vu-gs` | Reparto en hilos. El resultado es idéntico |
| `--isa auto\|sse2\|sse41\|avx2\|ee=<isa>,vu1=<isa>` | Variante del código traducido. Pedir una que la CPU no puede ejecutar es un error |
| `--mark <fotograma>` | Mide desde ahí hasta el final |
| `--pace 50` | Ritmo PAL |
| `--final-state 1` | Huella del estado final |
| `--osd-language <n>` | Idioma de la consola. Es una entrada del juego: cambia los ciclos |
| `--press-file <archivo>` | Pulsaciones, una por línea, como las de `tests/scenarios` |
| `--save-state <fotograma>:<archivo>`, `--load-state <archivo>` | Estado, para reproducir un fallo tardío |

Variables de comprobación: `PS2_VU_CHECK=1` (VU1 contra el intérprete), `PS2_VIF_CHECK=1` (UNPACK), `PS2_VU_RECORD=<carpeta>` (graba los microprogramas que faltan).

Los dos ejecutables ponen `COREGS_CORE2_PATCH_BITS=0` y `COREGS_CORE2_CLEAR_WHOLE=0` si no están definidas: son interruptores de IronGS sin documentar; `docs/ARQUITECTURA.md` explica por qué.

`T5_SIMD=scalar|sse41|avx2` fuerza la variante de los kernels de `src/simd`.

Documentación: `docs/ARQUITECTURA.md`, `docs/ESPECIFICACION_NUMERICA.md`. Licencias: `LICENSE`, `NOTICE`.
