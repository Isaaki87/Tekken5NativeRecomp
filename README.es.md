<p align="center"><img src="docs/assets/readme/native-recomp-header.svg" alt="Tekken 5 Native Recomp: un programa de consola pasa por el motor y sale convertido en una aplicación nativa moderna" width="100%"></p>

<div align="center">

### Recompilado. Optimizado. Preservado.

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

<img src="docs/assets/readme/badge-version.svg" alt="Windows x64, versión previa 1.0.1" height="26"> <img src="docs/assets/readme/badge-platform.svg" alt="Linux x64, Preview 1 (experimental)" height="26"> <img src="docs/assets/readme/badge-android.svg" alt="Android ARM64, Preview 1 (experimental)" height="26"> <img src="docs/assets/readme/badge-pal.svg" alt="PAL, SCES-53202" height="26"> <img src="docs/assets/readme/badge-ntsc.svg" alt="NTSC-U, SLUS-21059" height="26"> <img src="docs/assets/readme/badge-license.svg" alt="Licencia Apache 2.0" height="26">

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1"><img src="docs/assets/readme/download.svg" alt="Descargar la versión 1.0.1 (previa) para Windows x64" width="420"></a>

**[Descargar la versión 1.0.1](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)** · [Cómo se instala](#instalación-y-configuración) · [Notas de la versión](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)

**La versión 1.0.1 para Windows x64 es una versión previa**: funciona en nuestras pruebas, pero aún no se ha probado en un Windows recién instalado ni entre dos PC separados. La última marcada como estable es la [0.2.0](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v0.2.0), sin online ni NTSC-U. Las versiones experimentales de [Linux](#linux-preview-1-experimental) y [Android](#android-arm64-preview-1-experimental) no tienen descarga en este momento.

</div>

Tekken 5 Native Recomp convierte el programa de Tekken 5 para PlayStation 2 en una aplicación nativa de Windows. **Dos ediciones, trucos integrados, juego online y un launcher para todo**, sobre un motor hecho para este trabajo.

No es un emulador ni un remake: tu PC traduce el propio programa del juego, una sola vez y antes de jugar, a código que tu procesador ejecuta directamente.

> [!IMPORTANT]
> **Necesitas tu propia copia del juego.** El paquete trae el launcher, el motor y las herramientas para preparar el juego. No trae ningún programa del juego, ni imagen de disco, modelos, texturas, sonidos, vídeos, escenarios o BIOS: todo eso sale de tu propia imagen de disco.

*Un proyecto independiente hecho por aficionados. No está afiliado a Bandai Namco Entertainment ni a Sony Interactive Entertainment, ni cuenta con su respaldo o su soporte.*

## Contenido

- **Qué ofrece:** [Dual Edition](#dual-edition-dos-versiones-una-experiencia) · [IronCheats](#ironcheats-juega-a-tu-manera) · [IronNet](#ironnet-una-nueva-dimensión-multijugador) · [Cómo jugar online](#cómo-jugar-online) · [Integrated Launcher](#integrated-launcher-todo-desde-un-mismo-lugar) · [Contenido original](#contenido-original-preservado) · [Novedades](#novedades-de-la-101)
- **Instalar y jugar:** [Plataformas y requisitos](#plataformas-y-requisitos) · [Linux Preview](#linux-preview-1-experimental) · [Android Preview](#android-arm64-preview-1-experimental) · [Instalación](#instalación-y-configuración) · [Actualización](#actualización-desde-versiones-anteriores) · [Imagen y controles](#ajustes-de-imagen-y-controles) · [Solución de problemas](#solución-de-problemas-frecuentes) · [Limitaciones conocidas](#limitaciones-conocidas)
- **Cómo está hecho:** [Ingeniería](#la-ingeniería-por-dentro) · [Rendimiento](#rendimiento-y-compatibilidad) · [Compilar](#compilar-desde-el-código) · [Licencias y aviso legal](#licencias-créditos-y-aviso-legal)

## Dual Edition: dos versiones, una experiencia

<p align="center"><img src="docs/assets/readme/dual-edition.svg" alt="Dos discos, PAL y NTSC-U, siguen cada uno su ruta y se encuentran en una misma plataforma Native Recomp" width="100%"></p>

La edición europea y la americana del juego, **las dos en una sola descarga**. No hay nada más que elegir ni que bajar: dale tu disco al launcher y él sabe cuál es.

| | PAL (Europa) | NTSC-U (América) |
|---|---|---|
| Disco | SCES-53202 | SLUS-21059 |
| Programa nativo | Lo crea tu PC | Lo crea tu PC |
| Modos de vídeo | Progresivo 60 Hz, PAL 60 Hz, PAL 50 Hz | Progresivo 60 Hz, NTSC 60 Hz |
| Tus partidas y ajustes | `user` | `user/ntsc-u` |

- **Un programa nativo para cada edición**, no uno retocado para parecerse al otro.
- **Ajustes y tarjetas de memoria independientes.** Puedes usar las dos ediciones en la misma instalación, y ninguna toca las partidas de la otra.
- **Imagen progresiva de serie** en las dos. Los modos originales siguen en la configuración.

Las [imágenes de disco exactas](#plataformas-y-requisitos) están más abajo. Otras regiones y versiones se rechazan, y el launcher explica por qué.

## IronCheats: juega a tu manera

<p align="center"><img src="docs/assets/readme/ironcheats.svg" alt="Un panel de control unido a un escudo que protege una tarjeta de memoria" width="100%"></p>

Trucos hechos para este juego y dentro del producto, sin herramientas ajenas. Están en el launcher y en el menú que abre F1 mientras juegas.

- **Vida infinita**, para el jugador 1, el jugador 2 o los dos.
- **Multiplicador de daño** para cada jugador, desde una décima parte hasta diez veces.
- **KO de un golpe** para cada jugador.
- **Tiempo infinito**: el reloj del asalto se para y la velocidad del juego no cambia.
- **Todos los personajes**, Devil Jin incluido, mientras el truco esté activo. Desde el menú F1 también puedes dejar el dinero y los personajes ocultos en tu partida para siempre, pero no a Devil Jin: ese hay que conseguirlo en el juego.

**Tus partidas están protegidas.** Desde que actúa un truco, lo que el juego guarde en esa sesión no llega a tu tarjeta de memoria, y la pantalla te lo indica. Cierra el juego y tu tarjeta sigue como estaba. Si quieres conservar dinero o personajes, elige el cambio permanente: solo se permite en una sesión sin trucos de combate, y antes hace una copia comprobada de tu tarjeta. Puedes volver a cualquier copia.

Todo está apagado hasta que tú lo enciendas. Los trucos actúan solo en Tekken 5, no en Arcade History ni en Devil Within, y nunca online.

## IronNet: una nueva dimensión multijugador

<p align="center"><img src="docs/assets/readme/ironnet.svg" alt="Dos ordenadores intercambian los botones de los jugadores y llevan la misma hora" width="100%"></p>

Pelea contra otra persona, cada uno en su PC. **No hace falta crear ninguna cuenta.**

### Cómo jugar online

**Antes de empezar, los dos necesitáis:**

- La versión de Windows **1.0.1, los dos**. Dos versiones distintas no pueden jugar juntas, y las versiones preliminares de Linux y Android no tienen online.
- La **misma edición** del juego: los dos PAL o los dos NTSC-U.
- El juego funcionando ya por vuestra cuenta: si puedes pulsar Jugar y pelear, estás listo.

**En la misma casa o en la misma red**

1. Abrid los dos el launcher y entrad en **Online**.
2. La primera vez os explica qué verá el otro jugador. Elegid **Solo buscar**. Si Windows pide permiso, aceptadlo solo para redes privadas.
3. Pulsad los dos **Partida rápida**. El combate empieza solo.

**Cada uno en su casa**

1. Hace falta un *servicio de encuentro*: el sitio de Internet donde los dos PC se encuentran. Hoy el proyecto no tiene uno público; una comunidad de jugadores puede darte su línea de texto.
2. Abrid los dos **Online**, **Más opciones**, **Servicio de encuentro**, y pegad la misma línea.
3. Pulsa **Partida rápida** para jugar contra cualquiera, o sigue los pasos de abajo para jugar contra un amigo.

**Para invitar a un amigo**

1. Pulsa **Crear una sala**.
2. Pulsa **Copiar** en **Enlace de invitación** y envíaselo a tu amigo en un mensaje privado.
3. Tu amigo entra en **Online**, **Entrar con una invitación**, y lo pega. Si el combate no empieza solo, pulsa **Empezar el combate**.

**Durante la partida**

- Elige luchador como siempre. Online están todos abiertos, aunque no los hayas desbloqueado.
- Nadie puede poner pausa en mitad de un combate. Para la revancha, seguid en Duelo sin más.
- Para salir, pulsa Esc dos veces, o mantén pulsados Select y Start en el mando.
- Tu partida guardada no se toca y los trucos están apagados.

> [!WARNING]
> **El online todavía está en pruebas.** Solo lo hemos probado con dos copias del juego en un mismo PC, no entre dos casas. Puede fallar o no conectar.
>
> **Juega con gente de confianza.** Los dos PC suelen conectarse directamente, así que tu rival puede ver tu dirección IP. Con un servicio de encuentro puedes evitarlo en Online, Más opciones, **Ocultar mi dirección IP**.

¿Quieres alojar un servicio de encuentro para tu comunidad? [Aquí se explica](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md).

### Qué modo elegir

**Si tienes dudas, no cambies nada:** el launcher ya usa el recomendado. Los demás están en Online, Más opciones, y los dos tenéis que elegir el mismo.

<p align="center"><img src="docs/assets/readme/ironnet-sync.svg" alt="Delay (Retardo) espera cada botón; Rollback vuelve atrás y repite dos fotogramas cuando uno llega tarde; Adaptive (Adaptativo) cambia de método solo entre dos combates" width="100%"></p>

- **Retardo, o Delay (recomendado).** La imagen más estable. Se adapta solo a vuestra conexión.
- **Rollback (experimental).** Los botones responden antes, pero la imagen puede dar tirones.
- **Adaptativo, o Adaptive (experimental).** Empieza con Retardo y puede pasar a Rollback entre dos combates, nunca durante uno.

## Integrated Launcher: todo desde un mismo lugar

<p align="center"><img src="docs/assets/readme/integrated-launcher.svg" alt="Un botón central de jugar unido al disco, la imagen, el benchmark, la protección, la red, la tarjeta de memoria, las actualizaciones y los ajustes" width="100%"></p>

No hace falta saber nada técnico para jugar. El launcher y el juego son un solo programa y una sola ventana; habla **cinco idiomas** y se maneja con **mando, teclado o ratón**.

- **Tu disco**: lo eliges una vez; el launcher reconoce la edición y prepara el juego a partir de él.
- **Tu imagen**: modo de vídeo, formato, escalado, y resolución interna y de salida, cada una por su lado.
- **IronAdvisor**: la página *Benchmark* mide tu PC y te recomienda ajustes.
- **IronCheats e IronNet**: cada uno tiene su página.
- **Tus partidas**: se quedan en tu carpeta `user`, y cada truco permanente hace antes una copia de la tarjeta de memoria.
- **Actualizaciones**: el launcher te pregunta antes de instalarlas, y *Restaurar la versión* te devuelve a la que tenías.
- **Si algo va mal**: si una versión nueva no arranca, la anterior vuelve sola.

Las **opciones automáticas** son las adecuadas para casi todo el mundo: puedes jugar sin tocar ningún ajuste.

## Contenido original, preservado

<p align="center"><img src="docs/assets/readme/original-content.svg" alt="Cinco cápsulas de cristal conservan los juegos del disco: 1, 2, 3, 5 y DW" width="100%"></p>

Todo sale del mismo disco y funciona de forma nativa: **Tekken 5**, **Devil Within** y **Arcade History**, con las versiones recreativas de **Tekken 1, Tekken 2 y Tekken 3**.

El objetivo es conservar la experiencia original, no sustituirla por nuestra propia versión de las reglas. Los luchadores, los tiempos, las decisiones de la máquina y la música son obra del programa original.

Estos modos se han abierto y jugado en nuestras pruebas, pero no se han completado todos los recorridos de principio a fin en cada edición. **StarBlade** no está disponible: si lo eliges, el juego lo avisa y Tekken 5 vuelve a empezar.

## Novedades de la 1.0.1

- **Tu PC crea el juego** a partir de tu propio disco. La descarga ya no trae ningún programa del juego, y no hay que instalar nada más.
- **Una sola ventana**: el launcher y el juego son ahora un solo programa.
- **Launcher nuevo**, hecho para usarse también con mando.
- **Truco nuevo: todos los personajes**, Devil Jin incluido.
- **Las actualizaciones preguntan antes**, y no se instala nada sin tu permiso.
- **La versión anterior vuelve sola** si la nueva no arranca.
- **Todavía no está**: la página de copias de la tarjeta de memoria, el informe de diagnóstico y RecompLauncher.

Las notas de esta versión están en su [página de descarga](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1).

## Plataformas y requisitos

**Windows x64** es la plataforma principal. Hay además una primera [Linux Preview](#linux-preview-1-experimental) y una primera [Android Preview](#android-arm64-preview-1-experimental), las dos experimentales y sin descarga en este momento.

| | |
|---|---|
| Sistema | Windows 10 (versión 1903 o posterior) o Windows 11, de 64 bits |
| Procesador | De 64 bits con SSE2; se recomiendan 4 núcleos o más. Usa SSE4.1 y AVX2 si los hay |
| Tarjeta gráfica | Vulkan 1.2, DirectX 12 o DirectX 11 (nivel 11_0), con el controlador al día |
| Memoria | 8 GB recomendados; el juego usó entre 440 y 830 MB en nuestras pruebas |
| Disco | Unos 380 MB para el programa y 700 MB libres para preparar cada edición, más tu imagen de disco (de 4,1 a 4,5 GB) |
| Internet | Solo para descargar el juego, actualizarlo y jugar por Internet |

No hay que instalar nada más ni hacen falta permisos de administrador. Estos requisitos salen de lo que usa el programa: no se ha medido la velocidad en equipos modestos.

Tu imagen de disco tiene que estar completa y sin modificar. Este es el SHA-256 de cada edición:

| Edición | SHA-256 de la imagen |
|---|---|
| PAL, SCES-53202 | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` |
| NTSC-U, SLUS-21059 | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |

### Linux Preview 1 (experimental)

> [!WARNING]
> **Versión preliminar experimental, sin certificar.** Se compiló en Windows (WSL2) y **aún no se ha ejecutado en un PC con Linux ni en una Steam Deck**. No sustituye a la versión de Windows, que es la descarga principal.

**Esta versión preliminar no tiene descarga en este momento.** Se distribuye como `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.AppImage` (recomendado) o `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz`, cada uno con su `.sha256`. Son programas Linux nativos: sin Wine y sin Proton.

| | |
|---|---|
| Sistema | Linux x86-64 con glibc 2.38 o posterior: SteamOS 3.6+, Ubuntu 24.04+, Fedora 39+, Arch |
| Tarjeta gráfica | Vulkan 1.2 con su controlador (Mesa RADV o ANV, NVIDIA). En Linux no hay DirectX |
| Bibliotecas | X11 o Wayland, PipeWire, PulseAudio o ALSA. `libvulkan.so.1` y `libcrypto.so.3` (OpenSSL 3) son las del sistema; el AppImage lleva las dos solo como respaldo. FUSE es opcional: el AppImage también funciona extraído (`--appimage-extract`, o `APPIMAGE_EXTRACT_AND_RUN=1`) |

1. AppImage: hazlo ejecutable (`chmod +x`) y pon tu propia imagen del disco a su lado. tar.gz: extráelo, por ejemplo en `~/Games`, y copia tu propia imagen del disco en su carpeta `ISO`.
2. Ejecuta el AppImage, o `./tekken5.sh`. Reconoce la edición del disco y arranca a pantalla completa con la resolución de la pantalla (1280 x 800 en Steam Deck). Sin disco, se abre el menú del juego en la lista de archivos.
3. En Steam Deck: en el modo escritorio, Steam, *Añadir un juego que no es de Steam*, el AppImage (o `tekken5.sh`). No elijas Proton. El `STEAM_DECK.md` del paquete da los detalles.

**No incluido en esta versión preliminar:** el launcher gráfico (lo sustituye el menú del juego, con mando), la sala online, IronNet Rollback, las actualizaciones automáticas y el Benchmark. Está compilada sin PGO y su velocidad no se ha medido.

**Registros de diagnóstico y pruebas de la comunidad:** ejecuta el AppImage con `--diagnostics`, o `./tekken5.sh --diagnostics` en la carpeta del juego. Escribe `registros/launcher.log` en la carpeta de datos (`~/.local/share/Tekken5NativeRecomp` con el AppImage, `user` junto a `tekken5.sh`) e indica el registro del propio juego, `pal/registros/sistema.log` o `ntsc-u/registros/sistema.log`. Abre un [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) con tu distribución o versión de SteamOS, tu tarjeta gráfica, el formato que usaste, qué funcionó (arranque, imagen, sonido, mando, combates, guardar y cargar, salir) y esos dos archivos. Los informes desde una **Steam Deck** son los más necesarios.

### Android ARM64 Preview 1 (experimental)

> [!WARNING]
> **Versión preliminar experimental, sin certificar. Aún no se ha ejecutado en ningún dispositivo Android.** Se compiló en Windows (WSL2) y solo se ha comprobado de forma estática: arquitectura, alineación, manifiesto, firma e integridad del archivo. No sustituye a la versión de Windows, que es la descarga principal.

**Esta versión preliminar no tiene descarga en este momento.** Se distribuye como `Tekken5NativeRecomp-v1.0.0-Android-ARM64-preview.1.apk` y su `.sha256`. Es una sola app para las dos ediciones, PAL y NTSC-U, con el juego traducido a código ARM64 nativo: sin emulador de PS2, sin Wine y sin traducción x86.

| | |
|---|---|
| Sistema | Android 10 (API 29) o posterior, ARM de 64 bits (arm64-v8a) |
| Gráficos | **Vulkan 1.2** con semáforos de línea temporal y mezcla de doble fuente. Los dispositivos cuyo controlador solo ofrece Vulkan 1.1 (por ejemplo, algunos Adreno 6xx antiguos) aún no pueden arrancarlo; el launcher avisa si falta Vulkan 1.2 |
| Permisos | Solo vibración (controles táctiles). Sin Internet, sin permiso de almacenamiento, sin cuentas, sin anuncios y sin telemetría |

1. Copia el APK al dispositivo y ábrelo; permite *instalar aplicaciones desconocidas* para tu gestor de archivos cuando Android lo pida.
2. En el launcher, **Seleccionar disco** y elige la imagen de tu propio disco con el selector de archivos de Android. Puede estar en la memoria interna, en una **tarjeta microSD** o en un USB; se lee donde está y nunca se copia. La edición se reconoce sola, y cada edición guarda su propio disco, configuración y tarjeta de memoria.
3. **Jugar**. *Imagen, sonido, mandos y trucos* abre el menú del propio juego (imagen de IronGS, audio, asignación de botones, IronCheats).

- **Mandos:** USB, Bluetooth e integrados (Xbox, DualShock 4, DualSense, consolas Android) a través de SDL3, con reconexión y dos jugadores. Con mando no hace falta tocar la pantalla. Menú del juego: botón Menú/Guide, Atrás, L3 + R3, o Select + Start durante un segundo.
- **Controles táctiles (opcionales):** *Automático* (predeterminado: solo se ven mientras no hay mando), *Activados* o *Desactivados*. Cruceta o stick analógico, cuatro botones, L1/R1, L2/R2, Select, Start y Menú; se pueden cambiar y restaurar la transparencia, el tamaño y la posición. Se dibujan aparte de la imagen del juego y, ocultos, no cuestan nada.
- **No incluido en esta versión preliminar:** IronNet (necesita OpenSSL para Android; solo juego offline), una ruta para Vulkan 1.1, rutas NEON escritas a mano (se usa la ruta portable exacta; las variantes x86 SSE4.1 y AVX2 no existen en ARM) y PGO. Las instrucciones EFU de la VU usan la biblioteca matemática de Android, así que sus resultados pueden diferir de los de Windows en el último bit.

**Pruébalo y envía diagnósticos, por favor.** En el launcher, **Exportar diagnóstico** guarda un zip donde elijas (dispositivo, versiones de Android y Vulkan, ajustes, mandos vistos, los registros del juego y cualquier informe de fallo; nunca las tarjetas de memoria, el disco ni datos personales). Abre un [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) con el modelo de tu dispositivo, la versión de Android, la edición, qué funcionó (arranque, imagen, sonido, mando, táctiles, combates, guardar y cargar) y ese zip.

**Código fuente:** la rama [`android-preview.1`](https://github.com/Isaaki87/Tekken5NativeRecomp/tree/android-preview.1) (la v1.0.0 más los puertos de Linux y Android; cómo compilarla en [docs/ANDROID.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/android-preview.1/docs/ANDROID.md)). El APK está firmado con la clave propia del proyecto, que se guarda en privado; las próximas versiones para Android se firmarán con la misma clave y se instalarán encima de esta.

## Instalación y configuración

1. Descarga `Tekken5NativeRecomp-v1.0.1-Windows-x64.zip` desde [su página de GitHub](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1). Puedes comprobarlo con `SHA256SUMS.txt`.
2. Extrae el zip entero en una carpeta donde puedas escribir, por ejemplo `C:\Juegos\Tekken5NativeRecomp`. No uses `Archivos de programa`.
3. Abre `Tekken5NativeRecomp.exe`.
4. Pulsa **Elegir disco**, busca tu imagen de disco y después pulsa **Preparar el juego**. Tu PC traduce y compila el juego; en nuestro PC de pruebas tardó de 3 a 6 minutos. Se hace una sola vez por edición.
5. Pulsa **Jugar**. Si quieres, **Benchmark** mide tu PC y te recomienda ajustes.

La tarjeta de memoria, los ajustes, las capturas y los registros están en la carpeta `user`, junto al launcher. No se escribe nada fuera de la carpeta del juego, salvo los enlaces de invitación si los activas.

Windows puede mostrar un aviso porque el programa no está firmado con un certificado comercial. Descárgalo solo desde esta página y compara su SHA-256.

[RecompLauncher](https://recomplauncher.com) todavía no puede instalar ni abrir esta versión.

## Actualización desde versiones anteriores

<p align="center"><img src="docs/assets/readme/updates.svg" alt="Un paquete de actualización, una tarjeta de memoria tras un escudo y un camino de vuelta a la versión anterior" width="100%"></p>

- **Desde cualquier versión anterior:** tu launcher no te ofrecerá esta. Descarga el zip y **extráelo sobre la carpeta que ya tienes**. Tu carpeta `user`, con tus partidas y ajustes, se conserva. Lo hemos probado sobre la 1.0.0; si vienes de una más antigua, copia antes tu carpeta `user`.
- **A partir de ahí,** abre `Tekken5NativeRecomp.exe`. El antiguo `Tekken5Launcher.exe` se queda en la carpeta, pero ya no arranca el juego.
- **Próximas versiones previas:** para que te las ofrezca, elige *También las de prueba* en Actualizaciones, *Versiones que recibir*.

**Todas las actualizaciones van firmadas.** El launcher comprueba la firma y cada archivo antes de usarlo, y nada cambia hasta el final: si algo falla, tu versión se queda como estaba.

Si una versión nueva lo necesita, el launcher vuelve a preparar el juego a partir de tu disco. Para mayor tranquilidad, copia tu carpeta `user` antes de actualizar.

## Ajustes de imagen y controles

- **Resolución interna**: el detalle con el que se dibuja el juego, desde x1 (la de PlayStation 2) hasta x8. Es lo que más trabajo da a la tarjeta gráfica.
- **Resolución de salida**: el tamaño de la pantalla o de la ventana. Es independiente de la interna.
- **Escalado a la pantalla**: Bilineal es el más ligero; FSR 1 y Lanczos dan bordes más definidos.
- **Formato de imagen**: 4:3, como el original; 16:9, con la vista ancha del propio juego; o llenar la pantalla.
- **Modo de vídeo**: se recomienda el progresivo a 60 Hz. El modo PAL a 50 Hz va a la velocidad original de ese modo, como en la consola.

Si el juego va lento, baja primero la resolución interna y después usa Bilineal. Burning Temple y Moonlit Wilderness son los escenarios más pesados. La tecnología gráfica y la sincronización de imagen están en Configuración, **Imagen y pantalla**, y el retardo del sonido, en Sonido y mando; la elección automática es la adecuada para casi todo el mundo.

| Tecla o botón | Acción |
|---|---|
| W A S D, U I O, J K L, Intro | Direcciones, botones y START. Todo se puede cambiar |
| F1, o L3 + R3 en el mando | Menú de ajustes del juego |
| F11 o Alt + Intro | Ventana o pantalla completa |
| F12 | Captura de pantalla, en `user/capturas` |
| START + SELECT, en Arcade History | Volver a Tekken 5 |

Los mandos se reconocen al conectarlos, con vibración y para dos jugadores.

## Solución de problemas frecuentes

- **El launcher no acepta tu disco.** La imagen es de otra región o está incompleta. Vuelve a hacerla desde tu propio disco y compara su SHA-256 con la tabla de arriba.
- **El juego no se abre.** Actualiza el controlador de la tarjeta gráfica. Si sigue igual, elige DirectX 11 en Configuración, Imagen y pantalla, Tecnología gráfica.
- **«Otro programa ocupa la memoria que necesita el juego».** Cierra superposiciones en pantalla, grabadores y herramientas parecidas, y prueba otra vez.
- **«Un fichero está dañado o ha cambiado».** Vuelve a extraer el zip de esta versión sobre su carpeta. Puede que un antivirus haya quitado un fichero.
- **El juego va lento o a tirones.** Baja la resolución interna, usa Bilineal, cierra otros programas y repite el Benchmark.
- **El sonido se corta.** Sube un poco el retardo del sonido en Configuración, Sonido y mando.
- **La imagen no cambia a 16:9.** Reinicia el juego y mira PANORÁMICO en los AJUSTES DE PANTALLA del propio juego.
- **No aparece nadie en el online.** Comprobad que los dos tenéis la misma versión, la misma edición y la página Online abierta. Si estáis en casas distintas, los dos necesitáis el mismo servicio de encuentro. Permite el juego en el cortafuegos de Windows, solo para redes privadas.
- **La tarjeta de memoria.** El juego guarda su propia copia de seguridad. Mientras juegas, en F1, IronCheats, *Restaurar una copia* vuelves a una copia hecha antes de un truco permanente.

Para avisar de un problema, abre una [incidencia](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) y cuenta qué estabas haciendo, con qué edición y con qué tarjeta gráfica. Los registros están en `user/registros`; léelos antes de compartirlos, porque pueden mostrar los nombres de tus carpetas.

## Limitaciones conocidas

- Probado en un PC de sobremesa con Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER); las versiones anteriores, también en una ROG Ally X. Sin certificar en Windows 10, en un Windows recién instalado, en gráficas Intel ni en otras tarjetas AMD.
- Juego online: sin probar entre PC separados ni por Internet real, y no hay servidor público. Rollback y Adaptativo son experimentales.
- El cambio permanente que abre los personajes ocultos no abre a Devil Jin; el truco *Todos los personajes* sí, mientras está activo.
- Arcade History y Devil Within: no se han completado todos los recorridos en cada edición. StarBlade no está disponible.
- No hay modo progresivo a 50 Hz: el juego original no lo tiene.
- Cambiar el formato de imagen requiere reiniciar el juego.
- La versión 1.0.1 es solo para Windows, y es una versión previa. Linux Preview 1 aún no se ha ejecutado en equipos reales. Android ARM64 Preview 1 aún no se ha ejecutado en ningún dispositivo Android.

## La ingeniería por dentro

A partir de aquí, esta página es para quien quiera saber cómo funciona.

### Native Recomp Engine

<p align="center"><img src="docs/assets/readme/native-recomp-engine.svg" alt="Diagrama: EE, VU0 y VU1 van por código recompilado; los servicios del sistema, por HLE; el intérprete es el respaldo; todo se une en un mismo motor" width="100%"></p>

Varias formas de hacer funcionar la misma consola, que cooperan dentro de un solo motor:

- **La recompilación exacta** es la principal. El programa del procesador central, el Emotion Engine (EE), se traduce de antemano, junto con los programas conocidos de sus dos unidades vectoriales: los cuatro de VU0 y casi todos los de VU1.
- **El HLE selectivo** (emulación de alto nivel: hacer lo que hace una función en lugar de ejecutarla) se reserva para los servicios de sistema de la consola. Solo se usa donde el comportamiento se entiende y está comprobado. **En la 1.0.1 no se sustituye así nada de la lógica del propio juego.**
- **El intérprete de respaldo** ejecuta lo que no tiene versión nativa: el procesador de entrada y salida de la consola y cualquier programa vectorial que no esté en el inventario. Dos muy poco frecuentes de VU1 en PAL están en ese caso. El resultado es el mismo, con más coste.

Cada cambio del motor se compara con la versión exacta: imagen, sonido y estado de la consola, fotograma a fotograma en las escenas probadas.

### IronGS

<p align="center"><img src="docs/assets/readme/irongs.svg" alt="Un núcleo gráfico con tres ramas: DirectX 11, DirectX 12 y Vulkan" width="100%"></p>

IronGS reproduce el Graphics Synthesizer, el chip gráfico de PlayStation 2. Es **un único núcleo compartido con tres salidas**, no tres motores distintos: DirectX 11, DirectX 12 y Vulkan dieron la misma imagen en nuestras comparaciones.

- Resolución interna de x1 a x8, con pasos fraccionarios (x1,25, x1,5 y x1,75), y resolución de salida aparte.
- Salida progresiva, sin los dientes de sierra del vídeo entrelazado.
- Transferencias a la tarjeta gráfica ordenadas para no tener que esperarla, y memoria de texturas con límite.
- La elección automática toma la primera tecnología que admite tu gráfica.

### Escalado de imagen

<p align="center"><img src="docs/assets/readme/image-scaling.svg" alt="El mismo emblema dibujado con pocos píxeles, con más píxeles y con bordes limpios" width="100%"></p>

| | Qué hace |
|---|---|
| Resolución interna | El tamaño al que se dibuja de verdad el juego. Más resolución es más detalle real, y más trabajo |
| Pasos enteros, de x1 a x8 | Cada píxel original se convierte en un número entero de ellos |
| Pasos fraccionarios, de x1,25 a x1,75 | Pasos intermedios, para gráficas que no aguantan x2 |
| Resolución de salida | El tamaño de tu ventana o de tu pantalla |
| Filtro de escalado | Pasa de una a otra: Bilineal, FSR 1 (reconstruye los bordes) o Lanczos |
| Nitidez y FXAA | Opcionales: una realza el detalle, con FSR 1 o Lanczos; el otro suaviza los bordes dentados |

**IronScaler**, nuestro propio filtro de reconstrucción, es un experimento de laboratorio. No alcanzó sus objetivos de calidad y **no forma parte de la 1.0.1**.

### Multi-SIMD

<p align="center"><img src="docs/assets/readme/multi-simd.svg" alt="Un procesador con tres formas de ejecutar: SSE2, SSE4.1 y AVX2, que trabaja con el doble de datos a la vez" width="100%"></p>

Las instrucciones vectoriales hacen varias cuentas a la vez. El motor está compilado para **SSE2, SSE4.1 y AVX2** y al arrancar toma la mejor que admitan tu procesador y Windows; el juego se compila en tu PC solo para esa. Los procesadores antiguos pueden ejecutarlo y los modernos aprovechan lo que tienen. Las tres dan el mismo resultado; la velocidad en procesadores antiguos no se ha medido.

### PGO: optimización guiada por perfiles

<p align="center"><img src="docs/assets/readme/pgo.svg" alt="De todos los caminos del programa, el más usado está iluminado y va directo" width="100%"></p>

Se juega con una compilación especial que cuenta qué caminos toma el programa. Después, el compilador usa ese perfil para juntar el código que se ejecuta junto, favorecer los caminos frecuentes y ahorrar saltos innecesarios. Lo que se calcula no cambia. La ganancia está en las [mediciones](#rendimiento-y-compatibilidad), y el método, en [docs/PGO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/PGO.md).

### IronAdvisor

<p align="center"><img src="docs/assets/readme/ironadvisor.svg" alt="Un indicador mide el PC y señala una de tres opciones" width="100%"></p>

Está detrás de la página **Benchmark**. Juega los mismos segundos de un combate con cada tecnología gráfica, mide tu PC y recomienda tecnología, resolución y escalado. Tarda de 30 a 90 segundos y no cambia nada sin tu permiso. Es un buen punto de partida, no una promesa: un escenario más pesado puede pedir más de lo medido.

### Audio y sincronización

<p align="center"><img src="docs/assets/readme/audio-sync.svg" alt="Dos relojes que coinciden, con una onda de sonido estable entre ellos" width="100%"></p>

La consola y tu PC tienen relojes distintos. El motor mantiene el juego a la frecuencia original de cada modo y hace que el sonido lo siga: la velocidad de reproducción se ajusta un medio por ciento como mucho, y la del juego, nunca. La imagen puede esperar a la pantalla o no, como prefieras, y una cola corta absorbe las pausas de la tarjeta gráfica. Eso reduce el riesgo de cortes y de movimiento irregular; ningún sistema puede descartarlos en todos los PC.

## Rendimiento y compatibilidad

<p align="center"><img src="docs/assets/readme/performance.svg" alt="Trabajo del hilo principal por fotograma: 5,30, 5,53 y 3,86 milisegundos, de los 16,67 disponibles a 60 Hz" width="100%"></p>

El código nativo, un renderizador más ligero y la memoria acotada dejan margen de sobra en nuestro PC de pruebas. La gráfica muestra el trabajo del hilo principal en un fotograma típico (mediana), en milisegundos, frente al tiempo que hay a 60 Hz. Menos es mejor.

| Versión 1.0.0, a velocidad normal y con sonido | Gráficos y procesador | Trabajo por fotograma | Fotogramas tarde |
|---|---|---|---|
| PAL, Supervivencia | DirectX 12, AVX2 | 5,30 ms | 0 de 600 |
| PAL, Contrarreloj | DirectX 11, SSE2 | 5,53 ms | 0 de 600 |
| NTSC-U, Tekken 1 | Vulkan, AVX2 | 3,86 ms | 0 de 549 |

Lo que ganó el PGO por sí solo cuando se añadió (versión 1.0.0-dev.2, Vulkan elegido automáticamente, AVX2, a 60 Hz):

| Escena | Sin PGO | Con PGO |
|---|---|---|
| PAL, Supervivencia | 6,45 ms | 5,62 ms |
| NTSC-U, un combate | 6,31 ms | 5,41 ms |

**Condiciones:** Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER, Windows 11, resolución interna x1, progresivo a 60 Hz, en ventana, en escenas de unos diez segundos. Los hilos que preparan y dibujan la imagen trabajan aparte y no están en estas cifras.

Estos números describen solo ese PC. No dicen cómo funciona el juego en consolas portátiles, PC antiguos u otras gráficas, y no afirmamos que funcione en todos ellos. Si el tuyo tiene menos potencia, lo primero que conviene bajar es la resolución interna, y **Benchmark** lo hace por ti.

## Compilar desde el código

El repositorio no contiene código del juego. El código publicado aquí es el de la 1.0.0; el de la 1.0.1 aún no está publicado. La guía de desarrollo está en [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md), e IronNet, la biblioteca del online, tiene [la suya](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (en inglés).

## Licencias, créditos y aviso legal

El código propio del proyecto está bajo la licencia Apache 2.0 ([LICENSE](LICENSE)). Se apoya en ps2-web-recomp (MIT), IronGS Core (Apache-2.0 y MIT) y SDL3 (Zlib), e incluye el DirectX Shader Compiler y el runtime de Visual C++ de Microsoft, y el compilador de LLVM para preparar el juego. El `NOTICE` de la descarga enumera todos los componentes, y sus licencias están en la carpeta `licenses` de la versión. Las ilustraciones de esta página se dibujaron para el proyecto y no tienen nada del juego.

El programa traducido que crea tu PC deriva del programa original del juego. No lo cubre la licencia de este proyecto ni ninguna licencia libre: guárdalo para ti.

El launcher muestra el logotipo de Tekken 5 para indicar de qué juego se trata. El logotipo pertenece a Bandai Namco Entertainment, que no ha autorizado ni respaldado su uso aquí, y ninguna licencia de este proyecto lo cubre.

Tekken es una marca y una obra protegida de Bandai Namco Entertainment. PlayStation es una marca de Sony Interactive Entertainment. Este proyecto no está afiliado a ninguna de las dos ni cuenta con su respaldo. Necesitas tu propia copia del juego, obtenida legalmente.
