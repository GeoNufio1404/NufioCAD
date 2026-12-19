# Ejercicio 18 · Leva y seguidor

**Nivel:** mecanismos 2 · **Tiempo:** 55 min · **Herramientas:** Sketch con cotas, Extruir, Agujero, Fijar, Unión giratoria y deslizante, Interferencias, cálculo del recorrido

La **leva** es una pieza que gira y **empuja** a otra (el **seguidor**) según su forma: así se abren las válvulas de un motor, se mueve
la aguja de una máquina de coser o los muñecos de un juguete de cuerda. La forma de la leva **dibuja el movimiento** del seguidor.
Empezamos por la más simple, un **disco excéntrico**, y aprendes a **calcular el recorrido** y a ponerlo a mano (aquí el
enlace de movimiento no sirve: la relación no es lineal).

![Leva en reposo](img/e18-reposo.png)

## Cómo funciona

Un disco de radio R = 20 cuyo eje **no está en su centro**, sino desplazado **e = 5 mm**. Al girar, el punto del disco más lejano del eje
va cambiando, y un **seguidor plano** apoyado en él sube y baja:

> **s(θ) = e · (1 − cos θ)**: de 0 mm (reposo) a **2e = 10 mm** (carrera), en media vuelta.

![Desplazamiento del seguidor](img/e18-desplazamiento.svg)

| θ de la leva | s (mm) |
|---|---|
| 0° | 0 |
| 45° | 1,46 |
| 90° | 5 |
| 135° | 8,54 |
| 180° | **10** |
| 270° | 5 |
| 360° | 0 |

Una leva circular da un movimiento **suave** (senoidal), sin paradas. Una leva con otra forma puede **detener** al seguidor arriba o
abajo (reposo) o subirlo rápido y bajarlo despacio: en el reto la diseñas.

![Leva a media vuelta: el seguidor sube 10 mm](img/e18-alzado.png)

## Medidas

| Qué | Valor |
|---|---|
| Disco | Ø40 × 6 mm, con el centro a **5 mm** a la izquierda del eje (Ø5) |
| Seguidor | barra de 30 × 6 × 6 mm, a **0,4 mm** de la leva en reposo (X = 15,4) |
| Guía | 50 × 16 × 2 mm bajo el seguidor (Z de −2 a 0) |
| Recorrido | 10 mm: `s = 5·(1 − cos θ)` |
| Aire | 0,4 mm entre leva y seguidor; el eje, Ø4,6 en agujero Ø5 |

## Paso a paso

### 1. La leva

1. **Cilindro** (**Mayús+C**) en XY, centro (**−5**, 0), Z `0`, Ø`40`, Alto `6`, **Cuerpo nuevo** (`Leva`). El origen es el eje de giro y el disco está
   **descentrado** 5 mm: esa excentricidad es lo que mueve al seguidor.
2. **Agujero:** **Cilindro** Ø`5`, centro (0, 0), Z `−1`, Alto `8`, **Cortar**. *Resultado:* un disco con el agujero fuera de su centro.

### 2. El seguidor y su guía

3. **Caja** (**B**), XY, no centrada: X `15.4`, Y `−3`, Z `0`, Ancho `30`, Fondo `6`, Alto `6`, **Cuerpo nuevo** (`Seguidor`). Su cara izquierda queda a 0,4 mm de
   la leva en reposo (la leva llega a X = 15 con θ = 0).
4. **Caja** no centrada: X `5.4`, Y `−8`, Z `−2`, Ancho `50`, Fondo `16`, Alto `2`, **Cuerpo nuevo** (`Guía`). Queda **centrada bajo el seguidor** (X de 5,4 a 55,4,
   y el seguidor va de 15,4 a 45,4).

### 3. Base y eje

5. `Base`: **Caja** no centrada X `−30`, Y `−30`, Z `−4`, Ancho `100`, Fondo `60`, Alto `2`, **Cuerpo nuevo**.
6. `Eje`: **Cilindro** Ø`4.6`, centro (0, 0), Z `−3`, Alto `11` (hasta Z = 8), **Unir** (a la base). El eje visible va de Z = −2 a 8: su medio es Z = 3, el de la leva.
7. **Fija** `Base` y `Guía`.

### 4. Las uniones

8. **Unión giratoria** de la leva: cara **fija** = **cara lateral del eje**; cara **móvil** = **cara del agujero Ø5 de la leva**. Distancia `0`.
9. **Unión deslizante** del seguidor: cara **fija** = **cara de arriba de la Guía** (normal +Z); cara **móvil** = **cara de abajo del Seguidor**. Distancia `0`,
   Desplazamiento `0`, **límite de 0 a 10**. Con la cara fija mirando a +Z, el desplazamiento positivo va hacia **+X** (hacia fuera, donde empuja la leva).

   *Comprobado:* el seguidor no salta al unirse (X sigue en 15,4).

### 5. Poner el movimiento a mano

La app mueve cada unión por separado: **tú** calculas la pareja (θ, s) de la tabla (`s = 5·(1 − cos θ)`) y la pones.

10. Ángulo de la leva `90°`, Desplazamiento del seguidor `5` → **Interferencias…**: **no** debe haber choque (queda el aire de 0,4).
11. Ahora Desplazamiento `4`: el seguidor se mete en la leva → **sí** hay interferencia. Así compruebas tus cuentas: cualquier valor menor que s(θ) la pisa.
    (La prueba automática repite esto en 8 ángulos, de 45° en 45°: con `s` no hay choque y con `s − 1` sí.)
12. **▶ Animar** sobre la unión de la leva enseña el giro; con **Arrastrar piezas** puedes girarla con el ratón y mirar cómo debe subir el seguidor.
13. Guarda como `18-leva.nuf`.

## Comprueba

- **Medir** (**I**) la distancia máxima del eje a la cara más lejana del disco: 25 mm (R + e). La mínima: 15 mm (R − e). La diferencia, 10, es la carrera.
- Si cambias `e` a 8 (centro a 8 mm), la carrera pasa a 16: la leva y el seguidor deberían reajustarse (las guías no).

## Imprimirla

Leva **tumbada**. El seguidor plano roza: un **seguidor de rodillo** (una ruedecita Ø8 en la punta) gasta menos; y un muelle (o un peso)
debe mantener el seguidor **apretado** contra la leva al bajar, porque una leva **empuja**, pero no **tira**.

## Reto

**Leva con reposo.** Quieres que el seguidor **suba 10 mm en 90°, se quede arriba 90°, baje en 90° y se quede abajo 90°**. El radio en
cada ángulo es `r(θ) = 15 + 10·h(θ)` con `h` de 0 a 1:

| θ | r (mm) |
|---|---|
| 0° – 90° | sube de 15 a 25 (por ejemplo, 15 + 10·(1 − cos(2θ))/2) |
| 90° – 180° | 25 (reposo arriba) |
| 180° – 270° | baja de 25 a 15 |
| 270° – 360° | 15 (reposo abajo) |

Dibuja el perfil con una **polilínea de 36 puntos** (uno cada 10°, con **Línea** por longitud y ángulo, o con un **Spline** si lo tienes) y compara
con la tabla. Un seguidor sobre ella se queda **parado** dos veces por vuelta: así se hacen los mecanismos de «mover y parar» de las máquinas.

**Anterior:** [Ejercicio 17](17-trinquete-y-gatillo.md) · **Siguiente:** [Ejercicio 19 · Biela-manivela (el pistón)](19-biela-manivela.md) · [Índice](README.md)
