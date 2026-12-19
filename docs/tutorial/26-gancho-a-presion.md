# Ejercicio 26 · Gancho a presión (snap-fit)

**Nivel:** mecanismos 5 · **Tiempo:** 35 min · **Herramientas:** Sketch con coordenadas, Extruir, Caja, Interferencias

El **ajuste a presión** (*snap-fit*) es el «clic» de las tapas de los mandos a distancia, de las pilas, de los cierres de las cajas: una **viga en voladizo** con un **gancho** en la punta.
Al empujar, la viga **se dobla**, el gancho pasa por una ventana y la viga **vuelve a su sitio**: el gancho queda detrás y la pieza no sale. Es un mecanismo **sin ninguna pieza más**: el
muelle es el propio plástico. Aquí lo dibujas, mides **cuánto tiene que doblarse** y compruebas que **se traba**.

![El perfil de la viga con su gancho (verde) y la placa con la ventana (azul), vista desde arriba (ilustración aproximada)](img/e26-gancho.png)

## Cómo funciona

El gancho tiene dos caras: una **rampa de entrada** (inclinada: deja pasar) y una **cara de retención** (recta, perpendicular a la viga: no deja volver).

| Medida | Valor |
|---|---|
| Viga | 2 mm de grueso × 13 mm de largo × 6 mm de ancho |
| Gancho | sobresale 1,2 mm; la cara de retención está a 10 mm de la base; rampa de 10 a 13 mm |
| Ventana | placa de 1,5 mm de grueso con la ventana a **0,1 mm** de la viga |

**¿Cuánto hay que doblarla?** La viga solo tiene que apartarse lo que sobresale el gancho **por encima de la ventana**: 3,2 − 2,1 = **1,1 mm** (la ventana empieza a 2,1: 0,1 de holgura).
Y el plástico aguanta si la **deformación** de la fibra más estirada no pasa de su límite:

> **ε = 1,5 · y · h / L²** con y = flexión (1,1 mm), h = grueso (2 mm) y L = largo (13 mm) → ε = 1,5 · 1,1 · 2 / 169 = **0,0195 ≈ 2 %**.

| Material | Deformación admisible (aprox.) | ¿Vale? |
|---|---|---|
| PLA | 1,5–2 % | justo: frágil, se parte a la larga |
| PETG | 3–4 % | sí |
| Nailon / PP | 5–8 % | sí, el mejor |

Reglas para bajar ε: **alargar la viga** (ε baja con L²), **adelgazarla** (con h), o **reducir lo que sobresale el gancho**.

## Paso a paso

### 1. La viga con su gancho

1. **Crear sketch** (**S**) en el plano **XY**. Con **Línea** (**L**) dibuja el perfil cerrado, tecleando cada punto (X, Y):
   (0, 0) → (2, 0) → (2, 10) → (3.2, 10) → (3.2, 11) → (2, 13) → (0, 13) → cierra en (0, 0).

   *Resultado:* una viga de 2 × 13 con un **diente** en el costado de la derecha: la cara de abajo del diente (Y = 10) es la **retención** y la inclinada (de (3,2; 11) a (2; 13)) es la **rampa**.
2. **Extruir** (**E**) `6`. *Resultado:* una viga de 6 mm de ancho en Z.

### 2. La ventana y la prueba de inserción

La viga entra por una **placa con una ventana**. La dibujas como una placa que empieza a 0,1 mm de la viga y la vas **subiendo y bajando** para ver cómo toca el gancho.

3. **Caja** (**B**) en XY, no centrada: X `2.1`, Y `top − 1.5`, Z `−1`, Ancho `20`, Fondo `1.5`, Alto `8`, **Cuerpo nuevo** (`Placa`). Donde «top» es la **posición de la cara de arriba de la
   placa** respecto de la viga: prueba **16, 14, 12, 11.5, 10.5, 10 y 8** (cambia la **Y** de la placa: `top − 1.5`).
4. Para cada posición mira **Interferencias…** entre `Placa` y la viga. Resultado comprobado en una prueba automática:

   | Cara de arriba de la placa (Y) | ¿Se pisan? | Cuánto invade el gancho |
   |---|---|---|
   | 16 | no (la viga aún no llega) | — |
   | 14 | sí | 0,2 mm (la punta de la rampa) |
   | 12 · 11,5 · 10,5 | sí | **1,1 mm** (el máximo: lo que hay que doblar) |
   | 10 | **no**: el gancho ya pasó y la placa queda **debajo** de la cara de retención | — |
   | 8 | no | — |

   Lo que significa: entre 14 y 10,5 el gancho **empuja** a la viga (la dobla 1,1 mm como máximo); a 10 ya está **enganchado**.
5. **Retención:** con la placa en `10.01` (la placa sube 0,01 mm, como si tiraras de la pieza hacia fuera) **sí** hay interferencia: la cara de retención choca con la placa y la pieza **no sale** sin
   volver a doblar la viga. Eso es el «clic».

## Comprueba

- ¿Cuánto mide lo que invade el gancho? 3,2 − 2,1 = **1,1 mm**.
- Alarga la viga a `L = 18` (cambia el sketch: todos los Y por encima de 0 suben 5): ¿cuánto baja ε? 1,5 · 1,1 · 2 / 324 = **1,0 %**.
- **Más fácil de quitar:** pon la cara de retención también **inclinada** (de (3,2; 10) a (2; 8)): el clic sigue, pero ahora se puede sacar con fuerza (es lo que se hace en una tapa de pilas).

## Imprimirlo

**Tumbado**: el perfil (el plano XY) **sobre la cama**, de modo que las capas corran **a lo largo de la viga**. Si la imprimes **de pie**, las capas son perpendiculares a la viga y se parte
en la primera flexión. Usa PETG o nailon y 3–4 perímetros.

## Reto

**Dos ganchos enfrentados** (uno a cada lado de la viga) con una ventana de 4,4 mm (viga de 2 mm más dos ganchos de 1,2): ¿cuánto se dobla cada uno? Pruébalo con Interferencias.

**Anterior:** [Ejercicio 25](25-caja-push-push.md) · **Siguiente:** [Ejercicio 27 · Caja con tapa deslizante](27-caja-con-tapa-deslizante.md) · [Índice](README.md)
