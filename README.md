# Tekken 5 Native Recomp

Recompilación nativa estática (AOT) de Tekken 5 PAL (SCES_532.02) para PC. **Fase F1: fundación.** Todavía no ejecuta el juego.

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

`T5_SIMD=scalar|sse41|avx2` fuerza una variante.

Documentación: `docs/ARQUITECTURA.md`, `docs/ESPECIFICACION_NUMERICA.md`. Licencias: `LICENSE`, `NOTICE`.
