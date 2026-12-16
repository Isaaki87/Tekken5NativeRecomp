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

## Hilos (`--threads`)

| Hilo | Trabajo |
|---|---|
| EE | CPU principal, IOP, SPU2, VU0 y COP2. Decide el orden de todo |
| VU1 | VIF1 y microprogramas |
| GS | IronGS; es el hilo principal del proceso |

Cada flecha es una cola de un productor y un consumidor. El EE nunca lee un resultado de los otros hilos sin vaciar antes la cola, así que los ciclos y el orden de sucesos no dependen del host. `flush_vu_thread()` se llama antes de leer memoria VU1 y en cada VBlank auditado. Los sucesos que genera VU1 se insertan en el punto que les corresponde en el orden de un solo hilo. Un PATH1 con SIGNAL, FINISH o transferencia de salida detendría la ejecución con un error: el EE no podría verlo a tiempo. No ha ocurrido.

**Despertares de la cola.** Un aviso puede llegar tarde, cuando su mensaje ya se ha consumido. Por eso el contador que mira el consumidor solo cambia después de borrar su marca de espera, y solo el productor borra la suya. `ring_test` lo comprueba: con el código anterior, el consumidor dormía hasta agotar su plazo y, en Windows, un productor con la cola llena se quedaba bloqueado.

No hay cuarto hilo: el IOP y el SPU2 cuestan unos 2 ms por fotograma, menos de lo que haría falta para compensar la sincronización, y su orden respecto al EE es observable.

## VU1 compilado

`vurecomp` traduce los microprogramas grabados. Los registros viven en variables locales y se escriben al salir. Un programa no inventariado va al intérprete, con el mismo resultado y más coste; `PS2_VU_RECORD` lo graba.

## COP2

`ps2/vu.hpp` tiene dos versiones: `reference()`, en enteros, y `vector()`, que calcula cuatro componentes a la vez en binary64. Solo usa binary64 donde el resultado es exacto con cualquier modo de redondeo, y luego recorta los bits como la PS2. Sin FMA ni *fast-math*.

## Ajustes de IronGS

Son interruptores internos: hay que repetir la comparación de imágenes al cambiar de versión. `set_renderer_switches()` los pone. Decisión tomada al cerrar F4: se mantienen, e IronGS no se modifica.

Tekken 5 sube unas 30 texturas por fotograma encima de un búfer que también se dibuja. IronGS combina esas escrituras bit a bit y espera a la GPU muchas veces. `COREGS_CORE2_PATCH_BITS=0` evita esa ruta. La imagen es idéntica en todas las comparaciones hechas.

`COREGS_CORE2_CLEAR_WHOLE=0` evita un fallo. IronGS convierte el relleno de un búfer entero en un borrado de su imagen. Después de que el sol del escenario urbano dibuje un búfer de 128 × 128 sobre la memoria de texturas, ese camino deja todas las texturas en negro hasta el final de la sesión. El relleno como dibujo es correcto, y no cuesta más de forma medible.

## Campos entrelazados

Tekken 5 muestra medio cuadro distinto en cada VBlank. Lo primero que hace tras un VBlank es copiar su imagen al búfer visible, así que lo que se compone en el VBlank siguiente es **el campo que termina**. `IronGsObserver` lo indica así y escribe `SYNCV`, que en la consola programa la BIOS: sin él, IronGS trata la señal como progresiva y la imagen tiembla una línea.

## Modos de vídeo (`host/video_mode.cpp`)

El cambio de modo lo hace siempre el código del juego; el host solo lo pide.

| Modo | `SetGsCrt` | Cómo se pide |
|---|---|---|
| PAL 50 Hz | (1, 3) | Arranque normal |
| PAL 60 Hz | (1, 2) | Una vez, cuando la pantalla del juego ya existe, se escriben los mismos tres campos que deja su menú AJUSTES DE PANTALLA: el valor de la opción, el modo y la marca de cambio pendiente. El bucle principal lo aplica en el cuadro siguiente |
| Progresivo 525p, 60 Hz | (0, 0x50) | Argumento de arranque `vga`, que el programa ya admite. El menú PAL no lo ofrece |

La petición de 60 Hz es **la única escritura del host en la memoria del juego**. Antes comprueba el objeto de pantalla (número, 640 × 448, modo PAL, nada pendiente); si no es el esperado, no toca nada y sigue a 50 Hz. Ningún modo progresivo del programa va a 50 Hz. La tarjeta de memoria no guarda ni cambia el modo.

## Opciones de IronGS que actúan

IronGS 0.2.0 lee `COREGS_HW_PRESENT_FILTER`, `COREGS_HW_CAS_SHARPNESS` y `COREGS_HW_SHADEBOOST`, pero el renderizador que dibuja no las usa: la imagen no cambia ni un píxel. Se usan `COREGS_CORE2_PRESENT_FILTER`, `COREGS_CORE2_FSR_SHARPNESS` y `COREGS_HW_POSTFX=fxaa`, comprobadas con imágenes. `COREGS_CORE2_ANISO` deja bloques visibles en el suelo y no se ofrece. Se leen al arrancar, por eso esos cambios piden reiniciar.

## Host jugable (`host/play/`)

| Hilo | Trabajo |
|---|---|
| Principal | Ventana, menú, monitor, registro y sucesos de SDL |
| EE, VU1, GS | Los de la sección «Hilos». GS es el único que toca IronGS |
| Audio (SDL) | Pide muestras al dispositivo |
| Auxiliares | Escritura de la tarjeta, medidas, capturas PNG |

`Game::vblank()` es el único punto donde el host toca el guest: entrada, ritmo, modo de vídeo y sonido, siempre en el mismo instante del tiempo guest. Por eso `tekken5` y `t5run` dan los mismos ciclos y las mismas huellas con la misma entrada y el mismo idioma.

**Paradas de la GPU.** El juego pide tan poco que una tarjeta potente baja a su frecuencia mínima. Cuando la carga sube, puede parar 50–220 ms mientras cambia de estado. `Backlog` deja que hasta 12 cuadros esperen al hilo GS, de modo que ni la simulación ni el sonido se detienen. Si la tarjeta va siempre atrasada, el límite vuelve a 2 para no añadir latencia.

**Sonido.** Una cola propia entre el SPU2 y el dispositivo. La velocidad de *reproducción* se ajusta como mucho un 0,5 %, según lo llena que esté la cola; la del guest, nunca.

**Arranque rápido.** StarBlade es un bucle que termina por sí mismo al pulsar START cuando ya se ha cargado lo que hay detrás. `FastBoot` mira el estado de ese bucle y pulsa START, como haría un jugador. No se escribe en la memoria del juego ni se salta nada.

**Tarjeta.** Un hilo la escribe en un archivo temporal y la sustituye de una vez, conservando la copia anterior. Al arrancar se recupera la última completa. Un archivo de otro tamaño se rechaza sin tocarlo (parche 0040).

## Alcance de la v0.1.0

Tekken 5 principal. **Devil Within** y **Arcade History** arrancan `TK5DATA4.BIN`, otro ejecutable del disco sin recompilar. Si se eligen, el juego se detiene con un mensaje.

## Investigación futura: Operación Interfaz de Acero (registrada, sin implementar)

Sustitución de texturas de interfaz en alta definición, subtítulos y retratos en HD, fuentes vectoriales, menús remasterizados e interfaz a resolución nativa independiente del GS, con opción original o remasterizada. La técnica debería servir también para Tekken Tag y Tekken 4.

## Relojes

| Reloj | Fuente | Puede frenar a otro |
|---|---|---|
| Ciclos guest | Entero, 294 912 000 Hz | Es la referencia |
| Simulación | Campo k en `floor(k · Hz · den / num)` ciclos | No |
| Audio | Una muestra cada 6144 ciclos | No |
| Presentación | Host; lee el último campo | No: repite u omite campos |

El tiempo del host no aparece en `src/core/timebase.hpp`. El ajuste entre el audio producido y el dispositivo es del host.
