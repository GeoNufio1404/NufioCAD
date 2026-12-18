# Ejercicio 5 · Soporte de celular

**Nivel:** intermedio · **Tiempo:** 30 min · **Herramientas:** sketch con ángulos, Extruir simétrico, Caja que corta, Redondeo por cara

Un soporte de escritorio de 70 mm de ancho: una base con un tope delantero y un respaldo inclinado 70° donde se apoya el
teléfono, con un hueco en la base para el cable de carga. Es un **perfil lateral extruido**: se dibuja la silueta vista de
lado y se le da ancho. Esa es la técnica de casi todas las piezas «de perfil» (soportes, rampas, topes, perchas).

![Soporte terminado, con un teléfono de referencia](img/e05-final.png)

## Medidas

| Qué | Valor |
|---|---|
| Base | 80 mm de largo × 8 mm de espesor |
| Tope delantero | 8 mm de ancho, 20 mm de alto |
| Hueco del teléfono | 20 mm entre el tope y el respaldo |
| Respaldo | inclinado 70°, 9 mm de espesor, 55 mm de largo |
| Ancho total | 70 mm |
| Hueco del cable | 14 × 20 mm, atraviesa la base |
| Redondeo | R2 en el contorno de las dos caras laterales |

## Paso a paso

### 1. El perfil lateral

1. **Crear sketch** (**S**) en el **plano XZ**. Aquí el horizontal es X (hacia atrás del soporte) y el vertical es Z (arriba).
2. **Línea** (**L**), clic en el **origen** y, tramo a tramo, longitud **Tab** ángulo **Enter**:

   | Tramo | Longitud | Ángulo | Termina en (X, Z) | Qué es |
   |---|---|---|---|---|
   | 1 | 80 | 0° | (80, 0) | fondo de la base |
   | 2 | 8 | 90° | (80, 8) | borde trasero de la base |
   | 3 | 43 | 180° | (37, 8) | cara de arriba de la cola de la base |
   | 4 | 55 | 70° | (55.8, 59.7) | cara de atrás del respaldo |
   | 5 | 9 | 180° | (46.8, 59.7) | canto de arriba |
   | 6 | 55 | 250° | (28, 8) | cara de delante del respaldo |
   | 7 | 20 | 180° | (8, 8) | suelo del hueco del teléfono |
   | 8 | 12 | 90° | (8, 20) | cara de dentro del tope |
   | 9 | 8 | 180° | (0, 20) | canto de arriba del tope |
   | 10 | 20 | 270° | (0, 0) | cara de delante del tope; cierra |

   > Los ángulos 70° y 250° no caen en la rejilla, por eso se teclean. 250° es el 70° del tramo 4 más media vuelta: la
   > cara de delante del respaldo es **paralela** a la de atrás.

![Perfil del soporte](img/e05-sketch.svg)

3. Con **Cota** (**D**) comprueba el ángulo entre los tramos 3 y 4 (en el vértice (37, 8)): debe marcar **110°**, es decir,
   el respaldo está inclinado 70° respecto al suelo. **Terminar sketch**.

### 2. Dar ancho

4. Clic dentro del perfil y **E**. **Dirección** **Simétrica**, **Distancia** `35` (35 a cada lado = 70 de ancho). Acepta.

   *Resultado:* el perfil se convierte en un sólido de 70 mm de ancho, centrado en el plano.

![Soporte extruido](img/e05-extruida.png)

### 3. El hueco del cable

5. **Caja** (**B**), **plano XY**, **Centrada**. Posición **X** `18`, **Y** `0`, **Z** `-2`; Ancho `14`, Fondo `20`, Alto
   `12`; operación **Cortar**. Acepta.

   *Resultado:* una ranura rectangular atraviesa la base entre el tope y el respaldo (la base va de Z = 0 a 8; la caja de
   Z = −2 a 10 la pasa del todo). X = 18 es el centro del hueco del teléfono (entre el tope en X = 8 y el respaldo en X = 28).

### 4. Suavizar los bordes

6. **Redondeo** (**F**): haz clic en una **cara lateral** del soporte (la cara plana del perfil, a un lado). Se eligen de golpe
   **todas sus aristas**. Con **Mayús** + clic suma la cara del otro lado. **Radio** `2`. Acepta.

   *Resultado:* el contorno de las dos caras queda redondeado: más agradable al tacto y más resistente al impacto.

7. Guarda como `05-soporte.nuf`.

![Soporte sin teléfono](img/e05-sin-telefono.png)

## Comprueba

- Vista lateral (ViewCube, cara «Izquierda» o «Derecha»): el respaldo debe verse inclinado 70° respecto al suelo.
- **Medir** (**I**) entre la cara de delante del respaldo y la cara de dentro del tope: la distancia mínima es 20 mm (a la
  altura del suelo). El teléfono con su funda tiene que caber ahí: este hueco da para un grosor de hasta unos 15 mm.

![Vista lateral con el teléfono](img/e05-lateral.png)

## Imprimirlo

Se imprime **tumbado sobre una cara lateral**: así el perfil queda plano sobre la cama y las capas siguen la silueta (más
resistencia en el respaldo). Con **Archivo › Imprimir…** (**Ctrl+P**) la revisión te avisa de paredes finas y de lo que no es hermético.

## Reto

Cambia la inclinación a 60° y adapta el perfil (los tramos 4 y 6 y las posiciones). Segunda pregunta: ¿qué cambiaría si
dibujaras el perfil con **parámetros** (`angulo`, `largo_respaldo`)? Lo verás en el [ejercicio 7](07-brida-parametrica.md).

**Anterior:** [Ejercicio 4](04-pomo.md) · **Siguiente:** [Ejercicio 6 · Clip para cables](06-clip-para-cables.md) · [Índice](README.md)
