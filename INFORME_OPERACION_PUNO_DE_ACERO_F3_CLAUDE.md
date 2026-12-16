# INFORME · OPERACIÓN PUÑO DE ACERO · F3

**Multi-SIMD y paralelismo controlado · Tekken 5 PAL (SCES_532.02)** · 16 de diciembre de 2026

## 1. Veredicto

**GO para F4, con condiciones** (sección 13). F4 no se ha iniciado y no se ha publicado nada.

- El combate de referencia baja de **45,5 a 9,0 ms por fotograma** (5 veces menos), con **un 31 % menos de CPU** (33,1 → 22,7 ms).
- El estado del juego es idéntico a F2, bit a bit, en las combinaciones de hilos, ISA y sistema comprobadas.
- A 50 Hz reales, tres hilos sostienen el combate. Dos hilos (EE y GS) no bastan.
- Con la CPU en frecuencia baja, varias escenas suben a 13–15 ms de media: cumplen 16,67 ms, pero no el objetivo de 12 ms.

**Sigue sin ser jugable:** no hay ventana, sonido ni mando real.

| Objetivo | Combate de referencia | Peor escena, CPU rápida | Peor escena, CPU lenta |
|---|---|---|---|
| < 30 ms | cumple | cumple | cumple |
| < 20 ms | cumple | cumple | cumple |
| < 16,67 ms | cumple | cumple | cumple de media (15,1); p99 de hasta 19,6 |
| 12 ms | cumple (9,0) | cumple (10,6) | **no cumple** |

## 2. F3.1 · Conservación de F2

- Etiqueta `f2-certificada` creada. Informes F1 y F2 sin cambios.
- El intérprete VU sigue siendo la referencia. La aritmética COP2 escalar también se conserva.
- Huellas de F2 (SHA-256 de `frames.txt`, sin retornos de carro): combate de 3000 fotogramas `e87f3d16…7b73a3`; introducción de 6000 `4c957043…1e8d522a`.
- Tekken Tag (`f7ecaed`) y Tekken 4 (`d926ead`) siguen con los mismos cambios sin confirmar que antes (12 y 28).

## 3. Antes y después

Combate, fotogramas 2000–3000, Ryzen 7 5700X3D, IronGS Vulkan, 3 pasadas alternadas en la misma tanda. Medianas, en ms por fotograma.

| Configuración | Total | CPU del proceso | p95 | p99 |
|---|---|---|---|---|
| F2 (1 hilo) | 45,47 | 33,1 | 54,0 | 58,4 |
| F3, 1 hilo | 21,64 | 19,5 | 24,6 | 27,5 |
| **F3, 3 hilos** | **9,00** | 22,7 | 10,2 | 12,9 |

La fila F2 se ha medido de nuevo con el código VU1 y COP2 anterior y el ajuste de IronGS desactivado. Coincide con los 45,2 ms del informe F2.

## 4. F3.2 · VU1 compilado

**Es la ruta principal.** Cambios: registros en variables locales en vez de memoria, y UNPACK vectorial. Afectan a los 90 programas, incluidos los diez que suman el 55 % del coste.

| Comprobación contra el intérprete | Comparaciones | Discrepancias |
|---|---|---|
| Combate, en SSE2, SSE4.1 y AVX2 (cada una) | 1 972 213 llamadas | 0 |
| Diez escenas, rotando ISA | 32,5 millones de llamadas | 0 |
| UNPACK, siete escenas | 113 millones | 0 |
| Controles negativos (9 clases × 3 ISA) | 27 | 27 detectados |

Se comparan registros, acumulador, Q, indicadores MAC y clip, memoria y paquetes gráficos.

**Hubo una divergencia, y está explicada.** Tres escenas dieron 14 286 discrepancias. El fallo estaba en la base, en la referencia: el intérprete decidía qué valor de Q leer mirando también código sobrante de otro programa. El código compilado era correcto, y su texto no cambia con el arreglo (parche 0038). Las cifras de la tabla son posteriores.

**Programas dinámicos.** Se identifican comparando el contenido completo del código alcanzable, no solo una huella. Uno desconocido va al intérprete y puede grabarse.

**Despacho y tamaño.** Buscar el programa cuesta alrededor del 2 % del hilo VU1 (muestreo). Código VU1: 1,56 MB en SSE2, 1,52 en SSE4.1 y 1,40 en AVX2. El ejecutable ocupa 83 MB porque lleva las tres variantes del EE (unos 24 MB cada una).

## 5. F3.3 · Hilos

| Hilos | Total | CPU EE | CPU VU1 | CPU GS | Núcleos ocupados | VBlank → dibujado |
|---|---|---|---|---|---|---|
| 1 | 21,64 | 19,4 (todo) | – | – | 0,90 | 0,1 |
| 2: EE \| GS | 14,29 | 14,1 (con VU1) | – | 7,5 | 1,50 | 0,1 |
| 2: EE \| VU1 | 16,32 | 7,2 | 13,8 (con GS) | – | 1,27 | 41,6 |
| **3: EE \| VU1 \| GS** | **9,00** | 6,9 | 8,8 | 6,8 | 2,50 | 19,7 |

- **Cuello de botella:** VU1, ocupado casi el 100 %. El EE espera 1,9 ms y el GS 1,7 ms.
- **Colas, por fotograma:** VU1, 10 462 mensajes y 3,5 MiB; GS, 2244 mensajes y 3,2 MiB. Ocupación máxima de unos 10 MiB de 32.
- **Cuarto hilo: descartado sin medirlo.** El único candidato, IOP con SPU2, cuesta 1,8 ms. No es el cuello de botella y su orden respecto al EE es observable.
- **Cuatro núcleos** (proceso limitado a 4 núcleos físicos): 9,24 ms tanto en SSE4.1 como en AVX2. No equivale a un procesador antiguo de cuatro núcleos.

**Fallo grave encontrado y corregido.** Un pico de unos 58 ms caía en fotogramas al azar. La causa era la cola entre hilos: un aviso atrasado podía dejar dormido al consumidor 50 ms. El mismo defecto podía **bloquear el juego para siempre** en Windows con la cola llena, algo que no llegó a ocurrir en el juego.

- La prueba nueva `ring_test` reproduce ambos casos con el código anterior y no da ninguno con el parche 0039, en Windows y Linux.
- Solo afectaba al tiempo: no se perdían mensajes ni cambiaba el estado.
- El máximo del combate libre con 3 hilos baja de 59 a 20 ms.

## 6. F3.4 · Piloto COP2

Las operaciones vectoriales usan doble precisión solo donde el resultado es exacto. Sin FMA ni *fast-math*.

**Frecuencia en el combate:** 105,7 millones de operaciones. MADD xyzw, 35,0 M; MUL xyzw, 17,5 M; ADD y, 7,3 M; MUL xyz, 5,3 M.

| ns por operación, escalar → vectorial | ADD | MUL | MADD |
|---|---|---|---|
| SSE2 | 29,1 → 15,3 | 23,9 → 10,2 | 44,4 → 25,6 |
| SSE4.1 | 25,1 → 13,5 | 22,0 → 8,5 | 38,9 → 24,0 |
| AVX2 | 17,5 → 12,5 | 29,0 → 9,6 | 46,1 → 22,4 |

**Equivalencia:** 100,7 millones de casos por ISA con los cuatro modos de redondeo, y unos 1750 millones de operaciones del juego en diez escenas. 0 diferencias; el error inyectado se detecta.

**Efecto real:** alrededor de un 8 % menos de CPU en el EE. El total apenas cambia, porque limita VU1. **Aceptado.**

## 7. F3.5 · Auditoría de IronGS

IronGS 0.2.0 (`4d8f68a`) **sin modificar**.

**Problema interno.** Tekken 5 sube unas 30 texturas por fotograma sobre memoria que también se dibuja. IronGS combina esas escrituras bit a bit y espera a la GPU. Ocupaba el 57 % del tiempo con un solo hilo.

**Solución sin tocarlo:** `COREGS_CORE2_PATCH_BITS=0`, un interruptor que IronGS ya trae pero **no documenta**. `t5run` lo activa salvo que se defina otro valor.

| 3000 fotogramas | Antes | Después |
|---|---|---|
| CPU del hilo GS, ms por fotograma | 15,55 | 5,11 |
| Escrituras combinadas | 52 162 | 10 625 |
| Esperas a la GPU en picos | 780 ms | 85 ms |

Imágenes con y sin el ajuste: 668 comparadas, 0 distintas. No hay descargas de vuelta al EE, así que VU1 y GS solo se esperan por la cola.

**No necesito autorización para modificar IronGS ahora.** Si se quisiera eliminar esa dependencia, habría que cambiarlo por dentro, y entonces la pediría.

## 8. F3.6 · Selección de ISA

`--isa auto|sse2|sse41|avx2|ee=<isa>,vu1=<isa>`. Un solo ejecutable; `auto` elige la mejor que admite la CPU.

| EE / VU1, 3 hilos | Total | CPU VU1 |
|---|---|---|
| SSE2 / SSE2 | 9,72 | 9,5 |
| SSE4.1 / SSE4.1 | 9,48 | 9,2 |
| AVX2 / SSE2 | 9,78 | 9,5 |
| SSE2 / AVX2 | 9,15 | 8,9 |
| SSE4.1 / AVX2 | 9,06 | 8,9 |
| **AVX2 / AVX2** | **9,00** | 8,8 |

AVX2 solo se nota en VU1: un 7 % sobre SSE2 y un 5 % sobre SSE4.1. En el EE la diferencia está dentro del ruido. `auto` usa AVX2 en ambos por esta medida; en otras CPU no está probado.

**Intel SDE, juego completo, 2300 fotogramas:**

| CPU emulada | Elige | Estado final |
|---|---|---|
| Prescott, Merom | SSE2 | igual al nativo |
| Penryn, Nehalem, Ivy Bridge | SSE4.1 | igual al nativo |
| Haswell, Skylake-X | AVX2 | igual al nativo |

- **Controles negativos:** pedir AVX2 en Merom se rechaza; un ejecutable con AVX2 en Penryn lo detiene SDE.
- **Barrera ISA:** 652 objetos, 0 fugas. No hay AVX-512.
- **Cambio en la barrera:** dos ejecutables de prueba de una sola ISA quedan exentos de la regla de funciones compartidas. La de instrucciones se les sigue aplicando, y comprobé que aún detecta una fuga.
- Tras el parche 0039 repetí Merom, Penryn y Haswell. Los otros cuatro son de la versión anterior a ese parche.

## 9. F3.7 · Cobertura

De 71 a **90 programas VU1**: 19 nuevos. La última pasada no encontró ninguno más.

Cubierto: Story (dos personajes), Arcade Battle (un combate completo y la segunda fase), Practice, Time Attack, Team Battle, Survival, Customise, Options, selección de personaje, pausa, repeticiones e introducción. Siete guiones nuevos de modos y uno de Story, en `tests/scenarios`.

**Sin cubrir:** la mayoría de personajes y escenarios, los finales y los jefes.

**Bloqueo:** **Devil Within** y **Arcade History** arrancan otro ejecutable del disco, `TK5DATA4.BIN`, que no está recompilado. `t5run` se detiene con un mensaje claro.

## 10. F3.8 · Rendimiento por escena

3 hilos, ISA automática, ms por fotograma a velocidad libre. «CPU rápida» es la sesión del día 15, con el ejecutable anterior al parche 0039; «CPU lenta», la del 16, con el final.

| Escena | CPU rápida | CPU lenta | p99 lenta |
|---|---|---|---|
| Arcade Battle | 9,5 | 13,5 | 19,3 |
| Team Battle | 8,2 | 11,5 | 17,9 |
| Time Attack | 8,7 | 12,9 | 18,1 |
| Survival | 10,4 | 14,7 | 19,6 |
| Story, segundo personaje | 8,3 | 8,3 | 13,0 |
| Practice | 10,6 | 15,1 | 18,1 |
| Introducción | 8,7 | 8,9 | 17,8 |
| Options / Customise | – | 3,6 / 3,5 | 5,6 / 5,0 |

**La diferencia no viene del código.** El ejecutable anterior y el nuevo, alternados en Survival el día 16, oscilan igual (11,0–15,0 y 12,6–15,0 ms). Lo atribuyo a la frecuencia de la CPU con el plan «Equilibrado», pero no la he medido.

**A ritmo PAL (20 ms), combate:**

| Configuración | VBlanks tardíos de 1001 | CPU por fotograma |
|---|---|---|
| 3 hilos, SSE4.1 | 0, 0, 0 | 36,4 |
| 3 hilos, AVX2 | 0, 0, 8 (hasta 11 ms) | 35,8 |
| 2 hilos, EE \| GS | 712–793 | 30,3 |

- La noche anterior, los mismos 3 hilos gastaban 23,4 ms: a menor frecuencia, cada fotograma ocupa más tiempo de CPU.
- En una repetición a 50 Hz hubo un fotograma aislado de 52 ms y 8 VBlanks tardíos. No tiene la firma del fallo de la cola; **no he podido atribuirlo**.
- No he medido vatios. «Menos consumo» aquí significa menos tiempo de CPU.

## 11. Pruebas diferenciales

| Prueba, con el ejecutable final | Resultado |
|---|---|
| Windows: combate, 7 combinaciones de hilos e ISA | iguales a F2 |
| Windows: introducción, 1 y 3 hilos | iguales a F2 |
| Linux (GS por software): combate con 1 y 3 hilos; introducción con 3 | iguales a F2 |
| Nueve escenas, 1 hilo SSE2 contra 3 hilos AVX2 | mismo estado final |
| Imágenes contra F2 | 60 de 60 iguales |
| `ctest` propio | 18 de 18 |
| Pruebas de la base | 8 de 9; `gt3_state` ya fallaba en la base original |

**Anteriores al parche 0039**, que solo cambia la cola: las comprobaciones contra el intérprete y COP2 en diez escenas, las imágenes en SSE2 y SSE4.1 (120, todas iguales) y dos controles negativos: alterar código detiene la ejecución en el fotograma exacto, y alterar un dato se detecta en ese mismo fotograma.

## 12. Limitaciones y deuda técnica (F3.9)

- MAX/MINI y la aritmética de VU1, sin contrastar con una PS2 real.
- Audio: 46 s para 48 s de juego, sin explicar.
- IOP incompleto: `modload #30` y `thbase #45`.
- El guardián de código no cubre los saltos directos entre unidades (`0x2F27C8`).
- Cobertura pendiente, incluido `TK5DATA4.BIN`.
- ARM64 pendiente: el código es portable en diseño, pero el juego no se ha ejecutado ahí.
- Dependencia del interruptor no documentado de IronGS.
- Rendimiento medido en un solo PC. Nada probado en CPU antiguas reales.
- La latencia a dibujado es de unos 20 ms a velocidad libre y 10 ms a ritmo PAL. Falta añadir la presentación en pantalla.

**Requisito futuro registrado, sin implementar:** arranque rápido que omita StarBlade automáticamente mediante una transición válida del propio juego.

**Condiciones de parada:** se dio una, la divergencia de la sección 4, y quedó explicada y corregida. Ninguna sigue abierta.

## 13. Condiciones para F4

1. Usar 3 hilos por defecto. `t5run` conserva `1` por defecto como referencia.
2. Medir con frecuencia de CPU controlada, y en un equipo SSE4.1 de cuatro núcleos real.
3. Reducir VU1, que es lo que limita el total.
4. Decidir si se recompila `TK5DATA4.BIN`.
5. Repetir la comparación de imágenes si cambia la versión de IronGS.

## 14. Archivos

- **Parches nuevos de la base:** `patches/ps2-web-recomp/0032` a `0039`. Son 36 en total, fijados y verificados.
- **Código:** `host/threads.*`, `host/isa.*`, `host/profile_win.*`, `host/cop2_check.cpp`, `tools/isa_gate.py`.
- **Pruebas:** `tests/cop2/`, `tests/vu/`, `tests/scenarios/`.
- **Documentación:** `README.md`, `docs/ARQUITECTURA.md`.
- **Registros:** `logs/f3-*`, excluidos de Git. Los de rendimiento anteriores al parche 0039 están en `logs/f3-antes-0039/`.
- **Ejecutable medido:** SHA-256 `9befafa3d1c83f7f94d2ffe4ae2f017faf7b2e96fd512af74ebe496fdbb8cbfd`.
