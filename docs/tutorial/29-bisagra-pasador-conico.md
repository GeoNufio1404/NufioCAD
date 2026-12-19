# Ejercicio 29 · Bisagra «impresa en su sitio» con pasador cónico

**Nivel:** mecanismos 5 · **Tiempo:** 50 min · **Herramientas:** Sketch en el plano XZ, **Revolución** (Unir y Cortar), Caja, Fijar, **Unión giratoria con caras cónicas**, Interferencias

En el [ejercicio 13](13-bisagra-con-pasador.md) la bisagra llevaba un pasador de filamento aparte. Esta se imprime **ya montada, sin pasador y sin soportes**: una hoja lleva un **pasador cónico**
y la otra un **agujero cónico** con 0,4 mm de aire. Como el cono se **ensancha hacia arriba**, la hoja de arriba no se puede sacar levantándola: queda **cautiva**.

![La bisagra cónica cortada por la mitad: el pasador de la hoja A (azul) dentro del agujero de la hoja B (verde) (ilustración aproximada)](img/e29-bisagra.png)

## Cómo funciona

Un pasador **cilíndrico** impreso en vertical tiene el agujero con «voladizos» (necesita soportes dentro); un **cono** inclinado ≥ 45° **se imprime sin soportes**. El cono hace además de **cojinete** (el
agujero cónico se apoya en él) y de **retén** (más ancho arriba que abajo).

| Medida | Valor |
|---|---|
| Hoja A | 30 × 20 × 4 (X de −25 a 5, Z de 0 a 4), con el pasador |
| Pasador | cono: radio 2,5 a Z = 3 (dentro de la hoja) y **3,3 a Z = 8,8**; sobresale de Z = 4 a 8,8 |
| Hoja B | 30 × 20 × 4 (X de −5 a 25), a **Z de 4,4 a 8,4** (0,4 de aire sobre A) |
| Agujero de B | el cono del pasador **+ 0,4 mm** en el radio |

El radio del pasador a la altura z es **r(z) = 2,5 + 0,1379 · (z − 3)** (0,8 de aumento en 5,8 mm de altura).

## Paso a paso

### 1. Las dos hojas

1. **Caja** (**B**) en XY, no centrada: X `−25`, Y `−10`, Z `0`, Ancho `30`, Fondo `20`, Alto `4`, **Cuerpo nuevo** (`Hoja A`).
2. **Caja** X `−5`, Y `−10`, Z `4.4`, Ancho `30`, Fondo `20`, Alto `4`, **Cuerpo nuevo** (`Hoja B`). Está encima de A, con 0,4 mm de aire entre las dos.

### 2. El agujero cónico de B, antes que el pasador

3. **Crear sketch** (**S**) en el plano **XZ** (en este plano la X del dibujo es la X del mundo y la Y del dibujo es la **Z**). Con **Línea** (**L**): (0, 4.3) → (3.08, 4.3) → (3.66, 8.5) → (0, 8.5) → cierra. (Son los radios del pasador a Z = 4,3 y 8,5, **más 0,4**.)
4. **Revolución** (Sólido › Revolución): perfil el del sketch, **eje: el eje Z de origen**, **360°**, operación **Cortar**. *Resultado:* un agujero cónico en la hoja B (la hoja A queda a Z ≤ 4 y no la toca).

   > **El orden importa.** **Cortar** afecta a **todos** los cuerpos que toca el sólido. Si el pasador ya existiera, este cono —que lo rodea con 0,4 mm de holgura— le quitaría
   > material al pasador también (en una primera versión del ejercicio ocurría y nadie lo notaba). Por eso el agujero se corta **antes** de crear el pasador.

### 3. El pasador, en la hoja A

5. **Crear sketch** en XZ: (0, 3) → (2.5, 3) → (3.3, 8.8) → (0, 8.8) → cierra en (0, 3).
6. **Revolución**: ese perfil, **eje Z de origen**, **360°**, operación **Unir**. *Resultado (comprobado):* el pasador cónico llega a **Z = 8,8** y se **funde con la hoja A** (empieza en Z = 3, dentro de ella); a B no la toca (0,4 mm de aire): hay **dos cuerpos**.
7. **Fija** la `Hoja A`.

### 4. La unión

8. **Unión** (**Mayús+J**), tipo **Giratoria**: cara **fija** = la **cara cónica del pasador**; cara **móvil** = la **cara cónica del agujero de B**. **Ángulo** `0`. *Resultado (comprobado):* la hoja B **no se mueve** (Z de 4,4 a 8,4): el
   marco de una cara cónica está a la **mitad de la cara**, y las dos caras (la del pasador por encima de A y la del agujero) tienen su mitad a Z = 6,4.
9. Pon el **Ángulo** en `0`, `45`, `90`, `135`, `180` y `270` con **Interferencias…**: **nunca** hay volumen común, y B se queda siempre a Z de 4,4 a 8,4.
10. Guarda como `29-bisagra-conica.nuf`.

## Comprueba

- ¿Cuánto vale el aire entre el pasador y el agujero **medido perpendicular a la pared**? 0,4 · cos(8°) ≈ 0,40 mm.
- Intenta **levantar** B con el Mover 2 mm: **sí** choca con la cabeza del pasador (que es más ancha arriba): la hoja es cautiva.
- Quita los 0,4 mm de aire a propósito (agujero = cono sin holgura): la hoja B se fusiona con el pasador y ya no hay dos cuerpos.

## Imprimirla

**Con las hojas planas sobre la cama** (el pasador sale vertical, hacia arriba). La pared del cono se ensancha hacia arriba solo unos **8° respecto de la vertical**: es un voladizo suave que se
imprime sin soportes. El aire de 0,4 mm entre el cono y el agujero lo separa. Si la pieza sale **pegada**, sube el aire a **0,5 mm** (agujero = cono + 0,5) y pasa una uña por la rendija; si baila demasiado, bájalo a 0,3.
(No se ha podido verificar el comportamiento impreso: es lo que hay que probar en una pieza de prueba.)

## Reto

**Bisagra de tres hojas:** añade una hoja C debajo de A con un segundo cono invertido, y comprueba con **Interferencias** que las tres giran sin tocarse.

**Anterior:** [Ejercicio 28](28-bisagra-flexible.md) · **Siguiente:** [Ejercicio 30 · Mecanismo de cuatro barras](30-cuatro-barras.md) · [Índice](README.md)
