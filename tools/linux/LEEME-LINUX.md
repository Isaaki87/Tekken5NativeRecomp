# Tekken 5 Native Recomp v1.0.0 para Linux x86-64 (preview.1)

Versión **preliminar** de la v1.0.0 para Linux. Son programas Linux nativos: **no usan Wine ni Proton**.
Necesitas tu propio disco de Tekken 5 en imagen `.iso`: PAL (SCES-53202) o NTSC-U (SLUS-21059). El paquete no lleva
nada del juego.

## Requisitos

- Linux x86-64 con glibc 2.38 o posterior (SteamOS 3.6+, Ubuntu 24.04+, Fedora 39+, Arch).
- Procesador x86-64 (SSE2; SSE4.1 y AVX2 se usan si están).
- Tarjeta gráfica con **Vulkan 1.2** y su controlador (Mesa RADV, ANV o NVIDIA).
- Bibliotecas del sistema que casi todas las distribuciones ya tienen: `libvulkan.so.1`, `libcrypto.so.3` (OpenSSL 3),
  y para ventana, sonido y mandos X11 o Wayland, PipeWire/PulseAudio o ALSA.
- Unos 250 MB libres, más la caché de sombreadores.

## Instalación

```sh
tar xzf Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz
cd Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1
cp /ruta/a/tu/Tekken5.iso ISO/
./tekken5.sh
```

- `tekken5.sh` mira la imagen de `ISO/` y abre el programa de su edición (`bin/tekken5` PAL o `bin/tekken5us` NTSC-U).
- Sin disco, se abre el menú del juego en la lista de archivos para elegirlo con el mando o el teclado.
- `./tekken5.sh --iso /ruta/al/disco.iso` usa ese disco desde ahora. `./tekken5.sh pal` o `./tekken5.sh us` fuerzan la edición.
- `./tekken5.sh --setup` abre primero el menú del juego (imagen, sonido, controles, trucos, tarjeta).
- `./tekken5.sh --install-desktop` añade el juego al menú de aplicaciones.

## Datos y registros

- Partidas, ajustes y registros quedan en `user/` dentro de la carpeta del juego (`user/pal` y `user/ntsc-u`).
  Si la carpeta no se puede escribir, en `~/.local/share/Tekken5NativeRecomp`.
- La tarjeta de memoria es el mismo archivo que en Windows: puedes copiar `user/` de la versión de Windows.
- **Registro de diagnóstico automático**: `user/registros/launcher.log` (sistema, gráfica, bibliotecas) y
  `user/<edición>/registros/sistema.log` (el juego). `./tekken5.sh --diagnostics` lo muestra. Adjunta los dos si informas de un fallo.

## Qué incluye y qué no (preview.1)

| Incluido | Pendiente en Linux |
|---|---|
| PAL y NTSC-U, recompilación exacta, VU0/VU1 nativos, intérprete de respaldo | Launcher gráfico (el de Windows es WPF). Se usa el menú del juego |
| SSE2, SSE4.1 y AVX2, elegidos al arrancar | Sala online: IronNet va dentro del juego, pero la sala la abría el launcher |
| IronGS con Vulkan, resolución interna y de salida independientes, escalado FSR 1/Lanczos/bilineal | IronNet Rollback (necesita la memoria fija de Windows); en Linux se jugaría en Retardo |
| Sonido, mandos, teclado, pantalla completa, progresivo, PAL 50/60 Hz | Actualizaciones automáticas: se instala a mano cada paquete |
| IronCheats, tarjeta de memoria, Arcade History, Devil Within | Benchmark (IronAdvisor) |
| DirectX 11/12 no existen en Linux: solo Vulkan | PGO: esta compilación no usa los perfiles de Windows |

## Problemas conocidos

- Si la imagen no aparece en Wayland, prueba `SDL_VIDEODRIVER=x11 ./tekken5.sh`.
- Si no hay sonido, prueba `SDL_AUDIO_DRIVER=pulseaudio` o `SDL_AUDIO_DRIVER=alsa`.
- `ldd bin/tekken5` dice qué biblioteca falta si el juego no arranca.

Licencias en `LICENSE`, `NOTICE` y `licenses/`. Tekken 5 es de Bandai Namco; este proyecto no está afiliado a Bandai Namco.

## Pruebas de la comunidad

Esta versión **no se ha ejecutado en un Linux real ni en una Steam Deck**: se compiló en Windows (WSL2). Si la pruebas, abre un
*issue* en GitHub con tu distribución o SteamOS, tu gráfica, qué funcionó (arranque, imagen, sonido, mando, combate, guardar y cargar,
salir) y los dos archivos de `./tekken5.sh --diagnostics`.
