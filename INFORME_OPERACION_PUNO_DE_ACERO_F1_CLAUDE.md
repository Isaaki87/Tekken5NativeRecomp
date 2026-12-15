# OPERACIÓN PUÑO DE ACERO — Informe F1

Proyecto: Tekken 5 Native Recomp · Fecha: 2026-12-15 · Autor: Claude
Commit local verificado: `3da7c9cf66cf2f15d56cd3940e7d5233f931f10a` (rama `main`, sin remoto). El commit siguiente añade este informe y una corrección del inventario (IRX de tipo `0xFF81`).

## 1. Veredicto

**GO CONDICIONADO para F2.** Los diez bloques están ejecutados y ninguna condición de parada se ha activado. Hay tres límites que conviene conocer antes de autorizar F2:

1. **No se puede demostrar sin ejecutar el juego que no cargue más código EE.** La búsqueda estática no encontró ninguno desconocido, pero TK5DATA0 y TK5DATA1 (3,3 GB) tienen un formato que todavía no sé leer.
2. **La exactitud demostrada es interna.** Nada se ha contrastado con una PS2.
3. **ARM64 solo se ha compilado, no ejecutado**, y únicamente para Windows ARM64.

No se ha recompilado ni ejecutado el juego. No hay ninguna medida de FPS.

| Bloque | Resultado |
|---|---|
| F1.1 Repositorio, exclusiones y licencias | Hecho |
| F1.2 Dependencias y parches | Hecho; dos pruebas fallan también en el original |
| F1.3 Disco y descompresor | Hecho |
| F1.4 Imagen principal | Hecho |
| F1.5 Inventario estático | Hecho; queda el límite 1 |
| F1.6 Especificación numérica y referencia | Hecho para suma, resta, producto y MADD |
| F1.7 Núcleo Multi-SIMD | Hecho, incluidas variantes del código EE generado |
| F1.8 Control de ISA | Hecho, con SDE |
| F1.9 Linux y ARM64 | Linux completo; ARM64 solo compilación |
| F1.10 Informe | Este documento |

## 2. F1.1 — Repositorio y licencias

- Repositorio Git local con 51 archivos. Las exclusiones se crearon y comprobaron **antes** del primer commit: ISO, módulos, ELF, IRX, código generado, compilaciones y logs.
- Revisado el contenido del commit: sin datos del juego. No se ha publicado nada.
- Código propio en Apache-2.0, con `NOTICE` y textos de terceros en `licenses/`.

| Componente | Licencia | Uso en F1 |
|---|---|---|
| ps2-web-recomp `36006f70` | MIT; tablas IPU BSD-2-Clause | Recompilador y cabeceras |
| 15 parches de Tekken 4 | Apache-2.0, mismo propietario | Sobre la base anterior |
| Parche 0019 | Apache-2.0, nuevo | Variantes por ISA |
| IronGS 0.2.0 `4d8f68a` | Apache-2.0, con linaje MIT | Solo fijado, sin modificar |
| SDL3 3.4.22 | Zlib | Solo fijado |
| Vulkan-Headers 1.4.363.0 | Apache-2.0 o MIT | Solo fijado |

No se ha usado código GPL, los kernels de Tekken Tag ni el proyecto Rust sin licencia. La base MIT cita a PCSX2 en cuatro comentarios sobre comportamiento; no encontré avisos de licencia GPL en su código.

## 3. F1.2 — Base y clasificación de los 18 parches

Base elegida: ps2-web-recomp `36006f7`, 11 commits por delante de la que usa Tekken 4. Aporta LoadExecPS2, orden correcto de FCGET y cierre de DMA con el VIF detenido.

| Parches | Clasificación | Decisión |
|---|---|---|
| 0001 | Ya corregido en el original | Eliminado |
| 0002, 0004, 0015 | Corrección general (IPU, SPU2) | Adoptados |
| 0003, 0008, 0012 | Conexión con IronGS | Adoptados |
| 0006, 0007, 0009, 0010, 0011 | VU1: verificación y velocidad | Adoptados |
| 0005, 0013, 0014, 0018 | Estadísticas, espera del temporizador, idioma, sondas | Adoptados |
| 0016, 0017 | Experimentales (hilo VU) | Fuera; se revisarán en F2 |

Los conflictos de los adoptados estaban solo en la lista de pruebas de CMake.

**Pruebas de la base con los 15 parches: 7 de 9.** Fallan `gt3_state` y `gt3_core`. Las mismas dos fallan en el original sin parches, compilado aparte. `gt3_state` espera una versión antigua del formato de estados. No investigué la causa de `gt3_core`. Tras añadir 0019 repetí todas menos `gt3_core`, con el mismo resultado.

`tools/fetch_deps.py` descarga el commit exacto, aplica los parches y compara el árbol completo. Un checkout alterado se rechaza (comprobado).

## 4. F1.3 y F1.4 — Disco e imagen principal

`t5disc` es código propio en C++, sin dependencias, y compila en Windows y Linux.

| Prueba | Resultado |
|---|---|
| SHA-256 completo de la ISO | `aeb8f1cf…2cce`, coincide |
| Los siete módulos | Se descomprimen con el tamaño exacto |
| ISO truncada, archivo que no es ISO, un bit alterado en el módulo 5 | Rechazados los tres |
| Flujos, índices y referencias corruptos (sintéticos) | Rechazados |

Imagen compuesta, sin solapamientos:

| Segmento | Direcciones | Ejecutable |
|---|---|---|
| Arranque | `0x100000–0x132D58` | Sí |
| Datos de arranque | `0x132D80–0x15355D` | No |
| Principal, código (módulo 5) | `0x1F9F80–0x38A890` | Sí |
| Principal, datos y microcódigo | `0x38A890–0x4A8144` | No |
| Segundo, código (módulo 6) | `0x4A8200–0x536CB0` | Sí |
| Segundo, datos e IRX | `0x536CB0–0x756BB3` | No |
| Cargador | `0xD6ED00–0xDDF700` | Sí |

Hashes SHA-256:

```
módulo 5        6bbf1ddd3c38b3f27493bb16862c1fbbc57edda84986247ffd57216966d8b0d2
módulo 6        534afab7e1930017d0708a76020ad47b355c67b9281bd39c781a927c17427291
SCES_532.02     bcbd96495f5cfe677ca9b17b75b959912755d54a03c3aed9ecb5d0290c4fc236
main_image.elf  2e866f3b41d310e93d56d22ffe557e9d8d532b8336d784692de4601b947ee9e8
```

## 5. F1.5 — Inventario estático

Son recuentos de lo que los bytes decodifican, no de lo que el juego ejecuta.

### Código EE

Analizado con `eerecomp`, **sin generar código del juego**.

| Dato | Valor |
|---|---|
| Instrucciones alcanzadas | 598 905 (2,3 MB) |
| Funciones / entradas | 7023 / 57 266 |
| Semillas rechazadas | 1 (eran 11 048 antes de separar código y datos) |
| COP1 / COP2 / MMI | 13 785 / 15 887 / 1047 (aprox., por familia) |
| `VCALLMS` (microprogramas VU0) | 113 |
| Instrucciones decodificadas que el generador no contempla | Ninguna aparente; `J`, `Jal`, `Jr`, `Jalr` y `Eret` siguen otra ruta |

El 5 % del código es coma flotante o VU0, pero ahí se concentra el coste de emular la aritmética exacta.

### Búsqueda de código EE fuera de la imagen

| Evidencia | Resultado |
|---|---|
| Saltos directos (`jal`/`j`) desde el código EE | Ninguno sale de la imagen |
| Llamadas indirectas con dirección constante | Ninguna a una dirección externa válida |
| ELF del EE en el disco | Solo los conocidos: arranque y TK5DATA4 (lanzador) |
| Código sin comprimir en TK5DATA0, 1 y 2 | Ninguno (cero `jr ra`) |
| Flujos con la compresión conocida, en cada sector de TK5DATA0, 1 y 2 | Ninguno |
| Módulo 7 (modos arcade) | Código R3000: BIOS COH-100 y Tekken arcade; no es EE |

**Lo que queda abierto:** 1168 llamadas leen su destino de memoria y no pueden resolverse estáticamente. Además, `FlushCache` no sirve de prueba en ninguno de los dos sentidos, porque el propio cargador usa el modo 0. F2 debe **detener la ejecución** ante cualquier dirección no traducida, nunca continuar en silencio.

### VU

- Microcódigo contiguo en `0x38A890–0x3BC4B8`: 203 816 bytes, 25 477 pares.
- Aproximadamente 260 `XGKICK`.
- **Corrección a F0:** solo hay 8 bits E. Los programas no se pueden delimitar por el final; habrá que capturar las subidas reales. Como la memoria de VU1 es de 16 KB, el bloque contiene varias cargas.

### Sistema e IOP

- 163 stubs de syscall, 143 distintos. 64 números de syscall tienen llamadas directas; los más usados son semáforos, `FlushCache`, interrupciones y DMA SIF.
- 20 módulos IRX en la imagen, como indicó F0, con 14 nombres distintos: mandos, tarjeta de memoria, SPU2, secuenciador y streaming propio (`NU_SOUND`, `NU-Stream`).
- La lista completa de funciones importadas está en `logs/inventory.log`.

## 6. F1.6 — Exactitud numérica

Especificación en `docs/ESPECIFICACION_NUMERICA.md`. Referencia escalar con enteros en `src/numeric/ps2float.hpp`. El redondeo, la FMA y los denormales del host no la afectan.

La suma de la PS2 **no** equivale al redondeo hacia cero de IEEE 754: pierde bits al alinear. Hay una prueba fija para ese caso.

| Comparación | Valores | Diferencias |
|---|---|---|
| Referencia frente a `fpu.hpp` de ps2-web-recomp (independiente) | 60 000 000 | 0 |
| Referencia, SSE4.1 y AVX2, en los cuatro modos de redondeo | 449 841 264 | 0 |
| Total en Windows, y otra vez en Linux | 509 841 273 | 0 |
| Control negativo (un bit alterado) | — | Detectado |

| | Estado |
|---|---|
| **Exactitud interna** (variantes iguales entre sí y a otra implementación) | Demostrada en las muestras anteriores |
| **Exactitud frente a PS2** | **No comprobada** |

Riesgo conocido: se ha descrito que el multiplicador real puede dar una unidad menos en algunos operandos. No está modelado. El código VU1 de la base usa `float` del host con recorte, por lo que tampoco sigue esta especificación en el último bit.

## 7. F1.7 — Multi-SIMD

| Nivel | Cuándo se elige | Prueba |
|---|---|---|
| Kernels por familia | Una vez, al arrancar | VU (4), VIF UNPACK (6), SPU2 (2) en escalar, SSE4.1 y AVX2 |
| Código EE generado | Una vez, al registrar la tabla | Programa sintético de 2696 instrucciones en SSE2, SSE4.1 y AVX2: registros y memoria idénticos |
| Microprogramas VU | Al subir el microcódigo | Hash y comparación completa; una colisión forzada no ejecuta el programa equivocado |

- **Recompilador EE.** El mismo código generado se compila por ISA sin cambiar el generador. El parche 0019 evita que el enlazador mezcle funciones entre variantes. Sin él la fuga existe de verdad: el control la detectó al compilar sin el parche.
- **AVX-512.** Se detecta, no se elige y pedirlo da error. Sin kernels.
- **Relojes.** Presentar a 30, 60 o 144 Hz, o detener la imagen dos segundos, no cambia la simulación ni el audio producido. Sin deriva en un día simulado. Es una prueba del diseño, no del juego.

CPU detectada: **Ryzen 7 5700X3D, 8 núcleos, 16 hilos, 96 MB de L3**, SSE4.1, AVX2 y FMA, sin AVX-512. Corrige el inventario de F0.

### Rendimiento de los kernels piloto

5700X3D, datos en L1, mediana de 15 repeticiones, ns por elemento. **No son FPS ni permiten estimarlos.**

| Kernel | Escalar | SSE4.1 | AVX2 |
|---|---|---|---|
| Suma VU con banderas | 34,8 | 12,5 | 10,3 |
| Producto VU con banderas | 21,3 | 8,5 | 7,1 |
| MADD VU con banderas | 57,9 | 24,4 | 21,3 |
| UNPACK V4-16 | 0,96 | 0,37 | 0,44 |
| UNPACK V4-8 | 0,92 | **0,33** | 0,46 |
| UNPACK V4-5 | 1,18 | **0,68** | 0,86 |
| Mezcla SPU2 | 0,63 | 0,27 | 0,22 |
| Saturación SPU2 | 0,18 | 0,18 | 0,16 |

Consecuencias:

1. **AVX2 no gana siempre.** La mediana de SSE4.1 fue mejor en los tres UNPACK; en V4-16 la diferencia es pequeña. La elección debe ser por familia y medirse también en el i7-4770.
2. **El código EE generado apenas mejora con AVX2**: unos 755 µs frente a 768 µs. Su aritmética flotante sigue siendo escalar. Recompilar con otra opción no basta; F2 tendrá que emitir operaciones vectoriales de COP2.
3. **La aritmética VU exacta es cara** incluso con AVX2. Su uso en VU1 debe decidirse con medidas del juego.

## 8. F1.8 — Control de ISA

- `tools/isa_gate.py` desensambla cada objeto. Falla si hay instrucciones superiores a su ISA o funciones compartidas que puedan filtrarse. 18 objetos, 0 errores.
- Se prueba a sí mismo con dos fugas deliberadas. `tzcnt` se admite en la ruta base, porque las CPU antiguas lo ejecutan como `bsf` con igual resultado para los operandos no nulos con que lo emite el compilador.
- No cubre las bibliotecas de C y C++ del sistema, que hacen su propia detección.

| CPU emulada con Intel SDE | Elegida | Resultado |
|---|---|---|
| Merom (sin SSE4.1) | Escalar | Correcto |
| Penryn, Nehalem, Ivy Bridge | SSE4.1 | Correcto |
| Haswell (generación del i7-4770) | AVX2 | Correcto |
| Skylake-X (con AVX-512) | AVX2 | Correcto |

Control: SDE detiene un programa con AVX2 sin comprobar en Nehalem. Mi primera versión de ese control no contenía AVX2 porque el compilador la había simplificado; la sustituí y verifiqué las instrucciones.

## 9. F1.9 — Portabilidad

| Plataforma | Compila | Pruebas |
|---|---|---|
| Windows x64, Clang 23 | Sí, sin avisos | 9 de 9; también desde un clon limpio |
| Linux x64, Clang 18 (WSL) | Sí, sin avisos | 9 de 9 |
| Linux con ASan y UBSan | Sí | Unitarias, kernels y lectura del disco, sin errores |
| Windows ARM64 | Sí, núcleo escalar, pruebas y código EE sintético | **No enlazado ni ejecutado** |
| Linux ARM64 | **No concluyente** | Falta un entorno de compilación cruzada |

El código EE sintético generado en Linux es idéntico, byte a byte, al de Windows. El núcleo no incluye Windows, SDL3 ni Vulkan.

## 10. Condiciones de parada

| Condición | Estado |
|---|---|
| Diferencias numéricas no explicadas | No hay |
| Fuga de instrucciones SIMD | No hay en el resultado final |
| Código EE adicional | No encontrado; no se puede excluir hasta ejecutar |
| Dependencias incompatibles | No hay |
| Cambios necesarios en IronGS | Ninguno en F1. Su interfaz completa solo compila en Windows, así que Linux los exigirá más adelante |

## 11. Riesgos y decisiones pendientes

| | Asunto | Recomendación |
|---|---|---|
| D5 | ¿Hay una PS2 que pueda ejecutar pruebas propias? | Es la única forma de cerrar la exactitud real |
| D6 | Tarjeta gráfica del i7-4770 | Necesaria antes de medir IronGS allí |
| D7 | Aritmética de VU1 | Empezar F2 con la ruta actual de la base, comparar con la especificación y decidir con datos |
| D8 | Herramientas ARM64 en WSL (`g++-aarch64-linux-gnu`, `qemu-user`) | Instalarlas; requiere tu contraseña de administrador |

## 12. Propuesta de F2

Objetivo: traducir la imagen principal y llegar a la primera imagen del juego, sin optimizar.

1. Traducir boot y módulos 5 y 6, y compilarlos primero solo en SSE2.
2. Sustituir la carga de módulos por la imagen verificada, comparando la memoria con la que produciría el cargador original.
3. Detener la ejecución ante código no traducido, con dirección y contenido. Es el control que cierra el límite 1.
4. Arrancar los IRX originales y comprobar las llamadas de sistema.
5. Capturar las subidas de microcódigo e identificar los programas VU reales.
6. Conectar IronGS `4d8f68a` sin modificarlo.
7. Registrar una referencia determinista antes de cualquier optimización.

**Parada propuesta:** aparece código EE que el programa descifra o genera al vuelo, o IronGS necesita cambios.

## 13. Archivos y trazabilidad

- Código en `src/`, `tests/` y `tools/`; documentación en `docs/`. Instrucciones en `README.md`.
- Logs en `logs/`, fuera de Git. SHA-256 abreviado de los principales:

```
win-ctest.log        cc59040eeea53e8f    linux-ctest.log   cc99e7b1d318ef48
win-kernel-test.log  6913b7f2bddea006    linux-asan.log    d9a0a8b1afd62b33
win-isa-gate.log     589b8dcb7ac24d5b    sde.log           38ec988e78eb87dd
inventory.log        25897fa50b1b347d
```

- `private/image/` guarda los módulos extraídos para F2. Es contenido protegido, está excluido y puede borrarse: `t5disc extract` lo regenera.
- Los proyectos originales solo se han leído: Tekken Tag sigue en `f7ecaed` y Tekken 4 en `d926ead`, con los mismos cambios sin confirmar que antes. La ISO no se ha modificado.

F2 no ha comenzado. Queda a la espera de autorización expresa.
