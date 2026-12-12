# Ejercicio 11 · Tornillo y tuerca roscados

**Nivel:** avanzado · **Tiempo:** 40 min · **Herramientas:** Rosca (exterior e interior), Polígono, Alinear, Interferencias

Un tornillo M8 × 25 con cabeza hexagonal y su tuerca, los dos con rosca de verdad, para imprimirlos y que **enrosquen**.
Aprendes las dos caras de la herramienta **Rosca**: una rosca **exterior** (una varilla roscada que se une a otra pieza) y una
rosca **interior** (un agujero que se corta), con la **holgura** que necesita una impresión 3D.

![Tornillo, tuerca y montaje en sección](img/e11-montaje.png)

## Medidas

| Qué | Valor |
|---|---|
| Rosca | M8 × 1.25, largo 25 mm |
| Cabeza | hexágono de 13 mm entre caras, 5,3 mm de alto |
| Tuerca | hexágono de 13 mm entre caras, 6,5 mm de alto, agujero Ø6.5 |
| Holgura de la rosca interior | 0,2 mm (para que la tuerca impresa gire sin forzar) |

> Las roscas son lo más pesado de calcular: en la versión de depuración tardan unos segundos por cada cambio. Es normal.

## Paso a paso

### 1. El tornillo

1. **Rosca** (**Shift+T**): medida **M8 × 1.25**, largo `25`, **plano XY**, Posición X `0`, Y `0`, operación **Cuerpo nuevo**.
   El panel dice el diámetro menor (6,47 mm). Acepta.

   *Resultado:* una varilla roscada de 25 mm sobre el eje Z, desde Z = 0 hasta 25.

2. **Plano** (**Shift+N**): **Plano XY**, distancia `25` → **Plano1** (a la altura del final de la varilla).
3. **Crear sketch** en **Plano1**. **Polígono circunscrito** (**P**): clic en el origen, `6` lados, tamaño `13`
   (entre caras paralelas). **Terminar sketch**.

   > «Circunscrito» significa que el polígono rodea a un círculo de diámetro 13: las caras planas del hexágono tocan ese
   > círculo, así que la medida **entre caras** es 13 (que es lo que mide la llave). Si usaste «inscrito», el hexágono se
   > mide entre vértices: pon `15` (13 / cos 30° ≈ 15,01) para obtener el mismo. Comprueba con **Cota** (**D**) que dos lados
   > paralelos estén a 13.

![Sketch del hexágono](img/e11-sketch.svg)

4. Clic dentro del hexágono, **E**, **Distancia** `5.3`, operación **Unir**. Acepta.

   *Resultado:* la cabeza, unida a la varilla en un solo cuerpo.

![Tornillo terminado](img/e11-tornillo.png)

### 2. La tuerca

5. **Crear sketch** en el **plano XY**. **Polígono circunscrito** centrado en **(30, 0)** con `6` lados y tamaño `13`, y un
   **círculo** del mismo centro, Ø`6.5`. **Terminar sketch**.
6. Clic en la zona entre el círculo y el hexágono, **E**, **Distancia** `6.5`, operación **Cuerpo nuevo**. Acepta.

   *Resultado:* una tuerca lisa por dentro (el círculo dentro del hexágono hace el agujero), a 30 mm del tornillo.

7. **Rosca** (**Shift+T**): **M8 × 1.25**, **plano XY**, Posición X `30`, Y `0`, operación **Cortar (rosca interior)**,
   **Holgura** `0.2`, largo `6.5`. Acepta.

   > Con **Cortar** desaparece «Chaflán de entrada» y aparece «Holgura»: el agujero sale del perfil del tornillo más esa
   > holgura. Impreso, un agujero exacto no deja pasar el tornillo; con 0,15–0,2 mm entra sin forzar.
   > Si la rosca sale por debajo de la tuerca en vez de dentro, cambia el signo del largo.

![Tuerca en sección](img/e11-tuerca.png)

### 3. Armar la pareja

8. **Alinear** (**A**, con ningún sketch abierto): haz clic en la **pared roscada del agujero** de la tuerca y luego en la
   **superficie cilíndrica de la rosca** del tornillo. Los dos ejes quedan en línea y la tuerca se mete en el tornillo.
   Con **Desfase** colócala a unos `10` mm de la base (sobre la parte roscada). Acepta.
9. **Interferencias…**: sin volumen común (la holgura de 0,2 mm lo evita).
10. **Sección** (**Shift+S**) por el plano XZ: ves los dientes de la tuerca entre los del tornillo, con la holgura entre ellos.

![Pareja en sección](img/e11-montaje.png)

11. Guarda como `11-tornillo.nuf`.

## Comprueba

- **Medir**: el diámetro exterior de la rosca es Ø8 y el diámetro menor, 6,47.
- Archivo › **Imprimir…** con los dos cuerpos: léete los avisos (voladizos, paredes finas). La rosca es fina, así que es
  normal que avise de detalles pequeños.

## Imprimirlos

Tornillo: con la **cabeza en la cama** y la varilla hacia arriba (así el hexágono no lleva voladizos). Tuerca: apoyada en una de
sus caras planas. Capa de 0,12–0,16 mm para que la rosca salga fina.

## Reto

Prueba una rosca **trapezoidal** Tr10 × 2 (la lista «Medida» las incluye): los dientes son más anchos y cuadrados, de los de
tornillos de avance. Y prueba **Rosca a izquierdas**.

**Anterior:** [Ejercicio 10](10-jarron.md) · **Siguiente:** [Ejercicio 12 · Caja para electrónica](12-caja-para-electronica.md) · [Índice](README.md)
