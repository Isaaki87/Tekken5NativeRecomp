# TEKKEN 5 — NATIVE RECOMP

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

![Version](https://img.shields.io/badge/version-1.0.0-blue) ![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6) ![License](https://img.shields.io/badge/license-Apache--2.0-green)

**Tekken 5 de PlayStation 2, ediciones europea (PAL) y americana (NTSC-U), como programa nativo de Windows.**

*Un proyecto independiente hecho por aficionados. No es un producto oficial: no está afiliado a Bandai Namco Entertainment ni a Sony Interactive Entertainment, ni cuenta con su respaldo o su soporte.*

## Presentación del proyecto

Tekken 5 Native Recomp toma el programa original del juego y lo traduce, por adelantado, a código que tu procesador ejecuta directamente. No es un emulador ni una nueva versión: es el mismo juego, con sus luchadores, sus reglas, su música y su ritmo, dibujado por un motor gráfico nuevo, IronGS Core.

**Necesitas tu propio disco.** El paquete contiene el launcher, el motor y los programas del juego ya traducidos. No contiene ninguna imagen de disco, ni modelos, texturas, sonidos, vídeos o escenarios, ni la BIOS: el juego lee todo eso de tu propia copia del disco mientras funciona.

Incluye, todo nativo y desde el mismo disco: **Tekken 5**, **Devil Within** y las versiones recreativas de **Tekken 1, 2 y 3** (Arcade History).

## Novedades de la 1.0.0

- **La edición americana.** NTSC-U (SLUS-21059) tiene su propio programa nativo junto al de PAL. El launcher reconoce tu disco solo.
- **Juego online con IronNet.** Duelos entre dos PC, cifrados y sin cuenta: partida rápida, salas e invitaciones. Lee antes [qué se ha probado y qué no](#juego-online-ironnet).
- **Imagen progresiva de serie.** Las dos ediciones arrancan en progresivo a 60 Hz. Los modos originales, incluido PAL a 50 Hz, siguen en los ajustes.
- **Launcher nuevo**, con menú principal, páginas para todo y manejo completo con ratón, teclado o mando. Los ajustes técnicos no molestan si no los pides.
- **Menos trabajo para el procesador**: alrededor de una décima parte menos en el hilo principal, medido en el PC de pruebas, con la misma imagen y el mismo sonido.
- **Burning Temple**: la calima cubre toda la imagen, sin el corte que se veía en el centro.
- **Arranque más fiable**: si otro programa ha ocupado la memoria que necesita el juego, este lo reintenta solo y, si no puede arrancar, te dice por qué.

Todo está en la [lista completa de cambios](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/CHANGELOG.md) (en inglés).

## Compatibilidad PAL y NTSC-U

| | PAL (Europa) | NTSC-U (América) |
|---|---|---|
| Disco | SCES-53202 | SLUS-21059 |
| SHA-256 de la imagen | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |
| Modos de imagen | Progresivo 60 Hz, PAL 60 Hz, PAL 50 Hz | Progresivo 60 Hz, NTSC 60 Hz |
| Tus partidas y ajustes | `user` | `user/ntsc-u` |

La imagen tiene que estar completa y sin modificar. Las demás regiones y versiones se rechazan, y el launcher explica el motivo. Puedes usar las dos ediciones en la misma instalación; cada una tiene su propia tarjeta de memoria. En el online, los dos jugadores necesitan la misma edición.

## Requisitos del sistema

| | |
|---|---|
| Sistema | Windows 10 (versión 1903 o posterior) o Windows 11, de 64 bits |
| Procesador | De 64 bits con SSE2; se recomiendan 4 núcleos o más. Usa SSE4.1 y AVX2 si los hay |
| Tarjeta gráfica | Vulkan 1.2, DirectX 12 o DirectX 11 (nivel 11_0), con el controlador al día |
| Memoria | 8 GB recomendados; el juego usó entre 440 y 830 MB en nuestras pruebas |
| Disco | Alrededor de 1,5 GB libres para dos versiones instaladas, más tu imagen de disco (de 4,1 a 4,5 GB) |
| Internet | Solo para descargar el juego, actualizarlo y jugar por Internet |

No hay que instalar nada más ni hacen falta permisos de administrador. Estos requisitos salen de lo que usa el programa: no se ha medido la velocidad en equipos modestos.

## Instalación y configuración

1. Descarga `Tekken5NativeRecomp-v1.0.0-Windows-x64.zip` desde [Releases](https://github.com/Isaaki87/Tekken5NativeRecomp/releases). Puedes comprobarlo con `SHA256SUMS.txt`.
2. Extrae el zip entero en una carpeta donde puedas escribir, por ejemplo `C:\Juegos\Tekken5NativeRecomp`. No uses `Archivos de programa`.
3. Abre `Tekken5Launcher.exe`.
4. Elige tu imagen de disco o deja que el launcher la busque. La primera vez comprueba la imagen entera, y tarda unos segundos.
5. Pulsa **Jugar**. Antes de la primera partida, **Benchmark** se ofrece a medir tu PC y recomendarte ajustes. Puedes omitirlo.

La tarjeta de memoria, los ajustes, las capturas y los registros están en la carpeta `user`, junto al launcher. No se escribe nada fuera de la carpeta del juego, salvo los enlaces de invitación si los activas.

Windows puede mostrar un aviso porque el programa no está firmado con un certificado comercial. Descárgalo solo desde esta página y compara su SHA-256.

Con [RecompLauncher](https://recomplauncher.com) puedes instalar y abrir la edición PAL; en ese caso, RecompLauncher se encarga de las actualizaciones.

## Actualización desde versiones anteriores

- **Desde la 0.2.0, la 0.1.0 o la 0.0.2:** abre el launcher. Encuentra esta versión, la comprueba y la instala. Se conservan tus partidas, los ajustes, el idioma y el disco.
- **Desde la 0.0.1:** descarga el zip y **extráelo sobre tu carpeta de la 0.0.1**. Tu carpeta `user` se conserva.
- **Volver atrás:** en Actualizaciones, *Restaurar versión* vuelve a la que tenías, que sigue instalada junto a la nueva.

Al actualizar cambian dos cosas: la imagen arranca en progresivo a 60 Hz y los ajustes técnicos quedan ocultos. Las dos se pueden cambiar en la configuración. Para mayor tranquilidad, haz antes una copia en Configuración, Tarjeta de memoria.

Todas las actualizaciones van firmadas. El launcher comprueba la firma y cada fichero antes de usarlo, y nada cambia hasta el final: si algo falla, tu versión se queda como estaba.

## Configuración gráfica y rendimiento

- **Resolución interna**: el detalle con el que se dibuja el juego, desde x1 (la de PlayStation 2) hasta x8. Es lo que más trabajo da a la tarjeta gráfica.
- **Resolución de salida**: el tamaño de la pantalla o de la ventana. Es independiente de la interna.
- **Escalado a la pantalla**: Bilineal es el más ligero; FSR 1 y Lanczos dan bordes más definidos.
- **Formato de imagen**: 4:3, como el original; 16:9, con la vista ancha del propio juego; o llenar la pantalla.
- **Modo de vídeo**: se recomienda el progresivo a 60 Hz. El modo PAL a 50 Hz va a la velocidad original de ese modo, como en la consola.

Si el juego va lento, baja primero la resolución interna y después usa Bilineal. **Benchmark** lo hace por ti en 30 a 90 segundos y no cambia nada sin tu permiso. Burning Temple y Moonlit Wilderness son los escenarios más pesados.

En Configuración, Sistema, las **Opciones avanzadas** muestran los ajustes técnicos: tecnología gráfica (Vulkan, DirectX 12 u 11), sincronización de imagen, retardo del sonido y modo del procesador. La elección automática es la adecuada para casi todo el mundo, y las tres tecnologías gráficas dan la misma imagen.

## Juego online: IronNet

IronNet juega duelos entre dos personas con la misma edición y la misma versión del programa. El combate va cifrado, directo de un PC al otro siempre que se puede, y no necesita cuenta. En el online están todos los luchadores, tengas lo que tengas desbloqueado. Tu tarjeta de memoria no se toca y los trucos están apagados.

- **Partida rápida** busca un rival y el combate empieza solo.
- **Crear una sala** abre una que los demás ven en tu red y en la que entran con un clic, o una privada con invitación.
- **Entrar con una invitación** acepta el enlace o el código que te envía tu rival. Un enlace nunca entra en una sala sin preguntarte.

**Esta versión no tiene servidor público.** Sin él, IronNet encuentra jugadores en tu propia red. Para encontrarlos por Internet hace falta un *servicio de encuentro*, que puede alojar cualquier comunidad: pega su línea en Online, Más opciones. [Cómo alojar uno](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md) (en inglés).

**Qué se ha probado:** combates completos entre dos copias del juego en un mismo PC, simulando líneas buenas, lentas y con pérdidas. **Qué no:** dos PC distintos ni Internet real. Por eso el online no está certificado por Internet, y nos gustaría saber cómo te va.

Tu rival puede ver tu dirección IP, porque los dos PC se conectan directamente. Con un servicio de encuentro puedes ocultarla en Más opciones; entonces el combate pasa por ese servicio.

## Rollback y Adaptativo: limitaciones

**Retardo** es la forma normal de jugar y la recomendada: los dos PC esperan los botones del otro y la imagen es la más estable. El retardo se mide y se elige solo.

Hay dos formas más en Online, Más opciones, y son **experimentales**:

- **Rollback**: menos retardo, pero cuando un botón llega tarde el juego corrige lo que ya se había visto, y la imagen puede dar tirones.
- **Adaptativo**: empieza con Retardo y puede pasar a Rollback entre dos combates, nunca durante uno, si en ninguno de los dos PC se verían tirones. En nuestras pruebas casi siempre se quedó en Retardo.

Solo se usan si los dos jugadores eligen la misma; si no, el combate usa Retardo. Necesitan más procesador que Retardo. Se han probado únicamente con líneas simuladas en un solo PC.

## Solución de problemas frecuentes

- **«No es un disco compatible».** La imagen es de otra región o está incompleta. Vuelve a hacerla desde tu propio disco y compara su SHA-256 con la tabla de arriba.
- **El juego no se abre.** Actualiza el controlador de la tarjeta gráfica. Si sigue igual, elige DirectX 11 en Opciones avanzadas, Tecnología gráfica.
- **«Otro programa ocupa la memoria que necesita el juego».** Cierra superposiciones en pantalla, grabadores y herramientas parecidas, y prueba otra vez.
- **«Un fichero está dañado o ha cambiado».** Vuelve a extraer el zip de esta versión sobre su carpeta. Puede que un antivirus haya quitado un fichero.
- **El juego va lento o a tirones.** Baja la resolución interna, usa Bilineal, cierra otros programas y repite el Benchmark.
- **El sonido se corta.** Sube un poco el retardo del sonido en Opciones avanzadas.
- **La imagen no cambia a 16:9.** Reinicia el juego y mira PANORÁMICO en los AJUSTES DE PANTALLA del propio juego.
- **No aparece nadie en el online.** Los dos necesitáis la misma versión, la misma edición y la página Online abierta. Permite el juego en el cortafuegos de Windows, solo para redes privadas.
- **La tarjeta de memoria.** El juego guarda su propia copia de seguridad. En Configuración, Tarjeta de memoria, puedes volver a una copia anterior.

Para avisar de un problema, abre una [incidencia](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) con el fichero que crea Configuración, Sistema, *Informe de diagnóstico*. No incluye tu nombre, ni el de tu PC, ni tus partidas.

## Controles

| Tecla o botón | Acción |
|---|---|
| W A S D, U I O, J K L, Intro | Direcciones, botones y START. Todo se puede cambiar |
| F1, o L3 + R3 en el mando | Menú de ajustes del juego |
| F11 o Alt + Intro | Ventana o pantalla completa |
| F12 | Captura de pantalla, en `user/capturas` |
| START + SELECT, en Arcade History | Volver a Tekken 5 |

Los mandos se reconocen al conectarlos, con vibración y para dos jugadores.

## Limitaciones conocidas

- Probado en un PC de sobremesa con Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER); las versiones anteriores, también en una ROG Ally X. Sin certificar en Windows 10, en un Windows recién instalado, en gráficas Intel ni en otras tarjetas AMD.
- Juego online: lee el apartado de arriba. Sin probar entre PC distintos ni por Internet real.
- **StarBlade** no está disponible. Si lo eliges, el juego lo avisa y Tekken 5 vuelve a empezar.
- Los trucos solo actúan en Tekken 5, no en Devil Within ni en los juegos recreativos. Mientras se usan, no se guarda nada en la tarjeta de memoria.
- No hay modo progresivo a 50 Hz: el juego original no lo tiene.
- Cambiar el formato de imagen requiere reiniciar el juego.
- Solo para Windows.

## Compilar desde el código

El repositorio no contiene código del juego. Los programas publicados los compila el responsable del proyecto a partir de sus propios discos. La guía de desarrollo está en [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md), e IronNet, la biblioteca del online, tiene [la suya](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (en inglés).

## Licencias, créditos y aviso legal

El código propio del proyecto se publica con la licencia Apache 2.0 ([LICENSE](LICENSE)). Se apoya en ps2-web-recomp (MIT), IronGS Core (Apache-2.0 y MIT) y SDL3 (Zlib), e incluye el compilador de shaders de DirectX y las bibliotecas de Visual C++ de Microsoft. [NOTICE](NOTICE) enumera todos los componentes, y sus licencias están en la carpeta `licenses` de la versión.

Los programas del juego traducidos (`tekken5.exe` y `tekken5us.exe`) derivan de los ejecutables originales. No los cubre la licencia de este proyecto ni ninguna licencia libre.

El launcher muestra el logotipo de Tekken 5 para indicar de qué juego se trata. El logotipo pertenece a Bandai Namco Entertainment, que no ha autorizado ni respaldado su uso aquí, y ninguna licencia de este proyecto lo cubre.

Tekken es una marca y una obra protegida de Bandai Namco Entertainment. PlayStation es una marca de Sony Interactive Entertainment. Este proyecto no está afiliado a ninguna de las dos ni cuenta con su respaldo. Necesitas tu propia copia del juego, obtenida legalmente.
