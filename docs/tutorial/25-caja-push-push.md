# Ejercicio 25 · Caja push-push (se abre con un toque, se cierra con otro)

**Nivel:** mecanismos 5 (final) · **Tiempo:** 2 h · **Herramientas:** todo lo anterior: Caja + Vaciado, Plano de construcción, Sketch con coordenadas, Extruir (Cortar), Cilindro, Agujero, Mover, Interferencias, Sección, Componentes

El proyecto de cierre: una **cajita con un cajón** que se **cierra al empujarlo una vez** (queda enclavado) y **salta unos milímetros al empujarlo otra vez**, listo para tirar de él. Lleva dentro
el **corazón** del ejercicio 24, un **muelle** y un **pasador**. Reúne carcasa (3), cajón (14, 23), ranura grabada (24) y comprobación por estados.

> **Qué está demostrado.** El recorrido del pasador por el corazón (la simulación del [ejercicio 24](24-corazon-push-push.md), `nuf_tests "[t24]"`) y que la caja se construye con los pasos de abajo y el pasador cabe en cada uno de los cinco estados
> sin tocar nada (`nuf_tests "[t25]"`). **Lo que no se probó:** el rozamiento real y la varilla de plástico o de acero. Imprime primero **solo el cajón** (ver «Imprimirla y afinarla»).

![Cajón suelto, saltado 8 mm](img/e25-abierta.png)

## Cómo funciona

El cajón es el **émbolo** del ejercicio 24: lleva la ranura en forma de corazón **en su cara de abajo**, y el **pasador** sale hacia arriba del **suelo de la carcasa**, a través de una **ranura**
en el suelo por la que se desplaza de lado. Va en la punta de una **varilla** que pivota (37 mm de largo, tendida por debajo del suelo). Un **muelle** detrás del cajón lo empuja hacia fuera.

![Los cinco estados vistos desde arriba](img/e25-estados.svg)

| Estado | Cajón | Qué ha pasado |
|---|---|---|
| ① suelto | fuera: la cara delantera sobresale 5,5 mm de la carcasa | reposo con el cajón abierto |
| ② a tope | metido del todo (12,5 mm desde el reposo) | primera pulsación |
| ③ cerrado | 8,25 mm dentro desde el reposo: **enclavado** | sueltas, y el corazón retiene el pasador |
| ④ a tope | otra vez metido del todo | segunda pulsación |
| ⑤ → ① | vuelve a salir | sueltas, y el muelle lo saca |

![Planta, cerrado (sin la tapa)](img/e25-planta-cerrada.png)

## Medidas

| Pieza | Valor |
|---|---|
| Carcasa | 70 × 50 × 26 exterior, pared 3, abierta por +X; interior 67 × 44 × 20 |
| Cajón | 60 × 43,2 × 19,4 (0,4 de aire por lado), pared y suelo de 3 |
| Recorrido | 12,5 mm (8,25 hasta el enclavado) |
| Ranura | la del ejercicio 24 (X de cada punto = v + 8,1), en la cara de abajo del cajón |
| Pasador | varilla Ø1,75, 37 mm, pivota en un agujero del suelo; punta en (X 8, Y de −4,3 a 4,05) |
| Muelle | compresión, Ø6 × 24 mm |

## Paso a paso

### 1. La carcasa

1. **Caja** (**B**) **Centrada**, XY: X `0`, Y `0`, Z `−3`, Ancho `70`, Fondo `50`, Alto `26`, **Cuerpo nuevo** (`Carcasa`). **Vaciado** (**V**): grosor `3`, **quita la cara del frente (+X)**.
   *Resultado:* interior X de −32 a 35, Y de −22 a 22 y Z de 0 a 20.
2. **Ranura del pasador:** **Caja** (no centrada) en **Cortar**: X `6.6`, Y `−5.4`, Z `−3`, Ancho `2.8`, Fondo `10.6`, Alto `3` (atraviesa el suelo). Por aquí asoma el pasador y se mueve de lado.
   **Agujero del pivote:** **Cilindro** Ø`1.9`, X `−29`, Y `0`, Z `−3`, Alto `3`, **Cortar**.
3. **Canal de la varilla** en la cara de abajo: **Crear sketch** en la **cara de abajo** de la carcasa y dibuja con **Línea** un trapecio (un abanico que va del pivote a la ranura): (X, Y) = (−29.5, −1.2), (−29.5, 1.2), (9.4, 5.6), (9.4, −5.6). **Extruir › Cortar**, **Distancia** `2` hacia dentro del suelo (queda 1 mm de suelo por encima).
4. **Pasador:** **Cilindro** Ø`1.75`, X `8`, Y `−4.3`, Z `−2`, Alto `3.7` (**Cuerpo nuevo**, `Pasador`): es la punta (estado ①); su otro extremo gira en el agujero del pivote por el canal.
   Sobresale del suelo 1,7 mm y entra 1,4 mm en la ranura del cajón.

### 2. El cajón

5. **Caja** (no centrada): X `−19.5`, Y `−21.6`, Z `0.3`, Ancho `60`, Fondo `43.2`, Alto `19.4`, **Cuerpo nuevo** (`Cajón`). **Vaciado**: grosor `3`, **sin la cara de arriba**.
   Está dibujado en el **reposo** (estado ①): sobresale 5,5 mm de la carcasa.
6. **Refuerzo del muelle:** **Cilindro** Ø`10` en el plano **YZ** (X del formulario = Y mundo `0`; Y del formulario = Z mundo `12`), Posición Z (la X del mundo) `−16.5`, Alto `14`, **Unir** al cajón. Y el
   **alojamiento**: **Cilindro** Ø`6.4`, mismo centro, Posición Z `−19.5`, Alto `12`, **Cortar**. El muelle (Ø6 × 24) asienta aquí y empuja contra la pared de atrás de la carcasa (X = −32).

### 3. La ranura en la cara de abajo

7. **Plano** (**Mayús+N**): plano de construcción paralelo a XY a **Z `0.3`** (la cara de abajo del cajón).
8. **Crear sketch** en ese plano y dibuja con **Línea** el **contorno exterior** (clic y teclea X, Y de cada punto; son los del ejercicio 24 con X = 8,1 + v):

   | Punto | X | Y |
   |---|---|---|
   | 1 | 7.1 | −5.75 |
   | 2 | 7.1 | −4.06 |
   | 3 | 12.2 | 5.75 |
   | 4 | 21.5 | 5.75 |
   | 5 | 21.5 | 4.1 |
   | 6 | 19.53 | −0.6 |
   | 7 | 21.5 | −0.6 |
   | 8 | 21.5 | −1.88 |
   | 9 | 19.18 | −5.75 |

   Y la **isla** (corazón) de 8 puntos:

   | Punto | X | Y | | Punto | X | Y |
   |---|---|---|---|---|---|---|
   | 1 | 11.7 | 0 | | 5 | 15.1 | 0 |
   | 2 | 14.1 | 3.0 | | 6 | 16.7 | −2.0 |
   | 3 | 15.7 | 2.9 | | 7 | 15.7 | −2.9 |
   | 4 | 16.7 | 2.0 | | 8 | 14.1 | −3.0 |

9. Selecciona la **región entre el contorno y la isla** y **Extruir › Cortar**, **Distancia** `1.6` (hacia arriba, dentro del suelo del cajón). No hay nicho aparte: la hendidura es la forma de la isla.

### 4. Probar los cinco estados

La punta del pasador está en (X 8; Y −4,3) en el estado ①. Para cada estado, **mueves el `Cajón` en X** (hacia −X al meterlo) y la **punta del `Pasador`** de lado, a la **Y** que toca (por eso la varilla pivota):

| Estado | Mover el cajón en X | Punta del pasador, Y (u) |
|---|---|---|
| ① | `0` | −4,3 |
| ② | `−12.5` | −1,8 (al subir, el techo inclinado lo lleva hacia la derecha) |
| ③ | `−8.25` | `0` (en la hendidura) |
| ④ | `−12.5` | `4.05` |
| ⑤ | `−2.5` | `0.5` (bajando bajo la punta del corazón) |

10. **Interferencias…** entre `Cajón` y `Pasador` en cada estado: debe dar **cero** (la punta está dentro de la ranura). También `Cajón` y `Carcasa` en ② (a tope): **no** deben pisarse; el cajón llega a X = −32, justo a la pared de atrás.
    Como control, prueba el cajón a tope (−12.5) con la punta en Y `0`: **debe chocar** (el techo inclinado cierra el paso recto).
11. **Sección** (**Mayús+S**) por Z = 12 para ver la caja desde arriba en cada estado, como en las imágenes.
12. **Componentes**: pon `Carcasa`, `Cajón`, `Pasador` en un componente `Caja push-push`. Guarda como `25-caja-push-push.nuf`.

![Cajón enclavado (estado ③)](img/e25-cerrada.png)

## Imprimirla y afinarla

1. **Primero, solo el cajón** boca arriba (la ranura **hacia arriba**) y la carcasa por separado: no imprimas todo hasta que el corazón funcione. Si hay que cambiar el corazón, cambia solo el cajón.
2. **Pasador:** un trozo de filamento de 1,75 mm doblado en «U»: un brazo de 37 mm tendido por el canal, un extremo de 2 mm hacia arriba en el agujero del pivote y el otro, de 3,7 mm, hacia arriba por la ranura. Tapa el canal por debajo con cinta ancha o una tapa impresa para que no se salga.
3. **Muelle:** de ferretería, Ø6 × 24; si es muy duro, córtale una espira.
4. Pasa por la tabla de **«Afinar con una pieza de prueba»** del [ejercicio 24](24-corazon-push-push.md). Cambia los números en `docs/tutorial/_generador/pushpush.py` antes de imprimir, para ver si el ciclo sigue cerrando.

## Comprueba

- Con el cajón en ③, ¿cuánto queda su cara delantera por dentro de la carcasa? **2,75 mm** (el cajón llega a X = 32,25 y la carcasa a 35).
- ¿Cuántos milímetros salta el cajón al abrirse? **8,25**.
- ¿Qué pasa si quitas el pasador? El cajón sale **entero**: el pasador es también el **tope** que lo retiene.

## Reto

Haz que el cajón **salga del todo** y se pueda sacar: añade al suelo una **ranura de salida** para levantar el pasador (una pestaña a la que le des la vuelta con el dedo) o diseña el pasador **extraíble**. Y piensa cómo darle a la **cara delantera** un **frente** más grande que
la boca de la carcasa (un marco de 4 mm) para que quede **a ras** cuando esté cerrado.

## Y ahora, ¿qué?

Has recorrido: unión giratoria (13, 15, 17–19, 21), deslizante (14, 16, 23), engranajes (15, 20, 21), cremallera (16, 23), trinquete (17), leva (18), biela (19), bisagra y clip (22) y el push-push (24, 25). Con eso ya puedes **leer** casi cualquier mecanismo de
una impresora 3D o de un juguete y **replicarlo**. El siguiente paso es **elegir uno que uses** (un cierre, un pestillo, una manivela), buscar cómo está hecho, y modelarlo con la receta del final de los [fundamentos](mecanismos-fundamentos.md).

**Anterior:** [Ejercicio 24](24-corazon-push-push.md) · **Siguiente:** [Ejercicio 26 · Gancho a presión](26-gancho-a-presion.md) · [Índice](README.md)
