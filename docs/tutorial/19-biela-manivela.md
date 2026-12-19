# Ejercicio 19 · Biela-manivela (el pistón)

**Nivel:** mecanismos 3 · **Tiempo:** 70 min · **Herramientas:** Caja, Cilindro, Redondeo, Mover, **Alinear**, Fijar, Unión giratoria y deslizante, Interferencias, cálculo cinemático

La pareja **manivela + biela + corredera** convierte un **giro continuo en un vaivén** (o al revés): el motor de un coche, la
bomba de una bicicleta, la máquina de vapor, el limpiaparabrisas antiguo. Es el mecanismo más famoso de todos y, además, el
primero que **no se resuelve con un enlace lineal**: la posición de la corredera depende del ángulo con una **fórmula con raíz**.
Aprenderás a **entenderla, calcularla y comprobarla** en el CAD.

![Biela-manivela en la posición 0°](img/e19-final.png)

## Cómo funciona

Tres piezas móviles y la base:

- la **manivela** (el disco) gira alrededor de su eje;
- el **pasador de la manivela** está a un radio **r = 12 mm** del eje y recorre un círculo;
- la **biela**, una barra de longitud **L = 50 mm** entre agujeros, conecta ese pasador con
- la **corredera**, que solo puede ir y venir por su guía.

![Esquema geométrico](img/e19-esquema.svg)

Para un ángulo θ de la manivela:

> **x(θ) = r · cos θ + √(L² − r² · sin² θ)** (posición del pasador de la corredera, medida desde el eje)
> **φ(θ) = −asin(r · sin θ / L)** (inclinación de la biela)
> **carrera total = 2 · r = 24 mm**

| θ | pasador de la manivela | x (corredera) | desplazamiento *s = x − 62* | φ de la biela |
|---|---|---|---|---|
| 0° | (12; 0) | 62,00 | **0** | 0° |
| 30° | (10,39; 6) | 60,03 | −1,97 | −6,89° |
| 60° | (6; 10,39) | 54,91 | −7,09 | −12,00° |
| 90° | (0; 12) | 48,54 | −13,46 | −13,89° |
| 120° | (−6; 10,39) | 42,91 | −19,09 | −12,00° |
| 150° | (−10,39; 6) | 39,25 | −22,75 | −6,89° |
| 180° | (−12; 0) | 38,00 | **−24,00** | 0° |

De 180° a 360° se repite al revés (con la inclinación de la biela de signo contrario). Observa que la corredera **no** va a velocidad
constante: es más rápida a mitad de carrera y se **frena** en los extremos (y no es simétrica porque la biela se inclina).

## Medidas

| Qué | Valor |
|---|---|
| Manivela | barra de 24 × 8 × 6 mm (Z de 0 a 6), agujero Ø5 en el eje, pasador Ø4,6 en (12, 0) |
| Biela | 62 × 8 × 4 mm a **Z de 8,4 a 12,4**, agujeros Ø5 en (12, 0) y (62, 0): 50 mm entre centros |
| Corredera | bloque de 16 × 10 × 6 mm centrado en (62, 0), con su pasador Ø4,6 |
| Guía | 80 × 16 × 2 mm (X de 22 a 102, Z de −2 a 0), centro X = 62 |
| Pasadores | Ø4,6 de Z = 3 a 14,8: lo que sobresale de la pieza (de 6 a 14,8) tiene su medio en **Z = 10,4**, el de la biela |

## Paso a paso

### 1. Las piezas, en la posición 0°

Se dibuja todo en la posición θ = 0° (manivela hacia +X). Y **los cortes de los agujeros se hacen antes de poner pasadores y bloque**: un corte afecta
a todo lo que toca.

1. **Manivela:** **Caja** XY no centrada: X `−6`, Y `−4`, Z `0`, Ancho `24`, Fondo `8`, Alto `6`, **Cuerpo nuevo** (`Manivela`). **Agujero** del eje:
   **Cilindro** Ø`5`, (0, 0), Z `−1`, Alto `8`, **Cortar**.
2. **Biela:** **Caja** X `6`, Y `−4`, Z `8.4`, Ancho `62`, Fondo `8`, Alto `4`, **Cuerpo nuevo** (`Biela`) (a más altura que la manivela, para que pase por encima
   del eje).
3. **Agujeros de la biela:** **Cilindro** Ø`5`, Z `8.2`, Alto `5`, **Cortar**, en (12, 0) y en (62, 0). Empezar en Z = 8,2 evita cortar la manivela
   (que llega hasta Z = 6).
4. **Pasador de la manivela:** **Cilindro** Ø`4.6`, (12, 0), Z `3`, Alto `11.8`, **Unir** (se funde con la manivela; sobresale de Z = 6 a 14,8).
5. **Corredera:** **Caja** X `54`, Y `−5`, Z `0`, Ancho `16`, Fondo `10`, Alto `6`, **Cuerpo nuevo** (`Corredera`); su pasador: **Cilindro** Ø`4.6`, (62, 0), Z `3`,
   Alto `11.8`, **Unir**.
6. **Guía:** **Caja** X `22`, Y `−8`, Z `−2`, Ancho `80`, Fondo `16`, Alto `2`, **Cuerpo nuevo** (`Guía`).
7. **Base y eje:** **Caja** X `−30`, Y `−30`, Z `−4`, Ancho `120`, Fondo `60`, Alto `2`, **Cuerpo nuevo** (`Base`); **Cilindro** Ø`4.6`, (0, 0), Z `−3`, Alto `11` (hasta
   Z = 8), **Unir** a la base. La biela (Z ≥ 8,4) pasa por encima de la punta del eje (Z = 8).
8. **Fija** `Base` y `Guía`.

### 2. Las uniones que sí se pueden hacer

9. **Unión giratoria** de la manivela: fija = **cara lateral del eje**; móvil = **cara del agujero Ø5 de la manivela**. Distancia `0`.
10. **Unión giratoria** de la biela con el pasador de la manivela: fija = **cara lateral del pasador** de la manivela (en (12, 0)); móvil = **cara del agujero
    Ø5 de la biela de ese extremo** (el de (12, 0)). Distancia `0`.
11. **Unión deslizante** de la corredera: fija = **cara de arriba de la Guía** (Z = 0); móvil = **cara de abajo de la Corredera** (Z = 0). Distancia `0`. Pon un
    **límite de −26 a 2**.

    *Comprobado:* nada salta al unir y en reposo no hay interferencias.

> **¿Por qué no hay unión entre la biela y el pasador de la corredera?** El «lazo» manivela → biela → corredera → base se cierra sobre sí mismo, y la app **no
> resuelve lazos**: tú aportas la solución (la tabla). El segundo extremo de la biela cae sobre su pasador **solo si la cuenta es correcta**, y eso lo
> compruebas con **Interferencias**.

### 3. Poner el mecanismo en una posición

Con la tabla en la mano, cada posición se monta con **tres números**:

12. Unión de la manivela: **Ángulo** = θ.
13. Unión de la biela: **Ángulo** = φ (de la tabla, negativo: la biela baja la punta al subir la manivela).
14. Unión de la corredera: **Desplazamiento** = s (de la tabla).
15. **Interferencias…** no debe encontrar nada: los agujeros de la biela miden Ø5 y los pasadores Ø4,6, solo hay **0,2 mm por lado**, así que **cualquier error de
    cuenta se ve**. (La prueba automática lo confirma: con los valores de la tabla no hay choques en θ = 0°, 30°, 60°, 90°, 120°, 150°, 180°, 240° y 300°, y con 2° de
    error en φ el pasador de la corredera choca con la biela.)

Repite con `60°` (`φ −12°`, `s −7,09`), `90°` (`−13,89°`, `−13,46`) y `0°` (`0°`, `0`).

![El mecanismo a 90°](img/e19-giro.png)

## Comprueba

- A 0° y 180° la biela queda **recta** (φ = 0°) y la corredera en un **extremo** (±12 respecto al centro de la carrera): son los **puntos muertos**: ahí la corredera
  se detiene y cambia de sentido, y la manivela no puede ser empujada por la biela.
- La carrera total (de θ = 0° a 180°) es 24 mm = 2·r. **Medir** (**I**) entre las dos posiciones de la corredera.
- Cambia **L** a 70: ¿qué parte de la tabla cambia? (La inclinación de la biela y las posiciones intermedias, no la carrera.)

## Imprimirlo

Todas las piezas **tumbadas**. Los pasadores Ø4,6 con cabeza se imprimen **como parte** de su pieza y la biela se desliza por encima, como
un **pasador con hongo**: se monta a presión, o se pone una arandela. La manivela puede llevar un **mango** (un cilindro Ø6) para moverla a mano.

## Reto

**Yugo escocés.** Sustituye la biela y la corredera por una **barra con una ranura** vertical de 6,4 mm de ancho y 24 de largo: el pasador de la
manivela se mete en la ranura y la barra se mueve **exactamente** como `x = r · cos θ` (sin la raíz de la biela). ¿Qué se pierde y qué se gana? (Se
gana un movimiento **senoidal perfecto**; se pierde que el pasador roza en la ranura en vez de tirar una biela.) Prueba también el tipo de unión **Ranura-pasador**
entre el pasador y la ranura.

**Anterior:** [Ejercicio 18](18-leva-y-seguidor.md) · **Siguiente:** [Ejercicio 20 · Tornillo sin fin y rueda](20-tornillo-sin-fin.md) · [Índice](README.md)
