# Ejercicio 16 · Cremallera y piñón

**Nivel:** mecanismos 2 · **Tiempo:** 55 min · **Herramientas:** generador **Cremallera**, Fijar, Unión giratoria y **deslizante**, **Enlace de movimiento** con razón en mm/rad

La **cremallera** es un engranaje «desenrollado»: una barra dentada. Convierte un **giro en un desplazamiento recto** (y al revés).
Es la dirección de un coche, el elevador de un taladro de columna, el cajón que sale solo… y el corazón del ejercicio 23. Aquí
montas el par y haces que la app los mueva **juntos con la razón exacta**, que es una cuenta muy bonita.

![Cremallera y piñón en reposo](img/e16-final.png)

## Cómo funciona

El piñón y la cremallera tienen el **mismo módulo**. La barra es una rueda de radio infinito: sus dientes tienen los flancos rectos
y el **paso** es π · módulo. Cada vez que el piñón avanza un diente, la barra avanza un paso. Por vuelta completa:

> **avance = π · m · z** (con m = 2 y z = 20: 125,7 mm por vuelta)

Y por cada **radian** que gira el piñón, la barra se mueve su **radio primitivo**: `m · z / 2` = **20 mm/rad**. Ese número es el que
vamos a meter en el enlace de movimiento.

| Giro del piñón | Avance de la barra |
|---|---|
| 45° | 15,7 mm |
| 90° | 31,4 mm |
| 180° | 62,8 mm (la barra entera: 10 dientes) |
| 360° | 125,7 mm |

## Paso a paso

### 1. El generador

1. **Herramientas › Engranajes › Cremallera**. Valores por defecto: Módulo `2`, Dientes de la rueda `20`, Largo por número de dientes
   `10`, Ángulo de presión `20`, Ancho `8`, Base `5`, Agujero de la rueda `5`, Juego `0.15`. **Aceptar**.

   *Resultado:* el cuerpo **Rueda** (Ø40, en el origen) y el cuerpo **Cremallera**, una barra de 10 dientes (62,8 mm) **debajo**, con su línea
   primitiva a Y = −20,15 (tangente al piñón, alejada el juego), todo en el componente «Cremallera 1».
2. El formulario deja dar el largo de tres maneras: **por número de dientes**, **largo exacto** (el último diente puede quedar cortado) o
   **largo con dientes completos**. Con el modo exacto el largo queda ligado al parámetro `largo`, que puedes cambiar en **Parámetros**.
   Para este ejercicio deja los 10 dientes.

### 2. La base, el eje y la guía

Todo lo que no se mueve es **un solo cuerpo fijo**: la base, el eje del piñón y la guía de la barra.

3. **Caja** (**B**) en XY, **no centrada**: X `−50`, Y `−45`, Z `−4`, Ancho `100`, Fondo `60`, Alto `2`, **Cuerpo nuevo**: la `Base` (cara de
   arriba en Z = −2).
4. **Eje del piñón:** **Cilindro** Ø`4.6`, X `0`, Y `0`, Z `−3`, Alto `13` (llega a Z = 10), operación **Unir**. La parte visible del eje va de Z = −2
   a 10: su medio es **Z = 4**, el del piñón (Z de 0 a 8).
5. **Guía:** **Caja** X `−50`, Y `−32.05`, Z `−2`, Ancho `100`, Fondo `4`, Alto `12`, operación **Unir**. Su cara de arriba queda en **Y = −28,05**,
   **0,4 mm bajo la cremallera** (cuyo fondo está en Y = −27,65), y es más larga que la barra para que corra sobre ella.
6. **Fija** la `Base` (clic derecho › Fijar). La Rueda y la Cremallera siguen libres.

### 3. Las dos uniones

7. **Unión giratoria** del piñón: cara **fija** = la **cara lateral del eje** (cilindro Ø4,6); cara **móvil** = la **cara del agujero Ø5 de la Rueda**.
   **Distancia** `0`. Son cilindros con el medio a la misma altura (Z = 4): no hay salto.
8. **Unión deslizante** de la barra: cara **fija** = **cara de arriba de la Guía** (la que mira hacia +Y, Y = −28,05); cara **móvil** = **cara de abajo de la
   cremallera** (la que mira hacia −Y). **Distancia** `0.4`, **Desplazamiento** `0`, **límite de −31 a 31**.

   Las dos caras son rectángulos **centrados** en la barra y en la guía: no hay salto (comprobado: la cremallera no se mueve al unirla).
   No elijas la cara grande de la base: su centro no está bajo la barra.

   > **Hacia dónde es «positivo».** El desplazamiento de una unión deslizante va por el **eje X de la cara fija**, y en una cara cuya normal
   > apunta a +Y ese eje es **−X**. Por eso, para que el piñón girando hacia la izquierda (antihorario) empuje la barra hacia +X, la razón del
   > enlace será **negativa** (`−20`). Tabla de ejes de la cara fija (normal → eje «positivo»): +Z → +X; −Z → −X; +Y → −X; −Y → +X; +X → +Y;
   > −X → −Y.

### 4. El enlace

9. **Enlace de movimiento › Nuevo**, con los dos miembros:
   - unión del **piñón**, razón `1` (lo que gira el piñón, en radianes);
   - unión de la **cremallera**, razón `−20` (**mm por radián**: el radio primitivo; el signo, por el eje de la guía que acabas de ver).

   Si al mover la posición la barra va **al revés** de lo que esperabas, cambia el signo: es solo el sentido de la cara que elegiste.
10. **Posición** `85°` (≈ 1,48 rad): la barra avanza ≈ 29,7 mm hacia +X y el piñón gira 85°. **▶ Animar** mueve todo el recorrido.
11. **Interferencias › Revisar el giro** (180°, 12 pasos: comprobado en una prueba automática): sin choques; solo se tocan los flancos (con el juego de 0,15 mm).

![Después de un cuarto de vuelta: 31,4 mm](img/e16-avance.png)

## Comprueba

- **Medir** (**I**) cuánto se movió la barra: con 90° debe dar ≈ 31,4 mm (π · 2 · 20 / 4).
- La razón (20 mm/rad) depende **solo del piñón** (m · z / 2), no del largo de la barra; lo que cambia con el largo es el **límite**
  del desplazamiento (la mitad del largo).
- Haz la cuenta al revés: para que la barra avance 50 mm hace falta girar `50 / 20 = 2,5` rad ≈ 143°.

## Imprimirlo

Piñón **tumbado** (dientes rectos y limpios) y cremallera **tumbada** sobre su lado ancho. Imprime a 0,16 mm de capa si quieres
dientes finos; no hace falta soporte.

## Reto

**Pinza paralela:** dos cremalleras, una **arriba** y otra **abajo** del mismo piñón, cada una con una **mordaza** unida. Al girar el
piñón las dos barras van en sentidos contrarios y las mordazas se acercan o se alejan **a la vez**. Pistas: la segunda barra es un
**Espejo** de la primera en el plano XZ del piñón; en el enlace pon `20` en una y `−20` en la otra. Es un gripper de verdad.

**Anterior:** [Ejercicio 15](15-par-de-engranajes.md) · **Siguiente:** [Ejercicio 17 · Trinquete y gatillo](17-trinquete-y-gatillo.md) · [Índice](README.md)
