# Ejercicio 31 · Pinza de acción rápida (toggle clamp)

**Nivel:** mecanismos 5 · **Tiempo:** 70 min · **Herramientas:** las del ejercicio 30 (cuatro barras) + comprobar el **punto muerto**

La **pinza de acción rápida** (la de los talleres, la de los bancos de carpintería) sujeta con una fuerza enorme moviendo una palanca pequeña. Su secreto es el **punto muerto**: al final del recorrido
dos barras quedan **alineadas**, y en esa posición la fuerza que viene de la pieza apretada **no puede devolver la palanca** (se «bloquea sola»). Es el mismo mecanismo de cuatro barras del
[ejercicio 30](30-cuatro-barras.md) con otras medidas y mirado en un momento especial.

![La pinza de acción rápida: las mismas cuatro barras con otras medidas (ilustración aproximada)](img/e31-pinza.png)

## Cómo funciona

| Barra | Longitud |
|---|---|
| Bancada O₂–O₄ | **d = 40** |
| Palanca (manivela) | **a = 25** |
| Bieleta (acoplador) | **b = 20** |
| Brazo (balancín) | **c = 25** |

La bieleta (20) y el brazo (25) quedan **alineados y extendidos** cuando la distancia de A (el extremo de la palanca) a O₄ vale **20 + 25 = 45**. Eso ocurre cuando A está en
x = 2,5, y = 24,87, es decir, con la palanca a **θ ≈ 84,3°**. Es el **punto muerto**: a partir de ahí la bieleta no puede girar más sin que la palanca vuelva atrás.

| θ de la palanca | B (X; Y) | Giro de la bieleta φ | Giro del brazo ψ |
|---|---|---|---|
| 0° | (25; 20) | 0° | 0° |
| 20° | (35,45; 24,58) | −36,7° | −26,4° |
| 40° | (37,13; 24,83) | −64,0° | −30,3° |
| 60° | (32,38; 23,81) | −83,8° | −19,1° |
| 75° | (26,20; 20,84) | −99,5° | −3,4° |
| 82° | (22,10; 17,45) | −111,4° | +8,9° |
| 84° | (20,05; 15,06) | −119,3° | +16,1° |
| 85° | **no hay solución** | — | — |

A 85° la bieleta y el brazo no llegan a cerrar el lazo: es el **tope** del mecanismo. La palanca **no puede pasar de 84,3°** sin que algo se doble (en una pinza real el brazo se flexiona unas décimas y deja pasar
«un poquito» el punto muerto: es lo que da el **bloqueo**).

## Paso a paso

Se monta **igual que el ejercicio 30** con estas medidas (todo se dibuja en la pose θ = 0°: palanca de (0, 0) a A = (25, 0), bieleta de A a B = (25, 20) y brazo de O₄ = (40, 0) a B = (25, 20)).

1. **Barras:** palanca (Z 0–6), bieleta (Z 8,4–12,4, **Mover** Z `8.4`), brazo (Z 0–6): rectángulos de 8 mm de ancho con 5 mm de sobra en cada extremo (como en el ejercicio 30).
2. **Agujeros Ø5** (Cortar, antes de los pasadores): en O₂ (0, 0) y O₄ (40, 0) para las dos barras de la capa baja (Z `−0.5`, Alto `7`), y en A (25, 0) y B (25, 20) para la bieleta (Z `8.2`, Alto `4.4`).
3. **Base y ejes fijos** (Ø4,6, Z `−3`, Alto `11`, **Unir**) en O₂ y O₄; **pasadores** Ø4,6 (Z `3`, Alto `11.8`, **Unir**) en A (se funde con la palanca) y en B (se funde con el brazo). **Fija** la base.
4. **Tres uniones giratorias:** palanca ↔ eje de O₂; brazo ↔ eje de O₄; bieleta ↔ pasador de A. (La unión en B no se hace: cierra el lazo.)
5. Para cada fila de la tabla pon los tres ángulos y mira **Interferencias…**: en las **7 poses** de la tabla (de 0° a 84°) **no hay choques** (se comprobó); con 3° de error en el brazo, **sí**.
6. Guarda como `31-pinza-rapida.nuf`.

## Comprueba

- **Ventaja mecánica.** En el punto muerto la fuerza del brazo sobre la pieza crece sin límite (en teoría: por eso se bloquea). Cerca de él, con la bieleta a un ángulo pequeño α respecto del brazo, la fuerza de agarre es, como orden de magnitud
  (fórmula de la «rodilla»), ≈ F / (2 · tan α). Si a 82° mides α ≈ 3°, ¿cuánto multiplica? 1 / (2 · tan 3°) ≈ **9,5 veces**.
- El punto muerto es un **tope matemático**: dibuja la palanca a 84,3° y comprueba que la bieleta y el brazo quedan alineados (**Medir** el ángulo entre ellas: 180°).
- Si cambias el brazo a `c = 30`, ¿dónde queda el punto muerto? |O₄A| = 20 + 30 = 50 (máximo de A es 40 + 25 = 65): x = −3,44, y = 24,76 → **θ ≈ 97,9°**.

## Imprimirla

Las barras **tumbadas**; los pasadores con cabeza (como en el ejercicio 30). La palanca lleva un **mango** más largo para dar más par; y el brazo, una **zapata** (un tope) al final que apriete la pieza.
La fuerza real depende del material: el PLA se flexiona en los agujeros, usa PETG o mejor nailon con una arandela.

## Reto

**Añade el tope.** Un taco fijo que pare la palanca justo **antes** del punto muerto (a θ = 83°) y otro, pasado el punto muerto, para el bloqueo por sobrecentro. Comprueba con Interferencias que la palanca no puede ir más allá.

**Anterior:** [Ejercicio 30](30-cuatro-barras.md) · **Siguiente:** [Ejercicio 32 · Engranajes cónicos](32-engranajes-conicos.md) · [Índice](README.md)
