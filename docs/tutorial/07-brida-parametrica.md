# Ejercicio 7 · Brida con parámetros

**Nivel:** intermedio · **Tiempo:** 30 min · **Herramientas:** Parámetros y expresiones, cotas ligadas, desfase inicial, Patrón circular de un agujero

Una brida de Ø80 con un cubo central y seis agujeros para tornillos en un círculo de Ø60. Es la pieza ideal para aprender
**diseño paramétrico**: en vez de escribir números sueltos, nombras las medidas importantes (`D`, `d`, `esp`, `n`) y al
cambiar un parámetro **toda la pieza se recalcula**: el diámetro, el espesor, hasta el número de agujeros.

![Brida terminada](img/e07-final.png)

## Medidas (y su nombre de parámetro)

| Parámetro | Valor | Qué es |
|---|---|---|
| `D` | 80 | diámetro exterior de la brida |
| `d` | 30 | diámetro del agujero central |
| `esp` | 8 | espesor del disco |
| `n` | 6 | cantidad de agujeros de tornillo |

Fijos: cubo Ø44 × 6 mm de alto sobre el disco; agujeros de tornillo Ø6.5 en un círculo de Ø60 (radio 30).

## Paso a paso

### 1. Los parámetros

1. **Sólido › Parámetros** (**Ctrl+Mayús+P**). Pulsa **Añadir** cuatro veces y escribe: `D` = `80`, `d` = `30`, `esp` = `8`,
   `n` = `6`. A la derecha de cada fila ves el valor calculado. Acepta.

   > Un nombre repetido o inválido sale en rojo y no deja aceptar. Evita espacios y empieza con una letra.

### 2. El disco

2. **Crear sketch** en el **plano XY**. Dibuja un **círculo** en el origen con Ø`80` y otro, concéntrico, con Ø`30`.
3. Liga las cotas a los parámetros: con **Cota** (**D**) haz clic en el círculo grande y, en vez de un número, escribe `D`
   **Enter**; haz clic en el pequeño y escribe `d` **Enter**.

   *Resultado:* las cotas del sketch llevan una **ƒ** delante (por ejemplo «ƒ80»): están ligadas a un parámetro. Las cotas
   con un número fijo no llevan ƒ.

![Sketch del disco](img/e07-sketch.svg)

4. **Terminar sketch**. Clic en la zona entre los dos círculos y **E**: en **Distancia** escribe `esp` **Enter**.

   *Resultado:* un anillo plano de 8 mm.

![Disco extruido](img/e07-disco.png)

### 3. El cubo, a más altura

5. Otro **sketch** en el **plano XY**: círculos concéntricos de Ø`44` y Ø`d` (acota el pequeño con `d`).
6. **Terminar sketch**, clic en el anillo y **E**: **Distancia** `6`, **Desfase inicial** `esp` (así empieza donde acaba el
   disco), operación **Unir**.

   *Resultado:* un cubo de 6 mm de alto sobre el disco, unido en un solo cuerpo.

![Disco con cubo](img/e07-cubo.png)

### 4. Los agujeros de tornillo

7. Otro **sketch** en el **plano XY** con un **círculo** de Ø`6.5` centrado en **(30, 0)**. **Terminar sketch**.
8. **Agujero** (**H**): ese sketch, **Simple**, Ø`6.5`, **Atravesar todo** y **Al otro lado** (el plano XY mira hacia +Z y el
   disco queda por encima). Acepta.
9. **Patrón** (**Shift+A**): en «Cuerpo» elige **Operación: Agujero**, disposición **Circular**, eje **Z**, **cantidad** `n`
   (sí, escribe el nombre del parámetro), ángulo `360°`. Acepta.

   *Resultado:* seis agujeros a 60° uno de otro.

### 5. Cambiar de medida

10. Abre **Parámetros** y cambia `n` a `8` y `D` a `100`. Acepta.

    *Resultado:* la brida crece y tiene ocho agujeros, sin tocar ninguna operación.

![Variante con n = 8 y D = 100](img/e07-variante.png)

11. **Ctrl+Z** devuelve los valores anteriores. Guarda como `07-brida.nuf`.

## Comprueba

- **Medir** (**I**) entre dos agujeros contiguos con `n = 6`: «Distancia entre ejes» ≈ 30 mm (la cuerda de 60° en un círculo
  de radio 30).
- Pon `D = 50`: el disco se queda más pequeño que el círculo de tornillos y el agujero sale fuera de la pieza. Las
  operaciones con problemas se marcan con **!** en el timeline: el mensaje te dice cuál. Vuelve a `80`.

## Reto

Haz el círculo de tornillos paramétrico: crea `Dp = 60`, acota con él el centro del círculo del sketch de los agujeros
(el círculo de Ø6.5 a `Dp/2` del origen) y el agujero central con `d`. Prueba `Dp = 70` y `D = 90`.

**Anterior:** [Ejercicio 6](06-clip-para-cables.md) · **Siguiente:** [Ejercicio 8 · Abrazadera de tubo](08-abrazadera-de-tubo.md) · [Índice](README.md)
