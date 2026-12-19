# Ejercicio 1 · Placa de montaje

**Nivel:** fundamentos · **Tiempo:** 20 min · **Herramientas:** sketch, rectángulo por centro, círculo, Cota, Extruir, Redondeo

Una placa de 60 × 40 × 5 mm con cuatro agujeros de Ø5 y las esquinas redondeadas. Sirve de base para casi cualquier montaje
(una placa para atornillar un sensor, una tapa, un soporte). Con ella recorres el camino completo: **sketch → perfil →
extrusión → acabado**.

![Placa terminada](img/e01-final.png)

## Medidas

| Qué | Valor |
|---|---|
| Placa | 60 × 40 mm, espesor 5 mm, centrada en el origen |
| Agujeros | 4 × Ø5, a 10 mm de cada lado (centros en X = ±20, Y = ±10) |
| Esquinas | radio 5 mm |

## Paso a paso

### 1. El sketch de la placa

1. **Ctrl+N** para un diseño nuevo.
2. Pestaña **SÓLIDO** › **Crear sketch** (**S**) y haz clic en el **plano XY**. La vista se pone mirando el sketch.
3. En el desplegable de **Rectángulo** (pestaña SKETCH) elige **Rectángulo por centro**. Haz clic en el **origen** (se pega
   solo) y, sin mover más, escribe `60` **Tab** `40` **Enter**.

   *Resultado:* un rectángulo centrado en el origen con las cotas 60 y 40.

### 2. Los cuatro agujeros

4. Elige **Círculo** (**C**). Haz clic en el punto **X = 20, Y = 10** (mira las coordenadas del cursor; con la rejilla de
   10 mm se pega solo) y escribe `5` **Enter**.

   *Resultado:* un círculo de Ø5. La herramienta sigue activa.
5. Repite en **(−20, 10)**, **(−20, −10)** y **(20, −10)**. Pulsa **Esc** para soltar la herramienta.
6. Fija la posición de un agujero para ver cómo se acota: pulsa **D** (Cota), haz clic en el **centro** del círculo de
   arriba a la derecha y en el **lado derecho** del rectángulo; escribe `10` **Enter**. Repite con el **lado de arriba**.

   > Una cota entre un punto y una línea mide la **distancia perpendicular**. Así el agujero queda a 10 mm de cada borde
   > aunque cambies el tamaño de la placa.

![Sketch de la placa](img/e01-sketch.svg)

7. Pulsa **Terminar sketch**.

### 3. Extruir

8. Haz clic **dentro del rectángulo**, en la zona azul entre los círculos y el borde (no dentro de un círculo). Pulsa **E**.
9. Pon **Distancia** `5` y acepta. Deja la operación en «Cuerpo nuevo».

   *Resultado:* una placa con los cuatro círculos convertidos en agujeros. En el timeline aparece **Extrusión1**.

![Placa extruida, con las esquinas vivas](img/e01-extruida.png)

### 4. Redondear las esquinas

10. Pulsa **F** (Redondeo). Haz clic en las **cuatro aristas verticales** (las de las esquinas; las elegidas se marcan en
    azul).
11. Pon **Radio** `5` y acepta.

    *Resultado:* las esquinas quedan redondeadas, como en la imagen del principio. **Redondeo1** en el timeline.

12. Guarda: **Ctrl+S** › `01-placa.nuf`.

## Comprueba

- Pulsa **I** (Medir) y haz clic en dos agujeros contiguos: «Distancia entre ejes» debe ser **40** (o 20, según la pareja).
- Gira la vista: los agujeros deben cruzar toda la placa.
- Doble clic en **Extrusión1** en el timeline, cambia la distancia a `3` y acepta: la placa se adelgaza y el redondeo la
  sigue (editar el pasado no rompe lo que viene después).

## Reto

Cambia las esquinas a radio 8 y los agujeros a Ø6,5 (edita el Redondeo1 y las cotas del sketch con doble clic). ¿Sigue
siendo válida? ¿Qué pasa si pones un radio de 25 en las esquinas? (El panel te avisa de que es imposible.)

**Siguiente:** [Ejercicio 2 · Escuadra en L](02-escuadra-en-l.md) · [Índice](README.md)
