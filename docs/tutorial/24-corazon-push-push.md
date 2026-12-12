# Ejercicio 24 · El corazón del push-push

**Nivel:** mecanismos 4 · **Tiempo:** 80 min · **Herramientas:** Caja, Sketch con coordenadas, Extruir (Cortar), Cilindro, Mover, Interferencias, diseño por iteración

El mecanismo de los **bolígrafos retráctiles**, de las **guanteras de coche**, de las puertas de armario «de empujar» y de las cajas que se abren con
un toque: **pulsas una vez y se bloquea; pulsas otra y se suelta**. Dentro hay una **leva con forma de corazón**, un **pasador** y un **muelle**. Este ejercicio es
el **mecanismo solo**: entenderlo, dibujarlo y comprobar sus cinco posiciones. En el ejercicio 25 lo metes en una caja.

> **Aviso honesto.** El camino del pasador alrededor del corazón lo deciden **paredes inclinadas muy pequeñas**, y su comportamiento real depende del material, del
> pasador y del muelle. Lo que construyes aquí es una **primera versión razonada**; se **afina imprimiendo** una pieza de prueba (un bloque de 26 × 24 mm, 15 minutos). Aprender
> a iterar es parte del ejercicio. La idea general está descrita en muchas patentes de «push-push latch»: una **ranura cerrada** con una leva en forma de corazón por la que
> pasa un pasador que se queda en una de dos posiciones de reposo.

> ⚠️ **Ejercicio experimental: la geometría se construye, pero el movimiento del pasador NO está demostrado.**
> **Lo que sí se comprobó** (prueba automática `[t24]`): el émbolo, la ranura (contorno menos isla), el nicho y el pasador se construyen con los pasos de abajo; en las cinco
> posiciones de la tabla el pasador **cabe** en la ranura sin pisar material, y en una posición dentro de la isla o fuera del contorno **sí** choca.
> **Lo que NO se comprobó (y es lo que de verdad hace falta):** que el pasador **se desvíe** de un carril al otro. Una simulación plana (pasador como disco de Ø1,8, paredes
> sin rozamiento) con **este dibujo** dice que el pasador **solo sube y baja por el mismo carril** (u = −7,6) y nunca llega al nicho: en un push-push real lo desvían las
> **paredes inclinadas combinadas con escalones de profundidad** (rampas de una sola dirección) y un pasador con holgura lateral, y eso este dibujo todavía no tiene. Trátalo como
> punto de partida para **imprimir y ajustar** (tabla «Afinar»), no como un diseño validado. Queda anotado en la hoja de ruta (categoría Z).

![La pieza con su ranura y el pasador (sin la tapa)](img/e24-bloque.png)

## Cómo funciona

Tres piezas: el **émbolo** (lleva la ranura grabada), el **pasador** (fijo a la carcasa, un trozo de varilla) y el **muelle** (empuja el émbolo hacia fuera). Al pulsar, el
émbolo se mete; como el pasador no se mueve, **dentro de la ranura el pasador sube** (visto desde el émbolo). El **corazón** (la isla blanca) lo obliga a dar una vuelta
completa alrededor de sí mismo en **dos pulsaciones**:

![La ranura (naranja) y la isla en forma de corazón (blanca)](img/e24-corazon.svg)

| Estado | Qué has hecho | Dónde está el pasador |
|---|---|---|
| ① suelto | nada: el muelle empuja el émbolo fuera | abajo a la izquierda (recorrido 0) |
| ② a tope | **primera pulsación**: metes el émbolo hasta el fondo | arriba a la izquierda (recorrido 11,5) |
| ③ cerrado | **sueltas**: el muelle sube el émbolo un poco y la **muesca** del corazón retiene el pasador | en la hendidura del corazón (recorrido 8,2): **bloqueado** |
| ④ a tope | **segunda pulsación**: vuelves a meter el émbolo | arriba, al otro lado de la hendidura |
| ⑤ suelto | **sueltas**: el pasador baja por el otro lado y vuelve a ① | abajo a la derecha, y de ahí a ① |

El «clic» del bloqueo es el **escalón de 3,3 mm** entre ② y ③: la cara se queda **3,3 mm más afuera** que a tope, y esos milímetros son los que notas al soltar.

### El pasador tiene que poder moverse de lado

Mira la tabla: el pasador pasa de la columna izquierda (u = −7,6) a la hendidura (u = 0) y a la derecha (u = +7,6). Como el émbolo solo se mueve **de adelante atrás**, el
que se desplaza **de lado** es el **pasador**: va en la punta de una **varilla acodada que pivota** (un alambre de 1,75 mm con un extremo metido en un agujero y la punta
doblada hacia la ranura). Al ser flexible, la punta se desvía y sigue la pared. En el CAD lo representamos con el cilindro de la punta y colocamos sus posiciones con **Mover**;
la varilla real la haces con un trozo de filamento o de alambre de acero. (Al pivotar, la punta recorre un **arco** y no una recta: esa pequeña diferencia es otra cosa que se afina imprimiendo.)

### Qué hace cada pared

Esto es lo importante para **diseñar el tuyo**:

1. **Los dos lóbulos del corazón** (las dos «orejas» de arriba): sus lados inclinados **empujan** al pasador hacia la hendidura cuando el muelle lo baja.
2. **La hendidura** (el vértice de arriba del corazón): es el **nicho** donde se queda retenido el pasador. Su profundidad (3,3 mm bajo el tope) es la carrera de «bloqueo».
3. **La punta de abajo del corazón**: separa el camino de subida del de bajada.
4. **La esquina inclinada de abajo a la derecha** del contorno exterior: guía al pasador de vuelta, por debajo de la punta, a la posición de reposo.
5. **Los escalones del fondo** (más profundo en el nicho y en las salidas): impiden que el pasador **vuelva sobre sus pasos**. Un camino en bucle solo funciona **en un sentido** gracias a ellos.

## Medidas (primera versión)

| Qué | Valor |
|---|---|
| Émbolo | 26 × 24 × 6 mm |
| Pasador | Ø1,8 (varilla o filamento) |
| Ranura | profundidad 1,6; nicho 2,2 (0,6 más) |
| Recorrido total | 11,5 mm; bloqueo a 8,2 mm |
| Muelle | compresión, Ø6 × 20 mm (de ferretería) |

## Paso a paso

En el sketch, la **X** del dibujo es el **recorrido** del émbolo (la «v» de la tabla) y la **Y** es el lado (la «u»). Las coordenadas están en (u, v); **tú escribes (v, u)** (intercambiadas).

### 1. El émbolo

1. **Caja** (**B**), XY, no centrada: X `−8`, Y `−12`, Z `0`, Ancho `26`, Fondo `24`, Alto `6`, **Cuerpo nuevo** (`Émbolo`). *Resultado:* un bloque; su cara de arriba (Z = 6) es donde se graba la ranura.

### 2. El contorno exterior de la ranura

2. **Crear sketch** (**S**) en la **cara de arriba** del émbolo. Con **Línea** (**L**) dibuja el polígono **exterior** (cierra el último punto con el primero). Para cada punto
   teclea las coordenadas (v, u):

   | Punto | v (X) | u (Y) |
   |---|---|---|
   | 1 | −1.2 | −8.8 |
   | 2 | −1.2 | 2.0 |
   | 3 | 3.0 | 8.8 |
   | 4 | 12.4 | 8.8 |
   | 5 | 12.4 | −8.8 |

   *Resultado:* un pentágono: un rectángulo con **la esquina de abajo a la derecha cortada en diagonal** (la pared 4 de la lista).

### 3. La isla en forma de corazón

3. En el **mismo sketch**, dibuja la **isla**, un polígono de 12 puntos **dentro** del contorno:

   | Punto | v (X) | u (Y) | | Punto | v (X) | u (Y) |
   |---|---|---|---|---|---|---|
   | 1 | 7.2 | 0 | | 7 | 2.8 | 0 |
   | 2 | 8.6 | 1.2 | | 8 | 4.4 | −4.4 |
   | 3 | 9.2 | 3.2 | | 9 | 6.0 | −5.4 |
   | 4 | 8.0 | 5.0 | | 10 | 8.0 | −5.0 |
   | 5 | 6.0 | 5.4 | | 11 | 9.2 | −3.2 |
   | 6 | 4.4 | 4.4 | | 12 | 8.6 | −1.2 |

   *Resultado:* un corazón con la **hendidura** hacia arriba (en v ≈ 7,2) y la **punta** hacia abajo (v = 2,8), como en la figura. Termina el sketch.
4. Selecciona la **región entre el contorno y la isla** (la franja naranja de la figura) y **Extruir › Cortar**, **Distancia** `1.6` (hacia dentro del émbolo).
5. **El nicho:** otra **Caja** en **Cortar**: v de `7.2` a `9.6`, u de `−1.2` a `1.2`, desde la cara de arriba hacia abajo `2.2` de profundidad total (es decir, **0,6 más** que la ranura). Es el escalón que retiene el pasador.

### 4. Pasador y muelle

6. **Pasador:** **Cilindro** Ø`1.8`, centro en **X `0`, Y `−7.6`** (estado ①: v = 0, u = −7,6), Z `3`, Alto `6` (**Cuerpo nuevo**, `Pasador`). Entra 1,6 mm en la ranura.
7. **Alojamiento del muelle** en el otro extremo del émbolo: **Cilindro** Ø`6.4`, centro (X `−8`, Y `0`), Z `1`, Alto `4`, **Cortar** (un agujero de 4 mm donde asienta el muelle).

### 5. Comprobar las cinco posiciones

El «recorrido» lo da el movimiento del émbolo respecto del pasador. Con **Mover** (**Mayús+G**) desplazas el **Émbolo** en X lo que corresponda (el pasador es fijo):

| Estado | Mover el émbolo en X | Pasador respecto de la ranura |
|---|---|---|
| ① | `0` | (v 0, u −7,6) |
| ② | `−11.5` | (11,5; −7,6)… y deslizándose hacia la hendidura |
| ③ | `−8.2` | (8,2; 0): **en el nicho** |
| ④ | `−11.5` | (11,5; +1,2): al otro lado |
| ⑤ | `−4` | (4; +7,6): bajando por el lado derecho, justo sobre la pared inclinada que lo devuelve a ① |

8. **Interferencias…** entre el `Émbolo` y el `Pasador` en cada estado: en los estados **de la tabla**, **no** debe haber volumen común (el pasador está dentro de la ranura). Si en
   alguno hay, el pasador está en un sitio donde hay material: la ranura no pasa por ahí.
9. Guarda como `24-corazon-push-push.nuf`.

## Afinar con una pieza de prueba

Imprime el émbolo **boca arriba** (la ranura hacia arriba) y prueba con un trozo de varilla de 1,75 mm sujeto con los dedos:

| Síntoma | Arreglo |
|---|---|
| El pasador no cae en el nicho | haz el nicho más profundo (0,8) o empina el lado de la hendidura |
| No se suelta al pulsar la segunda vez | alarga el recorrido (12,4 → 13) o suaviza el escalón de salida |
| El pasador se sale de la ranura | sube la profundidad a 2 y usa una varilla más larga |
| Pulsa con mucha fuerza | muelle más blando; ranura 0,2 más ancha |

Cambia un solo número cada vez y anótalo: es **iteración**, la forma real de diseñar mecanismos pequeños.

## Comprueba

- ¿Cuántos estados de reposo estables tiene? **Dos**: ① (suelto) y ③ (bloqueado).
- ¿Qué pasa con el pasador si lo pulsas a medias? Que **no llega** al estado ② y, al soltar, vuelve a ① sin bloquear. Hay que pulsar «hasta el fondo».
- ¿Cuánto vale el escalón de bloqueo? 11,5 − 8,2 = **3,3 mm**.

## Reto

Dibuja el corazón **más grande** (todo × 1,5 en el recorrido) para tener **más carrera** (17 mm de recorrido y 12 mm de bloqueo) y compara la sensación. Y piensa: ¿cómo cambiarías la ranura para que
el mecanismo tuviera **tres** estados (suelto / medio / a tope) en vez de dos?

**Anterior:** [Ejercicio 23](23-cajon-con-cremallera.md) · **Siguiente:** [Ejercicio 25 · Caja push-push](25-caja-push-push.md) · [Índice](README.md)
