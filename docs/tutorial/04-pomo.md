# Ejercicio 4 · Pomo con tornillo

**Nivel:** intermedio · **Tiempo:** 25 min · **Herramientas:** Línea con ángulo, Revolución, Redondeo, Agujero ciego, Sección

Un pomo para una perilla o un regulador: base ancha, cuello y una cabeza en forma de hongo, con un agujero ciego de Ø4 en la
base para un tornillo. Las piezas que giran sobre un eje (pomos, ruedas, tapones, vasos) se hacen con **Revolución**: se
dibuja la **mitad del corte** y se hace girar.

![Pomo terminado](img/e04-final.png)

## Medidas

| Qué | Valor |
|---|---|
| Base | Ø32 × 4 mm |
| Cuello | Ø16, de Z = 4 a Z = 14 |
| Cabeza | Ø30, de Z = 14 a Z = 24 |
| Redondeos | R3 en la cabeza (arriba y abajo), R2 en la base |
| Agujero | Ø4 × 10 mm de profundidad, desde abajo |

## Paso a paso

### 1. El perfil

1. **Crear sketch** (**S**) en el **plano XZ**. Recuerda: aquí el eje horizontal es X (será el **radio**) y el vertical es Z
   (la **altura**).
2. **Línea** (**L**): clic en el origen y teclea longitud y ángulo de cada tramo (**Tab** entre ellos, **Enter** para fijar):

   | Tramo | Longitud | Ángulo | Termina en (radio, altura) |
   |---|---|---|---|
   | 1 | 16 | 0° | (16, 0) |
   | 2 | 4 | 90° | (16, 4) |
   | 3 | 8 | 180° | (8, 4) |
   | 4 | 10 | 90° | (8, 14) |
   | 5 | 7 | 0° | (15, 14) |
   | 6 | 10 | 90° | (15, 24) |
   | 7 | 15 | 180° | (0, 24) |
   | 8 | 24 | 270° | (0, 0), el origen |

   El tramo 8 va **sobre el eje Z** (X = 0): será el eje de giro y queda como una línea del perfil.

![Perfil del pomo](img/e04-sketch.svg)

3. **Terminar sketch**.

### 2. Revolución

4. **Revolución** (**Shift+R**): haz clic en el perfil. En **Eje** elige el **eje Z del origen**, ángulo `360°`. Acepta.

   *Resultado:* el pomo, con las aristas vivas.

   > La revolución no puede cruzar el eje: el perfil debe quedar a un solo lado. Por eso se dibujó sólo la mitad derecha.

![Revolución del perfil](img/e04-revolucion.png)

### 3. Redondeos

5. **Redondeo** (**F**): clic en la **arista circular de arriba** de la cabeza y en la de **abajo de la cabeza** (la que está
   a Z = 14, Ø30). **Radio** `3`. Acepta.
6. Si quieres, otro Redondeo con las dos aristas circulares de la base, radio `2`.

### 4. El agujero para el tornillo

7. **Crear sketch** en el **plano XY** (la base del pomo está en Z = 0). Dibuja un **círculo** en el origen de Ø`4`.
   **Terminar sketch**.
8. **Agujero** (**H**): elige el sketch, **Simple**, Ø`4`, **Profundidad** `10` (sin «Atravesar todo»). El plano XY mira
   hacia +Z, y el agujero entra en contra de la normal, es decir hacia −Z: **activa «Al otro lado»** para que suba por el
   cuerpo. Acepta.

![Sección del pomo con el agujero](img/e04-seccion.png)

## Comprueba

- **Sección** (**Shift+S**), plano XZ o YZ: se ve el perfil completo y el agujero ciego en el centro de la base, que no
  llega a la cabeza.
- **Medir**: la distancia desde la base hasta el fondo del agujero es 10.
- Doble clic en la **Revolución** y cambia el ángulo a `270°`: sale un pomo con un cuarto cortado, útil para ver cómo se
  forma. Vuelve a `360°`.

## Reto

Haz **estrías** en el borde de la cabeza: un **Cilindro** (**Shift+C**) de Ø3 y 10 de alto a (X = 15, Y = 0) desde Z = 14, con
operación **Cortar**, y un **Patrón circular** de esa operación (cantidad 8, eje Z, 360°). Quedan 8 ranuras para agarrar el
pomo mejor.

**Anterior:** [Ejercicio 3](03-organizador.md) · **Siguiente:** [Ejercicio 5 · Soporte de celular](05-soporte-de-celular.md) · [Índice](README.md)
