# Ejercicio 6 · Clip para cables

**Nivel:** intermedio · **Tiempo:** 30 min · **Herramientas:** Círculo concéntrico, Recortar, Cota punto–línea, Caja que corta, Agujero sobre una cara, Patrón de un agujero

Un clip para sujetar un cable de Ø7 a una pared o a un escritorio: un anillo abierto por arriba (el cable entra a presión) y
una brida con dos agujeros para tornillos. Es una pieza pequeña con un truco muy típico del sketch: dibujar formas que se
**solapan** y **recortar** lo que sobra.

![Clip terminado con un cable de referencia](img/e06-con-cable.png)

## Medidas

| Qué | Valor |
|---|---|
| Anillo | Ø14 exterior, Ø7 interior (el cable pasa justo; para uno más grueso cambia el Ø7) |
| Brida | 24 × 3 mm, bajo el anillo |
| Largo del clip | 10 mm |
| Abertura | 5 mm de ancho, arriba |
| Agujeros de la brida | 2 × Ø3.5, a ±8.5 mm del centro |

## Paso a paso

### 1. Las figuras que se solapan

1. **Crear sketch** (**S**) en el **plano XY**.
2. **Círculo** (**C**): clic en el **origen** y escribe `14` **Enter** (Ø14). Otro **círculo** con el mismo centro (clic en el
   origen, el programa se pega al punto) y `7` **Enter**.
3. **Rectángulo por centro**: clic cerca de **(0, −10)** y `24` **Tab** `3` **Enter** (24 × 3). No importa que no caiga exacto:
   se coloca con cotas.
4. Con **Cota** (**D**) coloca el rectángulo: clic en el **origen** (centro de los círculos) y en el **lado de arriba** del
   rectángulo → `5.5`; clic en el origen y en el **lado izquierdo** → `12`.

   > Una cota entre un punto y una línea fija la distancia perpendicular. Con esas dos cotas, el rectángulo queda
   > centrado bajo el anillo y a 5,5 mm del centro por arriba y 8,5 por abajo.

![Antes de recortar](img/e06-antes.svg)

### 2. Recortar lo que sobra

5. **Recortar** (**T**). Haz clic en cada trozo que sobra:
   - el **arco del círculo exterior que queda dentro del rectángulo** (la parte de abajo del anillo: clic cerca de (0, −7));
   - el **lado de arriba del rectángulo** entre los dos puntos donde corta al anillo (clic cerca de (0, −5.5)).

   *Resultado:* un único contorno en forma de «anillo con pie». **Esc** para soltar la herramienta.

![Después de recortar](img/e06-despues.svg)

6. **Terminar sketch**.

### 3. Dar largo y abrir el anillo

7. Clic en el perfil (en la zona azul del anillo o de la brida, no en el hueco del cable) y **E**, **Distancia** `10`. Acepta.

![Clip extruido](img/e06-extruida.png)

8. **Caja** (**B**): **plano XY**, **Centrada**, Posición **X** `0`, **Y** `5`, **Z** `-1`; Ancho `5`, Fondo `8`, Alto `12`;
   operación **Cortar**. Acepta.

   *Resultado:* una abertura de 5 mm arriba del anillo. Como el cable mide 7, el plástico tiene que ceder un poco para
   que entre; una vez dentro, el cable queda sujeto. Si el cable cuesta mucho, agranda la abertura a 6 mm.

### 4. Agujeros de la brida

9. **Agujero** (**H**) sin sketch: haz clic en la **cara de arriba de la brida** (la que mira hacia el anillo, fuera del
   anillo, cerca de un extremo). El agujero aparece donde hiciste clic y entra hacia dentro de la pieza. Pon Ø`3.5`,
   **Atravesar todo**, y ajusta **Posición X / Y** hasta que quede **centrado a lo ancho de la brida (en el centro de
   sus 10 mm) y a 8,5 mm del centro del clip**; la vista previa te lo enseña y **Medir** (**I**) lo confirma. Acepta.
10. **Patrón** (**Shift+A**): en «Cuerpo» elige **Operación: Agujero**, **Lineal**, eje **X**, **cantidad** `2`,
    **distancia** `17` (de ±8,5 a ∓8,5). Según en qué extremo pusieras el primer agujero, la distancia puede ser `−17`.

    *Resultado:* dos agujeros simétricos, uno a cada lado del anillo.

![Clip terminado](img/e06-final.png)

11. Guarda como `06-clip.nuf`.

## Comprueba

- Vista desde arriba (ViewCube, «Superior»): el anillo con su abertura y los dos agujeros alineados.
- **Medir**: el diámetro interior del anillo debe dar Ø7 y la distancia entre agujeros, 17.
- Archivo › **Imprimir…**: la revisión no debería avisar de paredes finas (la del anillo es de 3,5 mm).

## Imprimirlo

Con la brida apoyada en la cama y el anillo hacia arriba; imprime 2–3 copias y atorníllalas a unos 10 cm una de otra.

## Reto

Haz un clip **doble** para dos cables: copia el clip con **Mover › Crear una copia** (X = 20) y únelos con una **Caja**
que una las dos bridas.

**Anterior:** [Ejercicio 5](05-soporte-de-celular.md) · **Siguiente:** [Ejercicio 7 · Brida paramétrica](07-brida-parametrica.md) · [Índice](README.md)
