# Ejercicio 23 · Bandeja con cremallera y pomo

**Nivel:** mecanismos 4 (compuesto) · **Tiempo:** 75 min · **Herramientas:** generador **Cremallera**, Caja, Cilindro (Unir y Cortar), Fijar, Unión giratoria y deslizante, **Enlace de movimiento**, Interferencias

Una **bandeja que sale al girar un pomo**: la bandeja lleva una **cremallera** pegada a uno de sus lados, un **piñón** engrana con ella y su eje sube hasta un **pomo**. Girar el pomo
saca la bandeja (y al revés). Junta tres cosas que ya sabes: el par cremallera–piñón (ejercicio 16), un eje con su agujero (15) y una pieza que corre en una guía (14). Es la base de un
**cajón con carcasa** (el reto lo completa).

![Bandeja cerrada, con el pomo arriba (ilustración aproximada)](img/e23-cerrado.png)

## Cómo funciona

El piñón del generador (módulo 2, 20 dientes: Ø primitivo 40) solo gira sobre su eje fijo y la cremallera va **pegada a la bandeja**, que solo corre en su guía. Cada **radian** que gira
el pomo, la bandeja avanza el radio primitivo: **20 mm/rad** (62,8 mm por vuelta). La barra del generador mide 62,8 mm (10 dientes), así que, como en el ejercicio 16, el recorrido útil es de
unos ±31 mm.

| Giro del pomo | Bandeja fuera |
|---|---|
| 90° | 31,4 mm |
| 180° | 62,8 mm (la barra entera: el límite) |

## Medidas

| Pieza | Medidas |
|---|---|
| Piñón + pomo | piñón del generador (Ø40, Z de 0 a 8) con un pomo de Ø24 encima (Z de 8 a 14), agujero Ø5 |
| Cremallera del generador | barra de 62,84 × 9,5 (Y de −27,65 a −18,15), Z de 0 a 8 |
| Bandeja | un bloque de 62,84 × 40 × 8 mm pegado a la espalda de la cremallera (Y de −67,65 a −27,65) |
| Base y eje | placa de 100 × 110 × 2 (Z de −4 a −2), eje Ø4,6 de Z = −3 a 16 |
| Guía | 100 × 4 × 12 mm bajo la bandeja, a 0,4 mm de ella |

## Paso a paso

### 1. El par cremallera–piñón (generador)

1. **Herramientas › Engranajes › Cremallera**, con los **valores por defecto** (Módulo `2`, Dientes de la rueda `20`, Largo por número de dientes `10`, Ancho `8`, Base `5`, Agujero `5`, Juego `0.15`).
   **Aceptar.** *Resultado:* el cuerpo **Rueda** en el origen y la **Cremallera** debajo (a Y negativa), todo a Z de 0 a 8.

### 2. El pomo, con su agujero

2. **Pomo:** **Cilindro** (**Mayús+C**) en XY, centro (0, 0), Z `8`, Ø`24`, Alto `6`, operación **Unir** (se funde con la Rueda: su cara de arriba está en Z = 8).
3. **Agujero que atraviesa rueda y pomo:** **Cilindro** Ø`5`, centro (0, 0), Z `−0.5`, Alto `15`, **Cortar**.

   > **Cuidado con el orden.** El pomo **tapa** el agujero de la rueda por arriba: si te saltas este corte, el eje del paso 5 se mete en un pomo macizo y **se funde con él y con la
   > base** (se comprobó: salía un solo cuerpo). Corta siempre el agujero **después** de unir el pomo.

### 3. La bandeja

4. **Caja** (**B**), XY, no centrada: X `−31.42`, Y `−67.65`, Z `0`, Ancho `62.84`, Fondo `40`, Alto `8`, operación **Unir**. Toca la espalda de la cremallera (Y = −27,65) y se funde con
   ella: bandeja y cremallera son **un solo cuerpo** (`Cremallera`).

### 4. Base, eje y guía

5. **Base:** **Caja** no centrada X `−50`, Y `−90`, Z `−4`, Ancho `100`, Fondo `110`, Alto `2`, **Cuerpo nuevo**. **Eje:** **Cilindro** Ø`4.6`, centro (0, 0), Z `−3`, Alto `19` (hasta Z = 16),
   **Unir** (a la base). El eje visible va de Z = −2 a 16: **su medio es Z = 7**, el de la rueda con el pomo (Z de 0 a 14).
6. **Guía:** **Caja** X `−50`, Y `−72.05`, Z `−2`, Ancho `100`, Fondo `4`, Alto `12`, **Cuerpo nuevo** (`Guía`). Su cara de arriba (Y = −68,05) queda a **0,4 mm** bajo la bandeja (Y = −67,65).
7. **Fija** la `Base` y la `Guía`.

### 5. Las uniones y el enlace

8. **Unión giratoria** del piñón: fija = **cara lateral del eje**; móvil = **cara del agujero Ø5 de la Rueda**. Distancia `0`.
9. **Unión deslizante** de la bandeja: fija = **cara de arriba de la Guía** (la que mira a +Y); móvil = **cara de abajo de la bandeja** (la que mira a −Y, Y = −67,65). Distancia `0.4`,
   Desplazamiento `0`.
10. **Enlace de movimiento › Nuevo:** unión del piñón, razón `1`; unión de la bandeja, razón **`−20`** (mm por radián; negativa por el eje de la guía: ver el ejercicio 16).
11. **Posición** `180°`: el pomo da media vuelta y la bandeja sale **62,8 mm** hacia +X (20 · π). **▶ Animar** la mueve.

### 6. Comprobar

12. **Interferencias › Revisar el giro** del enlace (hasta 270°): sin choques. *(Comprobado en una prueba automática: la rueda, el pomo, el eje, la base y la bandeja no se pisan a lo
    largo del giro, y a 180° la bandeja se desplazó exactamente 20·π mm.)*
13. Guarda como `23-bandeja-cremallera.nuf`.

## Comprueba

- **Medir** (**I**): con la posición a 90°, cuánto salió la bandeja (31,4 mm).
- ¿Cuántos grados hay que girar para sacarla 20 mm? 20 / 20 = 1 rad = **57,3°**.
- Si cambias el piñón a 16 dientes (módulo 2): ¿cuánto vale ahora la razón? 2 · 16 / 2 = **16 mm/rad**.

## Imprimirlo

Cada pieza **por separado y tumbada**: la base con la guía, la bandeja con su cremallera con los dientes **hacia arriba** (sin soportes), el piñón con el pomo hacia arriba. Antes de imprimir, **combina**
(**Mayús+U**) la `Guía` con la base: es solo un cuerpo auxiliar para la unión.

## Reto

**Del cajón a la carcasa.** Haz una **carcasa** (Caja + Vaciado) alrededor de la bandeja, abierta por +X, con el piñón dentro y el eje saliendo por arriba, y una **pared** de 2,4 mm en la bandeja para
que sea un cajón de verdad (Vaciado, sin la cara de arriba). **Alarga la cremallera** a 24 dientes para tener unos 50 mm de recorrido sin quedarte sin dientes. Añade un **tope**: un taco de 3 mm
al final de la guía; **Interferencias** debe avisar si la bandeja pasa del tope. ¿Qué otro mecanismo de este tutorial resuelve «abrir y cerrar con una sola mano»? (El del **ejercicio 25**.)

**Anterior:** [Ejercicio 22](22-caja-con-bisagra-y-clips.md) · **Siguiente:** [Ejercicio 24 · El corazón del push-push](24-corazon-push-push.md) · [Índice](README.md)
