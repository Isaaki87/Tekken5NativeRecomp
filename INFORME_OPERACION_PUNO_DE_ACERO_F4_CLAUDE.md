# INFORME · OPERACIÓN PUÑO DE ACERO · F4

**Del motor al juego · Tekken 5 PAL (SCES_532.02)** · 16 de diciembre de 2026

## 1. Veredicto

**GO, con condiciones** (sección 14). Tekken 5 es jugable en Windows en este PC: ventana, sonido, mandos, tarjeta de memoria, menú propio y arranque rápido. F5 no se ha iniciado y no se ha publicado nada.

- Combate a **50,000 y 60,000 FPS**, con unos 6,6 ms de trabajo por cuadro (límites: 20 y 16,67 ms).
- **20 minutos seguidos sin un solo corte de sonido** ni deriva.
- La simulación es idéntica a F2 y F3, bit a bit, en Windows y Linux.
- El pico de 52 ms tiene una causa muy probable: la tarjeta gráfica en reposo. Ya no detiene el juego ni el sonido.

**Lo que no está probado:** ninguna persona ha jugado una sesión completa. Las partidas las han jugado guiones automáticos. Tampoco se ha probado en ROG Ally X, en un SSE4.1 de cuatro núcleos real ni con un mando físico durante una partida.

## 2. F4.1 · Conservación de F3

- Etiqueta local `f3-certificada` en `97fb756`. Los informes F1, F2 y F3 no han cambiado.
- Las 36 correcciones anteriores siguen intactas. Hay 3 nuevas (0040 a 0042). Las 39, aplicadas desde cero, reproducen el mismo árbol.
- IronGS 0.2.0 (`4d8f68a`): 0 cambios. Tekken Tag (`f7ecaed`) y Tekken 4 (`d926ead`): sin tocar.
- **SDE, las cuatro pendientes certificadas:** Prescott, Nehalem, Ivy Bridge y Skylake-X, con el mismo estado que las otras tres. Con el binario final repetí Merom, Penryn y Haswell: iguales entre sí y al nativo.

## 3. F4.2 · Ventana y vídeo

| Prueba | Resultado |
|---|---|
| Ventana, sin bordes 3840 × 2160, exclusiva 3840 × 2160 a 50 Hz | correctas |
| Redimensionar, minimizar, maximizar, F11, F1 y F12 durante el juego | correctas, sin cortes de sonido |
| Resolución interna (1x a 8x) independiente de la ventana | sí |
| Tres hilos por defecto; `t5run` sigue con uno | sí |

**Dos fallos de imagen encontrados y corregidos:**

1. **Pantalla negra permanente.** Tras una sesión larga, el escenario urbano con sol dejaba todo en negro. Es un **fallo interno de IronGS**: al convertir el relleno de un búfer en un borrado, las texturas quedan negras. El GS por software dibuja bien la misma escena. Lo evita un interruptor que IronGS ya trae, sin documentar: `COREGS_CORE2_CLEAR_WHOLE=0`. Después, 424 000 fotogramas en ocho sesiones sin repetirse.
2. **Temblor vertical de una línea.** Mi puente no daba a IronGS el registro `SYNCV` e indicaba el campo equivocado. Estaba así desde F2. Ahora las imágenes fijas no cambian entre campos y el movimiento sale sin peine.

Con el desentrelazado apagado, las imágenes siguen siendo **60 de 60 idénticas a F2**.

## 4. F4.3 · Mandos

| Prueba | Resultado |
|---|---|
| Dos jugadores en Duelo, cada uno con su mando | correcto, mandos virtuales |
| Desconectar y reconectar el segundo | vuelve a su puerto |
| Stick analógico, teclado, cambio de botones | correcto |
| Vibración original | 113 órdenes en un combate; llega al mando |

El juego trae su propia opción de vibración **apagada**: OPCIONES, CONFIGURACIÓN DEL MANDO.

SDL3 cubre Xbox, DualShock, DualSense y mandos integrados, pero **solo he usado mandos virtuales**: falta probarlo con los físicos.

## 5. F4.4 · Audio

**Diferencia de 46 y 48 segundos: resuelta.** Es constante, de 2,03 s a los 120, 600, 1800 y 2400 fotogramas. Es el arranque, antes de que el juego cargue su controlador de sonido. No había deriva ni error.

| Sesión de 20 minutos | |
|---|---|
| Sonido producido | 1193,7 s |
| Cortes / desbordamientos | 0 / 0 |
| Cola media + dispositivo | 35 + 10 ms |
| Ajuste de la reproducción | −0,12 % a +0,30 % |

El ajuste cambia la velocidad de *reproducción*. La del juego no se toca nunca.

## 6. F4.5 · Relojes

Binario final, combate, resolución interna 2x, plan «Equilibrado». Milisegundos.

| | Cuadros | VBlanks tardíos | Intervalo p95 | p99 | p99,9 | Trabajo medio | p99 |
|---|---|---|---|---|---|---|---|
| PAL 50 Hz, AVX2 | 3000 | 0 | 20,31 | 20,44 | 20,78 | 6,62 | 9,23 |
| **PAL 60 Hz, 16:9** | 2700 | 0 | 17,05 | 17,20 | 17,58 | 6,66 | 8,92 |

Del VBlank a entregar la imagen: 0,36 ms de mediana y 2,2 ms de p99 a 50 Hz. No incluye Windows ni el monitor: **no he medido la latencia total de botón a pantalla**.

**Los 60 Hz son del propio Tekken 5**, no un truco. Se eligen en OPCIONES, AJUSTES DE PANTALLA, junto con 16:9. Dos detalles del original:

- El juego no guarda los 60 Hz en la tarjeta, y lo avisa en pantalla. Hay que elegirlos en cada sesión.
- A 60 Hz, el cronómetro pequeño de la historia avanza 4 s cada 3,3 s reales: sigue contando a 50. La cuenta atrás del asalto va bien.

**Modo progresivo (525p):** existe en el código, pero el menú PAL no lo ofrece. Activarlo exigiría escribir en la memoria del juego, y no lo he hecho.

## 7. F4.6 · Arranque rápido

Pulsa START por el jugador en cuanto StarBlade lo admite. El juego queda listo en el fotograma 314, **unos 3 s**. No se escribe memoria ni se toca la ISO.

Comparado con dos arranques normales en los que START se pulsó más tarde:

- Mismos módulos del sistema, en las mismas direcciones. Memoria de sonido idéntica.
- 43 KB de RAM distintos frente a 25 KB entre los dos normales. Son restos de StarBlade en sus propios búferes.
- El procesador secundario difiere en 1,3–1,7 KB, frente a 0,56 KB.

No es idéntico byte a byte, como tampoco lo son dos arranques normales. `--fast-boot 0` o el menú recuperan el original.

La primera ejecución en un equipo puede tardar más: aquí, unos 15 s una única vez.

## 8. F4.7 · Configuración

Menú propio (F1 o botón guía): ISO con validación de la edición PAL, pantalla, resolución, formato, presentación, ISA, idioma, mandos, sonido, tarjeta y diagnóstico. Se guarda en `tekken5.ini`. No hace falta lanzador externo.

## 9. F4.8 · Tarjeta de memoria

| Prueba | Resultado |
|---|---|
| Formatear, guardar, cerrar y volver a cargar | correcto |
| Ajustes del juego | se conservan |
| Progreso: rango de Asuka en Arcade | 7º kyu tras reabrir |
| 40 cierres forzados en plena escritura | 0 tarjetas perdidas |
| Archivo corto, dañado o ausente | recupera la copia anterior |

**Desbloqueo de personajes: sin demostrar.** Ningún guion automático ha terminado una historia. Usa el mismo guardado que el rango, pero no lo he visto.

## 10. F4.9 · Rendimiento

Ryzen 7 5700X3D a 3,0 GHz efectivos y RTX 4080 SUPER, a 50 Hz reales. 3000 cuadros por ISA.

| ISA | Trabajo medio | p95 | p99 | p99,9 | CPU del hilo VU1 |
|---|---|---|---|---|---|
| SSE2 | 6,81 | 8,66 | 9,55 | 12,35 | 7,92 |
| SSE4.1 | 6,75 | 8,52 | 9,71 | 11,82 | 7,70 |
| AVX2 | 6,62 | 8,37 | 9,23 | 11,44 | 7,32 |

CPU por cuadro en AVX2: EE 6,58 (incluye IOP 2,19 y SPU2 0,56), VU1 7,32 y GS 6,73 ms. En total, 0,87 núcleos. La pasada SSE2 tuvo un VBlank tardío de 15 ms, sin carga que lo explique.

**El pico de 52 ms.** El juego pide tan poco que la RTX 4080 baja a 210–400 MHz. Al subir la carga, cambia de estado y se detiene.

- Reproduje paradas de 60–106 ms en 3 de 5 arranques, con hasta 8 VBlanks tardíos: los mismos que en F3.
- La CPU no estaba trabajando: 5 ms por cuadro.
- En cuatro pasadas con los relojes de la GPU registrados solo hubo una parada, pequeña (5 ms tarde), y coincidió con el salto a máxima frecuencia.

Es una correlación fuerte, no una prueba absoluta. **No hace falta el plan Alto rendimiento.** Ahora la simulación y el sonido siguen mientras el dibujo se pone al día. Con una parada provocada de 100 ms, la versión final da 0 VBlanks tardíos y 0 cortes en tres pruebas; una primera versión, con la mitad de margen, daba 11 y 1. La imagen aún puede dar un tirón breve.

**Vídeos.** Eran lo más pesado para la CPU: en los 20 minutos causaron 63 VBlanks tardíos, de 7 ms como máximo. He aligerado el decodificador (parche 0042), con los mismos bits en 3,9 millones de casos. La introducción completa da ahora 0 tardíos y un p99 de 13,7 ms.

**Energía:** este PC no ofrece sensores fiables a un programa sin permisos. No doy vatios.

## 11. Pruebas

| Prueba | Resultado |
|---|---|
| `ctest` propio | 22 de 22 |
| Windows: combate con 1 y 3 hilos, introducción con 3 | iguales a F2 |
| Linux: combate con 1 y 3 hilos, introducción con 3 | iguales a F2 |
| `tekken5` contra `t5run`, 3000 fotogramas | mismos ciclos y las 8 huellas |
| Barrera ISA | 903 objetos, 0 fugas |
| Pruebas de la base | 8 de 9; `gt3_state` ya fallaba en la base original |

**Condiciones de parada.** Se dieron dos, ambas cerradas: la pantalla negra (sección 3) y una huella de RAM distinta entre `tekken5` y `t5run`. Esta última era el nombre del ejecutable que la consola pasa al juego (`SCES_532.02` frente a `SCES_532.02.ELF`). Con el mismo nombre, todo coincide.

## 12. F4.10 · Alcance

- **Devil Within** y **Arcade History** quedan fuera de la v0.1.0: arrancan `TK5DATA4.BIN`, otro programa del disco sin recompilar. Si se eligen, un mensaje lo explica y el juego se cierra.
- **Operación Interfaz de Acero** queda registrada en `docs/ARQUITECTURA.md` como proyecto futuro. Sin implementar.
- Sin AVX-512, DirectX ni cambios en VU1.

## 13. Deuda técnica

- **IronGS:** dependencia de dos interruptores sin documentar. Decisión del responsable: mantenerlos y no modificar IronGS.
- MAX/MINI y la aritmética de VU1, sin contrastar con una PS2 real.
- IOP incompleto: `modload #30` y `thbase #45`.
- El guardián de código no cubre los saltos directos entre unidades. Solo actúa en `t5run`.
- Sin cubrir: finales, jefe final y bastantes personajes. Un programa VU1 desconocido iría al intérprete, con el mismo resultado y más coste.
- La versión jugable solo se compila en Windows. En Linux hay referencia; ARM64, pendiente.

## 14. Condiciones antes de una v0.1.0

1. Una sesión jugada por una persona, con mando físico: tacto, sonido y latencia.
2. Terminar una historia y comprobar el desbloqueo y el final.
3. Medir en ROG Ally X y en un SSE4.1 de cuatro núcleos real.
4. IronGS: **decidido, se mantienen los interruptores** y no se modifica. Al cambiar de versión hay que repetir la comparación de imágenes y la escena de la pantalla negra.

## 15. Archivos

- **Jugar:** `build/f4-host/tekken5.exe`. SHA-256 `fd61cfef421cd23bbc6510a6a701a3d1d4692476eefcdaa38a58499658b93c32`.
- **Código:** `host/play/`. **Pruebas:** `tests/play/`, `tests/ipu/`. **Parches:** 0040 a 0042.
- **Registros:** `logs/f4-*`.
- **Capturas**, fuera de Git por contener imágenes del juego:
  - [Combate a 60 Hz en 16:9](private/f4/informe/combate-60hz-16x9.png)
  - [Combate a 50 Hz](private/f4/informe/combate-50hz.png)
  - [Menú de configuración](private/f4/informe/menu.png)
  - [Sin desentrelazar y desentrelazado](private/f4/informe/desentrelazado-antes-despues.png)
  - [Escena del fallo: software arriba, IronGS corregido abajo](private/f4/informe/fallo-pantalla-negra-corregido.png)
  - [Rango guardado, arriba; tarjeta inicial, abajo](private/f4/informe/tarjeta-rango-guardado.png)
  - [Dos de las sesiones largas](private/f4/informe/sesiones-largas.png)
