# Ejercicio 13 · Bisagra con pasador

**Nivel:** mecanismos 1 · **Tiempo:** 35 min · **Herramientas:** Caja, Cilindro (Unir y Cortar), Componentes, Fijar, **Unión giratoria**, Límite, Animar

Tu primer mecanismo: dos hojas que giran una respecto a la otra alrededor de un eje. Es la **unión giratoria** (un solo grado de
libertad: el giro) y la base de casi todo lo que viene después: ruedas, manivelas, tapas. Antes de empezar, lee
[Fundamentos de mecanismos](mecanismos-fundamentos.md), sobre todo la **regla del centro**.

![Bisagra abierta a 100°](img/e13-abierta.png)

## Cómo funciona

Una bisagra de pasador son **nudillos** (cilindros) **alternados**: la hoja A lleva el de arriba y el de abajo, la hoja B el de
en medio. Un **pasador** los atraviesa a todos. Cada hoja es rígida; entre las dos solo queda libre el **giro** alrededor del
pasador. Entre un nudillo y el siguiente hay **0,4 mm de aire** para que, impresa de una vez, no se suelden.

![Vista desde arriba](img/e13-planta.svg)

## Medidas

| Qué | Valor |
|---|---|
| Hoja (A y B) | 25 × 3 mm, 40 mm de alto |
| Nudillo | Ø8; A: Z 0–12 y 28–40; B: Z 12,4–27,6 |
| Aire entre nudillos | 0,4 mm |
| Agujero del pasador | Ø3,4 en las hojas; el **pasador** es un cuerpo aparte de Ø3 × 42 (Z −1 a 41) |
| Agujeros de tornillo | 2 × Ø4 en cada hoja, a Z = 10 y Z = 30 |

## Paso a paso

### 1. La hoja A

1. **Caja** (**B**) en el plano **XY**, **no centrada**: Posición X `−30`, Y `−1.5`, Z `0`; Ancho `25`, Fondo `3`, Alto `40`.
   Operación **Cuerpo nuevo**. Será la placa de la hoja A (X de −30 a −5).
2. **Cilindro** (**Mayús+C**) en el plano XY, X `0`, Y `0`, Z `0`, Diámetro `8`, Alto `12`, Operación **Unir** (a la hoja A). Es el
   nudillo de abajo.
3. Otro **Cilindro** igual con Z `28` y Alto `12`: el nudillo de arriba.
4. **Caja** (alma que une el nudillo con la placa): X `−5`, Y `−1.5`, Z `0`, Ancho `5`, Fondo `3`, Alto `12`, **Unir**; y otra igual
   con Z `28`.

   *Resultado:* una placa con dos nudillos a la derecha, unidos con dos «almas» cortas. Hay un hueco entre ellos (Z de 12 a 28).

### 2. La hoja B

5. **Caja**: X `5`, Y `−1.5`, Z `0`, Ancho `25`, Fondo `3`, Alto `40`. Operación **Cuerpo nuevo** (B).
6. **Cilindro** Ø`8` en (0, 0), Z `12.4`, Alto `15.2`, **Unir** a B: el nudillo del medio (de 12,4 a 27,6: **0,4 mm** de aire por arriba
   y por abajo).
7. **Caja** (alma): X `0`, Y `−1.5`, Z `12.4`, Ancho `5`, Fondo `3`, Alto `15.2`, **Unir** a B.

> Cada alma de A y de B ocupa una altura distinta, así que no se tocan. Si **Interferencias** (más abajo) dice otra cosa, revisa
> las alturas.

### 3. Agujeros y pasador

8. **Agujero del pasador:** **Cilindro** en XY, X `0`, Y `0`, Z `−1`, Ø`3.4`, Alto `42`, Operación **Cortar**. *Cortar* corta **todos los cuerpos que
   toca**, así que de una vez agujerea los nudillos de A y de B (no hay que elegir cuerpo).
9. **Agujeros de tornillo:** **Cilindro** en el plano **XZ**, X `−17.5`, Y `10`, Posición Z `−2`, Ø`4`, Alto `4`, **Cortar**.

   > En el plano XZ el campo «Y» del formulario es la **Z del mundo** y la normal apunta a −Y: por eso la Posición Z `−2` empieza en
   > Y = +2 y el Alto `4` la atraviesa hasta Y = −2 (la placa mide ±1,5). Es la misma idea del ejercicio 2.

   Repite con Y `30`. Y para la hoja B, X `17.5` con Y `10` y `30`.
10. **El pasador, como cuerpo aparte:** **Cilindro** en XY, X `0`, Y `0`, Z `−1`, Ø`3`, Alto `42`, Operación **Cuerpo nuevo**. *Resultado:* una varilla que
    atraviesa los tres nudillos con 0,2 mm de aire por cada lado: no toca a ninguna hoja. Si el Navegador muestra que se fundió con una hoja,
    el agujero era más estrecho que la varilla (**siempre agujero mayor que pasador**).
11. **Nombres:** en el Navegador llama `Hoja A`, `Hoja B` y `Pasador` a los tres cuerpos y mételos en un componente **Bisagra**
    (**Componentes**, Sólido › Organizar).

> **Orden importa:** haz los agujeros **antes** de crear el pasador. Un corte que toca al pasador lo corta también (los cortes afectan
> a todos los cuerpos que tocan).

### 4. La unión

12. **Fija** `Hoja A` y `Pasador` (clic derecho en el Navegador › **Fijar**, aparece un candado).
13. **Unión** (**Mayús+J**). Tipo **Giratoria**.
    - Cara **fija**: la **cara cilíndrica del pasador** (haz clic en la varilla, en el lado, no en sus tapas).
    - Cara **móvil**: la **cara cilíndrica exterior del nudillo de B** (el de en medio, Ø8).

    *Por qué estas dos y no las caras planas ni el agujero de B:* el marco de una cara cilíndrica está en su **punto medio**. El pasador
    (Z −1 a 41) y el nudillo de B (Z 12,4 a 27,6) tienen el medio en **Z = 20**, así que B **no salta**. Las caras del agujero Ø3,4 se
    llaman igual en A y en B (las creó la misma operación) y el panel podría elegir la de A: el cilindro exterior de B es único.
14. Deja **Distancia** `0`, **Ángulo** `0`. Activa **Límite de giro** de `0` a `110°`.

    *Resultado:* B queda donde estaba (comprobado: ni se mueve al unirse).

### 5. Probarla

15. Cambia el **Ángulo** a `100`: la hoja B se abre. Pide `180`: se queda en el tope de 110° y avisa en naranja.
16. **▶ Animar:** la hoja se abre y se cierra sola entre sus límites. Al parar, vuelve a su valor.
17. **Interferencias…** (Sólido › Organizar) con las dos hojas: no debe haber volumen común ni a 0° ni a 100°.
18. Guarda como `13-bisagra.nuf`.

## Comprueba

- **Medir** (**I**) entre la cara de arriba del nudillo de A y la de abajo del de B: 0,4 mm.
- Con el ángulo a 0° las dos hojas quedan en el mismo plano (bisagra «abierta del todo»); a 110°, B apunta hacia delante.
- Con el ángulo a 100° la hoja B se abre hacia **+Y** (así está comprobado) y a 0° y 100° **Interferencias** no encuentra nada.
- Si al elegir las caras la hoja B **salta**, no eran las del pasador y el nudillo: Ctrl+Z y vuelve a elegir (el centro de una cara plana
  grande, como la de la placa, no es el eje: es la trampa de la regla del centro).

## Imprimirla «en su sitio»

Se imprime ya montada, con las hojas **tumbadas sobre la cama** (la placa plana abajo): los nudillos quedan horizontales y los
0,4 mm de aire los separan. Pasa una varilla de 3 mm (o un clavo) por el agujero. Si se pegan, sube el aire a 0,5.

## Reto

Rehaz la bisagra con **5 nudillos** de 7,6 mm y 0,4 mm de aire (A: Z 0–7,6, 16–23,6 y 32–39,6; B: Z 8–15,6 y 24–31,6) y repite la
unión. Después crea un **parámetro** `aire = 0.4` y úsalo en las alturas: así cambias el juego de toda la bisagra de una vez
(**Ctrl+Mayús+P**).

**Anterior:** [Ejercicio 12](12-caja-para-electronica.md) · **Siguiente:** [Ejercicio 14 · Corredera de cola de milano](14-corredera-cola-de-milano.md) · [Índice](README.md)
