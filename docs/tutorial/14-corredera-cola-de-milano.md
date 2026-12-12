# Ejercicio 14 · Corredera de cola de milano

**Nivel:** mecanismos 1 · **Tiempo:** 45 min · **Herramientas:** Sketch con ángulos tecleados, Extruir, Mover, Fijar, **Unión deslizante**, Límite

Un **riel** y un **carro** que corre a lo largo de él sin poder salirse hacia arriba ni de lado: la **cola de milano** (el perfil
trapezoidal que se ensancha hacia arriba) es el mecanismo de los cajones de carpintería, de las guías de las impresoras y de los
raíles de los visores. Aquí aprendes la **unión deslizante** y a **dibujar un perfil con ángulos** para que encajen dos piezas.

![Riel y carro de cola de milano](img/e14-final.png)

## Cómo funciona

El riel tiene un trapecio que **se ensancha hacia arriba**. El carro lleva la ranura contraria, así que no puede subir (el
trapecio lo retiene) ni moverse de lado (las paredes inclinadas). Le queda **un solo movimiento libre: correr a lo largo**. Entre
las dos piezas hay **0,3 mm de aire** por cada superficie, para que deslicen al imprimir.

![Perfil: riel y carro](img/e14-perfil.svg)

## Medidas

| Qué | Valor |
|---|---|
| Riel: base | 30 × 6 mm, 80 mm de largo (eje X) |
| Cola de milano | 8 mm de alto, 10 mm de ancho abajo, 19,2 arriba, flancos a 60° |
| Carro | 28 mm de ancho, 40 mm de largo, 15,7 de alto |
| Aire | 0,3 mm en las tres superficies de contacto |

## Paso a paso

### 1. El riel

1. **Crear sketch** (**S**) en el plano **YZ** (la X del dibujo es la Y del mundo; la Y del dibujo es la Z). Con **Línea** (**L**)
   dibuja desde el **origen** (que queda en el **centro de la base**) con estas longitudes y ángulos (teclea el largo, **Tab**, el
   ángulo, **Enter**):

   | Segmento | Largo | Ángulo | Llega a |
   |---|---|---|---|
   | 1 | 15 | 0° | (15, 0) |
   | 2 | 6 | 90° | (15, 6) |
   | 3 | 10 | 180° | (5, 6) |
   | 4 | 9.24 | 60° | (9.62, 14) |
   | 5 | 19.24 | 180° | (−9.62, 14) |
   | 6 | 9.24 | 240° | (−5, 6) |
   | 7 | 10 | 180° | (−15, 6) |
   | 8 | 6 | 270° | (−15, 0) |
   | 9 | 15 | 0° | (0, 0): cierra |

   Los segmentos 4 y 6 son los flancos de la cola: **60° sobre la horizontal**, el ángulo clásico. Termina el sketch.
2. Clic en el perfil y **Extruir** (**E**), **Distancia** `80`. El perfil está en YZ, así que se extruye a lo largo de **X**.
   Llámalo `Riel`.

### 2. El carro

La ranura del carro es la cola de milano **agrandada 0,3 mm** por todos lados. Para no teclear coordenadas lejos del origen, dibuja el carro con
el origen en la **esquina inferior izquierda de la ranura** y después lo colocas con **Mover**.

3. **Crear sketch** en el plano **YZ** y dibuja con **Línea** desde el origen:

   | Segmento | Largo | Ángulo | Qué es |
   |---|---|---|---|
   | 1 | 9.24 | 120° | flanco izquierdo de la ranura |
   | 2 | 20.2 | 0° | el techo de la ranura |
   | 3 | 9.24 | 240° | flanco derecho |
   | 4 | 8.52 | 0° | labio inferior derecho |
   | 5 | 15.7 | 90° | pared derecha |
   | 6 | 28 | 180° | parte de arriba |
   | 7 | 15.7 | 270° | pared izquierda |
   | 8 | 8.52 | 0° | labio inferior izquierdo: llega al origen y **cierra** |

   **Ojo con el 8,52:** con 8,5 el dibujo no cierra (queda 0,04 mm de hueco entre el último punto y el origen) y no sale el perfil. Los
   puntos exactos son (0,0), (−4.62,8), (15.58,8), (10.96,0), (19.48,0), (19.48,15.7), (−8.52,15.7), (−8.52,0): si te sale «perfil
   abierto», revisa que el último punto sea exactamente el primero (o aplica la restricción **Coincidente**).

   Cuenta: la ranura es la cola agrandada: el techo mide 20,2 (frente a los 19,2 de la cola) y la boca 11 (frente a 10), lo que deja
   unos 0,3 a 0,5 mm de aire en los flancos inclinados, además de los 0,3 de arriba y de las alas.
4. **Extruir** `40`; nómbralo `Carro`.
5. **Mover** (**Mayús+G**) el carro: **X** `20`, **Y** `−5.48`, **Z** `6.3`.

   *Resultado:* el carro cabalga sobre el centro del riel (X de 20 a 60), con **0,3 mm** de aire sobre las alas de la base y sobre el
   techo de la cola.

### 3. La unión deslizante

6. **Fija** el `Riel` (clic derecho › **Fijar**).
7. **Unión** (**Mayús+J**), tipo **Deslizante**:
   - Cara **fija**: la **cara de arriba de la cola de milano** (el rectángulo de 19,2 mm de ancho a Z = 14).
   - Cara **móvil**: el **techo de la ranura del carro** (la cara que mira hacia abajo, dentro de la ranura, a Z = 14,3).

   Son dos caras **simétricas** respecto del centro del carro y del riel, así que **no hay salto** al unirlas (regla del centro).
   Es importante no elegir la cara de la **base** del riel (la de 30 mm): su centro no está bajo el carro.
8. **Distancia** `0.3` (el aire). **Desplazamiento** `0`; activa el **límite** de `−20` a `20` (el carro mide 40 y el riel 80:
   así no se sale).
9. **▶ Animar:** el carro va y viene por el riel.

   > Si el carro se mueve **de lado** en vez de a lo largo, la cara que elegiste tiene sus ejes girados: cambia a **Plana** y pon
   > el valor en el otro eje, o ajusta el **Ángulo** de la unión a 90°.

## Comprueba

- **Interferencias…**: sin volumen común a `0`, `−20` y `20` (comprobado en una prueba automática, que además confirma que pedir `35` se queda en el tope de `20`).
- Con `20` el carro llega a ras del extremo del riel (X = 80).
- **Medir** (**I**) entre el flanco del riel y el de la ranura: ≈ 0,3 mm medidos en horizontal.

## Imprimirlos

- **Riel:** de pie, con la cola de milano arriba. Los flancos a 60° se imprimen **sin soportes**.
- **Carro:** **boca abajo** (la cara de arriba sobre la cama): así la ranura queda mirando hacia arriba y sus labios, a 60°,
  tampoco necesitan soportes. Revisa con **Archivo › Imprimir…**.
- Si no desliza: sube el aire a 0,4 mm (cambia los números del carro). Si bambolea: bájalo a 0,2.

## Reto

Dibuja **topes** al final del riel (dos Cajas de 6 mm que cierren la ranura en X = 0 y X = 80) como **cuerpos aparte** y comprueba con
**Interferencias** que el carro **no los atraviesa** en los límites ±20. Después agrega una **pestaña flexible** (un diente de 0,6 mm
en el carro) que dé un «clic» al pasar: es el principio de los topes de cajones.

**Anterior:** [Ejercicio 13](13-bisagra-con-pasador.md) · **Siguiente:** [Ejercicio 15 · Par de engranajes](15-par-de-engranajes.md) · [Índice](README.md)
