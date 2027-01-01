# Temas del launcher

El aspecto del launcher sale de una carpeta que se puede cambiar sin compilar nada. Se busca en este orden:

1. `user/theme/` — la del jugador. Las actualizaciones no la tocan.
2. `app/<versión>/theme/` — la del paquete, si trae una.
3. Sin carpeta: el launcher dibuja su propio fondo de fuego y el nombre del juego en texto.

La primera carpeta con `theme.ini` da los valores. Todo es opcional; lo que falta o no se puede leer lo dibuja el launcher.

| Archivo | Uso |
|---|---|
| `background.png` o `.jpg` | Fondo entero, en lugar del fuego |
| `logo.png` | Logotipo, arriba a la izquierda |
| `sublogo.png` | Segunda línea del logotipo. Sin tema, el launcher usa el logotipo plateado «Native Recomp» que lleva dentro |
| `characters/*.png` | Un personaje por archivo, con transparencia y apoyado en el borde inferior |

Cada vez que se abre el launcher elige dos personajes al azar, evitando repetir la pareja anterior si hay más de dos. Los
personajes de las dos carpetas se suman; si un nombre está en ambas vale el del jugador.

## theme.ini

Una línea `clave = valor`. Las medidas son unidades de una pantalla de 1280 x 720, que crece con la ventana.

| Clave | Valor inicial | |
|---|---|---|
| `accent`, `accent_dark`, `gold` | `#E0350C`, `#C8161A`, `#FFD27A` | Línea elegida, su degradado y su borde |
| `shade` | `#050304` | Sombra detrás del menú |
| `font` | `Bahnschrift, Segoe UI` | Letra |
| `background`, `logo`, `sublogo` | los nombres de arriba | Otro archivo de la misma carpeta |
| `logo_x`, `logo_y`, `logo_width` | 40, 16, 440 | |
| `sublogo_x`, `sublogo_y`, `sublogo_width` | 40, 0, 350 | |
| `menu_x`, `menu_y` | 56, 250 | |
| `left_x`, `right_x`, `character_height` | 0.525, 0.84, 0.94 | Fracciones de la ventana |
| `lightning` | 1 con el fondo propio, 0 con uno del tema | Rayos |
| `characters` | 1 | 0: sin personajes |

## Qué puede ir en el paquete público

Los personajes extraídos del disco no son del proyecto: solo van en la carpeta `user/theme` de quien los tiene.

Desde la v1.0.0 el paquete lleva en `app/<versión>/theme/` el logotipo oficial de Tekken 5, por decisión del propietario del
proyecto. Es de Bandai Namco Entertainment y no lo cubre ninguna licencia del proyecto (ver `NOTICE`), así que no está en el
repositorio. Sin esa carpeta, el launcher escribe el nombre del juego con su propia letra.
