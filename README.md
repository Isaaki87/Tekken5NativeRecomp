# Tekken 5 Native Recomp

Recompilación nativa estática (AOT) de Tekken 5 PAL (SCES_532.02) para PC. **Fase F2: primera recompilación.** Arranca el juego y llega a un combate completo, sin ventana, sonido ni mando: es una ejecución de referencia, no una versión jugable.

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

`-DT5_IRONGS=OFF` deja solo el GS por software, que sirve de diagnóstico. `-DT5_GAME_ISA=sse41|avx2` cambia el ISA del código EE. `-DT5_VU1_GENERATED=<carpeta de vurecomp>` usa VU1 compilado en lugar del intérprete de referencia.

`T5_SIMD=scalar|sse41|avx2` fuerza una variante.

Documentación: `docs/ARQUITECTURA.md`, `docs/ESPECIFICACION_NUMERICA.md`. Licencias: `LICENSE`, `NOTICE`.
