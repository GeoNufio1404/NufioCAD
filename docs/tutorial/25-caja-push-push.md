# Ejercicio 25 · Caja push-push (se abre con un toque, se cierra con otro)

**Nivel:** mecanismos 5 (final) · **Tiempo:** 2 h · **Herramientas:** todo lo anterior: Caja + Vaciado, Plano de construcción, Sketch con coordenadas, Extruir (Cortar), Cilindro, Agujero, Mover, Interferencias, Sección, Componentes

El proyecto de cierre: una **cajita con un cajón** que se **cierra al empujarlo una vez** (queda enclavado) y **salta unos milímetros al empujarlo otra vez**, listo para tirar de él. Lleva dentro
el **corazón** del ejercicio 24, un **muelle** y un **pasador**. Reúne carcasa (3), cajón (14, 23), ranura grabada (24) y comprobación por estados.

> ⚠️ **Ejercicio experimental.** Depende del corazón del [ejercicio 24](24-corazon-push-push.md), cuyo recorrido del pasador **no está demostrado** (ver el aviso de ese ejercicio):
> la carcasa, el cajón, la ranura y el pasador se construyen igual, pero el «clic» de enclavamiento hay que **validarlo imprimiendo** y ajustando la ranura.

![Cajón suelto, saltado 8 mm](img/e25-abierta.png)

## Cómo funciona

El cajón es el **émbolo** del ejercicio 24: lleva la ranura en forma de corazón **en su cara de abajo**, y el **pasador** va fijo en el **suelo de la carcasa**, apuntando hacia arriba. Un
**muelle** detrás del cajón lo empuja hacia fuera.

![Los cinco estados vistos desde arriba](img/e25-estados.svg)

| Estado | Cajón | Qué ha pasado |
|---|---|---|
| ① suelto | fuera, 8,2 mm más que cerrado | reposo con el cajón abierto |
| ② a tope | metido del todo (a 11,5 mm del reposo) | primera pulsación |
| ③ cerrado | 8,2 mm dentro: **enclavado** | sueltas, y el corazón retiene el pasador |
| ④ a tope | otra vez metido del todo | segunda pulsación |
| ⑤ → ① | vuelve a salir | sueltas, y el muelle lo saca |

![Planta, cerrado (sin la tapa)](img/e25-planta-cerrada.png)

## Medidas

| Pieza | Valor |
|---|---|
| Carcasa | 70 × 50 × 26 exterior, pared 3, abierta por +X; interior 67 × 44 × 20 |
| Cajón | 60 × 43,2 × 19,4 (0,4 de aire por lado), pared y suelo de 3 |
| Recorrido | 11,5 mm (8,2 hasta el enclavado) |
| Ranura | la del ejercicio 24, en la cara de abajo del cajón |
| Pasador | varilla Ø1,8 acodada, pivota en un agujero del suelo |
| Muelle | compresión, Ø6 × 24 mm |

## Paso a paso

### 1. La carcasa

1. **Caja** (**B**) **Centrada**, XY: X `0`, Y `0`, Z `−3`, Ancho `70`, Fondo `50`, Alto `26`, **Cuerpo nuevo** (`Carcasa`). **Vaciado** (**V**): grosor `3`, **quita la cara del frente (+X)**.
   *Resultado:* interior X de −32 a 35, Y de −22 a 22 y Z de 0 a 20.
2. **Agujero del pasador** (**H**) en la cara de abajo del interior (Z = 0): Ø`1.9` en **(X `−15`, Y `−7.6`)**, **Atravesar el suelo**. Y el **agujero del pivote** de la varilla: Ø`1.9` en **(X `−29`, Y `0`)**.
   Pon un **Cilindro** Ø`1.8` (`Pasador`) en el primero, Z `−3`, Alto `4.5` (sobresale 1,5 mm del suelo): es la punta; su otro extremo pivota en el agujero de (−29, 0).

### 2. El cajón

3. **Caja** (no centrada): X `−20.5`, Y `−21.6`, Z `0.3`, Ancho `60`, Fondo `43.2`, Alto `19.4`, **Cuerpo nuevo** (`Cajón`). **Vaciado**: grosor `3`, **sin la cara de arriba**.
   Está dibujado en el **reposo** (estado ①): sale 8,2 mm de más.
4. **Refuerzo del muelle:** **Cilindro** Ø`10` en el plano **YZ** (X del formulario = Y mundo `0`; Y del formulario = Z mundo `12`), Posición Z (la X del mundo) `−17.5`, Alto `14`, **Unir** al cajón. Y el
   **alojamiento**: **Cilindro** Ø`6.4`, mismo centro, Posición Z `−20.5`, Alto `12`, **Cortar**. El muelle (Ø6 × 24) asienta aquí y empuja contra la pared de atrás de la carcasa (X = −32).

### 3. La ranura en la cara de abajo

5. **Plano** (**Mayús+N**): plano de construcción paralelo a XY a **Z `0.3`** (la cara de abajo del cajón).
6. **Crear sketch** en ese plano y dibuja con **Línea** el **contorno exterior** (clic y teclea X, Y de cada punto; son los del ejercicio 24 con X = −15 + v):

   | Punto | X | Y |
   |---|---|---|
   | 1 | −16.2 | −8.8 |
   | 2 | −16.2 | 2.0 |
   | 3 | −12.0 | 8.8 |
   | 4 | −2.6 | 8.8 |
   | 5 | −2.6 | −8.8 |

   Y la **isla** (corazón) de 12 puntos:

   | Punto | X | Y | | Punto | X | Y |
   |---|---|---|---|---|---|---|
   | 1 | −7.8 | 0 | | 7 | −12.2 | 0 |
   | 2 | −6.4 | 1.2 | | 8 | −10.6 | −4.4 |
   | 3 | −5.8 | 3.2 | | 9 | −9.0 | −5.4 |
   | 4 | −7.0 | 5.0 | | 10 | −7.0 | −5.0 |
   | 5 | −9.0 | 5.4 | | 11 | −5.8 | −3.2 |
   | 6 | −10.6 | 4.4 | | 12 | −6.4 | −1.2 |

7. Selecciona la **región entre el contorno y la isla** y **Extruir › Cortar**, **Distancia** `1.6` (hacia arriba, dentro del suelo del cajón). Después, el **nicho**: **Caja** en Cortar, X de `−7.8` a `−5.4`, Y de `−1.2` a `1.2`,
   profundidad `2.2` desde Z = 0,3.

### 4. Probar los cinco estados

La punta del pasador está en (−15; −7,6) en el estado ①. Para cada estado, **mueves el `Cajón` en X** (hacia −X al meterlo) y la **punta del `Pasador`** de lado, a la **u** que toca (por eso la varilla pivota):

| Estado | Mover el cajón en X | Punta del pasador, Y (u) |
|---|---|---|
| ① | `0` | −7,6 |
| ② | `−11.5` | −7,6 (y, al subir, la pared lo lleva hacia 0) |
| ③ | `−8.2` | `0` (en el nicho) |
| ④ | `−11.5` | `+1.2` |
| ⑤ | `−4` | `+7.6` |

8. **Interferencias…** entre `Cajón` y `Pasador` en cada estado: debe dar **cero** (la punta está dentro de la ranura). También `Cajón` y `Carcasa` en ② (a tope): **no** deben pisarse; el cajón llega a X = −32, justo a la pared de atrás.
9. **Sección** (**Mayús+S**) por Z = 12 para ver la caja desde arriba en cada estado, como en las imágenes.
10. **Componentes**: pon `Carcasa`, `Cajón`, `Pasador` en un componente `Caja push-push`. Guarda como `25-caja-push-push.nuf`.

![Cajón enclavado (estado ③)](img/e25-cerrada.png)

## Imprimirla y afinarla

1. **Primero, solo el cajón** boca arriba (la ranura **hacia arriba**) y la carcasa por separado: no imprimas todo hasta que el corazón funcione. Si hay que cambiar el corazón, cambia solo el cajón.
2. **Pasador:** un trozo de filamento de 1,75 mm doblado en «L»; la parte larga (≈ 30 mm) entra en el agujero de pivote y la punta (3 mm) en la ranura. Fíjalo con una gota de pegamento por debajo.
3. **Muelle:** de ferretería, Ø6 × 24; si es muy duro, córtale una espira.
4. Pasa por la tabla de **«Afinar con una pieza de prueba»** del [ejercicio 24](24-corazon-push-push.md). Lo normal es 2 a 4 iteraciones del corazón.

## Comprueba

- Con el cajón en ③, ¿cuánto sale la cara delantera respecto a la carcasa? **3,7 mm dentro** (el cajón mide 60 y la carcasa llega a X = 35).
- ¿Cuántos milímetros salta el cajón al abrirse? **8,2**.
- ¿Qué pasa si quitas el pasador? El cajón sale **entero**: el pasador es también el **tope** que lo retiene.

## Reto

Haz que el cajón **salga del todo** y se pueda sacar: añade al suelo una **ranura de salida** para levantar el pasador (una pestaña a la que le des la vuelta con el dedo) o diseña el pasador **extraíble**. Y piensa cómo darle a la **cara delantera** un **frente** más grande que
la boca de la carcasa (un marco de 4 mm) para que quede **a ras** cuando esté cerrado.

## Y ahora, ¿qué?

Has recorrido: unión giratoria (13, 15, 17–19, 21), deslizante (14, 16, 23), engranajes (15, 20, 21), cremallera (16, 23), trinquete (17), leva (18), biela (19), bisagra y clip (22) y el push-push (24, 25). Con eso ya puedes **leer** casi cualquier mecanismo de
una impresora 3D o de un juguete y **replicarlo**. El siguiente paso es **elegir uno que uses** (un cierre, un pestillo, una manivela), buscar cómo está hecho, y modelarlo con la receta del final de los [fundamentos](mecanismos-fundamentos.md).

**Anterior:** [Ejercicio 24](24-corazon-push-push.md) · **Siguiente:** [Ejercicio 26 · Gancho a presión](26-gancho-a-presion.md) · [Índice](README.md)
