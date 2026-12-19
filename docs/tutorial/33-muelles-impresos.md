# Ejercicio 33 · Muelles impresos en 3D

**Nivel:** mecanismos 5 · **Tiempo:** 45 min · **Herramientas:** Caja (Unir), **Rosca** (varilla roscada) + Cilindro (Cortar), Medir

Un muelle impreso es un trozo de plástico **diseñado para doblarse y volver**. No es tan duradero ni tan fuerte como uno de acero, pero sirve para **tapas, cierres, pulsadores y trinquetes**. Aquí construyes los dos
tipos que se pueden hacer **solo con las herramientas del CAD**: un **zigzag plano** (de compresión) y un **muelle helicoidal** hecho con un truco de la herramienta Rosca.

![El muelle de zigzag (ilustración aproximada)](img/e33-zigzag.png)

![El muelle helicoidal: el hilo que queda de la rosca al vaciar el núcleo (ilustración aproximada)](img/e33-helicoidal.png)

## Cómo funciona

Un muelle es una pieza **larga y delgada**: lo que se dobla es la **barra** (la flexión de una viga: cuanto más larga y delgada, más blanda) y **no el material**. La **rigidez** de una barra de sección rectangular
(ancho w, grueso t, largo L, módulo E del plástico) en voladizo es k = E · w · t³ / (4 L³). Por eso **dos cosas mandan: el grosor (al cubo) y el largo (al cubo en el denominador)**: un 20 % más delgado y es la mitad de duro.

| Material | E (aprox.) | Notas |
|---|---|---|
| PLA | 3 500 MPa | duro y frágil: el muelle se parte o se queda deformado |
| PETG | 2 100 MPa | buen compromiso |
| Nailon | 1 500 MPa | el mejor para muelles de plástico |
| TPU | 30–80 MPa | casi una goma: muelles muy blandos |

## Paso a paso

### 1. Muelle de zigzag (compresión, plano)

Una banda de 1,2 mm de grueso que va y viene: cuatro **barras** de 7,2 × 1,2 unidas por tres **montantes** alternados.

1. **Caja** (**B**) en XY, no centrada: X `0`, Y `0`, Z `0`, Ancho `7.2`, Fondo `1.2`, Alto `6`, **Cuerpo nuevo** (la primera barra).
2. Otras tres **Cajas** iguales con Y `3.2`, `6.4` y `9.6`, todas **Unir**.
3. **Montantes** (**Unir**): **Caja** X `6`, Y `0`, Ancho `1.2`, Fondo `4.4`, Alto `6` (une la barra 1 con la 2 por la **derecha**); **Caja** X `0`, Y `3.2`, Ancho `1.2`, Fondo `4.4`, Alto `6` (une la 2 con la 3 por la
   **izquierda**); y **Caja** X `6`, Y `6.4`, Ancho `1.2`, Fondo `4.4`, Alto `6` (la 3 con la 4 por la derecha).

   *Resultado (comprobado):* **un solo cuerpo** de un solo sólido (volumen ≈ 250 mm³, caja de 7,2 × 10,8 × 6). Al **empujar por arriba y por abajo**, las barras se **doblan**: cada una trabaja como una viga de 6 mm de largo útil.
4. **Más blando o más duro:** cambia el grueso (1,2 → 1,0) y la rigidez baja a (1/1,2)³ = **58 %**. Añade un pliegue (otra barra y otro montante) y el muelle es **más largo y más blando**.

### 2. Muelle helicoidal con la herramienta Rosca (experimental)

La herramienta **Rosca** fabrica una varilla roscada. Si le **vacías el núcleo**, lo que queda es un **hilo helicoidal**: un muelle.

5. **Rosca** (Sólido › Rosca): plano XY, X `0`, Y `0`, **Diámetro** `12`, **Paso** `5`, **Largo** `30`, **Cuerpo nuevo**, métrica. *Resultado:* una varilla de rosca gruesa.
6. **Cilindro** (**Mayús+C**) en XY, centro (0, 0), Z `−1`, Ø`8`, Alto `32`, operación **Cortar**: vacía el núcleo y deja solo el **filete** (entre Ø8 y Ø12).

   *Resultado (comprobado):* un **solo sólido** válido, con volumen ≈ 590 mm³ (el 32 % de la varilla de 1 846): un hilo helicoidal de ≈ 12 mm de diámetro, 30 mm de largo y 6 vueltas, con **dos extremos planos**. Las vueltas **no se
   tocan** (la cresta es más estrecha que el paso).

   > **Cuánto aguanta (estimación medida en el modelo).** Una **loncha** fina por el eje (una **Caja** de 0,1 mm de ancho con **Intersecar**) da la sección del hilo: **≈ 3,3 mm²** por vuelta, como un hilo redondo de **≈ 2 mm** de
   > diámetro. Con la fórmula del muelle de hilo redondo (k = G · d⁴ / (8 · D³ · n), D = 10 mm de diámetro medio, n = 6 vueltas, G ≈ 780 MPa del PETG) sale **k ≈ 0,3 N/mm**: un muelle **muy blando** (3 mm de compresión por cada newton).
   > Es una cifra de orden de magnitud —el filete no es redondo y la impresión no es isótropa—: **imprime uno de prueba** antes de fiarte. Para más fuerza usa una varilla más ancha o un núcleo más pequeño (más material).
7. **Medir** (**I**) el paso: 5 mm; el largo libre: 30 mm.
8. Guarda como `33-muelles.nuf`.

## Comprueba

- ¿Por qué el muelle helicoidal impreso **no** necesita soportes? El filete tiene una pared inclinada a ~30° (la del perfil roscado) y se imprime **de pie**; el primer hilo de la base es el único voladizo.
- ¿Qué pasa si el paso es **menor** que el ancho de la base del filete? Que las vueltas se tocan y el muelle **no comprime**.
- Con el zigzag, ¿cuántos mm baja la barra superior bajo una carga de 1 N? Con PETG: k = 2 100 · 6 · 1,2³ / (4 · 6³) ≈ **25 N/mm** por barra, es decir, **0,04 mm por newton**: es muy rígido. Para un muelle más blando alarga las barras o
  adelgázalas (el grosor pesa al cubo).

## Imprimirlos

El zigzag, **de pie** (las barras horizontales: las capas **en paralelo** a la flexión no se separan). El helicoidal, **de pie** y con relleno 100 %. Ambos mejor en PETG o nailon; el PLA se fatiga rápido.

## Reto

**Muelle espiral plano** (como el de un reloj): un **Barrido** de un rectángulo de 1 × 6 a lo largo de una **espiral** dibujada en un sketch (con Spline o arcos). Comprueba con **Medir** el largo de la hélice y calcula cuántas vueltas de espiral caben en un
disco de Ø30. *(El barrido solo admite trayectorias planas; una espiral plana lo es.)*

**Anterior:** [Ejercicio 32](32-engranajes-conicos.md) · **Siguiente:** [Ejercicio 34 · Rueda de Ginebra](34-rueda-de-ginebra.md) · [Índice](README.md)
