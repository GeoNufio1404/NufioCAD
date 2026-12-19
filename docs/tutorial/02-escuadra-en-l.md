# Ejercicio 2 · Escuadra en L

**Nivel:** fundamentos · **Tiempo:** 25 min · **Herramientas:** Línea (longitud y ángulo), Extruir simétrico, Redondeo, Agujero abocardado y avellanado

Una escuadra para unir dos tablas: un ala horizontal de 40 mm y otra vertical de 30 mm, de 5 mm de espesor y 25 mm de ancho,
con un acuerdo interior de radio 3, la esquina exterior redondeada y un agujero para tornillo en cada ala (uno con la
cabeza **abocardada** y otro **avellanada**).

![Escuadra terminada](img/e02-final.png)

## Medidas

| Qué | Valor |
|---|---|
| Ala horizontal | 40 mm de largo, 5 mm de espesor |
| Ala vertical | 30 mm de alto en total, 5 mm de espesor |
| Ancho | 25 mm (12,5 mm a cada lado del plano XY) |
| Redondeos | interior R3, esquina exterior R8 |
| Agujero del ala horizontal | Ø5 pasante, abocardado Ø9 × 3 mm, a 20 mm del origen |
| Agujero del ala vertical | Ø5 pasante, avellanado Ø9 a 90°, a 10 mm del origen |

El **origen** está en la esquina interior de la L (donde se juntan las dos alas por dentro). Así el perfil empieza justo
en el origen y se dibuja tecleando longitudes y ángulos.

## Paso a paso

### 1. El perfil en L

1. **Crear sketch** (**S**) en el **plano XY**.
2. Elige **Línea** (**L**). Haz clic en el **origen** y escribe la **longitud** y el **ángulo** de cada tramo, con **Tab**
   entre los dos y **Enter** para fijar el tramo y empezar el siguiente. El ángulo se mide desde +X, hacia arriba (0° →
   derecha, 90° → arriba, 180° → izquierda, 270° → abajo):

   | Tramo | Longitud | Ángulo | Termina en |
   |---|---|---|---|
   | 1 | 35 | 0° | (35, 0) |
   | 2 | 5 | 270° | (35, −5) |
   | 3 | 40 | 180° | (−5, −5) |
   | 4 | 30 | 90° | (−5, 25) |
   | 5 | 5 | 0° | (0, 25) |
   | 6 | 25 | 270° | (0, 0), el origen |

   Al volver al origen el contorno queda **cerrado** (si ves un punto suelto, ahí está el hueco). **Esc** suelta la
   herramienta.

![Perfil de la escuadra](img/e02-sketch.svg)

3. Revisa con **Cota** (**D**) que las medidas totales sean 40 (abajo) y 30 (izquierda). **Terminar sketch**.

### 2. Extruir hacia los dos lados

4. Clic dentro de la L y **E**. En **Dirección** elige **Simétrica** y pon **Distancia** `12.5`.

   > La extrusión simétrica aplica la distancia **a cada lado**: 12,5 + 12,5 = 25 mm de ancho, con la escuadra centrada en
   > el plano. Comprueba la flecha turquesa de la vista previa.

   *Resultado:* una L de 25 mm de ancho.

![Escuadra extruida](img/e02-extruida.png)

### 3. Redondeos

5. **Redondeo** (**F**): elige la arista del **rincón interior** (donde se unen las alas por dentro) y pon `3`. Acepta.
6. **Redondeo** otra vez: elige la arista de la **esquina exterior** y pon `8`. Acepta.

   *Resultado:* el codo queda curvo; el radio exterior es mayor que el interior para que el espesor se vea parejo.

![Escuadra con los redondeos](img/e02-redondeos.png)

### 4. El agujero del ala horizontal (con cabeza abocardada)

7. **Crear sketch** en el **plano XZ**. Dibuja un **círculo** con centro en `(20, 0)` y Ø`5`. (En el plano XZ el eje
   vertical del sketch es Z: el centro queda en el eje horizontal, en medio del ancho de la escuadra.) **Terminar sketch**.
8. **Agujero** (**H**): elige ese sketch. Tipo **Abocardado**, diámetro `5`, diámetro de la cabeza `9`, profundidad de la
   cabeza `3`, **Atravesar todo**.
9. La vista previa muestra el agujero hacia arriba o hacia abajo. La cara de arriba del ala es el plano del sketch (Y = 0),
   pero la herramienta taladra en contra de la normal del plano XZ (−Y → entra hacia +Y) y el material está del lado −Y:
   activa **Al otro lado** hasta que el abocardado quede **en la cara de arriba**. Acepta.

### 5. El agujero del ala vertical (con cabeza avellanada)

10. **Crear sketch** en el **plano YZ**. Círculo con centro en `(10, 0)` (en el YZ el eje horizontal es Y) y Ø`5`.
    **Terminar sketch**.
11. **Agujero** (**H**): ese sketch, tipo **Avellanado**, Ø`5`, cabeza `9`, ángulo del cono `90°`, **Atravesar todo**.

    Aquí **no** hace falta «Al otro lado»: la normal del plano YZ es +X y la pared de la escuadra queda hacia −X, así que el
    agujero entra en el material con la cabeza en la cara interior de la escuadra.

12. Guarda como `02-escuadra.nuf`.

## Comprueba

- **Medir** (**I**): selecciona el borde de cada agujero. Debe decir Ø5.
- **Sección** (**Shift+S**) en el plano XY o XZ: se ve el escalón del abocardado y el cono del avellanado. **Esc** la quita.
- Cambia el ancho: doble clic en **Extrusión1**, pon `10` (total 20). Los agujeros se quedan centrados porque se dibujaron
  sobre el eje.

## Si algo sale al revés

| Qué ves | Qué hacer |
|---|---|
| El agujero horizontal no corta, o corta por debajo | Activa o desactiva **Al otro lado** |
| La escuadra sale tumbada hacia dentro | Comprueba que los ángulos sean 0°, 270°, 180°, 90°, 0°, 270° |
| La cabeza abocardada queda en la cara de abajo | **Al otro lado** y vuelve a mirar |

## Reto

Añade un **nervio** de refuerzo entre las dos alas: un sketch en el plano XY con un triángulo de catetos de 15 mm que
empiece en el origen (el rincón interior), extruido **Simétrico** con distancia `2.5` (5 mm de espesor de nervio) y
unido al cuerpo (operación **Unir**).

**Anterior:** [Ejercicio 1](01-placa-de-montaje.md) · **Siguiente:** [Ejercicio 3 · Organizador](03-organizador.md) · [Índice](README.md)
