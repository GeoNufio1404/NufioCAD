# Ejercicio 24 · El corazón del push-push

**Nivel:** mecanismos 4 · **Tiempo:** 80 min · **Herramientas:** Caja, Sketch con coordenadas, Extruir (Cortar), Cilindro, Mover, Interferencias, diseño por iteración

El mecanismo de los **bolígrafos retráctiles**, de las **guanteras de coche**, de las puertas de armario «de empujar» y de las cajas que se abren con
un toque: **pulsas una vez y se bloquea; pulsas otra y se suelta**. Dentro hay una **leva con forma de corazón**, un **pasador** y un **muelle**. Este ejercicio es
el **mecanismo solo**: entenderlo, dibujarlo y comprobar sus cinco posiciones. En el ejercicio 25 lo metes en una caja.

> **Qué está demostrado y qué no.** El recorrido del pasador se simuló: [`_generador/pushpush.py`](_generador/pushpush.py) (solo Python) y la prueba `nuf_tests "[t24]"` mueven un
> pasador de Ø1,7 a Ø2,0 por **este mismo dibujo** durante tres vueltas completas (pulsar, bloquear, pulsar, soltar) y el ciclo se repite sin atascarse, con la varilla recta o
> pivotando (28 mm o más). La prueba también construye la pieza con los pasos de abajo y comprueba que el pasador **cabe** en cada posición y **choca** donde no debe.
> **Lo que la simulación no sabe:** el **rozamiento** (el pasador resbala por las paredes inclinadas solo si el plástico no lo frena: las pendientes de este dibujo son de 23° a 39°, y
> resbalan con un coeficiente de rozamiento de hasta 0,42; el PLA contra el acero está en 0,2–0,35) ni la **elasticidad** de la varilla. Por eso sigue habiendo una pieza de prueba por imprimir (tabla «Afinar»).

![La pieza con su ranura y el pasador (sin la tapa)](img/e24-bloque.png)

## Cómo funciona

Tres piezas: el **émbolo** (lleva la ranura grabada), el **pasador** (la punta de una varilla fijada a la carcasa) y el **muelle** (empuja el émbolo hacia fuera). Al pulsar, el
émbolo se mete; como el pasador no se mueve, **dentro de la ranura el pasador sube** (visto desde el émbolo). Lo único que mueve al pasador **de lado** son las **paredes inclinadas**: él solo
sigue la pared mientras el émbolo lo empuja. Con un solo dibujo plano, de profundidad uniforme, el **corazón** lo obliga a dar una vuelta
completa a su alrededor en **dos pulsaciones**:

![La ranura (naranja), la isla en forma de corazón (blanca) y el camino del pasador](img/e24-corazon.svg)

| Estado | Qué has hecho | Dónde está el pasador (v, u) |
|---|---|---|
| ① suelto | nada: el muelle empuja el émbolo hasta que el pasador topa con el **suelo** de la ranura | abajo a la izquierda (−0,1; −4,3) |
| ② a tope | **primera pulsación**: el pasador sube por el carril de la izquierda; el **techo inclinado** de la izquierda lo empuja hacia la derecha hasta la esquina del techo plano | arriba (12,4; −1,8) |
| ③ bloqueado | **sueltas**: el pasador baja, cae sobre la ladera del lóbulo izquierdo y resbala hasta la **hendidura**; el muelle lo mantiene ahí | en la hendidura (8,15; 0): **bloqueado** |
| ④ a tope | **segunda pulsación**: sale de la hendidura hacia arriba y el **techo inclinado** de la derecha lo empuja, por encima del lóbulo derecho, hasta el carril de la derecha | arriba a la derecha (12,4; 4,05) |
| ⑤ → ① | **sueltas**: baja por el carril de la derecha hasta el **suelo inclinado**, que lo lleva por debajo de la punta del corazón hasta el reposo | por el camino (2,4; 0,5) y de ahí a ① |

El «clic» del bloqueo es el **escalón de 4,25 mm** entre ② y ③: al soltar, el émbolo vuelve esos milímetros hacia fuera y se queda ahí, y eso es lo que notas.

### El pasador tiene que poder moverse de lado

Como el émbolo solo se mueve **de adelante atrás**, el que se desplaza **de lado** (u) es el **pasador**: va en la punta de una **varilla que pivota** o se flexiona (un alambre de
Ø1,75 con un extremo sujeto y la punta doblada hacia la ranura). Al ser flexible, la punta se desvía y sigue la pared. En el CAD lo representamos con el cilindro de la punta y colocamos sus posiciones con **Mover**;
la varilla real la haces con un trozo de filamento o de alambre de acero. Al pivotar, la punta recorre un **arco** y no una recta: con una varilla de **28 mm o más** esa diferencia
(menos de 0,35 mm) no afecta al ciclo —la prueba lo comprueba—; con una más corta, sí.

### Qué hace cada pared

Esto es lo importante para **diseñar el tuyo**:

1. **El suelo inclinado** (de la esquina de abajo a la izquierda a la de abajo a la derecha, pendiente 0,52): cuando el pasador baja por el carril de la derecha, esta pared lo **desvía hacia la izquierda**, por debajo de la punta del corazón, hasta el reposo.
2. **El techo inclinado de la izquierda** (pendiente 0,6): al pulsar, empuja al pasador hacia la derecha hasta que queda **encima de la ladera** del lóbulo izquierdo, no del carril.
3. **La hendidura** (el vértice de arriba del corazón): es donde se queda retenido el pasador. Su profundidad (4,25 mm bajo el tope) es el escalón de bloqueo.
4. **El techo inclinado de la derecha** (pendiente 0,42), que empieza **a la derecha** de la pared vertical del hueco del techo izquierdo: al pulsar desde la hendidura, empuja al pasador hacia la derecha, por encima del lóbulo derecho, hasta el carril de la derecha. Por eso la pared vertical está unas décimas a la izquierda de la hendidura: si estuviera encima, el pasador se desviaría hacia el hueco izquierdo.
5. **Los lóbulos** (las dos «orejas» del corazón): sus laderas lo llevan hacia la hendidura al soltar. El derecho no lo hace porque el pasador, después del techo derecho, baja por **fuera** de él.

> No hace falta ningún escalón de profundidad: el corazón de la ranura es plano. Los **escalones de profundidad** que usan algunos diseños sirven para impedir que el pasador vuelva sobre sus pasos con
> paredes menos inclinadas; aquí lo impiden las propias pendientes (todas hacen que, al invertir el movimiento, el pasador siga otro camino).

## Medidas

| Qué | Valor |
|---|---|
| Émbolo | 26 × 24 × 6 mm |
| Pasador | Ø1,75 (filamento) o Ø1,8; **entre Ø1,7 y Ø2,0** funciona; con Ø1,6 o con Ø2,3 se atasca |
| Ranura | profundidad 1,6 (la misma en todo el dibujo); holgura de 0,1 mm por lado alrededor de la pista del pasador |
| Recorrido total | 12,5 mm (de −0,1 a 12,4); bloqueo a 8,15 mm |
| Varilla del pasador | pivotante o flexible, **28 mm o más** |
| Muelle | compresión, Ø6 × 20 mm (de ferretería) |

## Paso a paso

En el sketch, la **X** del dibujo es el **recorrido** del émbolo (la «v» de la tabla) y la **Y** es el lado (la «u»). Los puntos de abajo ya están en el orden **(X, Y) = (v, u)**: tecléalos tal cual.

### 1. El émbolo

1. **Caja** (**B**), XY, no centrada: X `−8`, Y `−12`, Z `0`, Ancho `26`, Fondo `24`, Alto `6`, **Cuerpo nuevo** (`Émbolo`). *Resultado:* un bloque; su cara de arriba (Z = 6) es donde se graba la ranura.

### 2. El contorno exterior de la ranura

2. **Crear sketch** (**S**) en la **cara de arriba** del émbolo. Con **Línea** (**L**) dibuja el polígono **exterior** (cierra el último punto con el primero). Para cada punto
   teclea las coordenadas (X, Y):

   | Punto | X (v) | Y (u) |
   |---|---|---|
   | 1 | −1.0 | −5.75 |
   | 2 | −1.0 | −4.06 |
   | 3 | 4.1 | 5.75 |
   | 4 | 13.4 | 5.75 |
   | 5 | 13.4 | 4.1 |
   | 6 | 11.43 | −0.6 |
   | 7 | 13.4 | −0.6 |
   | 8 | 13.4 | −1.88 |
   | 9 | 11.08 | −5.75 |

   *Resultado:* un polígono con el **fondo plano** a la izquierda y un **suelo inclinado** (1→3) que sube hasta la derecha; arriba, el **techo**: un tramo plano a la derecha (4→5), el techo inclinado de la derecha (5→6), una pared vertical (6→7), un hueco plano (7→8) y el techo inclinado de la izquierda (8→9).

### 3. La isla en forma de corazón

3. En el **mismo sketch**, dibuja la **isla**, un polígono de 8 puntos **dentro** del contorno:

   | Punto | X (v) | Y (u) | | Punto | X (v) | Y (u) |
   |---|---|---|---|---|---|---|
   | 1 | 3.6 | 0 | | 5 | 7.0 | 0 |
   | 2 | 6.0 | 3.0 | | 6 | 8.6 | −2.0 |
   | 3 | 7.6 | 2.9 | | 7 | 7.6 | −2.9 |
   | 4 | 8.6 | 2.0 | | 8 | 6.0 | −3.0 |

   *Resultado:* un corazón con la **hendidura** hacia arriba (v = 7) y la **punta** hacia abajo (v = 3,6), como en la figura. Termina el sketch.
4. Selecciona la **región entre el contorno y la isla** (la franja naranja de la figura) y **Extruir › Cortar**, **Distancia** `1.6` (hacia dentro del émbolo).

### 4. Pasador y muelle

5. **Pasador:** **Cilindro** Ø`1.75`, centro en **X `−0.1`, Y `−4.3`** (estado ①: v = −0,1, u = −4,3), Z `4.6`, Alto `4.4` (**Cuerpo nuevo**, `Pasador`). Entra 1,4 mm en la ranura (el fondo está en Z = 4,4) y asoma por arriba.
6. **Alojamiento del muelle** en el otro extremo del émbolo: **Cilindro** Ø`6.4`, centro (X `−8`, Y `0`), Z `1`, Alto `4`, **Cortar** (un agujero de 4 mm donde asienta el muelle).

### 5. Comprobar las cinco posiciones

El «recorrido» es la posición del pasador respecto del émbolo. Con **Mover** (**Mayús+G**) recoloca el `Pasador` por su centro (X es el recorrido, Y el lado):

| Estado | Pasador en (X, Y) = (v, u) | Qué hace |
|---|---|---|
| ① | `−0.1`, `−4.3` | reposo, contra el suelo |
| ② | `12.4`, `−1.8` | a tope, en la esquina del techo izquierdo |
| ③ | `8.15`, `0` | **en la hendidura**: bloqueado |
| ④ | `12.4`, `4.05` | a tope, ya en el carril de la derecha |
| ⑤ | `2.4`, `0.5` | bajando por debajo de la punta del corazón |

7. **Interferencias…** entre el `Émbolo` y el `Pasador` en cada estado: en los estados **de la tabla**, **no** debe haber volumen común (el pasador está dentro de la ranura). Si en
   alguno hay, el pasador está en un sitio donde hay material: la ranura no pasa por ahí. Prueba también **(5, 0)** (dentro de la isla), **(−3, 0)** (fuera del contorno) y **(12.4, 0)** (debajo de la hendidura, a tope: el techo inclinado cierra el paso recto): ahí **sí** debe chocar.
8. Guarda como `24-corazon-push-push.nuf`.

## Afinar con una pieza de prueba

Imprime el émbolo **boca arriba** (la ranura hacia arriba) y prueba con un trozo de varilla de 1,75 mm sujeto con los dedos, **dejándolo libre de lado** (que se pueda mover como lo haría la varilla pivotante):

| Síntoma | Arreglo |
|---|---|
| El pasador se queda parado en una pared inclinada (no resbala) | es el rozamiento: pule o lubrica la pared, o sube la pendiente (techo derecho 0,42 → 0,6, suelo 0,52 → 0,7) |
| No cae en la hendidura | sube la hendidura (más escalón de bloqueo) o empina las dos laderas de los lóbulos |
| No se suelta al pulsar la segunda vez | alarga el recorrido (12,4 → 13) o empina el techo inclinado de la derecha |
| El pasador se sale de la ranura | sube la profundidad a 2 y usa una varilla más larga |
| Pulsa con mucha fuerza | muelle más blando; ranura 0,1 más ancha por lado (y comprueba el ciclo en `pushpush.py`) |

Cambia un solo número cada vez y anótalo: es **iteración**, la forma real de diseñar mecanismos pequeños. Y **antes de imprimir**, cambia el mismo número en `pushpush.py` (las listas `CONTORNO` y `CORAZON`) y ejecuta `python pushpush.py`: tarda un segundo y dice si el ciclo sigue funcionando.

## Comprueba

- ¿Cuántos estados de reposo estables tiene? **Dos**: ① (suelto) y ③ (bloqueado).
- ¿Qué pasa si lo pulsas a medias? Que no llega al techo inclinado (a unos 10,8 mm de recorrido) y, al soltar, vuelve a ① sin bloquear. Hay que pulsar «hasta el fondo».
- ¿Cuánto vale el escalón de bloqueo? 12,4 − 8,15 = **4,25 mm**.
- ¿Por qué al soltar la segunda vez el pasador no vuelve a la hendidura? Porque, al subir, el techo derecho lo dejó **a la derecha de la cresta** del lóbulo derecho, en el carril de la derecha.

## Reto

Dibuja el corazón **más grande** (todo × 1,5 en el recorrido) para tener **más carrera** (18,6 mm de recorrido y 12 mm de bloqueo) y compara la sensación; después comprueba con `pushpush.py` que el ciclo se cierra. Y piensa: ¿cómo cambiarías la ranura para que
el mecanismo tuviera **tres** estados (suelto / medio / a tope) en vez de dos?

**Anterior:** [Ejercicio 23](23-cajon-con-cremallera.md) · **Siguiente:** [Ejercicio 25 · Caja push-push](25-caja-push-push.md) · [Índice](README.md)
