# Informe · OPERACIÓN PINGÜINO DE ACERO · Tekken 5 Native Recomp v1.0.0 para Linux x86-64

1 de enero de 2027

## 1. Resultado

Hay un primer paquete Linux x86-64 **nativo** (ELF, sin Wine ni Proton) con las dos ediciones:

**`C:\Users\isaac\Documents\Codex\2026-12-15\Tekken 5 Native Recomp\private\ENTREGA_LINUX_PREVIEW1\Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz`**

- 140.311.222 bytes, SHA-256 `1fa35aad4ed71e8d03cdfbcc0127cb5459a7ac0bada385bab1e7216e2a99f622` (también en el `.sha256` de al lado).
- Junto a él, `sin-strip/`: los dos ejecutables con símbolos y sus mapas, para interpretar informes de fallos.
- **No se ha ejecutado en un Linux real ni en una Steam Deck.** Se compiló en WSL2 (Ubuntu 24.04) sobre este PC con Windows.
  Por orden del propietario, durante la fase, las pruebas quedan para la comunidad: no se simularon en Windows las certificaciones de Linux.
- No se ha publicado nada.

## 2. Componentes reutilizados sin cambios

- Todo el código traducido: EE (recompilación exacta), VU0 y VU1 nativos, en SSE2, SSE4.1 y AVX2. Los mismos generados que la v1.0.0
  (`private/f2l/rel2/gen/ee` PAL, `private/lab-v030/gen/us/gen/ee` NTSC-U y sus `vu0`/`vu1`). No se regeneró nada.
- El runtime (ps2-web-recomp con sus 50 parches), HLE, intérprete de respaldo, SPU2, IPU, tarjeta de memoria, IronCheats.
- El núcleo de IronGS y sus sombreadores: los SPIR-V salen del mismo `glslang.exe` fijado (SHA-256 `df70126a…` de `deps.lock.json`),
  llamado desde WSL con un envoltorio.
- SDL3 3.4.22, Vulkan-Headers y la lista de sombreadores Vulkan (`shaders/variants.bin`) del paquete de Windows.
- IronNet: su parte Linux ya existía (cifrado con OpenSSL 3, UDP, servidor). El menú del juego en cinco idiomas.
- El runtime ya traía su camino portable: fuera de Windows la memoria de la consola son variables del programa, sin la dirección fija
  `0x40000000`. No hizo falta `mmap` a dirección fija.

En la primera compilación completa solo fallaron **4 archivos del host**, todos por la misma causa (IronNet no enlazado en Linux).

## 3. Adaptaciones realizadas

Rama `linux-native` en los tres repositorios, en worktrees propios (`private/t5-linux`, `private/t5ext-linux/IronGS`,
`private/t5ext-linux/ps2-web-recomp`; SDL3, Vulkan-Headers y glslang son enlaces a los fijados, sin copiar).

| Dónde | Cambio |
|---|---|
| IronGS `coregs.h`, `hw_gs_backend.cpp`, cargador Vulkan | `coregs::LinuxWindow`: superficie Vulkan sobre ventana X11 o superficie Wayland; extensiones de instancia según lo que ofrezca el cargador. Temporizadores de ritmo de presentación como `clock_nanosleep`. El backend Vulkan se compila en todas las plataformas; DXGI sigue solo en Windows |
| ps2-web-recomp `system.cpp` | En Linux `ps2::g_cpu` empieza una línea de caché (`alignas(64)`): el truco de `layout.cpp` depende del orden de enlazado de Windows. Queda en `…a40` en las dos ediciones |
| `host/play/game.cpp` | Pasa a IronGS la ventana X11 o Wayland de SDL |
| `host/play/play.cpp` | Reinicio tras cambiar ajustes (`posix_spawn`), `sistema.log` cuando no hay terminal (Steam, escritorio), informe de fallos por señal con archivo y fotograma, CPU y batería en la cabecera de sesión |
| `host/play/online.cpp` | Órdenes del launcher por tubería POSIX (no heredada), huella del propio ejecutable desde `/proc/self/exe` |
| `host/play/settings.*`, `menu.cpp` | Linux: salida por defecto «la de la pantalla» (1280 × 800 en Steam Deck); solo Automática/Vulkan en Tecnología gráfica |
| `ironnet/` | UPnP inexistente fuera de Windows: responde «router sin UPnP». `-fstack-protector-strong` limitado al código de IronNet (antes se extendía a todo el juego, incluidos los microprogramas VU) |
| `host/CMakeLists.txt` | Linux: enlaza IronNet, `tekken5us` para NTSC-U, mapa de enlazado, sin build-id, libstdc++ y libgcc estáticas |
| `tools/linux/` | `configure.sh`, `glslang-wsl.sh`, `make_package.sh`, `tekken5.sh`, instrucciones ES/EN y Steam Deck |

**Windows no cambia**: todo lo nuevo está bajo `#if !defined(_WIN32)` o en ramas `else()` de CMake. Los 8 archivos compartidos
modificados compilan con las órdenes exactas de la compilación PAL de Windows (`-fsyntax-only`). No se recompiló ni se tocó la v1.0.0
publicada. Tekken Tag, Tekken 4 y DQ8: sin tocar.

## 4. Lanzador en Linux

El launcher de Windows es WPF (.NET de escritorio, solo Windows) y no hay .NET en WSL. No se ha portado. En su lugar:

- `tekken5.sh` reconoce la edición por el disco (`SLUS_210.59` / `SCES_532.02` en sus primeros 8 MB; comprobado con los dos discos),
  recuerda la última, guarda datos en `user/` (o `~/.local/share/Tekken5NativeRecomp`), y sin disco abre el menú del juego en la lista de archivos.
- El menú del propio juego hace de configuración con mando: imagen, resoluciones interna y de salida, escalado, sonido, controles, trucos, tarjeta.
- `--install-desktop` (menú de aplicaciones), `--diagnostics` (informe), registro automático en `user/registros/launcher.log` y `sistema.log`.

## 5. Estado real del ejecutable

| | PAL `bin/tekken5` | NTSC-U `bin/tekken5us` |
|---|---|---|
| Tipo | ELF 64-bit PIE x86-64 | ELF 64-bit PIE x86-64 |
| Tamaño sin símbolos | 195.029.504 | 196.303.360 |
| Dependencias al enlazar | glibc (libc, libm), `libcrypto.so.3` | igual |
| Se abren al ejecutar | libvulkan, X11 o Wayland, PipeWire/PulseAudio o ALSA (SDL3) | igual |
| glibc mínima | **2.38** | 2.38 |
| PGO | No | No |

- **glibc 2.38**: lo exigen las cabeceras de Ubuntu 24.04 (`fmod`, `__isoc23_strtol…`, `strlcpy` de SDL). Sirve para SteamOS 3.6+,
  Ubuntu 24.04+, Fedora 39+ y Arch; **no para Ubuntu 22.04**. Bajarlo exige compilar en un sistema más antiguo (p. ej. el SDK de Steam Runtime).
- **PGO no reutilizable**: los perfiles de Windows llevan nombres MSVC (`?trap@ps2@@YAXAEAUCpu@1@I@Z`) y la biblioteca estándar de
  Microsoft; en Linux los símbolos son Itanium y libstdc++, y clang 18 ni siquiera lee el formato de clang 23. Se entrega Release `-O3` sin PGO,
  con las mismas opciones de código (sin `-march`, sin contracción).
- **IronNet Rollback** no funciona en Linux: depende de la memoria fija y `GetWriteWatch` de Windows. Retardo sí está compilado.

## 6. Comprobaciones efectuadas

| Comprobación | Resultado |
|---|---|
| Compilación PAL y NTSC-U, las tres variantes ISA | Correcta, sin avisos tratados como error |
| Arranque PAL en WSLg desde el disco real, 600 fotogramas sin límite | Arranca; ventana X11; IronGS en Vulkan (llvmpipe, por software); película de introducción visible y correcta a 2×; sonido generado (3,1 s); tarjeta creada; salida normal (código 0) en 27 s |
| Detección de edición por el disco | PAL y NTSC-U reconocidos |
| Paquete | SHA-256 del `tar.gz` y de los 20 archivos correctos; permisos de ejecución; `--diagnostics` funciona extraído; ninguna ruta privada dentro |
| Sintaxis Windows de los archivos compartidos | 8/8 |

- Una prueba de mando virtual y combate (`--pad-test`) se **detuvo** por orden del propietario: no aporta resultados.
- **Sin comprobar**: NTSC-U en ejecución, controles, combate, guardar y cargar, pantalla completa, Wayland, audio real,
  GPU real, rendimiento y Steam Deck. Todo queda para la comunidad.

## 7. Limitaciones del entorno

- WSL2 solo ofrece Vulkan por software (llvmpipe): la RTX 4080 no llega a Vulkan dentro de WSL. Sirve para ver que la imagen sale, no para medir.
- Audio por el servidor PulseAudio de WSLg (hacia RDP): no representa un PC Linux real.
- Sin `sudo` en WSL: se usaron solo las herramientas instaladas (clang 18, CMake 3.28, Ninja). Sin ccache.

## 8. Problemas pendientes

1. Pruebas reales en Linux y Steam Deck (comunidad): imagen en Wayland/gamescope, mandos por Steam Input, audio PipeWire, rendimiento.
2. Launcher gráfico para Linux (sala online, actualizaciones, benchmark, copias de la tarjeta). Hasta entonces, IronNet no tiene sala en Linux.
3. IronNet Rollback en Linux (equivalente a `GetWriteWatch`, p. ej. `mprotect` o `userfaultfd`).
4. Compatibilidad con glibc antiguas (compilar en Steam Runtime *sniper* o similar).
5. PGO propio de Linux, si las pruebas de la comunidad muestran que hace falta.
6. Actualizaciones: de momento se instala cada paquete a mano; el sistema firmado de Windows no está adaptado.
7. `t5disc` y el resto de herramientas no van en el paquete Linux.

## 9. Tiempo invertido

| Tarea | Tiempo |
|---|---|
| Lectura, inventario y diseño de adaptadores | ≈ 25 min |
| Configuración CMake en WSL | ≈ 1,5–2 min por edición |
| Primera compilación completa PAL (incluye todo el código traducido ×3) | ≈ 27 min |
| Cinco compilaciones incrementales PAL tras correcciones | ≈ 4 min en total |
| Compilación completa NTSC-U | 9,5 min (suma de CPU 2 h 48 min en 16 hilos) |
| Pruebas en WSL | 27 s de arranque + la prueba detenida |
| Empaquetado y verificación | ≈ 2 min |

## 10. Restauración

- Etiqueta `pinguino-inicio` en los tres repositorios (la v1.0.0: `v100-cierre` / `dominio-v100`). Las ramas de Windows no se han movido.
- Commits: Tekken 5 `ea03139`; IronGS `2107eb3`, `215d13f`; ps2-web-recomp `2c53e97`, todos en `linux-native`.
- Compilaciones Linux en WSL: `~/t5lx/pal` y `~/t5lx/us` (incrementales; `tools/linux/configure.sh pal|us <carpeta>` las rehace).
