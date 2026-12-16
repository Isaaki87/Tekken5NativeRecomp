# INFORME · OPERACIÓN PUÑO DE ACERO · F4.1-PRIVATE

**Kit privado para ASUS ROG Ally X · Tekken 5 PAL (SCES_532.02)** · 16 de diciembre de 2026

## 1. Veredicto

**Kit preparado, listo para las pruebas de Isaac.** F5 no se ha iniciado y no se ha publicado nada.

- Con el vídeo original, el nuevo ejecutable es **idéntico a F4**: mismos ciclos, mismas huellas y 6 de 6 imágenes sin un píxel distinto.
- **El progresivo original 525p funciona, a 60 Hz.** A 50 Hz no existe en el juego y no se ofrece.
- Se elige la ISO, se configura, se juega y se sale **solo con el mando**.

**Sin probar:** la Ally X. Todo se ha medido en un PC de sobremesa (Ryzen 7 5700X3D, RTX 4080 SUPER) con mandos virtuales. **Ninguna cifra de este informe dice cómo irá en la consola.**

## 2. Kit

`C:\Users\isaac\Documents\Codex\2026-12-15\Tekken 5 Native Recomp\private\AllyX-Preview` (15 archivos, 87 MB)

| Contenido | |
|---|---|
| `tekken5.exe` | SHA-256 `4f523b7d74da5eba11e40b4d745d26548b9f9b670978cf9e193baf254eb7a049` |
| 4 DLL de Visual C++ | Redistribuibles de Microsoft; no hay que instalar nada |
| `user\tekken5.ini` | Configuración inicial; aquí irán también tarjeta, capturas y registros |
| `LEEME.txt`, `licenses\`, `LICENSE`, `NOTICE`, `SHA256.txt` | Instrucciones, licencias y huellas |

No lleva la ISO, archivos extraídos ni tarjetas. Busqué 1,6 millones de fragmentos del juego dentro del ejecutable y solo coinciden tablas de números consecutivos. **Aun así, el programa está compilado a partir del código del juego: no debe compartirse.**

Lo probé en otras dos carpetas, con tildes y espacios en la ruta. Usó sus propias DLL, encontró la ISO y, en la segunda, la eligió con un mando virtual. El segundo arranque entra directo al juego.

## 3. Modos de vídeo

| Modo | Orden del juego | Estado |
|---|---|---|
| PAL 50 Hz | `SetGsCrt(1, 3)` | Original. Idéntico a F4 |
| PAL 60 Hz | `SetGsCrt(1, 2)` | Certificado. Ahora se recuerda |
| Progresivo 525p, 60 Hz | `SetGsCrt(0, 0x50)` | Certificado |
| Progresivo a 50 Hz | No existe | **No se ofrece** |

- **525p.** El programa admite el argumento de arranque `vga`, que el menú PAL no muestra. Basta con dárselo. **Corrige a F4**, donde dije que haría falta escribir en la memoria del juego.
- **Progresivo a 50 Hz.** Ninguna orden de vídeo del juego lo pide. El «50 progresivo» de Tekken 4 es un truco de presentación, no un modo original.
- **60 Hz.** No hay argumento para pedirlo. El port escribe una vez los tres campos que deja el menú AJUSTES DE PANTALLA, y el cambio lo hace el juego. El objeto de pantalla queda igual que al elegirlo a mano. **Es la única escritura del host en la memoria del juego**; si no reconoce el estado esperado, no toca nada.
- **Tarjeta.** Probé tarjetas guardadas a 50 y a 60 Hz en los tres modos: cargan bien y no cambian el modo.

**Equivalencia**, 3000 fotogramas por prueba:

| Comparación | PAL 50 | PAL 60 | 525p |
|---|---|---|---|
| SSE2, SSE4.1 y AVX2 | iguales | iguales | iguales |
| Uno y tres hilos | iguales | iguales | iguales |
| IronGS y GS por software (1300 fotogramas) | — | mismo estado | mismo estado |
| Contra el ejecutable F4 | iguales | — | — |

## 4. Imagen

| Opción | Valores | Inicial |
|---|---|---|
| Pantalla | Completa, completa sin cambiar de modo, ventana | Completa |
| Salida | 720p, 900p, 1080p, la de la pantalla | 1080p |
| Resolución interna | x1 a x8, solo enteros | x2 |
| Escalado | FSR 1, Lanczos, bilineal | FSR 1 |
| Nitidez (RCAS) | No, suave, media, fuerte | No |
| Suavizado de bordes (FXAA) | No, sí | No |
| Formato | 4:3, 16:9, llenar | 4:3 |

**Respecto a Tekken 4:** tiene el mismo escalado (FSR 1 al ampliar, Lanczos al reducir) y la misma elección de resolución interna, formato y sincronía. Tekken 4 no ofrece filtros adicionales; nitidez y FXAA son añadidos.

**Perfiles**, puntos de partida sin certificar:

| Perfil | Interna | Salida | Nitidez |
|---|---|---|---|
| Ahorro | x1 | 720p | No |
| Equilibrado (inicial) | x2 | 1080p | No |
| Calidad | x3 | 1080p | Suave |

**Dos fallos de F4 corregidos:**

1. **El «filtro de salida» no hacía nada.** IronGS lee esa opción, pero su renderizador no la usa. La he sustituido por opciones cuyo efecto he comprobado con imágenes. Por la misma razón no ofrezco CAS ni ajuste de color.
2. **Reiniciar desde el menú no aplicaba la nueva resolución interna.** El proceso nuevo heredaba la anterior. Corregido y probado.

El filtrado anisotrópico sí actúa, pero deja bloques visibles en el suelo: descartado.

**16:9** necesita dos pasos: elegirlo en el port y elegir PANORÁMICO en AJUSTES DE PANTALLA del juego.

## 5. Mando y menú

| Acción | Con el mando |
|---|---|
| Abrir el menú | L3 + R3, Select + Start un segundo, o el botón guía |
| Elegir la ISO | Explorador de carpetas propio |
| Salir | SALIR DEL JUEGO, última línea del menú |

- L3 + R3, volver, reabrir y salir: probado con mando virtual. Select + Start mantenidos no lo he probado.
- La vibración llega al mando en 525p. Hay que activarla también en el juego.
- **Falta por confirmar en la Ally X:** que Windows vea el mando integrado como Xbox y qué hace Armoury Crate con el botón guía. Por eso hay dos combinaciones alternativas.

## 6. Monitor y registro

- **Monitor opcional:** FPS, frametime, tiempos de EE, VU1 y GS, VBlanks tardíos, audio, ISA y resoluciones.
- **Registro automático:** cada partida deja un archivo en `user\registros` con el equipo, los ajustes y cada segundo con VBlanks tardíos, imagen parada o cortes de sonido. Conserva 30 sesiones.
- **Modo diagnóstico:** cada fotograma, en `user\diag`.

## 7. Medidas en el PC de sobremesa

Cinco minutos por modo a ritmo real, con guion automático y sin sonido. Tiempos en ms.

| Tanda | FPS | VBlanks | Tardíos | Intervalo p99 | Trabajo p50 | Trabajo p99 |
|---|---|---|---|---|---|---|
| PAL 50, x2, 1080p | 50,000 | 14 399 | 0 | 20,47 | 7,24 | 9,61 |
| PAL 60, x1, 720p | 60,000 | 17 399 | 1 (0,96 ms) | 17,14 | 7,18 | 9,51 |
| 525p, x3, 1080p, monitor puesto | 60,000 | 17 399 | 0 | 17,12 | 6,76 | 9,16 |

- **Con sonido**, 100 s a 60 Hz (SSE4.1) y 100 s a 525p (SSE2): 0 cortes y, en la segunda, 1 VBlank tardío.
- **Presentación menos regular en PAL 60 a x1 y 720p:** p95 de 23 ms entre imágenes, frente a 17 ms en 525p. La simulación no se retrasó. No he investigado la causa; conviene mirarlo en la consola.
- En 525p, una imagen quedó parada 100 ms al arrancar. El juego no se detuvo.

## 8. Restricciones

| | |
|---|---|
| IronGS 0.2.0 (`4d8f68a`) | 0 cambios; los dos interruptores, puestos |
| Base y 39 parches | Mismo árbol, `47b9b5b9…` |
| Optimizaciones de VU, escalado fraccionario, velocidad del juego | Sin tocar |
| ISO | Sin modificar; reconocida de nuevo como la edición compatible |
| Tekken 4 (`d926ead`), Tekken Tag (`f7ecaed`) | Sin tocar por este trabajo |
| Ejecutables F4 | Conservados en `private\f4\ref` (`tekken5-f4.exe`: `fd61cfef…`) |
| Pruebas propias / puerta de ISA | 22 de 22 / correcta |
| GitHub | Nada publicado; commit solo local |

## 9. Qué probar en la Ally X

1. Copiar la carpeta y la ISO, poner el modo Gamepad y abrir `tekken5.exe`.
2. Unos 10 minutos por perfil, enchufada y con batería, anotando el modo de energía.
3. **Empezar por 525p o PAL 60.** La pantalla va a 120 Hz, múltiplo de 60 pero no de 50. A 50 Hz el movimiento puede verse menos uniforme aunque el juego vaya bien, salvo que VRR lo compense.
4. Comprobar botones, vibración, L3 + R3, suspender y reanudar, y que la partida guardada sigue ahí.
5. Enviar `user\registros`.

**Pendiente:** ninguna persona ha jugado aún una sesión completa, suspender y reanudar está sin probar, y el programa no va firmado, así que Windows puede avisar.

## 10. Archivos

- **Kit:** `private/AllyX-Preview`. Se rehace con `tools/private_kit.py`.
- **Código nuevo:** `host/video_mode.cpp`, `host/play/monitor.cpp`. **Registros:** `logs/kc-*`, `logs/kg-*`, `logs/k-*`.
- **Capturas**, fuera de Git:
  - [Combate en 525p con el monitor](private/f4.1/monitor-525p.png)
  - [Perfiles y salidas](private/f4.1/perfiles.png)
  - [Menú](private/f4.1/menu.png)
  - [Filtros comparados](private/f4.1/filtros.png)
