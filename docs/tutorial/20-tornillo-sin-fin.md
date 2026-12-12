# Ejercicio 20 · Tornillo sin fin y rueda

**Nivel:** mecanismos 3 · **Tiempo:** 70 min · **Herramientas:** generador **Tornillo sin fin y rueda**, Cilindro en el plano YZ, Fijar, Unión giratoria, **Enlace de movimiento 1 : 1/30**, Medir

Un **tornillo** que mueve una **rueda dentada**: la reducción más grande que cabe en el espacio más pequeño. Un solo tornillo
da **30 vueltas** para que la rueda dé **una**. Así se afinan las guitarras, se mueven los cabrestantes y se orientan las antenas. Y tiene
un truco: con el ángulo adecuado, **no se deja mover desde la rueda**. Es el **autobloqueo**, y vas a calcularlo.

![Tornillo sin fin y rueda (ilustración aproximada del resultado del generador)](img/e20-final.png)

## Cómo funciona

El tornillo (el «sin fin») tiene **una o varias entradas**, como una rosca: por cada vuelta, la rueda avanza **un diente por entrada**. Los
ejes se **cruzan a 90°**, sin cortarse. Lo que sale del generador:

| Qué | Fórmula | Con Ø tornillo 20 (el valor por defecto), 1 entrada, módulo 2 y 30 dientes |
|---|---|---|
| Reducción | dientes de la rueda : entradas | **30 : 1** |
| Ángulo de avance | atan(entradas · m / Ø tornillo) | atan(2 / 20) = **5,7°** |
| Distancia entre ejes | (Ø tornillo + m · z) / 2 + juego | (20 + 60) / 2 + 0,15 = **40,15 mm** |
| Ø primitivo de la rueda | m · z | 60 mm |

**Autobloqueo.** Cuando el ángulo de avance es **menor de unos 5°**, la fricción es mayor que la fuerza con que la rueda intenta
girar el tornillo: el mecanismo es **irreversible**. Sirve para sostener una carga sin freno (un elevador). Con más entradas o un tornillo
más fino el ángulo sube y el mecanismo se vuelve **reversible**.

| Entradas | Ø tornillo | Ángulo | ¿Autobloqueo? |
|---|---|---|---|
| 1 | 20 | 5,7° | límite (el valor por defecto) |
| 1 | 24 | 4,8° | sí (Ø tornillo 24 = 12 módulos) |
| 2 | 24 | 9,5° | no (sube la velocidad: reducción 15 : 2) |
| 4 | 20 | 21,8° | no |

## Paso a paso

### 1. El generador

1. **Herramientas › Engranajes › Tornillo sin fin y rueda**. Deja los valores por defecto (Módulo `2`, Entradas `1`, Dientes de la rueda `30`, Ø primitivo del
   tornillo `20`, Largo `40`, Ancho de la rueda `8`, Agujero `5`, Juego `0.15`).
2. El resumen del formulario dice: «Reducción 30:1 · ángulo de avance 5,7° · distancia entre ejes 40,15 mm · Ø primitivo de la rueda 60 mm». **Compáralo con
   tu tabla.** Cambia las **Entradas** a `2` y fíjate cómo cambia la reducción; vuelve a `1`. **Aceptar.**

   *Resultado (comprobado):* los cuerpos **Rueda** (X de −13,15 a 50,85, centro en `x_rueda` ≈ **18,85**, Z de 0 a 8) y **Tornillo sin fin** (X de 0 a 40; eje en
   **Y = −40,15, Z = 4**; radio exterior ≈ 13,5, así que baja hasta Z ≈ −9,5) en el componente «Tornillo sin fin y rueda 1».

### 2. El agujero del tornillo, la base y los apoyos

La rueda **ya trae su agujero** de Ø5; **el tornillo no**: se lo haces tú. Todo lo que no gira es **un solo cuerpo fijo** (base + apoyos + eje de la rueda), y
el eje del tornillo es **otro cuerpo fijo** que lo atraviesa.

3. **Agujero del tornillo:** **Cilindro** en el plano **YZ** (en ese plano la X del formulario es la **Y del mundo**, la Y es la **Z** y la **Posición Z** es la **X**
   del mundo): X `−40.15`, Y `4`, Posición Z `−0.5`, Ø`5`, Alto `41`, operación **Cortar**. (Solo toca al tornillo.)
4. **Base:** **Caja** no centrada: X `−15`, Y `−52.15`, Z `−12`, Ancho `70`, Fondo `92.15`, Alto `2`, **Cuerpo nuevo** (`Base`). Queda por debajo del tornillo.
5. **Eje de la rueda:** **Cilindro** Ø`4.6`, (`18.85`; 0), Z `−11`, Alto `29` (hasta Z = 18), **Unir**. Su parte visible (de Z = −10 a 18) tiene el medio en **Z = 4**, como la rueda.
6. **Dos apoyos del tornillo:** **Caja** X `−5`, Y `−46.15`, Z `−10`, Ancho `4`, Fondo `12`, Alto `22`, **Unir**; y otra con X `41`. Quedan a ambos lados del tornillo (que
   va de X = 0 a 40).
7. **Agujeros de los apoyos:** **Cilindro** en YZ, X `−40.15`, Y `4`, Ø`5`, Alto `6`, **Cortar**, con Posición Z `−6` (el apoyo izquierdo) y otra con Posición Z `40.5` (el derecho).
   Acota cada corte para que **no toque el tornillo**: el corte afecta a todo lo que toca.
8. **Eje del tornillo:** **Cilindro** en YZ, X `−40.15`, Y `4`, Posición Z `−8`, Ø`4.6`, Alto `56`, **Cuerpo nuevo** (`Eje del tornillo`). Atraviesa los dos apoyos y el tornillo
   (de X = −8 a 48: su medio es X = 20, el del agujero del tornillo).
9. **Fija** `Base` y `Eje del tornillo`.

### 3. Las uniones y el enlace

10. **Unión giratoria** de la **rueda**: fija = **cara lateral del eje de la rueda**; móvil = **cara del agujero Ø5 de la rueda**. Distancia `0`.
11. **Unión giratoria** del **tornillo**: fija = **cara lateral del eje del tornillo**; móvil = **cara del agujero Ø5 del tornillo** (el que cortaste en el paso 3).
    Distancia `0`. *Comprobado:* ni el tornillo ni la rueda saltan, y en reposo no hay interferencias.
12. **Enlace de movimiento › Nuevo**: unión del tornillo con razón `1`; unión de la rueda con razón **`−0.0333`** (= −1 / 30).

    > **El signo no es de adorno.** Comprobado en una prueba automática: con **−1/30** el tornillo y la rueda giran 45°, 90° y 180° sin que nada se pise; con **+1/30** los
    > flancos de la rueda se meten en el tornillo (≈ 100–200 mm³ de choque a 45° y 90°). Es el sentido de la hélice: si usas **dos entradas** o una hélice a izquierdas,
    > vuelve a comprobarlo con **Interferencias**.
13. **Posición** `360°` del enlace: el tornillo da una vuelta, la rueda gira **12°** (un diente). **Posición** `10800°` (30 vueltas): la rueda, **360°**. **▶ Animar** lo hace despacio.
14. **Interferencias › Revisar el giro** del enlace (con pocos pasos: el tornillo es una pieza pesada de comprobar): sin choques, salvo el roce normal de los flancos.

## Comprueba

- **Medir** (**I**) la distancia entre ejes (el del tornillo y el centro de la rueda): 40,15 mm.
- Con una vuelta de tornillo, la rueda avanza **un diente**: 360° / 30 = 12°.
- ¿Y si pasas a **2 entradas**? La razón pasa a 2/30 = **0,0667** y el mecanismo deja de ser autobloqueante.

## Imprimirlo

Rueda **tumbada**; tornillo **tumbado** (el eje horizontal sobre la cama): la hélice sale limpia con 0,12–0,16 mm de capa. Usa PETG o nailon si quieres
que dure: los dientes **frotan** más que ruedan. Un poco de grasa de silicona ayuda mucho.

## Reto

**Cabrestante:** añade un **tambor** (un cilindro Ø30 con dos bridas) fijo a la rueda y una cuerda imaginaria: ¿cuántos milímetros de cuerda
recoge cada vuelta de manivela? (π · Ø tambor / 30 = **3,1 mm**). ¿Qué fuerza hace falta en la manivela para subir 10 kg, suponiendo
un rendimiento del 40 %? Haz la cuenta (te sirve para elegir el material).

**Anterior:** [Ejercicio 19](19-biela-manivela.md) · **Siguiente:** [Ejercicio 21 · Tren planetario](21-tren-planetario.md) · [Índice](README.md)
