# Ejercicio 27 · Caja con tapa deslizante

**Nivel:** mecanismos 5 · **Tiempo:** 45 min · **Herramientas:** Caja (Cortar), Fijar, **Unión deslizante** con desfase y límite, Interferencias

La caja de lápices de siempre: una **caja abierta por arriba y por un extremo** y una **tapa plana** que corre por dos **ranuras** en las paredes. Es el hermano sencillo de la corredera de
cola de milano del [ejercicio 14](14-corredera-cola-de-milano.md): allí el perfil se **dibujaba** con ángulos; aquí la guía son dos **cortes rectangulares**. (Con una cola de milano las paredes
llevan el perfil del ejercicio 14 y la tapa no puede ir hacia arriba, pero el procedimiento de la unión es el mismo.)

![La caja con la tapa cerrada (ilustración aproximada)](img/e27-cerrada.png)

![La tapa a medio camino, corriendo por las ranuras (desplazamiento 25; ilustración aproximada)](img/e27-media.png)

## Cómo funciona

Las paredes tienen una **ranura** de 1,5 mm de profundidad; la tapa mide 1,5 mm menos de cada lado… y lleva **0,3 mm de aire** a los lados y **0,2** arriba y abajo. Solo puede correr hacia
**+X** (el extremo abierto). Un tope en el otro extremo (la pared trasera de la caja) la detiene.

| Pieza | Medidas |
|---|---|
| Caja | 60 × 40 × 20; paredes de 3 y fondo de 2; abierta por arriba y por +X |
| Ranuras | 2,4 de alto (Z de 15 a 17,4) × 1,5 de profundo, a lo largo de toda la caja |
| Tapa | 57 × 36,4 × 2 (Z de 15,2 a 17,2) |

## Paso a paso

1. **Caja** (**B**) en XY, no centrada: X `−30`, Y `−20`, Z `0`, Ancho `60`, Fondo `40`, Alto `20`, **Cuerpo nuevo** (`Caja`).
2. **El hueco:** otra **Caja** X `−27`, Y `−17`, Z `2`, Ancho `60`, Fondo `34`, Alto `20`, operación **Cortar**. El ancho `60` hace que el corte **salga por +X**: queda la pared de atrás (3 mm)
   y las dos laterales; la caja queda **abierta por arriba y por delante**.
3. **Las ranuras:** **Caja** X `−27`, Y `−18.5`, Z `15`, Ancho `60`, Fondo `37`, Alto `2.4`, **Cortar**. Con 37 de fondo el corte entra 1,5 mm en cada pared lateral y se para en la pared de atrás.
4. **La tapa:** **Caja** X `−27`, Y `−18.2`, Z `15.2`, Ancho `57`, Fondo `36.4`, Alto `2`, **Cuerpo nuevo** (`Tapa`). *Resultado:* una placa metida en las ranuras sin tocar nada.
5. **Fija** `Caja`.
6. **Unión** (**Mayús+J**), tipo **Deslizante**:
   - Cara **fija**: el **suelo del hueco** de la caja (la cara que mira hacia arriba a Z = 2, dentro).
   - Cara **móvil**: la **cara de abajo de la tapa** (Z = 15,2).
   - **Distancia** `13.2` (15,2 − 2). **Desplazamiento** `0`; **límite de 0 a 50**.

   *Resultado (comprobado):* la tapa **no salta**: el suelo del hueco y la cara de abajo de la tapa son dos rectángulos con el mismo centro. El desplazamiento positivo va hacia **+X** porque la cara fija
   mira hacia +Z.
7. **Desplazamiento** `0`, `10`, `25`, `50` con **Interferencias…**: en ninguna posición hay volumen común (la tapa sale limpiamente de las ranuras: a 50 mm solo queda dentro un trozo).
8. Guarda como `27-caja-tapa-deslizante.nuf`.

## Comprueba

- La tapa en `0` queda **al ras** del extremo de atrás (X = −27) y su borde de +X en X = 30 (el borde de la caja).
- ¿Por qué hay que cortar el hueco **hasta +X** y no solo hasta la pared de enfrente? Porque la tapa tiene que **salir** por ahí.
- **Medir** (**I**) entre la tapa y el fondo de la ranura: 0,3 mm a los lados y 0,2 arriba y abajo.

## Imprimirla

La caja **boca arriba** y la tapa **plana** sobre su cara grande. Si no desliza, sube el aire a **0,4 mm** (cambia el Fondo de la tapa a 36 y el Alto de las ranuras a 2,6). Un **pequeño
resalte** en el borde de la tapa (un hueso de 1 mm) hace de **agarre**.

## Reto

**Tope a presión:** añade a la tapa un **gancho** como el del [ejercicio 26](26-gancho-a-presion.md) en el extremo de atrás y una muesca en la pared de la caja: la tapa cierra con un «clic» y
no se abre sola.

**Anterior:** [Ejercicio 26](26-gancho-a-presion.md) · **Siguiente:** [Ejercicio 28 · Bisagra flexible](28-bisagra-flexible.md) · [Índice](README.md)
