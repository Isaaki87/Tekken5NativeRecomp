# OPERACIÓN PUÑO DE ACERO — Informe técnico F0

**Proyecto:** Tekken 5 Native Recomp (PAL, SCES-53202) · **Fecha:** 15 de diciembre de 2026 · **Fase:** F0, auditoría y diseño
**Autoría:** elaborado por Claude (Opus 5.5) en Claude Code. El sufijo `_CODEX` del archivo es el nombre que pedía la orden.

**Marcas de evidencia**

- **[V]** Verificado en esta fase, leyendo la ISO, el código o una API.
- **[R]** Resultado de informes anteriores del propietario. No se ha vuelto a medir.
- **[H]** Hipótesis o criterio de diseño pendiente de comprobar.

En F0 no se ha ejecutado el juego, no se ha compilado nada y no se ha medido rendimiento. Todas las cifras de rendimiento son [R] y pertenecen a Tekken Tag o a Tekken 4, no a Tekken 5.

---

## 0. Resumen ejecutivo

**Veredicto: GO CONDICIONADO para F1. NO-GO, por ahora, para la recompilación completa** (§13).

1. **El ejecutable de arranque no contiene el juego [V].** `SCES_532.02` tiene solo 208 KB de `.text`. El código principal está comprimido dentro de `TK5DATA3.BIN`. Aplicar sin más el procedimiento de Tekken 4 (traducir el ELF de arranque) produciría un cargador sin juego.
2. **Ese obstáculo tiene solución estática [V].** He descifrado el formato de compresión y los siete módulos se descomprimen hasta el último byte. Los dos del juego principal van a direcciones fijas, así que la estrategia AOT sigue siendo válida.
3. **El disco contiene siete programas EE, no uno [V].** Son Tekken 5, Tekken 1, 2 y 3 (Arcade History), StarBlade, Devil Within y un lanzador. Propongo que la v0.1.0 cubra solo el juego principal.
4. **La mejor base es la de Tekken 4:** `ps2-web-recomp` (MIT), su host SDL3 (Apache-2.0) e IronGS. Los kernels VU0 rápidos de Tekken Tag son GPL-3.0 y no deben entrar si se quiere un proyecto sin GPL.
5. **El ancho del vector no es lo principal.** Una VU trabaja con 4 carriles de 32 bits, es decir, 128 bits. AVX2 aporta sobre todo operaciones mejores, no el doble de trabajo. AVX-512 solo existe en uno de los equipos x86 de la lista.
6. **Dos núcleos es el objetivo más difícil.** Ni Tekken Tag con AVX2 sostiene 60 FPS ahí en escenas exigentes [R].
7. **IronGS solo ofrece su interfaz completa en Windows [V].** Linux y Steam Deck exigirán modificarlo, y eso requiere autorización aparte.

---

## 1. Inventario de herramientas, dependencias y material

### 1.1 Equipo de desarrollo [V]

| Elemento | Valor |
|---|---|
| CPU | AMD Ryzen 7 5700X3D, 8 núcleos / 16 hilos, 96 MB de L3. **Tiene AVX2 y no tiene AVX-512** |
| GPU | NVIDIA GeForce RTX 4080 SUPER |
| RAM | 32 GB |
| Disco | C: 302 GB libres (decimales) |
| Sistema | Windows 11 Home 10.0.26300 |

Este equipo no representa a los objetivos modestos. Su L3 oculta problemas de caché y su GPU no se satura.

### 1.2 Herramientas [V]

| Herramienta | Versión | Estado |
|---|---|---|
| LLVM/Clang | 23.1.4 en `C:\Program Files\LLVM` | Correcta. No está en el PATH. La última publicada es 23.1.8 |
| CMake / Ninja | 4.4.4 / 1.13.2 | Correctas |
| VS Build Tools 2022 | 17.14 | Aporta la CRT y las bibliotecas de MSVC |
| Windows SDK | 10.0.26100.0 | Correcto |
| Vulkan SDK | 1.4.363.1 | Correcto; IronGS no lo necesita obligatoriamente |
| Git / GitHub CLI | 2.47.1 / instalada y con sesión | Correctas |
| Python | 3.10.5 | Funciona, pero la rama 3.10 ha terminado su ciclo de soporte. Conviene fijar una más reciente en F1 |
| WSL | Ubuntu 24.04 (WSL2) y Debian (WSL1) | Sirve para comprobar la compilación en Linux |
| ccache, sccache, NASM, GCC | No encontrados en el PATH | No bloquean |
| Ejecutable de PCSX2 | No encontrado en las rutas buscadas; sí existe su carpeta de datos | Hace falta como referencia externa |
| Intel SDE | Usado en Silicio de Hierro F4 [R] | Necesario para probar AVX-512 y CPU antiguas |

**Recomendación:** mantener Clang 23.1.4 durante la fundación, porque es la versión con la que se certificaron Tekken 4 e IronGS.

### 1.3 Imagen del juego [V]

| Dato | Valor |
|---|---|
| Ruta | `ISO\Tekken 5.iso`, dentro del proyecto |
| Tamaño | 4 100 685 824 bytes |
| SHA-256 | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` |
| MD5 | `bc0685727cf9d68e04da3e166b33016e` |
| SYSTEM.CNF | `SCES_532.02`, VER 1.00, VMODE PAL |
| SHA-256 del ELF de arranque | `bcbd96495f5cfe677ca9b17b75b959912755d54a03c3aed9ecb5d0290c4fc236` |

No he comparado estos hashes con una base de datos de volcados. Queda para F1.

**Precaución:** la ISO está dentro de la carpeta que será el repositorio. `ISO/` debe quedar excluida de Git **antes** del primer commit.

### 1.4 Estructura real del disco [V]

| Archivo | Función |
|---|---|
| `SCES_532.02` | Arranque, bibliotecas de Sony y, en la sección `.y4` (0xD6ED00), un segundo bloque con código que [H] es el cargador |
| `TK5DATA3.BIN` | Índice de 10 entradas: siete módulos comprimidos (0–6) y tres archivos de datos (7–9) |
| `TK5DATA0`, `1`, `2` | Datos del juego; 0 y 1 son mayoritariamente de alta entropía |
| `TK5DATA4.BIN` | Otro ELF, cargado en 0x1E00000: el lanzador de programas [H] |
| `IRXARC.BIN`, `IOPRP300.IMG` | Módulos e imagen del IOP |

**Módulos comprimidos de `TK5DATA3.BIN`**

| N.º | Comprimido | Descomprimido | Contenido | `.text` |
|---|---:|---:|---|---:|
| 0 | 4 953 107 | 5 790 808 | Tekken (System 11) | 406 116 |
| 1 | 4 432 455 | 6 221 216 | Tekken 2 | 514 524 |
| 2 | 7 063 866 | 8 442 976 | Tekken 3, con una sección `.psx` adicional | 604 928 |
| 3 | 968 103 | 1 517 440 | StarBlade | 693 056 |
| 4 | 1 319 793 | 3 281 440 | Devil Within, con 112 048 bytes de `.vutext` | 1 638 952 |
| 5 | 1 326 282 | 2 810 308 | **Tekken 5: código, VU y datos** (imagen en bruto) | — |
| 6 | 2 094 958 | 2 812 339 | **Tekken 5: segunda imagen**, con módulos IOP incluidos | — |

Los módulos 0, 2 y 4 se identifican por sus propias cadenas. La identificación de 1 y 3 se apoya además en el proyecto externo descrito abajo.

**Formato de compresión.** Es un LZSS con un byte de control cuyos bits se leen del menos significativo al más significativo, con un bit centinela:

- Bit 1: un byte literal.
- Bit 0: referencia de 16 bits *big-endian*, con 5 bits de longitud (0 significa 32) y 11 de distancia (0 significa 2048).
- Un byte de control 0 termina el flujo.

En los siete módulos, el terminador coincide exactamente con el tamaño declarado en el índice.

**Direcciones de carga del juego principal**

| Imagen | Rango | Prueba |
|---|---|---|
| ELF de arranque | desde 0x100000 | Cabecera ELF |
| Módulo 5 | 0x1F9F80 – 0x4A8144 | 157 coincidencias entre destinos `jal` y prólogos; la segunda candidata tiene 21 |
| Módulo 6 | 0x4A8200 – 0x756BB3 | 100 coincidencias frente a 29. Además, **acaba justo en 0x756BB3, dirección que declara el propio ELF** |

Los rangos no se solapan.

**Perfil estático** (barrido lineal; incluye datos, así que los recuentos son cotas superiores)

| Dato | Valor |
|---|---|
| Código EE denso en el módulo 5 | Aprox. 0x1F9F80–0x386000, 1,6 MB |
| Código EE denso en el módulo 6 | Aprox. 0x4A8200–0x525000, 0,5 MB |
| Microcódigo VU en el módulo 5 | Entre 0x38A890 y 0x3BC4B0, unos 200 KB |
| Palabras COP1 / COP2 / LQC2-SQC2 / VCALLMS en el módulo 5 | 21 933 / 10 292 / 6 024 / 117 |
| Firmas ELF (IRX) en el módulo 6 | 20 |
| Syscalls distintas enlazadas en el arranque | 145; las realmente usadas están por determinar |

La memoria de microprogramas de VU1 es de 16 KB. Con unos 200 KB de microcódigo, **el juego tiene que cambiar de microprogramas durante la partida**. Tekken 4 solo usaba una imagen de VU1 [R]. El código VU aparece sin cabeceras MPG, de modo que la herramienta `vu_overlays.py` de Tekken 4 no lo encontraría tal cual.

La cadena `DisplayNTSC525p` sugiere que existe un modo progresivo [H].

**Corroboración externa [V].** [MrPrinceYL/tekken5-recomp](https://github.com/MrPrinceYL/tekken5-recomp) es una recompilación a Rust de la edición USA. Su README describe la misma organización y el mismo formato de compresión, con otras direcciones, y declara jugable el juego principal. Llegué al resultado PAL antes de consultarlo. **No tiene licencia**, por lo que su código no puede copiarse ni adaptarse. Sirve como indicio de viabilidad.

### 1.5 Proyectos existentes

| Proyecto | Estado [V] | Estado de trabajo |
|---|---|---|
| Tekken Tag Native Recomp | v0.2.2 publicada el 15-12-2026 | El clon de `Documents\GitHub` tiene cambios locales sin commit |
| Tekken 4 Native Recomp | v0.2.0, `d926ead` | También tiene cambios locales sin commit |
| IronGS | `main` = `4d8f68a` (0.2.0), CI en verde | Repositorio **privado**; submódulo limpio |
| ps2-web-recomp | Tekken 4 fija `d8a0a45` | El original va **11 commits** por delante |

---

## 2. Auditoría de tecnologías: reutilizar, adaptar o reconstruir

| Componente | Origen recomendado | Decisión | Motivo |
|---|---|---|---|
| Recompilador EE (`eerecomp`) | ps2-web-recomp, MIT | **Adaptar** | Ya admite imágenes adicionales y ventanas de código. Debe aceptar la composición de Tekken 5 |
| Recompilador VU1 (`vurecomp`) | El mismo, con parches de Tekken 4 | **Adaptar** | Tiene flags perezosos y comprobación diferencial. Falta extraer varias imágenes de microcódigo |
| VU0 micromodo rápido (G2b) | Tekken Tag, **GPL-3.0** | **Reconstruir** | Deriva en parte de PCSX2 y está ligado a los programas de Tekken Tag |
| VU0/COP2 de referencia | ps2-web-recomp, MIT | **Reutilizar** | Aritmética entera y portable |
| Runtime, kernel, DMAC, VIF, GIF | ps2-web-recomp + parches | **Reutilizar y adaptar** | Probado con combates completos en Tekken 4 |
| IPU | El mismo | **Reutilizar** | Tablas BSD-2 de Play!, con aviso obligatorio |
| IOP | El mismo: intérprete R3000 y bibliotecas HLE | **Reutilizar y ampliar** | Ejecuta los IRX originales. Los módulos de Namco (`nuFile`, `nuSound`, `nuSndStr`) son una incógnita |
| SPU2 | El mismo + parches 0004 y 0015 | **Reutilizar** | Incluye reverberación y final correcto de voces |
| GS | IronGS | **Reutilizar sin modificar** | §6 |
| Host, entrada, ventana y pacer | Tekken 4, SDL3 | **Adaptar** | 1 393 líneas, con variables y nombres propios de T4 |
| Validación | Tekken 4 | **Adaptar** | `run_diag`, `hash_diverge`, `compare_frames`, bloqueos por hash |
| Selección de CPU | Método de Silicio de Hierro | **Reconstruir** | Se conserva la idea, no los archivos GPL |
| Launcher | Tekken 4 | **Aplazar** | No hace falta para validar el motor |

### 2.1 Cambios recientes del original que interesan [V]

- `LoadExecPS2` puede iniciar otro ejecutable del disco. Es justo lo que necesitan los modos extra de Tekken 5.
- Corrección del orden de lectura de los flags de recorte VU (`FCGET`).
- Corrección del final de un DMA de VIF cuando VIF está detenido.

F1 debe elegir entre la revisión actual y `d8a0a45` con sus parches. Al menos el arreglo de DMA con TTE coincide con un parche propio, así que habrá que revisar conflictos. No basta con aplicar los 18 parches en bloque: varios son experimentales o específicos de Tekken 4.

### 2.2 Licencias y procedencia

| Código | Licencia | ¿Puede entrar? |
|---|---|---|
| ps2-web-recomp | MIT | Sí, con aviso |
| Host y herramientas de Tekken 4 | Apache-2.0 | Sí |
| IronGS | Apache-2.0, con linaje MIT | Sí, con NOTICE |
| SDL3 | Zlib | Sí |
| Tablas IPU de Play! | BSD-2-Clause | Sí, con aviso |
| `simd_mul_donor`, `fast_kernels`, `vu0_sse41.hpp` y G2b | GPL-3.0 o posterior | **No**, si el proyecto es Apache-2.0 |
| tekken5-recomp | Sin licencia | **No** |
| PCSX2 | GPL | Solo como programa externo de comparación |

**Recomendación:** publicar el código propio con Apache-2.0 y prohibir GPL en el motor. La procedencia de Tekken Tag documenta un conflicto no resuelto entre la GPL y la distribución de código derivado del juego [R].

El riesgo general permanece: un motor compilado contiene código traducido del juego. Distribuir solo las herramientas, para que cada persona genere el código con su disco, es la opción más prudente. No es un dictamen jurídico.

---

## 3. Arquitectura propuesta

```
 Disco del usuario
   │  herramientas: identidad → descompresión → imagen compuesta
   ▼
 Recompilación AOT (EE, VU0, VU1) ──► C++ generado, local, nunca versionado
   │
   ▼
 ┌───────────────── núcleo portable (sin API de Windows) ────────────────┐
 │ guest EE ─ COP2/VU0 ─ DMAC ─ VIF ─ VU1 ─ GIF      IOP ─ SPU2 ─ IPU    │
 │        │                                            │                 │
 │        └── simd: tablas por familia, elegidas una vez al arrancar     │
 └────────┼────────────────────────────────────────────┼─────────────────┘
          ▼ flujo GS ordenado                          ▼ muestras
     adaptador GS → IronGS → Vulkan              cola de audio → dispositivo
          └────────────── host SDL3: ventana, mando, relojes ────────────┘
```

**Reglas**

1. El núcleo no incluye cabeceras de Windows, SDL ni Vulkan.
2. El host no puede alterar el estado del juego, salvo por la entrada registrada.
3. Todo lo específico de Tekken 5 vive en `games/tekken5`.
4. El código generado se reproduce desde el disco y se comprueba por hash.
5. Cada optimización tiene una ruta de referencia y un interruptor.

**Modelo de hilos**

| Perfil | Hilos principales | Uso |
|---|---|---|
| `seq` | EE y VU1 juntos; GS | 2 núcleos |
| `par` | EE; VU1; GS; presentación | 4 núcleos físicos o más |

La separación no es gratuita. En Tekken 4, mover VU1 a su hilo bajó el trabajo medio del hilo de emulación de 13,89 a 6,88 ms con 8 núcleos, pero fue NO-GO con 2: la latencia se triplicó [R].

---

## 4. Estructura recomendada de directorios

Propuesta para F1; **no se ha creado nada**.

```
Tekken 5 Native Recomp/
├─ ISO/                    excluida de Git
├─ cmake/                  toolchains y opciones por variante SIMD
├─ core/                   runtime portable
│  ├─ ee/ vu/ dmac/ vif/ gif/ ipu/ iop/ spu2/ kernel/ clock/
│  └─ simd/
│     ├─ api/              tipos y tablas de funciones
│     ├─ dispatch/         detección y selección
│     ├─ scalar/ sse41/ avx2/ avx512/ neon/
│     └─ tests/
├─ gs/                     adaptador hacia IronGS
├─ host/                   SDL3, audio, entrada, presentación
├─ recomp/                 eerecomp y vurecomp adaptados
├─ games/tekken5/          identidad, direcciones, entradas y referencias
├─ external/               dependencias fijadas (IronGS como submódulo)
├─ tools/                  disco, generación, validación y medición
├─ tests/                  diferenciales y de integración
├─ docs/  LICENSES/
├─ generated/              excluida de Git
└─ build/  logs/           excluidas de Git
```

---

## 5. Motor Multi-SIMD

### 5.1 Qué dicen los datos anteriores [R]

| Hecho medido en Tekken Tag (Ryzen 7 5700X3D) | Consecuencia |
|---|---|
| Sin VU0 nativa, la ruta base cayó a unos 18 FPS guest con 4 núcleos | La ruta escalar es una referencia, no un modo de juego |
| SSE4.1 optimizada alcanzó 59,99 FPS con 4 núcleos, igual que AVX2 | SSE4.1 es un suelo jugable realista |
| v0.2.2: el motor SSE4.1 gasta un 5,9 % más de CPU que el de AVX2 | AVX2 ayuda, pero de forma moderada |
| Un truncamiento exacto redujo la multiplicación SSE4.1 de unas 24 a 13 instrucciones | El algoritmo importa más que el ancho |
| Reducir un programa de 217 a 53 KB no mejoró este equipo | Con 96 MB de L3 no se puede descartar un beneficio en CPU pequeñas |

### 5.2 Qué aporta cada nivel

| Nivel | Papel | Ventaja real | Cautela |
|---|---|---|---|
| Escalar | Referencia de exactitud | Aritmética entera, sin depender del redondeo del host | Lenta |
| SSE4.1 | Suelo de rendimiento | `blendv`, `pminsd`, `ptest` | Sin FMA ni desplazamientos por carril |
| AVX2 | Ruta optimizada | Tres operandos, FMA, desplazamientos por carril y 4 productos `double` a la vez | 256 bits no duplica una VU de 4 carriles |
| AVX-512 | Experimental | Máscaras, `vpternlog`, más registros; útil incluso a 128/256 bits (VL) | Zen 4 ejecuta 512 bits sobre unidades de 256 |
| NEON | Futuro | 128 bits, que encaja con VU y MMI | Requiere validar su redondeo y sus NaN |

**AVX-512 en los objetivos:** según las especificaciones conocidas de cada arquitectura, solo el Z1 Extreme (Zen 4) lo tiene. No existe en Haswell, en el 5700X3D ni en la APU Zen 2 de Steam Deck. [Zen 4 divide las operaciones de 512 bits](https://www.techinsights.com/blog/amd-zen-4-adds-avx-512) para sus unidades de 256. Por eso, AVX-512 no debe condicionar el calendario y debe empezar en anchos de 128 y 256 bits.

### 5.3 Detección

Se ejecuta una vez, antes de cualquier código especializado.

| Nivel | Condiciones |
|---|---|
| SSE4.1 | CPUID: SSSE3 y SSE4.1 |
| AVX2 | CPUID: AVX, AVX2, FMA y OSXSAVE; XCR0 con estado XMM e YMM |
| AVX-512 | Lo anterior; F, VL, BW y DQ; XCR0 con opmask, ZMM alto e Hi16-ZMM |
| NEON | Obligatorio en AArch64; extensiones mediante la API del sistema |

- `XGETBV` solo se ejecuta si OSXSAVE está activo.
- `T5_SIMD=scalar|sse41|avx2|avx512` permite forzar un nivel **inferior o igual** al detectado.
- El registro de arranque indica el nivel elegido por familia.
- AVX-512 no se elige automáticamente hasta demostrar ventaja medida.

### 5.4 Selección por familias

| Familia | Grano de selección |
|---|---|
| VU1 AOT | Microprograma completo |
| VU0 micromodo | Microprograma completo |
| EE traducido, con MMI, FPU y COP2 | Conjunto completo de unidades |
| VIF UNPACK | Transferencia |
| SPU2 | Lote de muestras |
| IPU (IDCT y color) | Macrobloque o lote |
| Copias DMA | Transferencia grande |

**Nunca se elige por instrucción guest.** Las operaciones cortas (MMI, COP2) se integran dentro de la unidad EE de su variante.

```cpp
// Esquema ilustrativo, no es código del proyecto
struct VuKernels { ProgramFn const* programs; /* ... */ };
const VuKernels* vu = select(detect_cpu());   // una vez, al arrancar
```

**EE en varias variantes.** Compilar todo el código EE varias veces aumenta el ejecutable y el tiempo de compilación. Propuesta:

1. Empezar con una sola variante EE en base x86-64 (SSE2).
2. Añadir la de AVX2 solo si reduce la CPU total al menos un 3 %, fuera del ruido.
3. Comparar un ejecutable con dos tablas frente a dos ejecutables, como hace Tekken Tag v0.2.2.

### 5.5 Compilación independiente

| Conjunto | Opciones |
|---|---|
| Núcleo, host, generado base y despacho | `-march=x86-64` |
| Variante SSE4.1 | `-mssse3 -msse4.1` |
| Variante AVX2 | `-mavx2 -mfma` |
| Variante AVX-512 | `-mavx512f -mavx512vl -mavx512bw -mavx512dq` |
| Todas | `-ffp-contract=off`, sin `-ffast-math` |

**Riesgo principal: fuga de instrucciones por funciones `inline`.** Si una función de cabecera se compila en una variante AVX2, el enlazador puede conservar esa copia y usarla también en la ruta base. El resultado sería un cierre por instrucción ilegal. Medidas:

- Un espacio de nombres distinto por variante.
- Enlace interno en los kernels.
- Sin contenedores ni algoritmos de la STL en archivos de variante.
- Desensamblado automático: cero VEX/EVEX fuera de los símbolos permitidos.
- Ejecución bajo Intel SDE con CPU antiguas, y prueba física posterior.

IronGS y SDL3 también entran en la comprobación. En Tekken Tag, la DLL oficial de SDL2 contenía SSE3 en una ruta seleccionada solo por SSE [R].

### 5.6 Exactitud numérica

La coma flotante de PS2 no sigue IEEE 754: no tiene infinitos ni NaN operativos, anula los denormales, trunca y usa una suma y una multiplicación con particularidades.

**Hallazgo [V].** En la base de Tekken 4 conviven dos criterios:

- EE y COP2 usan `fpu.hpp`, con aritmética entera y truncamiento.
- VU1 AOT usa la coma flotante del host y después limita los extremos. El propio README original reconoce que el último bit puede diferir de la consola.

Que el AOT coincida con su intérprete **no demuestra** que coincida con una PS2, porque ambos pueden compartir el mismo error.

**Propuesta**

1. Definir una especificación numérica única: operandos, resultado, MAC, STATUS, CLIP, Q y P.
2. Implementarla en escalar y derivar de ella todas las variantes.
3. Calcular el producto truncado mediante `double`, donde el producto de dos mantisas de 24 bits cabe exactamente.
4. Tratar la suma aparte: activar «redondeo hacia cero» en el host **no basta**, porque la PS2 descarta bits al alinear los operandos.
5. Mantener el modo de redondeo fijo y verificarlo al cruzar hacia bibliotecas externas.
6. Contrastar con vectores de una PS2 real. `fpu.hpp` no está certificado contra hardware y no modela la multiplicación inexacta que su propio README menciona.

La [ficha pública de compatibilidad de PCSX2](https://github.com/PCSX2/pcsx2/blob/master/bin/resources/GameIndex.yaml) indica para SCES-53202 un ajuste de límites de FPU del EE que corrige la cámara y un sonido en Pirates Cove. Es una señal de que **este juego es sensible a la aritmética del EE**. Esa escena debe ser un caso de prueba temprano.

### 5.7 Memoria, caché y vectorización

- Registros EE y VU alineados a 16 bytes; bloques calientes a 64.
- Índices de productor y consumidor en líneas de caché distintas.
- Escrituras parciales de un registro mediante mezcla de 16 bytes. Evita bloqueos de reenvío ya observados en Tekken 4 [R].
- Rutas frías fuera de línea. Medir fallos de L1I e iTLB, no solo tiempo total.
- **Intrinsics o vectores del compilador** en VU, MMI y conversión; **autovectorización** solo en bucles simples de lotes, revisando el resultado.
- Los tipos vectoriales de Clang ya usados en el runtime facilitan NEON.

### 5.8 Criterio de admisión

Una variante se acepta si cumple todo lo siguiente:

1. Equivalencia exacta con la referencia escalar.
2. Control negativo detectado.
3. Mejora mayor que el ruido en al menos un equipo objetivo.
4. Ninguna regresión superior al 1 % en los demás.
5. Consumo por frame igual o menor, cuando se pueda medir.

---

## 6. Estrategia de recompilación EE, VU0 y VU1

### 6.1 EE

1. Verificar la ISO por SHA-256.
2. Descomprimir los módulos 5 y 6 y comprobar sus hashes.
3. Componer la imagen: ELF de arranque + módulo 5 en 0x1F9F80 + módulo 6 en 0x4A8200.
4. Descubrir funciones desde la entrada, llamadas, tablas de salto y punteros.
5. Traducir como un único programa, separando código, VU, IRX y datos.
6. Mantener el intérprete como respaldo y registrar cada entrada no traducida.
7. Comprobar en ejecución que la memoria de código coincide con la imagen traducida.

**Huellas SHA-256 de las imágenes descomprimidas [V]**

| Módulo | SHA-256 |
|---|---|
| 5 | `6bbf1ddd3c38b3f27493bb16862c1fbbc57edda84986247ffd57216966d8b0d2` |
| 6 | `534afab7e1930017d0708a76020ad47b355c67b9281bd39c781a927c17427291` |

**Qué queda sin saber:** si el juego carga más código EE desde `TK5DATA0/1/2`. No he visto zonas densas de código sin comprimir en esos archivos, pero casi todo `TK5DATA0` es de alta entropía y esa prueba no excluye código comprimido. El paso 7 lo detectaría.

El cargador original debe ejecutarse también, al menos al principio. Sustituirlo por una carga directa solo sería admisible si deja la misma memoria.

### 6.2 VU1

1. Localizar los microprogramas por las cadenas DMA/VIF reales y no solo por búsqueda de MPG.
2. Identificar cada imagen por el hash de la memoria de microprograma y su punto de entrada.
3. Traducir con `vurecomp`, incluidos flags perezosos y propagación de latencias.
4. Conservar el intérprete para programas desconocidos y registrarlos.
5. Incluir la imagen activa en la clave de despacho e invalidarla solo cuando cambie la memoria.

En Tekken 4, VU1 interpretada ocupaba 48,8 de 60,1 ms por frame [R]. **Sin AOT de VU1 no habrá velocidad completa**, pero el intérprete sí sirve para validar el primer arranque.

### 6.3 VU0

- **Macromodo (COP2):** integrado en las unidades EE.
- **Micromodo (`VCALLMS`):** AOT por programa, con sincronización y flags exactos.
- Hay 117 posibles llamadas `VCALLMS` en el módulo 5. Su frecuencia real se desconoce.

No se portará el generador G2b. Sus resultados guían el diseño, pero el código se escribirá de nuevo a partir de la especificación.

### 6.4 HLE

| Se admite desde el principio | Se admite tras prueba diferencial | No se admite |
|---|---|---|
| Kernel EE y bibliotecas del IOP en el runtime | Bucles de espera y copias de memoria | Sustituir lógica, física, IA, cámara o animación |

Cada HLE adicional debe identificar la función por hash, conservar registros, memoria y ciclos contabilizados, y poder desactivarse.

---

## 7. Integración de IronGS

### 7.1 Qué versión usar [V]

| Revisión | Situación |
|---|---|
| `v0.1.0` (`3cd71b5`) | Última **etiqueta** |
| **`main` `4d8f68a` (0.2.0)** | Línea validada según su propia documentación; CI en verde; usada en Tekken 4 v0.2.0 |

**Recomendación:** fijar `4d8f68a`. La 0.2.0 no tiene etiqueta ni Release. Crear `v0.2.0` sería conveniente, pero implica tocar el repositorio de IronGS y necesita permiso.

El repositorio es privado: un proyecto público con ese submódulo no podrían compilarlo terceros. Hay que resolverlo antes de publicar.

### 7.2 Frontera

IronGS recibe el flujo GIF en orden, las escrituras privilegiadas y los límites de campo. Devuelve las lecturas de memoria GS. No interviene en la simulación.

- Se adapta el observador de Tekken 4 (183 líneas más un parche del runtime).
- El runtime sigue siendo la autoridad de CSR, SIGNAL, FINISH e interrupciones. Una auditoría previa señaló que el *callback* público de eventos no llega al núcleo activo [R].
- Se conserva el GS por software como diagnóstico.
- Las optimizaciones experimentales siguen apagadas hasta validarlas con Tekken 5.

### 7.3 Límites conocidos

| Límite | Efecto |
|---|---|
| `hw_gs_backend.cpp` solo se compila en Windows [V] | **Bloquea Linux y Steam Deck** hasta modificar IronGS |
| Interlock de fragmentos | [RADV lo declara disponible desde GFX9](https://gitlab.freedesktop.org/mesa/mesa/-/blob/main/docs/features.txt); falta probarlo en Steam Deck |
| Sin interlock | Existe respaldo, pero con muchas más barreras. Riesgo alto en Android |
| Lecturas CPU↔GPU | En Tekken 4 hay un drenaje por VBlank en combate [R] |
| Coste en Ally X | Barreras y comandos pequeños pesan más que los píxeles [R] |
| Haswell | El i7-4770 depende de la GPU instalada: hay que indicar cuál se usará |

Las escenas que conviene vigilar son el posprocesado, la profundidad de campo y la distorsión por calor. No deben copiarse correcciones de PCSX2 a IronGS, por su norma de sala limpia.

---

## 8. Relojes independientes

| Reloj | Autoridad | Función |
|---|---|---|
| Guest | Ciclos EE | Temporizadores, DMA, VBlank e IOP. Única fuente de verdad |
| Simulación | Reloj monotónico del host | Decide cuándo liberar el siguiente VBlank |
| Audio | Dispositivo de sonido | Consume muestras; se corrige con remuestreo mínimo |
| Presentación | Pantalla | Muestra el último frame terminado |
| Entrada | Reloj del host | Se toma justo antes de liberar cada frame |

**Reglas**

1. El tiempo del host **nunca** entra en el estado guest. La misma entrada debe producir los mismos ciclos y hashes.
2. La frecuencia la fija el modo elegido por el juego: 50 Hz en PAL, y aproximadamente 59,94 Hz en 60 Hz o progresivo, si se confirma este último.
3. Un monitor de 120 o 144 Hz repite frames; no acelera la lógica.
4. Si la presentación se retrasa, se descarta la imagen antigua y la simulación continúa.
5. Si la CPU no llega a tiempo, el juego se ralentiza de forma limpia. No se salta lógica.
6. Todas las colas tienen límite.

**Prueba previa [R].** En Tekken Tag, una presentación lenta en el hilo GS arrastraba la simulación hasta la velocidad de la GPU. Con presentación en otro hilo se mantuvieron 59,94–59,97 ticks/s con 20–50 FPS visibles y audio continuo. La función ya existe en IronGS (`COREGS_HW_PRESENT_THREAD=1`), desactivada por defecto.

**Límite de ese resultado:** resuelve una presentación lenta, no una GPU incapaz de terminar el dibujo. Para este segundo caso se necesita una política explícita, porque el juego puede leer memoria GS y no siempre se puede omitir trabajo.

Lecciones de Tekken 4 que se incorporan desde el principio: despertar por evento sin avisos perdidos, una sola espera de alta resolución y lectura tardía del mando.

---

## 9. Riesgos técnicos y bloqueos

| N.º | Riesgo | Prob. | Impacto | Mitigación |
|---|---|---|---|---|
| R1 | Código comprimido fuera del ELF | Resuelto en análisis | Crítico | Descompresor propio, probado por hash, en F1 |
| R2 | Más código cargado dinámicamente | Media | Alto | Vigilancia de escrituras y saltos; intérprete |
| R3 | Muchos microprogramas VU1 | Alta | Alto | Extracción por DMA y registro de los que falten |
| R4 | Diferencias de coma flotante | Alta | Alto | Especificación única y vectores reales |
| R5 | Dos núcleos no alcanzan velocidad completa | Alta | Alto | Perfil `seq`; objetivo experimental |
| R6 | IOP: módulos `nu*` y funciones HLE ausentes | Media | Alto | Inventario de importaciones IRX en F1 |
| R7 | Contaminación con GPL o código sin licencia | Media | Crítico | Lista de orígenes permitidos y revisión automática |
| R8 | Fuga de AVX2 a la ruta base | Media | Alto | §5.5 |
| R9 | IronGS no disponible en Linux | Cierta | Alto para Deck | Fase aparte, con autorización |
| R10 | Efectos GS nuevos para IronGS | Media | Medio | Capturas GS y comparación por escenas |
| R11 | Falta una referencia externa fiable | Media | Medio | PCSX2 separado y PS2 real si es posible |
| R12 | Distribución de código derivado del juego | Alta | Crítico | Generación local y asesoramiento |
| R13 | Resultados engañosos por el 5700X3D | Alta | Medio | Pruebas en los equipos reales |

**Bloqueos para F1:** ninguno técnico.

**Bloqueos posteriores**

- Para recompilar por completo: terminar la imagen compuesta, el inventario de VU e IOP y la especificación numérica.
- Para Steam Deck: adaptar IronGS a Linux.
- Para certificar AVX-512: usar SDE (corrección) y la Ally X (rendimiento).

---

## 10. Plan de validación diferencial

| Nivel | Qué se compara | Referencia | Criterio |
|---|---|---|---|
| N0 Herramientas | ISO, módulos, imagen y código generado | Hashes | Idénticos en dos ejecuciones |
| N1 Kernels | Escalar frente a cada variante | Escalar | 0 diferencias en resultado y flags |
| N2 Programas | VU0/VU1 AOT e intérprete | Intérprete con la misma especificación | Registros, memoria, XGKICK, flags y ciclos iguales |
| N3 EE | Unidades traducidas e intérprete | Intérprete | Mismo estado en puntos de control |
| N4 Sistema | Ciclos, RAM EE/IOP, VRAM y audio | Ejecución grabada | Hashes idénticos con la misma entrada |
| N5 Imagen | IronGS y GS por software | Capturas propias | Diferencias explicadas; nunca ocultas por tolerancia |
| N6 Externa | PCSX2 y PS2 real | Observación externa | Concordancia en hitos y vectores |

**Cobertura de N1**

- Exhaustiva cuando hay una entrada de 32 bits (2³² casos).
- Al menos 50 millones de vectores por operación con dos o tres entradas.
- Casos dirigidos: ceros, exponentes 1, 254 y 255, cancelación, desbordamiento y alias entre registros.

**Reglas**

- Cada prueba incluye un **control negativo** que debe fallar.
- Los hashes se comparan entre `scalar`, `sse41`, `avx2` y, si procede, `avx512`.
- También se comparan 1 y N hilos.
- Una referencia nunca se regenera para hacer pasar una prueba sin explicar el cambio.

**Recorridos mínimos:** arranque, selector de vídeo, menús, combate 1P, VS local, repetición, vídeo FMV, guardado y Pirates Cove.

**Rendimiento**

| Métrica | Método |
|---|---|
| CPU y GPU por frame | Tiempo por hilo y marcas de tiempo Vulkan |
| Frametime | P50, P95, P99, máximo y frames tardíos |
| Energía | Contadores del paquete y de la GPU, en ejecuciones separadas |
| Caché y memoria | Contadores de hardware, cuando el equipo los permita |

Se excluyen los tramos de arranque con otra frecuencia. En Tekken 4, 160 frames a 50 Hz falseaban el P99 de una sesión a 60 Hz [R]. Las comparaciones alternan A y B, con un mínimo de cinco repeticiones, y publican la dispersión.

**Banco objetivo**

| Equipo | Nivel esperado | Papel |
|---|---|---|
| Ryzen 7 5700X3D | AVX2 | Desarrollo y regresiones |
| Core i7-4770 | AVX2 | CPU antigua con 4 núcleos |
| ROG Ally X | AVX2; AVX-512 experimental | Energía y GPU integrada |
| Steam Deck | AVX2 | Linux, tras adaptar IronGS |
| 2 núcleos | SSE4.1 o AVX2 | Experimental |
| ARM64 | NEON | Solo compilación al principio |

Limitar la afinidad en el 5700X3D simula menos núcleos, **no** una CPU antigua.

---

## 11. Hoja de ruta hacia la v0.1.0

| Fase | Objetivo | Criterio de salida |
|---|---|---|
| **F0** | Auditoría y diseño | Este informe |
| **F1** | Fundación, disco y núcleo Multi-SIMD | §12 |
| **F2** | Recompilación EE e inventario completo VU/IOP | Generación determinista; el código enlaza; cobertura documentada |
| **F3** | Primer arranque sin gráficos finales | Menú alcanzado de forma determinista, con intérprete VU |
| **F4** | IronGS y host SDL3 | Primer combate visible y controlable |
| **F5** | VU0 y VU1 AOT | 0 diferencias frente a la referencia; sin programas sin identificar en los recorridos |
| **F6** | Audio, vídeo y relojes | Audio continuo; simulación estable con presentación lenta |
| **F7** | Multi-SIMD y rendimiento | SSE4.1 y AVX2 certificadas; velocidad original con 4 núcleos en el banco |
| **F8** | Cobertura y estabilidad | Arcade completo, VS, guardado y sesiones largas |
| **F9** | Candidata v0.1.0 | Reproducible, auditada y probada en equipos físicos |

**Alcance propuesto de la v0.1.0**

- **Incluye:** juego principal PAL, Windows x86-64, Vulkan/IronGS, escala original, SSE4.1 y AVX2.
- **No incluye:** Arcade History, StarBlade, Devil Within, AVX-512 automático, DirectX, panorámico, Linux ni ARM64.

Los modos excluidos deben mostrarse como no disponibles sin bloquear el juego. Son programas completos, con su propia traducción y validación. Tekken 1–3 añaden además una capa para ejecutar código de la placa original.

---

## 12. Propuesta detallada para F1

**Nombre:** Fundación, extracción verificada y núcleo Multi-SIMD.
**Límite:** F1 **no** recompila el juego ni lo ejecuta.

| Bloque | Trabajo | Criterio de aceptación |
|---|---|---|
| **F1.1 Repositorio** | Git local, exclusiones, licencias, versiones fijadas y CMake | Árbol limpio; `ISO/`, `generated/` y `build/` excluidas antes del primer commit |
| **F1.2 Dependencias** | Comparar `d8a0a45` con la revisión actual de ps2-web-recomp y clasificar los 18 parches | Una revisión elegida, con motivo para cada parche |
| **F1.3 Disco** | Verificador, lector ISO y descompresor propios | Los 7 módulos coinciden en tamaño y hash; las entradas corruptas se rechazan |
| **F1.4 Imagen principal** | Componer arranque + módulos 5 y 6 | Mapa de memoria sin solapes y resultado determinista |
| **F1.5 Inventario estático** | Funciones EE, syscalls, microprogramas VU e importaciones IRX | Listado con lo cubierto, lo ausente y lo dudoso |
| **F1.6 Especificación numérica** | ADD, SUB, MUL, MADD, MSUB, conversión, DIV, SQRT y flags | Documento e implementación escalar con casos límite |
| **F1.7 Núcleo SIMD** | Detección, tablas y tres familias piloto: aritmética VU, VIF UNPACK y mezcla SPU2; en escalar, SSE4.1 y AVX2 | 0 diferencias y controles negativos detectados |
| **F1.8 Puerta de ISA** | Desensamblado automático y prueba con SDE | 0 instrucciones superiores fuera de sus variantes |
| **F1.9 Portabilidad** | Compilar el núcleo en Ubuntu; compilación cruzada ARM64 escalar | Compila sin cabeceras de Windows |
| **F1.10 Informe** | Resultados y decisión para F2 | Informe único |

**Fuera de F1:** AVX-512 más allá de la detección, cambios en IronGS, kernel completo, gráficos, audio en tiempo real, launcher y publicación.

**Orden:** F1.1 → F1.2 → F1.3 → F1.4 → F1.5. El bloque numérico y SIMD (F1.6–F1.8) puede avanzar por separado después de F1.1.

**Condición de parada:** si F1.5 descubre código EE cargado fuera de la imagen principal, se documenta y se revisa la estrategia antes de F2.

### Decisiones que necesito del propietario

| N.º | Decisión | Recomendación |
|---|---|---|
| D1 | Licencia del código propio | Apache-2.0, sin GPL |
| D2 | Alcance de la v0.1.0 | Solo Tekken 5 principal |
| D3 | Revisión de IronGS | Fijar `4d8f68a`, sin modificarlo |
| D4 | CPU mínima jugable | SSE4.1 y 4 núcleos; 2 núcleos como experimental |
| D5 | Referencia de hardware | Indicar si hay una PS2 capaz de ejecutar pruebas propias |
| D6 | Equipo i7-4770 | Indicar su tarjeta gráfica |

D1 a D4 pueden aprobarse con el propio GO de F1. D5 y D6 no lo bloquean.

---

## 13. Veredicto

### GO CONDICIONADO para F1

**A favor**

- El código principal está localizado, se descomprime por completo y tiene direcciones fijas.
- Existe una base permisiva que ya ejecuta combates completos de Tekken 4.
- IronGS está integrado en un proyecto publicado.
- Las herramientas necesarias para F1 están instaladas o ya se han usado en el equipo.

**Condiciones**

1. Autorización expresa para comenzar F1.
2. Confirmación de D1 a D4.
3. Exclusión de la ISO antes del primer commit.
4. Ningún código GPL de Tekken Tag ni código del proyecto Rust sin licencia.

### NO-GO, por ahora

| Acción | Motivo |
|---|---|
| Recompilación completa | Faltan imagen compuesta, inventario VU/IOP y especificación numérica |
| Prometer 2 núcleos, Steam Deck o ARM64 | Sin pruebas de Tekken 5 |
| Activar AVX-512 por defecto | Sin ventaja demostrada |
| Publicar binarios | Cuestiones de licencia y contenido derivado sin resolver |

---

## Anexo A. Método y límites de F0

- **Lectura:** ISO completa para hashes y búsqueda de código, repositorios locales, informes previos y datos públicos de GitHub, Mesa y PCSX2.
- **Temporales:** los scripts de análisis, una copia del ELF y los módulos descomprimidos estuvieron en la carpeta temporal de la sesión, fuera del proyecto. Se eliminan al cerrar F0.
- **Proyectos originales:** consultados solo en lectura.
- **No comprobado:** ejecución del juego, rendimiento, fidelidad visual, coincidencia con un volcado de referencia, código comprimido en `TK5DATA0/1/2`, uso real del modo progresivo y funcionamiento en los equipos objetivo.

## Anexo B. Fuentes principales

**Locales**

- `2026-12-14\operaci-n-silicio-de-hierro-f1\outputs\`: informes F1, F3, F4 y F6.
- `2026-12-05\Tekken4NativeRecomp\`: `deps.lock.json`, `docs\`, `irongs\`, `native\`, informes F9.2, F9.3 y Acero Eficiente.
- `2026-11-05\operaci-n-pu-o-de-hierro\outputs\`: informes de desacoplamiento y Fusión Titán F1.
- `Documents\GitHub\TekkenTagNativeRecomp\`: arquitectura, procedencia y licencias.

**Públicas**

- [ps2-web-recomp](https://github.com/snuri00/ps2-web-recomp)
- [tekken5-recomp](https://github.com/MrPrinceYL/tekken5-recomp)
- [Matriz de funciones de Mesa](https://gitlab.freedesktop.org/mesa/mesa/-/blob/main/docs/features.txt)
- [Índice de compatibilidad de PCSX2](https://github.com/PCSX2/pcsx2/blob/master/bin/resources/GameIndex.yaml)
- [TechInsights: AVX-512 en Zen 4](https://www.techinsights.com/blog/amd-zen-4-adds-avx-512)

---

**F0 finalizada. F1 no se ha iniciado y queda a la espera de autorización expresa.**
