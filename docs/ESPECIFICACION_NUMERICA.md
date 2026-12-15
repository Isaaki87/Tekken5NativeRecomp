# Especificación numérica

Referencia ejecutable: `src/numeric/ps2float.hpp`. Toda variante SIMD debe dar los mismos bits y las mismas banderas.

**Estado: exactitud interna.** Las variantes coinciden entre sí y con una implementación independiente (`fpu.hpp` de ps2-web-recomp). Ninguna regla se ha contrastado con una PS2 en este proyecto. Las marcadas [H] son las de mayor riesgo.

## Formato

- 1 bit de signo, 8 de exponente, 23 de mantisa.
- Exponente 0: cero con signo, sea cual sea la mantisa. No hay denormales.
- Exponente 255: un número ordinario. No hay infinitos ni NaN. El máximo es `0x7FFFFFFF`.

## Operaciones

| Operación | Regla |
|---|---|
| Redondeo | Truncamiento de la magnitud a 24 bits |
| Desbordamiento | Satura a ±`0x7FFFFFFF`, bandera O |
| Subdesbordamiento | Cero con el signo del resultado, banderas U y Z |
| Suma y resta | Al alinear, el operando menor conserva **un** bit de guarda: con diferencia de exponentes d se pierden sus d−1 bits bajos antes de sumar. Con d > 24 no interviene |
| Cancelación exacta | +0; solo (−0)+(−0) da −0 |
| Producto | Producto exacto de 48 bits, truncado [H] |
| MADD | Producto truncado y saturado, después suma. Dos redondeos, nunca FMA |
| Banderas de MADD | Solo las de la suma final [H] |

[H] Producto: se ha descrito públicamente que el multiplicador de la PS2 puede dar, para algunos operandos, un resultado una unidad menor que el truncamiento exacto. No está modelado. Solo una PS2 puede decidirlo.

## Reglas para el código

1. La referencia usa aritmética entera. No depende del redondeo, FMA ni modo de denormales del host.
2. Las variantes x86 usan binary64 como contenedor **exacto**: el producto de 24×24 bits y la suma alineada caben en 53 bits. El recorte final se hace sobre el patrón de bits, no con la conversión de la CPU.
3. `-ffp-contract=off` en todo el proyecto. `-ffast-math` está prohibido.
4. No usar el redondeo hacia cero del host como sustituto: la suma de la PS2 no lo es. Ejemplo: `1 − 0x33800001` da `0x3F7FFFFF`, y el truncamiento IEEE da `0x3F7FFFFE`.

## Fuera de esta especificación (F2)

DIV, SQRT, RSQRT, EFU, conversiones, CLIP, MAX/MINI y las latencias de banderas. Hoy los cubre la base MIT. Su código AOT de VU1 calcula con `float` del host y recorte, así que el último bit puede diferir de esta especificación.
