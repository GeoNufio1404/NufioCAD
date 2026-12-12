# Ejercicio 22 · Caja con bisagra y clips

**Nivel:** mecanismos 3 · **Tiempo:** 55 min · **Herramientas:** generador **Caja con tapa** (bisagra y clips), Eje de construcción, **Mover alrededor de un eje**, Interferencias, Cortar

Una caja de verdad con **tapa que se abre y se cierra**: bisagra atrás y dos **clips** que la cierran con un «clic». Es el ejercicio 13 (la bisagra)
y el 14 (el ajuste) **combinados dentro de una pieza** y, sobre todo, la primera vez que ves un mecanismo **impreso en su sitio**, de una sola vez, sin montar
nada. El generador hace el trabajo difícil; tú aprendes **cómo está hecho**, a **moverlo** en el CAD y a **comprobarlo**.

![Caja cerrada, con la bisagra atrás y los clips a los lados (ilustración aproximada)](img/e22-cerrada.png)

## Cómo funciona

**La bisagra.** Tres **nudillos** a lo largo del borde de atrás: **dos de la caja** y **uno de la tapa** entre ellos, con **0,4 mm de aire**. Un **pasador de filamento**
de 1,75 mm los cruza por un agujero de 2,05 mm. Está **por fuera** de la pared (el eje queda a «Ø/2 − 1» de la cara exterior) para que los nudillos no entren en la
caja, y la tapa llega a su nudillo por un **puente** (un trozo que baja de la placa).

**Los clips.** Una **lengüeta** del plástico que sale de la tapa, baja por fuera de la caja y termina en un **gancho**. La caja lleva un **resalte** de 1 mm. Al
cerrar, la lengüeta se **dobla** un poco (el plástico es flexible), pasa el resalte y **vuelve a su sitio**, quedando el gancho justo debajo: ya no se abre sola.
Es el **ajuste a presión** (*snap-fit*), el mismo de las tapas de las cajas de plástico.

![Abierta a 100° (ilustración aproximada)](img/e22-abierta.png)

| Parte | Valor del generador |
|---|---|
| Nudillos | Ø7 (parámetro `bisagra_diametro`), 3 en 40 mm (`bisagra_largo`) |
| Pasador | 1,75 mm (`bisagra_pasador`); agujero de 2,05 |
| Aire entre nudillos | 0,4 mm |
| Tapa sobre la caja | 0,2 mm de aire |
| Clips | 10 mm de ancho (`clip_ancho`), lengüeta de 8 mm (`clip_largo`), resalte de 1 mm |

## Paso a paso

### 1. El generador

1. **Herramientas › Cajas › Caja con tapa**. Valores: **Forma** Rectangular, Ancho `100`, Fondo `60`, Alto `40`, Pared `2`, Base `2`, Radio de esquinas `3`, Grosor de la tapa `2`,
   **Cierre** Labio a presión, **Bisagra** «Bisagra atrás (con pasador de filamento)» con nudillos Ø`7`, largo `40` y pasador `1.75`, **Clips** «2 clips en los lados», ancho `10`, largo `8`.
   La bisagra no puede ser más larga que el **ancho − 6**: aquí 40 ≤ 94 ✔.
2. **Aceptar**. *Resultado:* dos cuerpos, **Caja** y **Tapa**, con la tapa **cerrada sobre la caja** (a 0,2 mm), no al lado como en una caja sin bisagra.
3. Lee el **historial**: «Caja: nudillo 1», «Caja: nudillo 2», «Caja: hueco del nudillo de la tapa», «Caja: hueco del puente de la tapa», «Tapa: puente de la bisagra»,
   «Tapa: nudillo» y el agujero del pasador. Son las piezas que describimos arriba, cada una ligada a los parámetros (`bisagra_diametro`…): cámbialos en
   **Parámetros** y todo se rehace.

### 2. Abrirla en el CAD

La tapa no tiene una «unión» con la caja (es una sola impresión), pero puedes **girarla alrededor del eje de la bisagra** para ver cómo se abre. El eje del generador
es una recta a lo largo de **X**, en **Y = 32,5** y **Z = 36,5** (lo muestra el agujero del pasador); se construye como el cruce de dos planos:

4. **Plano** (Sólido › Plano): base «Plano XZ», distancia `−32.5` (en este plano la normal apunta a −Y, así que una distancia negativa lo deja en **Y = +32,5**). Y otro
   **Plano**: base «Plano XY», distancia `36.5` (Z = 36,5).
5. **Eje** (Sólido › Eje): elige los **dos planos** que acabas de hacer. Queda una recta a lo largo de X por (Y 32,5; Z 36,5): llámala `Eje bisagra`.
6. **Mover** (**Mayús+G**): cuerpo **Tapa**, **Girar alrededor del eje** `Eje bisagra`, ángulo `100°`. *Resultado (comprobado):* la tapa se abre hacia **arriba y hacia atrás**, como
   una puerta. Si pones `−100°` la tapa **baja** y se hunde en la caja.
7. **Interferencias…** entre `Caja` y `Tapa`, probando varios ángulos (comprobado en una prueba automática):

   | Ángulo de la tapa | ¿Se pisan? |
   |---|---|
   | `0°` (cerrada) | no |
   | `+10°`, `+20°`, `+30°` | **sí, un poco** (27–54 mm³): el **labio** de la tapa roza la pared de atrás de la caja porque el eje de giro queda fuera de la pared |
   | `+45°`, `+60°`, `+100°`, `+120°` | no: ya abre libre |
   | `−20°` | sí, mucho (≈ 530 mm³): la tapa se hunde en la caja |

   Lo que significa: con esta bisagra la tapa **se abre con un pequeño roce** entre unos 5° y 40° (el plástico del labio cede; en una impresión real se nota como un
   «clic» suave) y, abierta, queda libre. Si quieres abrirla **sin roce**, aleja el eje de la pared (parámetro de la bisagra) o redondea el labio de atrás.
8. Vuelve la tapa a su sitio: quita el Mover (o ponle `0°`).

### 3. Retocar el diseño: una muesca para abrir

Para abrir con la uña, necesitas un hueco en el borde de la tapa, al **lado contrario** de la bisagra (delante).

9. **Cilindro** (**Mayús+C**) en el plano XY: X `0`, Y `−30`, Z `40.1`, Ø`16`, Alto `4`, Operación **Cortar**. Empieza en Z = 40,1 (por encima del borde de la caja, que llega a 40)
   para **no cortar la caja**: un corte afecta a todo lo que toca. Hace una media luna en el borde delantero de la **placa** de la tapa (Z de 40,2 a 42,2).
10. **Redondeo** (**F**) de las aristas de la muesca: radio `1`.

### 4. Probar los clips

11. Mira la lengüeta de un clip y el resalte de la caja: el gancho de la lengüeta queda **justo debajo** del resalte. **Medir** (**I**) cuánto se solapan en vertical
    (la lengüeta debe doblarse ≈ 1 mm para pasar).
12. **Interferencias** con la tapa cerrada: no debe haber volumen común (comprobado) (el gancho está **debajo** del resalte, no dentro). Si algo sale, el gancho tiene que subir o bajar unas décimas.
13. Cambia `clip_largo` de 8 a 12 en Parámetros: la lengüeta es más larga y por eso **más blanda**. A más largo, menos fuerza y más flexión (una lengüeta de 4 mm saltaría o se
    rompería).
14. Guarda como `22-caja-bisagra.nuf`.

## Comprueba

- ¿Qué pasa si el pasador mide 1,75 pero el agujero **también**? Que no gira. Por eso el generador suma **0,3**.
- Con la caja de 100 mm de ancho, ¿cuánto vale `bisagra_largo` como máximo? 94 (ancho − 6).
- ¿A partir de qué ángulo deja de rozar la tapa? Con el generador por defecto, a los **45°** (en 10°, 20° y 30° roza); anótalo para tu caja.

## Imprimirla

La caja se imprime **con el fondo en la cama** y la tapa **cerrada** sobre ella (así sale del generador): los 0,2 mm de aire de la tapa y los 0,4 de los nudillos
la separan. Luego, **rompe con cuidado** las uniones finas, y pasa el **filamento de 1,75 mm** por el agujero de la bisagra. Imprime en **PETG** o **PLA**: las lengüetas de PLA
son frágiles; PETG aguanta cientos de aperturas. Si se pega, sube el aire (parámetro de la bisagra).

## Reto

**Cierre magnético.** Quita los clips y añade en la tapa y en el borde de la caja, al frente, un **hueco de Ø6 × 2** para un imán de neodimio cada uno. Calcula la **fuerza**:
dos imanes de Ø6 × 2 dan ~0,6 kg de tracción: ¿basta para una tapa de 40 g? Después diseña un **tope** para que la tapa **no pase de 110°**: un taco en la parte de atrás de la caja.

**Anterior:** [Ejercicio 21](21-tren-planetario.md) · **Siguiente:** [Ejercicio 23 · Cajón con cremallera y manivela](23-cajon-con-cremallera.md) · [Índice](README.md)
