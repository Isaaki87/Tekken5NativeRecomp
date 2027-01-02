<p align="center"><img src="docs/assets/readme/native-recomp-header.svg" alt="Tekken 5 Native Recomp: un programa de consola pasa por el motor y sale convertido en una aplicación nativa moderna" width="100%"></p>

<div align="center">

### Recompilado. Optimizado. Preservado.

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

<img src="docs/assets/readme/badge-version.svg" alt="Windows x64, versión previa 1.0.1" height="26"> <img src="docs/assets/readme/badge-platform.svg" alt="Linux x64, Preview 1 (experimental)" height="26"> <img src="docs/assets/readme/badge-android.svg" alt="Android ARM64, Beta 1 (experimental)" height="26"> <img src="docs/assets/readme/badge-pal.svg" alt="PAL, SCES-53202" height="26"> <img src="docs/assets/readme/badge-ntsc.svg" alt="NTSC-U, SLUS-21059" height="26"> <img src="docs/assets/readme/badge-license.svg" alt="Licencia Apache 2.0" height="26">

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1"><img src="docs/assets/readme/download.svg" alt="Descargar la versión 1.0.1 (previa) para Windows x64" width="420"></a>

**[Descargar la versión 1.0.1](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)** · [Cómo se instala](#instalación-y-configuración) · [Notas de la versión](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)

**La versión 1.0.1 para Windows x64 es una versión previa**: funciona en nuestras pruebas, pero aún no se ha probado en un Windows recién instalado ni entre dos PC separados. La última marcada como estable es la [0.2.0](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v0.2.0), sin online ni NTSC-U. La versión experimental de [Linux](#linux-preview-1-experimental) no tiene descarga en este momento; [Android ARM64 Beta 1](#android-arm64-beta-1-experimental) es una beta experimental.

</div>

Tekken 5 Native Recomp convierte el programa de Tekken 5 para PlayStation 2 en una aplicación nativa de Windows. **Dos ediciones, trucos integrados, juego online y un launcher para todo**, sobre un motor hecho para este trabajo.

No es un emulador ni un remake: tu PC traduce el propio programa del juego, una sola vez y antes de jugar, a código que tu procesador ejecuta directamente.

> [!IMPORTANT]
> **Necesitas tu propia copia del juego.** El paquete trae el launcher, el motor y las herramientas para preparar el juego. No trae ningún programa del juego, ni imagen de disco, modelos, texturas, sonidos, vídeos, escenarios o BIOS: todo eso sale de tu propia imagen de disco.

*Un proyecto independiente hecho por aficionados. No está afiliado a Bandai Namco Entertainment ni a Sony Interactive Entertainment, ni cuenta con su respaldo o su soporte.*

## Contenido

- **Qué ofrece:** [Qué es una recomp](#qué-es-una-recomp) · [Capturas](#capturas) · [Dual Edition](#dual-edition-dos-versiones-una-experiencia) · [IronCheats](#ironcheats-juega-a-tu-manera) · [IronNet](#ironnet-una-nueva-dimensión-multijugador) · [Cómo jugar online](#cómo-jugar-online) · [Integrated Launcher](#integrated-launcher-todo-desde-un-mismo-lugar) · [Contenido original](#contenido-original-preservado) · [Novedades](#novedades-de-la-101)
- **Instalar y jugar:** [Plataformas y requisitos](#plataformas-y-requisitos) · [Linux Preview](#linux-preview-1-experimental) · [Android Beta](#android-arm64-beta-1-experimental) · [Instalación](#instalación-y-configuración) · [Actualización](#actualización-desde-versiones-anteriores) · [Imagen y controles](#ajustes-de-imagen-y-controles) · [Solución de problemas](#solución-de-problemas-frecuentes) · [Limitaciones conocidas](#limitaciones-conocidas)
- **Más:** [Compilar](#compilar-desde-el-código) · [Licencias y aviso legal](#licencias-créditos-y-aviso-legal)

## Qué es una recomp

Una recomp (de «recompilación») toma el programa original de un juego de consola y lo convierte en un programa para tu PC.

- **Es el juego original**: los mismos luchadores, los mismos tiempos y los mismos modos. No se ha rehecho nada.
- **Se traduce una sola vez**, antes de jugar. A partir de ahí se abre y se juega como cualquier otro juego de Windows.
- **Añade lo que puede dar un PC**: más resolución, pantalla panorámica, mandos actuales, trucos y juego online.
- **Sale de tu disco**: sin tu propia copia de Tekken 5 no hay juego.

## Capturas

<p align="center"><img src="docs/assets/readme/shot-fight.jpg" alt="Asuka da una patada a Nina junto a una cascada, en panorámico" width="100%"></p>

<p align="center"><img src="docs/assets/readme/shot-king.jpg" alt="King da una patada a Jin sobre el hielo, con pingüinos mirando" width="49%"> <img src="docs/assets/readme/shot-xiaoyu.jpg" alt="Xiaoyu, de rosa, lanza una patada a Steve ante un dragón de piedra" width="49%"></p>

*La versión 1.0.1 en nuestro PC de pruebas: resolución interna x4; la primera imagen, en 16:9.*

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

<p align="center"><img src="docs/assets/readme/shot-cheats.jpg" alt="La página Trucos del launcher" width="49%"> <img src="docs/assets/readme/shot-fighters.jpg" alt="La selección de personaje con todos los luchadores abiertos" width="49%"></p>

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

<p align="center"><img src="docs/assets/readme/shot-online.jpg" alt="La página Online del launcher, con partida rápida y salas" width="70%"></p>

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

<p align="center"><img src="docs/assets/readme/shot-launcher.jpg" alt="El menú principal del launcher, listo para jugar" width="70%"></p>

No hace falta saber nada técnico para jugar. El launcher y el juego son un solo programa y una sola ventana; habla **cinco idiomas** y se maneja con **mando, teclado o ratón**.

- **Tu disco**: lo eliges una vez; el launcher reconoce la edición y prepara el juego a partir de él.
- **Tu imagen**: modo de vídeo, formato, escalado, y resolución interna y de salida, cada una por su lado.
- **Benchmark**: mide tu PC y te recomienda ajustes.
- **IronCheats e IronNet**: cada uno tiene su página.
- **Tus partidas**: se quedan en tu carpeta `user`, y cada truco permanente hace antes una copia de la tarjeta de memoria.
- **Actualizaciones**: el launcher te pregunta antes de instalarlas, y *Restaurar la versión* te devuelve a la que tenías.
- **Si algo va mal**: si una versión nueva no arranca, la anterior vuelve sola.

Las **opciones automáticas** son las adecuadas para casi todo el mundo: puedes jugar sin tocar ningún ajuste.

## Contenido original, preservado

<p align="center"><img src="docs/assets/readme/original-content.svg" alt="Cinco cápsulas de cristal conservan los juegos del disco: 1, 2, 3, 5 y DW" width="100%"></p>

<p align="center"><img src="docs/assets/readme/shot-tekken1.jpg" alt="Tekken 1: Paul contra Kazuya" width="32%"> <img src="docs/assets/readme/shot-tekken2.jpg" alt="Tekken 2: Law contra Anna" width="32%"> <img src="docs/assets/readme/shot-tekken3.jpg" alt="Tekken 3: Paul contra Nina" width="32%"></p>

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

**Windows x64** es la plataforma principal. Hay además una primera [Linux Preview](#linux-preview-1-experimental), experimental y sin descarga en este momento, y la [Android ARM64 Beta 1](#android-arm64-beta-1-experimental), una beta experimental.

| | |
|---|---|
| Sistema | Windows 10 (versión 1903 o posterior) o Windows 11, de 64 bits |
| Procesador | De 64 bits; se recomiendan 4 núcleos o más |
| Tarjeta gráfica | Vulkan 1.2, DirectX 12 o DirectX 11, con el controlador al día |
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
> **Versión preliminar experimental, sin certificar.** **Aún no se ha ejecutado en un PC con Linux ni en una Steam Deck**. No sustituye a la versión de Windows, que es la descarga principal.

**Esta versión preliminar no tiene descarga en este momento.** Se distribuye como `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.AppImage` (recomendado) o `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz`, cada uno con su `.sha256`. Son programas Linux nativos: sin Wine y sin Proton.

| | |
|---|---|
| Sistema | Linux x86-64: SteamOS 3.6+, Ubuntu 24.04+, Fedora 39+, Arch |
| Tarjeta gráfica | Vulkan 1.2, con el controlador al día |

1. AppImage: hazlo ejecutable (`chmod +x`) y pon tu propia imagen del disco a su lado. tar.gz: extráelo, por ejemplo en `~/Games`, y copia tu propia imagen del disco en su carpeta `ISO`.
2. Ejecuta el AppImage, o `./tekken5.sh`. Reconoce la edición del disco y arranca a pantalla completa con la resolución de la pantalla (1280 x 800 en Steam Deck). Sin disco, se abre el menú del juego en la lista de archivos.
3. En Steam Deck: en el modo escritorio, Steam, *Añadir un juego que no es de Steam*, el AppImage (o `tekken5.sh`). No elijas Proton. El `STEAM_DECK.md` del paquete da los detalles.

**No incluido en esta versión preliminar:** el launcher gráfico (lo sustituye el menú del juego, con mando), la sala online, IronNet Rollback, las actualizaciones automáticas y el Benchmark. Su velocidad no se ha medido.

**Registros de diagnóstico y pruebas de la comunidad:** ejecuta el AppImage con `--diagnostics`, o `./tekken5.sh --diagnostics` en la carpeta del juego. Escribe `registros/launcher.log` en la carpeta de datos (`~/.local/share/Tekken5NativeRecomp` con el AppImage, `user` junto a `tekken5.sh`) e indica el registro del propio juego, `pal/registros/sistema.log` o `ntsc-u/registros/sistema.log`. Abre un [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) con tu distribución o versión de SteamOS, tu tarjeta gráfica, el formato que usaste, qué funcionó (arranque, imagen, sonido, mando, combates, guardar y cargar, salir) y esos dos archivos. Los informes desde una **Steam Deck** son los más necesarios.

### Android ARM64 Beta 1 (experimental)

> [!WARNING]
> **Beta experimental, no es una versión estable.** El rendimiento **todavía no está optimizado** y que funcione **depende de cada dispositivo**: se ha probado en un solo teléfono (Snapdragon 695) y **no hay ningún dispositivo certificado**. No sustituye a la versión de Windows, que es la descarga principal.

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1-android-beta.1"><img src="docs/assets/readme/download-android.svg" alt="Descargar Android ARM64 Beta 1 (v1.0.1), experimental" width="420"></a>

`Tekken5NativeRecomp-v1.0.1-Android-ARM64-beta.1.apk` y su `.sha256`. Una sola app para las dos ediciones, PAL y NTSC-U, con el juego como código ARM64 nativo: sin emulador de PS2, sin Wine y sin traducción x86.

**El APK no lleva código del juego.** La primera vez que juegas una edición, el teléfono **prepara el juego a partir de tu propio disco**: traduce el programa del disco, comprueba que la traducción es exactamente la esperada, la compila con el compilador que va dentro de la app y comprueba el SHA-256 del resultado antes de usarlo. No se descarga nada. Funciona con una notificación, así que puedes salir de la app mientras tanto; si Android lo corta, sigue donde estaba. Después arranca al momento.

| | |
|---|---|
| Sistema | Android 10 (API 29) o posterior, ARM de 64 bits (arm64-v8a) |
| Gráficos | **Vulkan 1.1**. El launcher avisa si tu dispositivo no lo tiene |
| Espacio | Unos **520 MB libres** mientras se prepara el juego; después quedan unos 360 MB |
| Permisos | Vibración (controles táctiles), servicio en primer plano, notificaciones y mantener la CPU despierta mientras se prepara el juego. Sin Internet, sin permiso de almacenamiento, sin cuentas, sin anuncios y sin telemetría |

1. Copia el APK al dispositivo y ábrelo; permite *instalar aplicaciones desconocidas* para tu gestor de archivos cuando Android lo pida. Se instala encima de las versiones preliminares de Android y **conserva las tarjetas de memoria y los ajustes**.
2. En el launcher, **Seleccionar disco** y elige la imagen de tu propio disco con el selector de archivos de Android (memoria interna, **tarjeta microSD** o memoria USB; se lee donde está, nunca se copia). La edición se reconoce sola, y cada edición guarda su disco, sus ajustes y su tarjeta de memoria.
3. **Jugar**. La primera vez, elige una velocidad (*Normal*, *Rápida*: todos los núcleos, se calienta más, o *Suave*) y deja el teléfono cargando. Al terminar, el juego arranca.

- **Mandos:** USB, Bluetooth e integrados (Xbox, DualShock 4, DualSense, consolas Android) a través de SDL3, con reconexión y dos jugadores. Menú del juego: botón Menú/Guía, Atrás, L3 + R3, o Select + Start durante un segundo.
- **Controles táctiles (opcionales):** *Automático* (solo se muestran si no hay mando conectado), *Activados* o *Desactivados*; se pueden cambiar la opacidad, el tamaño y la posición.

**Limitaciones conocidas de la Beta 1:**
- El rendimiento todavía no está optimizado; la velocidad depende del dispositivo.
- Preparar el juego la primera vez tarda bastante (decenas de minutos en un teléfono de gama media) y calienta el teléfono.
- **Sin juego online:** IronNet está desactivado en Android por ahora.
- Algunos teléfonos detienen el trabajo en segundo plano para ahorrar batería: si la preparación se corta, deja que la app funcione sin restricciones de batería.
- Probada en un solo teléfono; no se han probado otros dispositivos, gráficas ni versiones de Android.

**Pruébala y envía diagnósticos, por favor.** En el launcher, **Exportar diagnóstico** guarda un zip (dispositivo, versiones de Android y Vulkan, ajustes, mandos, los registros del juego y el de la preparación; nunca las tarjetas de memoria, el disco ni datos personales). Abre una [incidencia](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) con el modelo del dispositivo, la versión de Android, la edición, qué funcionó y ese zip.

**Código fuente:** la rama [`android-beta.1`](https://github.com/Isaaki87/Tekken5NativeRecomp/tree/android-beta.1) (scripts de compilación en `tools/android/`). El compilador de la app es LLVM 23.1.4, compilado desde las fuentes oficiales. El APK está firmado con la clave propia del proyecto, la misma que las versiones preliminares.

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
- La versión 1.0.1 es solo para Windows, y es una versión previa. Linux Preview 1 aún no se ha ejecutado en equipos reales. Android ARM64 Beta 1 es una beta experimental: su rendimiento todavía no está optimizado, se ha probado en un solo teléfono (Snapdragon 695) y no hay ningún dispositivo certificado; preparar el juego la primera vez tarda bastante; sin juego online.

## Compilar desde el código

El repositorio no contiene código del juego. El código publicado aquí es el de la 1.0.0; el de la 1.0.1 aún no está publicado. La guía de desarrollo está en [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md), e IronNet, la biblioteca del online, tiene [la suya](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (en inglés).

## Licencias, créditos y aviso legal

El código propio del proyecto está bajo la licencia Apache 2.0 ([LICENSE](LICENSE)). Se apoya en ps2-web-recomp (MIT), IronGS Core (Apache-2.0 y MIT) y SDL3 (Zlib), e incluye el DirectX Shader Compiler y el runtime de Visual C++ de Microsoft, y el compilador de LLVM para preparar el juego. El `NOTICE` de la descarga enumera todos los componentes, y sus licencias están en la carpeta `licenses` de la versión. Los dibujos de esta página se hicieron para el proyecto. Las capturas muestran el juego en marcha: lo que se ve en ellas pertenece a Bandai Namco Entertainment, y ninguna licencia de este proyecto lo cubre.

El programa traducido que crea tu PC deriva del programa original del juego. No lo cubre la licencia de este proyecto ni ninguna licencia libre: guárdalo para ti.

El launcher muestra el logotipo de Tekken 5 para indicar de qué juego se trata. El logotipo pertenece a Bandai Namco Entertainment, que no ha autorizado ni respaldado su uso aquí, y ninguna licencia de este proyecto lo cubre.

Tekken es una marca y una obra protegida de Bandai Namco Entertainment. PlayStation es una marca de Sony Interactive Entertainment. Este proyecto no está afiliado a ninguna de las dos ni cuenta con su respaldo. Necesitas tu propia copia del juego, obtenida legalmente.
