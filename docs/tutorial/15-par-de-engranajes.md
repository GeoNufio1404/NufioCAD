# Ejercicio 15 · Par de engranajes

**Nivel:** mecanismos 2 · **Tiempo:** 50 min · **Herramientas:** generador **Par de engranajes**, Parámetros, Fijar, **Unión giratoria**, **Enlace de movimiento**, Interferencias

Dos ruedas dentadas que engranan: la manera más antigua de **cambiar la velocidad y la fuerza** de un giro, e invertir su
sentido. Aquí no dibujas los dientes (los hace el **generador**): aprendes **qué significan sus números**, cómo montar el par
sobre una base con ejes, y cómo hacer que la app **mueva las dos ruedas a la vez** con la razón correcta.

![Par de engranajes 12:24 sobre su base](img/e15-final.png)

## Cómo funciona

Cada rueda se imagina como un **círculo primitivo** (Ø = módulo × dientes): dos ruedas engranan como si dos cilindros de ese
diámetro **rodaran uno sobre otro sin resbalar**. De ahí salen todas las cuentas:

![Círculos primitivos y distancia entre ejes](img/e15-esquema.svg)

| Qué | Fórmula | Con 12 y 24 dientes, módulo 2 |
|---|---|---|
| Diámetro primitivo | m · z | 24 mm y 48 mm |
| Distancia entre ejes | m · (z₁ + z₂) / 2 + juego | 36 + 0,15 = **36,15 mm** |
| Relación | z₁ : z₂ | **1 : 2**: la grande da media vuelta por cada vuelta de la pequeña |
| Sentido | siempre opuesto | si una gira a la derecha, la otra a la izquierda |
| Giro de el engranaje 2 | `7,5°` (lo calcula el generador) | para que un diente caiga en un hueco |

Regla para elegir: **más dientes en la salida = más fuerza y menos velocidad** (reductor); al revés, multiplicador.
**Mismo módulo** en las dos o no engranan.

## Paso a paso

### 1. El generador

1. **Herramientas › Engranajes › Par de engranajes**. Deja los valores por defecto: Módulo `2`, Dientes `12` y `24`, Ángulo de
   presión `20`, Ancho `8`, Hélice `0`, Agujeros `5` y `5`, Juego `0.15`.
2. Mira el formulario: mientras cambias números enseña la **relación**, la **distancia entre ejes** y los **diámetros**. Y la **vista
   previa** se recalcula sola (250 ms después de tu último cambio). Pulsa **Aceptar**.

   *Resultado:* dos cuerpos, **Engranaje 1** (en el origen) y **Engranaje 2** (en X = 36,15), dentro del componente «Par de engranajes 1».
   Abre **Sólido › Parámetros**: están `modulo`, `dientes_1`, `dientes_2`, `juego`… y la distancia y el giro como **fórmulas** ligadas a
   ellos.
3. **Experimento:** pon `dientes_2` en `30`. La rueda 2 crece y se aleja sola (42,15 mm). Vuelve a `24`.

   > Esa es la gracia de un generador: **no dibujas, declaras**. Todo lo que depende de los dientes se recalcula.

### 2. La base y los ejes

Una rueda necesita un **eje** que la sujete. Aquí la base y los dos ejes son **un solo cuerpo fijo** (ejes de 4,6 mm en agujeros de 5).

4. **Caja** (**B**) en XY, **no centrada**: X `−20`, Y `−20`, Z `−4`, Ancho `76`, Fondo `40`, Alto `2`, **Cuerpo nuevo**. Nómbrala `Base`
   (su cara de arriba queda en Z = −2).
5. **Cilindro** (**Mayús+C**): X `0`, Y `0`, Z `−3`, Ø`4.6`, Alto `13` (llega a Z = 10), operación **Unir** (se funde con la base). Es el
   eje: Ø4,6 dentro de un agujero de Ø5 deja **0,2 mm por lado**.
6. Otro **Cilindro** igual en X `36.15`, Y `0`: el segundo eje, también **Unir**.
7. **Fija** `Base` (clic derecho › Fijar). Se mueve solo lo que está sin candado.

   > **Por qué Z −3 a 10:** la parte de eje **que se ve** va de Z = −2 (la cara de la base) a Z = 10, su **punto medio es Z = 4** y los
   > engranajes (Z de 0 a 8) tienen **el suyo en Z = 4**. Con las uniones sobre cilindros el marco está a media altura de cada cilindro:
   > si los dos medios coinciden, el engranaje **no salta** al unirse. (Los 2 mm de aire bajo el engranaje valen de arandela.)

### 3. Las uniones

8. **Unión** (**Mayús+J**), tipo **Giratoria**: cara **fija** = la **cara lateral del eje** del Engranaje 1 (el cilindro de Ø4,6, X = 0); cara
   **móvil** = la **cara cilíndrica del agujero** del Engranaje 1 (la de dentro, Ø5). **Distancia** `0`, **Ángulo** `0`.
9. Otra **Unión** giratoria igual para el **Engranaje 2** con el eje de X = 36,15.

   *Comprobado en una prueba automática:* tras las dos uniones los engranajes no se mueven (ni saltan) y no hay choques en reposo.

### 4. Que giren juntas: el enlace de movimiento

Las dos uniones son independientes: girar una no mueve a la otra. El **Enlace de movimiento** lo arregla con una **razón**.

10. **Sólido › Enlace de movimiento › Nuevo.** Añade como miembros las dos uniones:
    - la de la Engranaje 1, razón `1`;
    - la de la Engranaje 2, razón `−0.5` (la mitad de rápido: z₁ / z₂ = 12 / 24; y **negativa** porque gira al revés).
11. Mueve la **posición** del enlace a `90°`: el engranaje 1 gira 90° y la 2, **−45°**. Pulsa **▶ Animar**.

    *Resultado:* los dientes se meten uno en el hueco del otro, y la grande da una vuelta por cada dos de la pequeña.
12. **Interferencias… › A lo largo del giro de** tu enlace › **Revisar el giro**: no debe haber piezas pisándose (el juego de 0,15
    mm lo evita; la prueba automática lo comprueba a lo largo de 90° en 10 pasos). Si encuentra algo, anota el ángulo del peor momento.
13. Guarda como `15-par-de-engranajes.nuf`.

## Comprueba

- **Medir** (**I**) entre los dos ejes: 36,15 mm.
- Con la posición del enlace a 180°: el engranaje 1 media vuelta y el engranaje 2 un cuarto (−90°).
- Cambia `dientes_2` a `36` en Parámetros: ¿cuánto vale ahora la razón que habría que poner? Respuesta: `−1/3` (12/36).

## Imprimirlo

Cada rueda **tumbada** (cara plana sobre la cama): los dientes salen rectos y precisos. Imprime con 3 perímetros y relleno del
20 %. Si las ruedas se atascan, sube el **juego** a 0,2 en Parámetros.

## Reto

Haz un **tren de dos etapas**: añade una **Engranaje 3** de 12 dientes que comparta eje con el engranaje 2 (mismo Eje 2, encima de ella) y una
**Engranaje 4** de 24 dientes que engrane con ella. ¿Cuánto vale la relación total? (**1 : 4**.) ¿Y el sentido final? (el mismo que la
rueda 1: dos inversiones.) Pon el enlace con razones `1`, `−0,5`, `−0,5` y `+0,25`, comprueba y compáralo con tu cuenta.

**Anterior:** [Ejercicio 14](14-corredera-cola-de-milano.md) · **Siguiente:** [Ejercicio 16 · Cremallera y piñón](16-cremallera-y-pinon.md) · [Índice](README.md)
