# Arquitectura de la fundación

## Capas

`src/` es el núcleo: C++20 sin Windows, SDL3 ni Vulkan. El host (ventana, audio, IronGS) será otra biblioteca que depende del núcleo, nunca al revés.

| Carpeta | Contenido |
|---|---|
| `src/core` | Relojes |
| `src/disc` | ISO9660, LZSS, verificación e imagen del programa |
| `src/numeric` | Referencia escalar |
| `src/simd` | Detección, tablas de kernels y variantes |
| `src/vu` | Registro de microprogramas |

## Multi-SIMD

Tres niveles, todos elegidos **fuera del camino crítico**:

1. **Kernels de familia** (`KernelTable`): una tabla por ISA, elegida una vez al arrancar.
2. **Código EE generado**: los mismos `.cpp` se compilan una vez por ISA con `-Dgen=gen_<isa>`, `-Dregister_generated_code=register_generated_code_<isa>`, `-DPS2_ISA_NAMESPACE=isa_<isa>` y las opciones de esa ISA. Al arrancar se registra una sola tabla. El generador no cambia; las llamadas internas no llevan despacho.
3. **Microprogramas VU** (`ProgramRegistry`): identificados por hash y comparados byte a byte. La variante se fija al crear el registro y el programa se resuelve al subir el microcódigo.

La selección exige CPUID y que el sistema operativo guarde los registros (OSXSAVE y XCR0). AVX-512 se detecta y nunca se elige; pedirlo es un error. NEON está reservado.

**Regla de enlace.** Una función `inline` compilada con AVX2 no puede compartirse con la ruta base, porque el enlazador conservaría una sola copia. Por eso todo es interno o lleva la ISA en el nombre. `tools/isa_gate.py` lo comprueba en cada objeto.

Para añadir una ISA: un archivo `kernels_<isa>.cpp`, una entrada en `table_for` y una variante del código generado.

## Host de referencia (`host/`)

`t5run` une el código EE generado, el runtime de la base, la auditoría y un GS: IronGS o el de software. No tiene ventana.

- **Guardián de código** (`Audit::enter`). El código traducido se ejecuta sin leer la memoria del guest, así que seguiría corriendo aunque el juego hubiera cargado otra cosa en esa dirección. En cada entrada por el despachador se compara el bloque de 64 bytes con la imagen traducida. Si difiere, la ejecución se detiene y registra dirección, registros y contenido. Una escritura en el segmento invalida el bloque. Los saltos directos entre unidades no pasan por el despachador: los cubre la comparación completa de los segmentos en cada VBlank.
- **Sin intérprete silencioso.** `t5run` rechaza `PS2_INTERP`. El código EE sin traducir detiene la ejecución.
- **Huella por fotograma** (`frames.txt`): ciclos, registros EE, RAM, scratchpad, memoria VU0, registros y memoria VU1, RAM del IOP, RAM del SPU2, sucesos y su número. `tools/reference_run.py compare` nombra el primer fotograma y la columna que divergen.
- **Reloj de consola fijo**: 2005-01-01 más los fotogramas ejecutados.

## Relojes

| Reloj | Fuente | Puede frenar a otro |
|---|---|---|
| Ciclos guest | Entero, 294 912 000 Hz | Es la referencia |
| Simulación | Campo k en `floor(k · Hz · den / num)` ciclos | No |
| Audio | Una muestra cada 6144 ciclos | No |
| Presentación | Host; lee el último campo | No: repite u omite campos |

El tiempo del host no aparece en `src/core/timebase.hpp`. El ajuste entre el audio producido y el dispositivo será del host.
