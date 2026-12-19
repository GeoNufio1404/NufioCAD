# Ejercicio 21 · Tren planetario

**Nivel:** mecanismos 3 · **Tiempo:** 60 min · **Herramientas:** generador **Tren planetario**, Reabrir un generador, Navegador, Enlace de movimiento, Interferencias (revisar el giro), Sección

El **tren planetario** (o epicicloidal) es el mecanismo de las cajas de cambio automáticas, de los reductores de los taladros a batería
y de los «spinners»: un engranaje **solar** en el centro, **planetas** a su alrededor y una **corona** (un engranaje con los dientes hacia dentro)
que los rodea. Es el ejemplo perfecto de un mecanismo con **tres entradas posibles**. En este ejercicio el generador **hace el montaje
completo** (uniones y enlace incluidos) y tú aprendes a **leerlo**, a **comprobarlo** y a **calcular sus tres modos**.

![Tren planetario: sol, tres planetas, corona y portasatélites](img/e21-final.png)

## Cómo funciona

Hay **tres elementos que giran sobre el mismo eje**: el **sol** (centro), el **portasatélites** (la placa que sujeta los ejes de los planetas) y la
**corona**. Los planetas engranan a la vez con el sol y con la corona. Si **fijas uno** de los tres, los otros dos quedan ligados por una razón:

| Elemento fijo | Entrada → salida | Razón (con 12 dientes en el sol y 36 en la corona) | Para qué |
|---|---|---|---|
| **Corona** | sol → portasatélites | **1 : 4** (0,25 vueltas del portasatélites), mismo sentido | reductor (taladros) |
| **Portasatélites** | sol → corona | **−1/3** (gira al revés y 3 veces más despacio) | inversor |
| **Sol** | portasatélites → corona | **4/3 = 1,33** (la corona va más deprisa) | multiplicador |

Todo sale de una sola ecuación, la **fórmula de Willis**, con z = dientes y ω = velocidad de giro:

> **ω_sol · z_sol + ω_corona · z_corona = ω_portasatélites · (z_sol + z_corona)**

Con la corona fija (ω_corona = 0): ω_portasatélites = z_sol / (z_sol + z_corona) · ω_sol = 12 / 48 = **0,25**.

**Montaje: las condiciones.** La corona debe tener `z_sol + 2 · z_planeta` dientes (12 + 2·12 = **36**), y para que los planetas engranen **todos a la vez**,
`(z_sol + z_corona) ÷ nº de planetas` debe ser un **entero** (48 ÷ 3 = 16 ✔). Con 5 planetas daría 9,6: no se puede repartir.

## Paso a paso

### 1. El generador

1. **Herramientas › Engranajes › Tren planetario**. Valores por defecto: Módulo `2`, Dientes del sol `12`, Dientes de cada planeta `12`, Planetas `3`,
   Ángulo de presión `20`, Ancho `8`, Hélice `0`, Grosor del aro `6`, Agujero del sol `5`, Agujero de cada planeta `4`, y «Adelgazar el diente» `0.1`
   (tres engranes a la vez necesitan aire para girar al imprimirlo).
2. Lee el resumen del formulario: «Corona de 36 dientes (fija) · por cada vuelta del sol, el portasatélites da 0,250 vueltas y cada planeta gira 0,750 veces
   sobre su eje». **Es la fila de arriba de la tabla.** Prueba `Planetas = 5`: aparece el **AVISO** de que (dientes del sol + de la corona) ÷ planetas no es entero.
   Vuelve a `3` y pulsa **Aceptar**.

   *Resultado:* en el Navegador, un componente **Tren planetario 1** con el sol, los tres planetas, la corona, el portasatélites y los ejes. La
   corona sale **fija** (candado).

> **Comprobado:** el generador y su enlace de movimiento tienen su propia prueba automática (`test_assembly.cpp`, «El tren planetario engrana a la vez con el sol y la corona, y gira al mover el enlace»), que
> revisa los dientes a lo largo del giro. Este ejercicio no añade nada a mano: solo **lee** lo que hace el generador.

### 2. Leer lo que ha hecho

3. En el Navegador abre el componente y mira cada cuerpo; en **Parámetros** busca `dientes_sol`, `dientes_planeta`, `planetas`: son los que dan forma al montaje.
4. Mira las **uniones**: una **giratoria** por cada rueda y una para el portasatélites (**Unión**, o en el historial: «Unión…»). Todas con su eje.
5. Abre **Sólido › Enlace de movimiento** y elige el que trae el tren: liga las uniones del sol, del portasatélites y de cada planeta con sus
   razones: el sol `1`, el portasatélites `0,25` y los planetas, sobre su eje, `−0,75`.

   > Cada razón sale de Willis: **portasatélites** = z_sol / (z_sol + z_corona) = 0,25; **planeta** (sobre su eje) = −z_corona · z_sol / ((z_sol + z_corona) · z_planeta) = −0,75.

### 3. Moverlo y comprobarlo

6. En el enlace, mueve la **Posición** a `360°` (una vuelta del sol): el portasatélites gira **90°** (0,25 vueltas) y cada planeta, **−270°** sobre su propio eje (0,75
   vueltas hacia atrás). **▶ Animar**: los planetas ruedan por dentro de la corona sin deslizar.
7. **Interferencias… › A lo largo del giro de** este enlace › **Revisar el giro**: debe decir que no hay interferencias. Si dejaste el «adelgazar» en 0
   (dientes sin aire), puede dar roces: súbelo a `0.1` o `0.15`.
8. **Sección** (**Mayús+S**) por el plano XZ en Y = 0: se ve el corte a través de la corona, el sol y los planetas: los tres con los dientes metidos unos entre otros.

![Corte: los dientes engranan](img/e21-seccion.png)

### 4. Probar otros trenes

9. Clic derecho en el componente › **Reabrir** (el formulario del generador vuelve con tus valores y se rehace con los mismos nombres). Prueba y anota:

   | Sol | Planeta | Planetas | Corona | ¿Se monta? | Reducción sol → portasatélites |
   |---|---|---|---|---|---|
   | 12 | 12 | 3 | 36 | sí (48 ÷ 3 = 16) | 4 : 1 |
   | 12 | 12 | 4 | 36 | sí (48 ÷ 4 = 12) | 4 : 1 |
   | 12 | 18 | 3 | 48 | sí (60 ÷ 3 = 20) | 5 : 1 |
   | 12 | 12 | 5 | 36 | **no** (48 ÷ 5 = 9,6: el formulario avisa) | — |
   | 16 | 8 | 4 | 32 | sí (48 ÷ 4 = 12) | 3 : 1 |

   > Haz tú la cuenta antes de mirar: razón = (z_sol + z_corona) / z_sol. Y recuerda que la **corona** no es un dato: sale de `z_sol + 2 · z_planeta`.

10. Guarda como `21-tren-planetario.nuf`.

## Comprueba

- Con la corona **fija**, ¿gira el portasatélites en el mismo sentido que el sol? Sí (razón +0,25).
- Quita el candado de la corona y **fija el portasatélites**: ¿en qué sentido gira ahora la corona? Al **revés** (−1/3). Cambia la razón del enlace a mano y compruébalo.
- Si cambias los dientes de los planetas a 18, ¿cuántos dientes tiene ahora la corona? 12 + 36 = **48**.

## Imprimirlo

Todas las piezas **tumbadas**. Los ejes de los planetas, con una cabeza o una arandela; el sol tiene su eje central; la corona se imprime **con el aro hacia abajo**. Con tres
engranes a la vez conviene un **juego** de 0,15–0,2 mm.

## Reto

**Diferencial/relojería.** Haz un **tren de dos etapas** acoplando dos trenes planetarios: la salida del primero (su portasatélites) es la entrada
del segundo (su sol). ¿Cuánto vale la reducción total? (4 × 4 = **16 : 1**.) ¿Cuánto mide en el CAD? No hace falta un generador nuevo: dos componentes, y un
eje que una portasatélites con sol. Es la base de un reductor de taladro de varias velocidades.

**Anterior:** [Ejercicio 20](20-tornillo-sin-fin.md) · **Siguiente:** [Ejercicio 22 · Caja con bisagra y clips](22-caja-con-bisagra-y-clips.md) · [Índice](README.md)
