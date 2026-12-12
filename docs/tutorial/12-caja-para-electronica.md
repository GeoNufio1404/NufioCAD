# Ejercicio 12 · Caja para electrónica (proyecto)

**Nivel:** proyecto · **Tiempo:** 40 min · **Herramientas:** generador **Caja con tapa**, Parámetros, Caja que corta, Mover, Exportar

Para terminar, un proyecto completo con las herramientas **generadoras**: una caja de 100 × 60 × 40 mm con tapa atornillada
para una placa de electrónica (un Arduino, una Raspberry Pi Zero, un módulo con pantalla), con ranuras de ventilación y una
abertura para el cable USB. El generador hace en un clic lo que haría falta una hora de operaciones, y todo lo que crea son
operaciones normales con parámetros que puedes editar después.

> Las imágenes de este ejercicio son una **aproximación** de lo que genera la herramienta (cuerpos, postes y agujeros con
> las medidas de `docs/generadores.md`); los detalles de forma pueden diferir un poco en tu pantalla.

![Caja con su tapa, ranuras y abertura USB](img/e12-final.png)

## Medidas

| Qué | Valor |
|---|---|
| Caja | 100 × 60 × 40 mm, paredes 2 mm, fondo 2 mm, esquinas R3 |
| Tapa | 100 × 60 × 2 mm, cierra con 4 tornillos M3 |
| Postes | Ø8, con agujero de Ø2.5 (el tornillo se rosca en el plástico) |
| Agujeros de la tapa | Ø3.4 (el tornillo pasa libre) |
| Ranuras de ventilación | 3 por pared larga |
| Abertura USB | 12 × 6 mm en una pared corta |

## Paso a paso

### 1. El generador

1. Pestaña **HERRAMIENTAS** › **Caja con tapa** (o el menú Herramientas). A la derecha sale un formulario y la vista previa
   muestra la caja y su tapa al lado.
2. Rellena las preguntas (las que no cambies quedan por defecto): Ancho `100`, Fondo `60`, Alto `40`, Pared `2`, Base `2`,
   Radio de esquinas `3`, Grosor de la tapa `2`. **Cierre: Tornillos en las esquinas** (aparecen los de los postes: Ø de los
   postes `8`, agujero del poste `2.5`, agujero de la tapa `3.4`).
3. En **Ranuras por pared** pon `3` y en **Paredes con ranuras** elige las paredes **largas** (el formulario ofrece
   largas, cortas o las cuatro). Pasa el ratón por cada cuadro: el tooltip
   dice para qué sirve y, con el cuadro enfocado, una flecha turquesa en la vista marca esa medida sobre la pieza.
4. Acepta. Con **un solo Ctrl+Z** puedes deshacerlo todo y volver a empezar.

   *Resultado:* en el Navegador aparece el componente **«Caja con tapa»** con dos cuerpos, **Caja** y **Tapa**; en el
   historial, las operaciones «Caja: cuerpo», «Caja: hueco», «Tapa: placa» y las de los postes y sus agujeros; y en
   Parámetros, `ancho`, `fondo`, `alto`, `pared`, etc.

![Lo que genera la herramienta](img/e12-base.png)

> La tapa sale **al lado de la caja**, con la cara que se ve apoyada en la cama (así se imprime). Para mirarla cerrada hay
> que moverla (paso 5).

### 2. Ajustar con parámetros

5. **Sólido › Parámetros** (**Ctrl+Mayús+P**): cambia `alto` a `35` y mira cómo la caja y los postes se acortan. Vuelve a `40`.

### 3. La abertura para el cable

6. **Caja** (**B**): **plano XY**, **Centrada**, Posición **X** `49`, **Y** `0`, **Z** `14`; Ancho `6`, Fondo `12`, Alto `6`;
   operación **Cortar**. Acepta.

   > El ancho es 6 (en X) para atravesar la pared de 2 mm del lado derecho con margen (X de 46 a 52), el fondo 12 es el ancho
   > de la abertura (en Y) y el alto 6 su altura. Solo toca la caja: la tapa está a 110 mm de distancia.

### 4. Cerrar y revisar

7. **Mover cuerpo** (**Shift+G**): elige la **Tapa**, **Mover en X** `-110`, **Mover en Z** `40`. Acepta.

   *Resultado:* la tapa queda encima de la caja, alineada con los cuatro postes.

![Caja cerrada](img/e12-cerrada.png)

8. **Interferencias…**: no debe haber volumen común entre la caja y la tapa.
9. **Ctrl+Z** para volver a dejar la tapa al lado (así se imprime). Guarda como `12-caja.nuf`.

### 5. Exportar

10. **Archivo › Imprimir…** (**Ctrl+P**) abre la revisión: lee los avisos (paredes finas, voladizos) y elige el material. O
    **Archivo › Exportar…** para sacar un STL (o abrirlo en el slicer).

## Comprueba

- La tapa (placa de 2 mm con 4 agujeros) y la caja deben tener los agujeros alineados: **Medir** (**I**) la distancia entre
  centros de agujeros de la tapa y la de los postes; ambas deben coincidir.
- **Sección** (**Shift+S**): los postes llegan desde el fondo hasta el borde y sus agujeros tienen 10 mm como mucho.

## Reto final

Elige uno y hazlo sin guía:

1. **Llavero:** Herramientas › **Letrero o llavero**, tipo **Llavero**, con tu nombre, texto en relieve en otro cuerpo y la
   anilla de Ø12 con agujero de Ø5. Imprime la placa en un color y el texto en otro.
2. **Cierre con clips:** repite esta caja pero con **Cierre: Labio a presión** y **Clips para cerrarla** (los clips y la
   tapa de bisagra son opciones de este generador).
3. **Engranajes:** Herramientas › **Par de engranajes** con módulo 2 y 20 y 30 dientes. El formulario te dice la relación de
   transmisión y la distancia entre ejes (60 mm con estos valores: 2 × (20 + 30) / 2 más el juego); acepta y comprueba con
   **Medir** la distancia entre los centros de los dos agujeros.
4. **Pieza propia:** mide algo de tu escritorio (un soporte de auriculares, un clip de bolsa, una pata de mueble) y diséñalo
   con lo que aprendiste: perfil + extrusión (5), revolución (4), barrido (9) o loft (10).

**Anterior:** [Ejercicio 11](11-tornillo-y-tuerca.md) · [Índice](README.md)
