# IronCheats

Trucos para Tekken 5 Native Recomp, pensados para reutilizarse en Tekken 4 y Tekken Tag Tournament mediante
adaptadores. Están apagados por defecto. Con el interruptor general apagado, el juego es el original estado a estado.

## Piezas

| Pieza | Dónde | Qué sabe del juego |
|---|---|---|
| IronCheats Core | `host/ironcheats/core/cheats.*` | Nada. Registro de trucos (`CheatInfo`), valores atómicos, validación de límites, archivo de texto `user/ironcheats.ini` |
| IronCheats SaveGuard | `host/ironcheats/core/saveguard.*` | Nada. Retención de guardados, copias comprobadas, restauración diferida al siguiente arranque |
| IronCheats Tekken 5 | `host/ironcheats/t5/` | Las reglas (`t5_rules.*`, sin emulación) y el runtime con los puntos de intervención de SCES-53202 (`t5_cheats.*`) |
| IronCheats UI | `host/play/menu.cpp` (página «IronCheats / Trucos»), `host/play/cheats_text.hpp`, `Badge` en `host/play/monitor.*` | Solo lo que el adaptador le da (`CheatsMenu`) |
| Puntos de intervención | `data/ironcheats/t5_sces53202.probes` | Las tres direcciones donde `eerecomp --probes` inserta `probe(c, pc)` |
| Pruebas | `tests/ironcheats/ironcheats_test.cpp`, `tools/ironcheats/certify.py`, `host/cheats_cli.*` (variables `T5_CHEATS*` de `t5run`) | — |

Un juego nuevo necesita su propio adaptador: su lista de `CheatInfo`, sus puntos, sus comprobaciones de código y sus
reglas. No se supone que los juegos compartan direcciones, estructuras ni lógica.

## Cómo actúa en Tekken 5 (SCES-53202)

Todo ocurre en puntos del propio código del juego. No se escribe memoria fotograma a fotograma, ni se toca el reloj del
juego, la ISO o el ejecutable extraído. Cada punto comprueba antes las tres instrucciones originales que lo rodean; si
no coinciden (otra edición, otro código), ese punto no hace nada y lo cuenta como rechazado.

| Punto | Instrucción original | Uso |
|---|---|---|
| `0x001FFD44` | `bnez v1` tras `lw v1, [0x003BF568]`: la palabra «sin daño» del propio juego | Vida infinita de la víctima: el juego toma su camino sin daño. Solo cuando hay daño que restar |
| `0x001FFD5C` | `sll v0, a2, 16` tras `a2 = s4 + s5` | Multiplicador y KO de un golpe: se cambian `s4` (agarres), `s5` (golpes) y `a2` |
| `0x002150A8` | `bnez v1` tras `lw v1, [0x003BF574]`: la congelación del reloj del propio juego | Tiempo infinito |

La rutina de daño (`0x001FF9D0`) se ejecuta para el luchador que recibe (`s1` = `0x003BCC30` P1 o `0x003BD500` P2).
El atacante es el rival de la víctima. El multiplicador de P1 es el daño que hace P1. La vida es una palabra 16.16 en
luchador + `0x69C`. El juego mantiene después sus propios límites (0 y el máximo), su KO, sus animaciones, sus
efectos y sus asaltos.

Reglas (`t5_rules.cpp`):
- **Multiplicador:** cada parte positiva vale `round(x · m)`, con un mínimo de 1 para que un golpe que cuenta siga
  contando y un máximo de `0x3FFF`. Las partes ≤ 0 no se tocan. Va de x0,1 a x10; los preajustes son x0,25, x0,5,
  x1, x1,5, x2, x3, x5 y x10, con ajuste fino de 0,05 en 0,05.
- **KO de un golpe:** el daño cubre como mínimo toda la vida que le queda a la víctima. Sin daño en ese fotograma no
  hay KO.

**Prioridad cuando dos trucos chocan:**
1. la vida infinita de la víctima: no recibe daño y lo demás no se aplica;
2. el KO de un golpe del atacante;
3. el multiplicador del atacante.

**Progreso.** El bloque de la partida es `0x003F8AD0`, de `0x5780` bytes; es la copia en memoria del archivo
`BESCES-53202` de la tarjeta.
- El dinero (FIGHT MONEY) es la palabra `+0x108`.
- El contador `+0x24` abre los nueve personajes ocultos del original, uno por cada valor de 1 a 9. La casilla que
  sigue con «?» es la selección aleatoria.
- Desbloquear pone el contador al menos a 9. No se inventa contenido, y Devil Within y Arcade History, que no están en
  el port, no se presentan como jugables.

El cambio se hace en memoria con el juego detenido (menú F1). El juego lo guarda luego con su propia suma de
comprobación, así que nunca hace falta calcularla.

## SaveGuard

- **Temporal:** el cambio solo dura la sesión. SaveGuard retiene desde ese momento todo lo que el juego guarde, hasta
  reiniciar. La tarjeta del disco queda intacta.
- **Trucos de combate:** si un truco ha actuado en la sesión, o hay alguno activo, también se retiene. Lo conseguido con
  trucos no llega a la tarjeta.
- **Permanente:** solo se permite en una sesión sin trucos, y después de confirmar en la página «CAMBIO PERMANENTE».
  Antes se hace una copia de la tarjeta, que se lee de nuevo y se compara, en `user/ironcheats/`. Después el jugador
  guarda en el juego: OPCIONES, TARJETA DE MEMORIA, o el guardado automático.
- **Restaurar:**
  - la copia elegida sustituye a la tarjeta en el siguiente arranque, antes de abrirla, así que el juego en marcha
    nunca puede escribir encima;
  - la tarjeta sustituida se guarda también como copia `antes-de-restaurar`;
  - cada paso escribe a un lado, comprueba y renombra.

## Compilar la versión con trucos (privada)

```
eerecomp main_image.elf --probes data/ironcheats/t5_sces53202.probes --out <gen-ironcheats>/ee
cmake -S host -B build/cheats ... -DPS2_GENERATED=<gen-ironcheats>/ee -DT5_IRONCHEATS=ON
ninja -C build/cheats tekken5 t5run
```

`T5_IRONCHEATS` está apagado por defecto. La release normal sigue igual: sin sondas en el código traducido, sin
página de trucos y sin código de IronCheats en `tekken5`. Con `T5_IRONCHEATS=ON`, CMake comprueba que el código
traducido tiene los tres puntos y se niega a compilar si falta alguno. Sin sondas, el código traducido es byte a byte
el de la release.

## Certificación

`tools/ironcheats/certify.py fidelity|combat|scenarios|progress|perf --ref <t5run sin sondas> --exe <t5run con sondas>
--root <checkout> --out <carpeta privada>`. Las suites se describen en el propio script.
