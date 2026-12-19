# Fundamentos de mecanismos (léelo antes del ejercicio 13)

Los ejercicios 13 a 34 ya no son «una pieza», sino **piezas que se mueven entre sí**. Esta hoja explica las pocas ideas que
se repiten en todos y cómo las maneja NufioCAD. Ten a mano [`generadores.md`](../generadores.md) para las fórmulas de los engranajes.

## 1. Un mecanismo son restricciones

Una pieza libre en el espacio se puede mover de **6 maneras** (3 desplazamientos y 3 giros): son sus *grados de libertad*.
Una **unión** quita las que no queremos y deja las que sí. Casi todo mecanismo se entiende preguntando: *¿qué deja mover
esta unión y qué impide?*

| Unión en NufioCAD | Deja mover | En la vida real | Ejercicio |
|---|---|---|---|
| **Rígida** | nada | un tornillo apretado, una soldadura | — |
| **Giratoria** | girar alrededor de **un** eje | bisagra, rueda en su eje, manivela | 13, 15, 17, 18, 19, 21 |
| **Deslizante** | correr en **un** plano (eje X de la cara fija) | carro sobre un riel, cajón | 14, 16, 19, 23 |
| **Cilíndrica** | girar **y** correr por el mismo eje | varilla en un tubo, émbolo | 18 |
| **Plana** | correr en el plano en X e Y | pieza apoyada en una mesa | — |
| **Esférica** | cabecear en todas direcciones | rótula | — |

En la **Unión** (Sólido › Organizar, **Mayús+J**) eliges **dos caras** (o dos aristas circulares): la primera es la **fija**, la
segunda la **móvil**. La pieza móvil salta a quedar enfrentada a la fija **centro con centro**, y luego el panel te deja dar
la **Distancia** (separación entre las caras), el **Ángulo** (giro) o el **Desplazamiento** (deslizamiento), con un
**Límite** si quieres un tope. El botón **▶ Animar** mueve la pieza sola entre sus límites. Si te equivocas de cuál es la fija:
**Intercambiar fija y móvil**.

## 2. La regla del centro (la más importante)

> La unión pone **el marco de la cara móvil sobre el marco de la cara fija**.

El **marco** de una cara depende de su forma:

| Cara elegida | Dónde está su marco |
|---|---|
| **Plana** | en su **centro de masa** (el centro de su área, **no** el de su caja) |
| **Cilíndrica** (un eje o un agujero) | sobre el **eje**, a **media altura** de la parte visible de la cara |
| **Cónica** | no está a media altura: la pieza «salta» (se corrige con la **Distancia**: ejercicio 29) |
| Arista circular | en el **centro** del círculo |

Eso es muy cómodo para un eje en su agujero (los dos círculos son concéntricos) y una trampa con una cara irregular: el centro de una cara con muescas, o de una pieza alargada que cuelga de un lado, **no**
está donde piensas, y la pieza «salta» al colocarse. Los hábitos que lo evitan (todos comprobados en las pruebas automáticas):

1. **Une por cilindros, no por caras planas.** Eje (cara lateral) ↔ agujero (cara interior). Lo único que hay que cuidar es que **el punto medio de la parte visible del eje coincida con el punto medio del agujero**: si la pieza
   móvil va de Z = 0 a 8, el eje visible va de Z = −2 a 10 (medio 4). Dibuja el eje **más largo por los dos lados** hasta que los medios coincidan.
2. **Haz los ejes, pasadores, rieles y guías como cuerpos aparte (o unidos a una base fija) y Fíjalos.** La base queda limpia y solo se mueve lo que tiene unión.
3. **Los agujeros, siempre más grandes que el pasador** (Ø5 para un pasador Ø4,6; Ø3,4 para un Ø3): con el mismo diámetro (o más estrecho) las piezas se **funden** en una.
4. Si una cara plana te hace saltar la pieza, es que **su centro de masa no está donde crees** (suele pasar cuando un **Unir** fundió dos caras coplanares en una): usa el cilindro.

Si una unión te «roba» la pieza y la deja torcida: **Ctrl+Z**, mira qué caras elegiste y cómo es su centro (**Medir**, **I**).

### Hacia dónde mueve cada unión

- **Giratoria:** el ángulo positivo es **antihorario** visto desde el lado al que apunta el eje de la cara fija (con un eje en +Z, antihorario visto desde arriba). Se mide **desde la pose dibujada**: si dibujas la pieza a 48°,
  la unión a 0° la deja a 48°.
- **Deslizante:** el desplazamiento positivo va por el **eje X de la cara fija**. Según hacia dónde mire la normal de esa cara:

  | Normal de la cara fija | «Positivo» va hacia |
  |---|---|
  | +Z | +X |
  | −Z | −X |
  | +Y | −X |
  | −Y | +X |
  | +X | +Y |
  | −X | −Y |

  (Por eso en el ejercicio 16, con la guía mirando a +Y, la razón del enlace es **−20**.)
- **Enlace de movimiento:** `cantidad = razón × posición`; para un deslizante la razón son **mm por radián**.

### Cosas del programa que conviene saber

- **Cortar y Unir afectan a TODOS los cuerpos que tocan.** Haz los agujeros **antes** de crear pasadores o piezas vecinas, y acota el corte (que empiece y acabe donde quieres) para que no toque otra pieza.
- **Las caras que crea una misma operación en varios cuerpos tienen el mismo nombre.** Si pides la cara del agujero Ø3,4 y la hicieron los cortes de dos hojas a la vez, la app puede elegir la de la **otra** hoja
  (se usa el primer cuerpo que la tenga) y sale «los dos elementos son del mismo cuerpo». Elige caras que existan **en un solo cuerpo** (el cilindro exterior de un nudillo, un eje, el agujero de una pieza) o corta cada agujero con **su propia operación**.
- **Un cuerpo fijado se queda quieto:** si el cuerpo «móvil» está fijado, se mueve el otro; si los dos lo están, la unión da error («Las dos piezas están fijas»).

## 3. Lo demás que vamos a usar

| Herramienta | Para qué | Cómo se llega |
|---|---|---|
| **Fijar / Soltar** | Una pieza fija no se mueve nunca (la base). | Clic derecho en el cuerpo, en el Navegador |
| **Alinear** (**A**) | Poner una pieza sobre otra de una vez, sin dejar unión (ejes con agujeros). | Sólido › Organizar |
| **Enlace de movimiento** | Que dos uniones se muevan **a la vez con una razón fija** (1 : −2, por ejemplo). Es la «transmisión». | Sólido › Enlace de movimiento |
| **Interferencias…** | Avisa si dos piezas **se pisan**, y puede revisar **a lo largo de todo el giro** de un enlace. | Sólido › Organizar |
| **Arrastrar piezas** | Mover una pieza con el ratón (si tiene unión giratoria, solo gira). | Interruptor en la barra |
| **Mover** (**Mayús+G**) | Colocar una pieza con números, también girándola. | Sólido |
| **Duplicar** (**Ctrl+D**) | Copia de una pieza (otro planeta, otro diente). | Clic derecho en el Navegador |

**Una limitación que conviene saber.** El **Enlace de movimiento** solo sabe de razones **lineales** («cuando esta gira 1, aquella
gira −2»). Un mecanismo con un **lazo cerrado** (la biela del ejercicio 19, la leva del 18) no se resuelve solo: **calculas** la
posición de cada pieza (el ejercicio te da la fórmula y una tabla) y la pones a mano con Mover o con el valor de cada unión.
Entender esa cuenta es parte de entender el mecanismo.

## 4. Holguras para imprimir

Las piezas que se mueven necesitan **aire** entre ellas; si no, la impresora las suelda. Valores de partida para una boquilla
de 0,4 mm y capa de 0,2 mm (ajústalos con una pieza de prueba):

| Dónde | Aire por lado |
|---|---|
| Eje en su agujero (giro libre) | 0,2 mm (agujero Ø5 → eje Ø4,6) |
| Pieza que corre sobre un riel | 0,3 mm |
| Cabeza del pasador sobre la pieza | 0,4 mm |
| Dientes de un engranaje (juego) | 0,15 mm (ya viene en el generador) |
| Pieza «impresa en su sitio» (bisagra) | 0,4 mm |

Los ejes largos y finos se imprimen **tumbados** (la fuerza va en el sentido de las capas); un eje de 5 mm impreso de pie se
parte. Para ejes que trabajan mucho, usa una **varilla de acero o filamento de 1,75 mm** en un agujero.

## 5. Receta para cualquier mecanismo

1. **Piezas por separado**, cada una en su cuerpo y con nombre (Navegador).
2. **Fija la base** y todo lo que no se mueve (ejes, rieles).
3. **Una unión por pieza móvil**, eligiendo caras simétricas (regla del centro). Pon sus **límites**.
4. Si hay engranajes o varias piezas ligadas: **Enlace de movimiento** con la razón que sale de la cuenta.
5. **▶ Animar** y **Interferencias › Revisar el giro**. Si se pisan, mira dónde y ajusta una holgura.
6. Guarda, y recuerda la pieza de prueba: un mecanismo se valida **imprimiendo**.

## 6. Glosario

| Palabra | Qué es |
|---|---|
| **Módulo** (m) | Tamaño del diente en mm. Dos engranajes engranan solo si tienen el **mismo módulo**. |
| **Paso** | Distancia entre dientes sobre la circunferencia primitiva: π·m. |
| **Círculo primitivo** | El círculo «imaginario» donde dos engranajes ruedan sin deslizar: Ø = m·z. |
| **Relación** | Dientes de uno : dientes del otro. 12 : 24 → la grande gira a la mitad de velocidad y con el doble de fuerza. |
| **Ángulo de presión** | Inclinación del flanco del diente (20° es lo normal). |
| **Avance** | Lo que se mueve una pieza por cada vuelta de otra (cremallera: π·m·z por vuelta). |
| **Carrera** | El recorrido total de una pieza que se desliza. |
| **Autobloqueo** | Cuando el mecanismo no se deja mover «desde la salida» (el tornillo sin fin). |

[Índice del tutorial](README.md) · **Siguiente:** [Ejercicio 13 · Bisagra con pasador](13-bisagra-con-pasador.md)
