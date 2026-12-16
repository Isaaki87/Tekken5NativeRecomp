# Tekken 5 Native Recomp

Recompilación nativa estática (AOT) de Tekken 5 PAL (SCES_532.02) para PC. **Fase F3: varias ISA y varios hilos.** Arranca el juego y juega combates completos en Story, Arcade, Time Attack, Team Battle, Survival y Practice, sin ventana, sonido ni mando: es una ejecución de referencia, no una versión jugable.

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

## Ejecutar el juego recompilado

Hace falta el contenido extraído con `t5disc`. IronGS necesita además `external/glslang` (`archives` en `deps.lock.json`; `fetch_deps.py` no lo descarga).

```
build/ps2wr/eerecomp private/image/main_image.elf --out generated/ee
cmake -S host -B build/host -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DPS2_GENERATED=<ruta completa de generated/ee> -DCOREGS_GLSLANG_SHA256=<tool_sha256 de deps.lock.json>
cmake --build build/host --target t5run
python tools/reference_run.py run build/host/t5run tests/scenarios/story_fight.txt private/ref1 --boot private/image/SCES_532.02.elf --image private/image/main_image.elf --disc <iso> --frames 3000 --gs irongs
python tools/reference_run.py compare private/ref1 private/ref2
```

`-DT5_IRONGS=OFF` deja solo el GS por software, que sirve de diagnóstico. `-DT5_VU1_GENERATED=<carpeta de vurecomp>` usa VU1 compilado; sin ella, VU1 va en el intérprete de referencia. `-DT5_ISA_VARIANTS=OFF` deja solo la variante SSE2. `-DT5_COP2=reference|check` usa la aritmética COP2 escalar o compara las dos.

| Opción de `t5run` | Efecto |
|---|---|
| `--threads 1\|ee-gs\|ee-vu\|ee-vu-gs` | Reparto en hilos. El resultado es idéntico |
| `--isa auto\|sse2\|sse41\|avx2\|ee=<isa>,vu1=<isa>` | Variante del código traducido. Pedir una que la CPU no puede ejecutar es un error |
| `--mark <fotograma>` | Mide desde ahí hasta el final |
| `--pace 50` | Ritmo PAL |
| `--final-state 1` | Huella del estado final |

Variables de comprobación: `PS2_VU_CHECK=1` (VU1 contra el intérprete), `PS2_VIF_CHECK=1` (UNPACK), `PS2_VU_RECORD=<carpeta>` (graba los microprogramas que faltan).

`t5run` pone `COREGS_CORE2_PATCH_BITS=0` si no está definida: es un interruptor de IronGS sin documentar; `docs/ARQUITECTURA.md` explica por qué.

`T5_SIMD=scalar|sse41|avx2` fuerza la variante de los kernels de `src/simd`.

Documentación: `docs/ARQUITECTURA.md`, `docs/ESPECIFICACION_NUMERICA.md`. Licencias: `LICENSE`, `NOTICE`.
