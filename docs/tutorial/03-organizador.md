# Ejercicio 3 · Organizador con divisiones

**Nivel:** fundamentos · **Tiempo:** 25 min · **Herramientas:** Extruir, Redondeo, Vaciado, Caja, Patrón

Una bandeja de 80 × 50 × 30 mm con paredes de 2 mm, esquinas redondeadas y dos divisores que la parten en tres
compartimentos. Es un clásico para tornillos, cables o componentes. Aprendes a **vaciar** un bloque y a **añadir cuerpos
sencillos** con la herramienta Caja.

![Organizador terminado](img/e03-final.png)

## Medidas

| Qué | Valor |
|---|---|
| Exterior | 80 × 50 × 30 mm, esquinas verticales R6 |
| Paredes y fondo | 2 mm |
| Divisores | 2 mm de espesor, 22 mm de alto desde el fondo, en X = −13 y X = +13 |

## Paso a paso

### 1. El bloque

1. **Crear sketch** (**S**) en el **plano XY**. **Rectángulo por centro**: clic en el origen, `80` **Tab** `50` **Enter**.
   **Terminar sketch**.

![Sketch del bloque](img/e03-sketch.svg)

2. Clic dentro del rectángulo, **E**, **Distancia** `30`, acepta.

![Bloque extruido](img/e03-bloque.png)

### 2. Esquinas redondeadas

3. **Redondeo** (**F**): clic en las **cuatro aristas verticales**; **Radio** `6`. Acepta.

![Esquinas redondeadas](img/e03-redondeo.png)

### 3. Vaciar

4. **Vaciado** (**V**): haz clic en la **cara de arriba** del bloque (la que se quita para abrir la caja). **Espesor** `2`,
   hacia dentro (deja «Hacia fuera» sin marcar). Acepta.

   *Resultado:* una caja abierta por arriba con paredes y fondo de 2 mm, y esquinas interiores también redondeadas.

![Bloque vaciado](img/e03-vaciado.png)

### 4. Los divisores

5. **Caja** (**B**): elige el **plano XY** y marca **Centrada**. Pon: Posición **X** `-13`, **Y** `0`, **Z** `2`; Ancho
   `2`, Fondo `47`, Alto `22`; operación **Unir**. Acepta.

   > Se apoya en el fondo (Z = 2) y mide 47 de fondo, medio milímetro más que el hueco de 46, para meterse en las paredes
   > y que se unan sin dejar rendijas. **Posición Z** separa la caja del plano a lo largo de la normal.

6. **Patrón** (**Shift+A**): en «Cuerpo» elige **Operación: Caja** (la que acabas de crear), disposición **Lineal**, eje
   **X**, **cantidad** `2`, **distancia** `26`, operación **Unir**. Acepta.

   *Resultado:* un segundo divisor en X = +13.

   > Si la lista no ofrece la caja como operación, repite el paso 5 con X = `13`: el resultado es el mismo.

7. Guarda como `03-organizador.nuf`.

## Comprueba

- **Sección** (**Shift+S**), plano YZ: se ven las paredes de 2 mm, el fondo y los divisores un poco más bajos que el borde.
- **Medir** (**I**): la distancia entre las caras interiores de los divisores debe ser 24 (26 − 2).
- En **Parámetros** nada es obligatorio aquí, pero si quieres ir un paso más: crea `pared = 2` y escríbelo en el Vaciado.

## Reto

Haz un divisor que cruce a los otros en perpendicular, a lo largo de X (una Caja de Ancho `77`, Fondo `2`, Alto `22`;
piensa por qué mide 77 y no 76) y un **chaflán** (**Shift+F**) de 1 mm en el borde superior de las paredes. Pista: con un clic en la cara de
arriba se eligen todas sus aristas.

**Anterior:** [Ejercicio 2](02-escuadra-en-l.md) · **Siguiente:** [Ejercicio 4 · Pomo](04-pomo.md) · [Índice](README.md)
