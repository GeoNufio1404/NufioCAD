# Ejercicio 10 · Jarrón

**Nivel:** avanzado · **Tiempo:** 30 min · **Herramientas:** Planos de construcción, Loft, Vaciado

Un jarrón de 70 mm de alto con la base estrecha, una «barriga» de Ø52 y el cuello cerrado a Ø28. No se puede hacer con una
extrusión ni con un barrido simple: es una forma que **cambia de sección** a lo largo de la altura. Con **Loft** dibujas
tres círculos a tres alturas y el programa construye la superficie que pasa por los tres.

![Jarrón terminado](img/e10-final.png)

## Medidas

| Altura (Z) | Diámetro | Dónde se dibuja |
|---|---|---|
| 0 mm | Ø36 | plano XY |
| 30 mm | Ø52 | Plano1 (XY a 30 mm) |
| 70 mm | Ø28 | Plano2 (XY a 70 mm) |

Vaciado: paredes y fondo de 2 mm, abierto por arriba.

## Paso a paso

### 1. Dos planos más

1. **Plano** (**Shift+N**): base **Plano XY**, distancia `30` → **Plano1**. Otro **Plano** con distancia `70` → **Plano2**.

### 2. Tres perfiles

2. **Crear sketch** en el **plano XY**: **círculo** en el origen, Ø`36`. **Terminar sketch**.
3. **Crear sketch** y haz clic en **Plano1**: **círculo** en el origen (el origen del plano es el mismo punto de XY), Ø`52`.
   **Terminar sketch**.
4. **Crear sketch** en **Plano2**: **círculo** en el origen, Ø`28`. **Terminar sketch**.

![Los tres perfiles en sus planos](img/e10-perfiles.png)

### 3. Loft

5. **Loft** (**Shift+Y**): haz clic en los tres círculos **en orden**, de abajo hacia arriba (Ø36 → Ø52 → Ø28). **Suave**.
   Acepta.

   > El orden importa: si los eliges salteados (Ø36 → Ø28 → Ø52) la forma se retuerce.

   *Resultado:* un sólido liso que ensancha hasta la altura de 30 y se cierra hacia el cuello.

![Loft suave](img/e10-loft.png)

6. Para ver la diferencia, edita el Loft (doble clic) y cambia a **Recto**: se hace con dos conos pegados, con arista en el
   plano de en medio. Vuelve a **Suave**.

![Loft recto, para comparar](img/e10-recto.png)

### 4. Vaciado

7. **Vaciado** (**V**): haz clic en la **cara de arriba** (la del cuello, Ø28). **Espesor** `2`, hacia dentro. Acepta.

   *Resultado:* un jarrón hueco, abierto por arriba.

![Jarrón vaciado](img/e10-final.png)

8. Guarda como `10-jarron.nuf`.

## Comprueba

- **Sección** (**Shift+S**), plano XZ: las paredes miden 2 mm en todo el recorrido y el fondo también.

![Sección del jarrón](img/e10-seccion.png)

- Archivo › **Imprimir…**: sin avisos de paredes finas.

## Imprimirlo

Con la base en la cama y el cuello arriba. La «barriga» ensancha de Ø36 a Ø52 en 30 mm de altura (unos 15° respecto a la
vertical), un voladizo suave que no necesita soportes; la parte que se cierra hacia el cuello es voladizo hacia dentro, que
tampoco los pide. Con paredes de 2 mm (cinco perímetros de 0,4) sale estanco.

## Reto

Haz un cuarto perfil: un **hexágono** (**P**, 6 lados) de 30 mm de tamaño en un plano a 90 mm, para que el cuello termine en
forma de hexágono. ¿Qué diferencia hay entre perfiles con distinto número de lados?

**Anterior:** [Ejercicio 9](09-gancho-de-pared.md) · **Siguiente:** [Ejercicio 11 · Tornillo y tuerca](11-tornillo-y-tuerca.md) · [Índice](README.md)
