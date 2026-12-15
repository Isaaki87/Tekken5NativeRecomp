# INFORME · OPERACIÓN PUÑO DE ACERO · F2

**Primera recompilación nativa de Tekken 5 PAL (SCES_532.02)** · 15 de diciembre de 2026

## 1. Veredicto

**GO para F3, con condiciones** (sección 13).

El código EE de Tekken 5 está recompilado a nativo y funciona. Arranca con el cargador original, pasa por StarBlade, los menús y la selección de personaje, y completa un combate con K.O. IronGS 0.2.0, sin modificar, dibuja todo el recorrido. El vídeo de introducción se reproduce hasta donde llega la prueba (fotograma 6 000).

Dos ejecuciones iguales dan el mismo estado en cada fotograma. Windows y Linux también coinciden.

**No es una versión jugable.** No hay ventana, salida de sonido ni mando real, y el combate va más lento que el tiempo real en esta máquina (sección 10).

| Objetivo | Resultado |
|---|---|
| Recompilación EE (arranque, módulos 5 y 6, cargador) | Hecha: 598 905 instrucciones, 0 errores |
| Memoria tras el cargador original | Módulos 5 y 6 idénticos byte a byte a la imagen traducida |
| Código EE sin traducir encontrado | Ninguno en 12 000 fotogramas |
| Microprogramas VU reales | Inventariados con hash, entrada, frecuencia y coste |
| Primera imagen con IronGS | Conseguida, hasta el combate completo |
| Determinismo | Idéntico en 2 escenarios, 2 sistemas, 2 GS y 3 ISA |
| `gt3_core` | Causa encontrada y corregida; ajeno al runtime |

## 2. F2.1 · Conservación de F1

- El commit y la etiqueta `f1-certificada` siguen en su sitio. El informe F1 no ha cambiado (SHA-256 `b3ca9d4f…508333c`).
- Las pruebas de F1 siguen pasando: **9 de 9**.
- Commit local de F2: `7f146d1`. Sin repositorio remoto y sin publicar nada.
- Tekken 4 está igual que al empezar: `d926ead`, con los mismos 28 cambios previos sin confirmar. Tekken Tag también: `f7ecaed`, con sus 12 cambios previos.

## 3. F2.2 · Recompilación del EE

| Medida | Valor |
|---|---|
| Instrucciones traducidas | 598 905 (2 339 KiB) |
| Funciones / entradas | 7 023 / 57 266 |
| Código C++ generado | 154 archivos (152 unidades), 38 984 522 bytes, 2,4 s |
| Regeneración | Idéntica byte a byte |
| Primera compilación SSE2 | 47,4 s, 187 pasos, 0 errores |
| Compilación completa del host con IronGS | Alrededor de 65 s |
| Código máquina del EE (SSE2) | 23,3 MB |
| Entradas alcanzadas por el despachador | 2 096 en el recorrido más largo |

**Cobertura.** Las instrucciones traducidas equivalen a cerca del 98 % de las palabras de los segmentos de código del arranque y de los módulos 5 y 6. Doy por hecho que el resto son tablas y relleno; no lo he comprobado palabra por palabra. La cobertura *ejecutada* es mucho menor: solo he recorrido el modo Story, un combate y la introducción.

**Semilla rechazada: resuelta.** Es `0x132D24`, dentro de la tabla `.dtors`: una marca `FFFFFFFF` seguida de punteros. Son datos, así que el rechazo es correcto.

**SSE4.1 y AVX2.** El mismo código se compila también para esos dos niveles y da exactamente el mismo estado que SSE2. En la compilación SSE2 no hay ninguna instrucción superior a SSE2. En la AVX2 solo las unidades EE contienen AVX2. AVX-512 no se usa. Cada ejecutable lleva un único ISA de EE: no he probado la selección en arranque con el juego completo.

## 4. F2.3 · Cargador y memoria

Se ejecuta el **cargador original**, no un equivalente.

| Segmento | Resultado |
|---|---|
| `0x100000` (arranque) | Igual a la imagen en todos los VBlank |
| `0x1F9F80` (módulo 5, el juego) | Igual desde el fotograma 28 y hasta el final. Recibe 1 640 720 escrituras, justo su tamaño: solo lo escribe su descompresión |
| `0x4A8200` (módulo 6, StarBlade) | Igual en el fotograma 31. Desde el 714 el juego reutiliza esa memoria para datos y no vuelve a ejecutarla |
| `0xD6ED00` (cargador) | Código igual. Difieren 132 bytes, todos en su zona de variables |

Todas las diferencias están explicadas.

**Guardián de código.** El código traducido seguiría corriendo aunque la memoria contuviera otra cosa. `t5run` compara cada entrada por el despachador con la imagen y, si difiere, se detiene y registra dirección, contenido y registros. Al corromper un bit a propósito, se detuvo en ese mismo fotograma. En las ejecuciones normales no ha saltado nunca.

**Límite del guardián.** Los saltos directos entre unidades no pasan por él; solo los cubre la comparación en cada VBlank. Del módulo 5 al 6 hay un único salto directo (`0x2F27C8`), el que inicia StarBlade.

**Sin intérprete silencioso.** `t5run` se niega a arrancar si el intérprete EE de la base está activado. El código sin traducir detiene la ejecución.

## 5. F2.4 · Runtime, IOP y servicios

Hicieron falta doce parches sobre la base (0020–0031), fijados con su SHA-256. Los que corrigen el comportamiento del juego:

| Parche | Qué fallaba |
|---|---|
| 0020 | Un segmento solapado borraba bytes de otro al cargar el ELF |
| 0023, 0024 | El gestor de archivos del juego se bloqueaba; faltaba parar y descargar módulos IOP |
| 0025 | El VIF recibía 64 bits de basura por cada etiqueta DMA y acababa bloqueado |
| 0026 | MAX/MINI ponían a cero los valores pequeños y la pantalla quedaba negra |
| 0030 | Faltaba `GetThreadmanIdList`; el juego recorría una cuenta sin inicializar |
| 0031 | El vídeo se descodificaba distinto según el sistema operativo (sección 9) |

Los demás son diagnóstico (0022, 0027, 0029), reloj fijo (0021) y la corrección de una prueba (0028).

**0026 se apoya en el propio juego, no en hardware.** El microcódigo construye etiquetas GIF con MAX a partir de enteros pequeños, y sin el cambio no hay imagen. No lo he contrastado con una PS2 real. El JIT de navegador de la base conserva el comportamiento antiguo; aquí no se usa.

**IRX originales.** Se cargan desde el disco: sio2man, padman, libsd, sdr_driver, SPU2_Synthesizer, sbse_drv, mcman, mcserv, NU_File_Manager, NU_SOUND y NU-Stream.

**Syscalls EE.** Se usan 40 distintas en el combate. Dominan los semáforos y SIF.

**Servicios que siguen faltando**, con un aviso cada uno y sin efecto visible:

- `modload #30`: devuelve 0.
- `thbase #45`: rellena un búfer local que el módulo no utiliza.

**Estado de cada bloque**

| Bloque | Comprobado | Sin comprobar |
|---|---|---|
| DMA, VIF, GIF | Combate y menús completos | Comparación con hardware |
| IPU | Introducción hasta el fotograma 6 000 | Los demás vídeos |
| SPU2 | Señal con contenido y sin recortes en 46 s; estado determinista | **Nadie lo ha escuchado.** Salen 46 s de audio para 48 s de juego; no he investigado la diferencia |
| Tarjeta de memoria | El aviso de «sin tarjeta» | Guardar y cargar partidas |
| Mando | Pulsaciones programadas | Un mando real |

**`gt3_core`: causa encontrada.** La prueba lanza `bash` y Windows elige el de `System32` (WSL), que no recibe sus variables. Con el bash correcto pasan sus 6 casos. Solo prueba scripts de Gran Turismo, así que **no afecta a Tekken 5**.

Las pruebas de la base quedan en **8 de 9**. Falla `gt3_state`, que ya fallaba en el original: espera un formato de estados antiguo.

## 6. F2.5 · Inventario dinámico de VU

Combate de 3 000 fotogramas, con el intérprete como referencia:

| Unidad | Entrada | Llamadas | Coste medio |
|---|---|---|---|
| VU1 | `0x0000` | 1 398 388 | 59,4 µs |
| VU1 | `0x0128` | 573 825 | 21,4 µs |
| VU0 | `0x0C00`, `0x0C80` | 404 597 y 451 581 | 0,7 µs |
| VU0 | `0x0D00`, `0x0D40` | 489 261 cada una | 0,2 µs |

El coste es tiempo de host con varias pruebas a la vez: sirve para comparar programas entre sí, no como rendimiento.

- **Un solo programa VU1 residente**, subido una vez (fotograma 707), y **una ranura en `0x2800`** que el juego cambia sin parar.
- En el combate hay 24 fragmentos de microcódigo distintos (23 de VU1 y uno de VU0). El más frecuente se sube 33 199 veces.
- La ranura deja restos de programas anteriores. Por eso hay 74 imágenes completas de memoria, pero solo **49 programas reales**. Conviene identificar por el código alcanzable, no por la memoria entera.
- Cada llamada encadena unos 6 saltos dinámicos de media. **Cortar programas en el bit E habría sido un error**, como advertía la orden.
- Las 10 combinaciones más caras suman el 55 % del tiempo de VU1.

**Preparación del AOT.** Los 49 programas se traducen a C++. Comparados con el intérprete en **1 972 213 llamadas: 0 discrepancias** en registros, memoria y paquetes gráficos. El intérprete sigue siendo la referencia. Falta elegir la variante ISA al arrancar.

**Límites de D7.**

- La aritmética VU1 es la de la base. AOT e intérprete comparten esas reglas, así que su acuerdo no demuestra fidelidad al hardware.
- ESIN, EATAN y EEXP dependen de la biblioteca C del sistema. El microcódigo del combate no las usa; solo aparecen ESQRT y ERLENG.

## 7. F2.6 · IronGS y primeras imágenes

- IronGS `4d8f68a`, Vulkan, **sin modificar** (0 cambios) y enlazado solo por su API pública. GPU: RTX 4080 SUPER.
- Primera imagen: el logotipo de Namco, en el fotograma 50. Después, StarBlade, menús, selección, escenas, combate con K.O. y vídeo.
- En 25 fotogramas comparados con el GS por software, el PSNR va de 39,0 dB a idéntico. Las diferencias no están analizadas una a una y ninguno de los dos es hardware real.
- Dos ejecuciones producen **60 imágenes idénticas byte a byte**.

El compilador de shaders es el glslang 16.7.0 oficial de Windows. Su hash difiere del que IronGS trae por defecto, así que se le indica el correcto al configurar, igual que en Tekken 4.

Las capturas contienen material del juego y quedan en `private/`, fuera de Git: combate en `private/f2/img1/`, resumen en `private/f2/sheeti3.png`.

## 8. F2.7 · Hipótesis SIMD y emisión COP2/MMI

**Hallazgo principal: activar SSE4.1 o AVX2 en el compilador casi no cambia el código EE.** De unos 5 millones de instrucciones generadas:

| | SSE2 | SSE4.1 | AVX2 |
|---|---|---|---|
| Coma flotante empaquetada | 0 | 0 | 0 |
| Enteros empaquetados | 2 289 | 9 698 | 8 908 |
| Código máquina | 23,32 MB | 23,19 MB | 23,19 MB |

- **COP2** (8 250 instrucciones) se emite carril a carril. Necesita operaciones vectoriales escritas a propósito.
- **MMI** (1 047) tiene poco peso estático. El compilador ya vectoriza una parte.
- **VU1 AVX2** sigue siendo la hipótesis más fuerte: es donde se va el tiempo en el combate.
- **VIF UNPACK SSE4.1 y SPU2 AVX2** siguen sin medirse dentro del juego. SPU2 supone 1,4 s de los 152 s del recorrido, así que su margen es pequeño.

No he cambiado la emisión del EE ni activado optimizaciones.

## 9. F2.8 · Determinismo

En cada fotograma se guardan 11 valores: ciclos guest, registros EE, RAM, scratchpad, memoria VU0, registros y memoria VU1, RAM del IOP, RAM del SPU2, sucesos y su número.

| Comparación | Fotogramas | Resultado |
|---|---|---|
| Combate, dos veces | 3 000 | Idéntico |
| Introducción, dos veces | 6 000 | Idéntico |
| Combate: Windows + IronGS y Linux + GS software | 3 000 | Idéntico |
| Introducción: Windows + IronGS y Linux + GS software | 6 000 | Idéntico |
| Combate: SSE2, SSE4.1 y AVX2 | 3 000 | Idéntico |
| Combate: VU1 interpretado y compilado | 3 000 | Idéntico |
| Control negativo: un bit cambiado | – | Detectado en su fotograma |

Huellas de referencia (SHA-256 de `frames.txt`):

- Combate: `e87f3d1633dff462e53d8845c294398fb9b59f9196779c6d3d062d8c7f7b73a3`
- Introducción: `4c95704365262a9ad18788198b8089be62c5931cc677e9cc0a5f34e21e8d522a`

**Hubo una divergencia, y está resuelta.** Linux y Windows diferían en un solo byte de RAM en el fotograma 1076. El descodificador de vídeo calculaba su tabla de cosenos con la biblioteca del sistema, y el último bit cambiaba. Ahora usa constantes exactas (0031). Repetí después todas las comparaciones de la tabla, salvo el control negativo.

El reloj de consola es fijo y los relojes siguen separados: el tiempo del host no entra en la simulación.

## 10. Métricas

Ryzen 7 5700X3D, emulación en un solo hilo, sin ventana ni auditoría, mediana de 3 ejecuciones con variación de alrededor del 1 %. Tramo de combate, fotogramas 2 000 a 3 000:

| Por fotograma | VU1 interpretado | VU1 compilado |
|---|---|---|
| Total | 111,5 ms | 45,2 ms |
| VU1 | 68,8 ms | 11,1 ms |
| IronGS en el mismo hilo | 38,7 ms | 30,1 ms |

Los tiempos de VU1 e IronGS pueden solaparse, porque VU1 envía gráficos mientras corre; no deben sumarse.

**PAL exige 20 ms.** Este tramo va más lento que el tiempo real incluso con VU1 compilado. No son cifras de FPS del juego terminado: faltan los hilos separados, las optimizaciones y la presentación.

## 11. Bloqueos y limitaciones

**Ninguna condición de parada sigue abierta.** La divergencia entre sistemas se resolvió y no hizo falta tocar IronGS.

- Solo se han recorrido el modo Story (un combate) y la introducción. Quedan sin probar los demás modos, personajes y escenarios, Devil Within y las versiones arcade.
- No hay comparación con una PS2 real ni con otro emulador. «Idéntico» significa reproducible, no fiel al hardware.
- No he probado los estados guardados con el juego.
- En Linux solo se ha probado el GS por software.

## 12. Archivos

| Qué | Dónde |
|---|---|
| Host, auditoría e IronGS | `host/` |
| Escenarios | `tests/scenarios/` |
| Ejecutar y comparar referencias | `tools/reference_run.py` |
| Parches | `patches/ps2-web-recomp/0020` a `0031` |
| Logs | `logs/f2-*` |
| Referencias y capturas (protegidas) | `private/f2/r/`, `private/f2/img1/` |

`host/irongs_observer` está adaptado de Tekken 4 (Apache-2.0, misma autoría) y consta en `NOTICE`. No hay código GPL ni sin licencia. Git no contiene datos del juego ni código generado.

## 13. Condiciones para F3

1. **VU1 compilado como ruta principal**, con el intérprete como referencia y variantes SSE2, SSE4.1 y AVX2. Es la mayor mejora medida.
2. **Separar hilos** (EE, VU1, GS) sin perder las huellas de la sección 9.
3. **Revisar el coste de IronGS en combate** desde nuestro lado. Si hiciera falta modificarlo, pedir autorización.
4. **COP2 vectorial explícito**, con prueba de equivalencia.
5. **Ampliar la cobertura** a los demás modos y personajes antes de dar por cerrado el inventario VU.
6. **Contrastar con hardware real** MAX/MINI y la aritmética VU1, si se dispone de una consola.

**Decisión pendiente:** autorizar F3 con estas condiciones.
