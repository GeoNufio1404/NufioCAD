# Ejercicio 34 · Rueda de Ginebra (movimiento intermitente)

**Nivel:** mecanismos 5 (final) · **Tiempo:** 2 h · **Herramientas:** Cilindro y Caja (Cortar), Sketch, Extruir, Mover, Unión giratoria, Interferencias, una tabla de ángulos

La **rueda de Ginebra** convierte un giro **continuo** en un giro **a saltos**: el proyector de cine de película (una imagen por cuarto de vuelta), las máquinas de empaquetar, los relojes con calendario. Un **conductor** que da vueltas lleva un **pasador** que
entra en una **ranura** de la rueda conducida, la empuja un cuarto de vuelta y sale; mientras tanto, un **disco de bloqueo** la mantiene **quieta**. Es el ejercicio más fino del tutorial: las dos ruedas giran **sin relación lineal** (no se puede usar el Enlace de movimiento) y hay
que calcular cada pose.

![La rueda de Ginebra de 4 ranuras con el conductor y su pasador (ilustración aproximada)](img/e34-ginebra.png)

## Cómo funciona (4 ranuras)

| Pieza | Medida |
|---|---|
| Radio del pasador respecto del conductor | **r = 14** |
| Distancia entre ejes | **a = r / sin 45° = 19,8** (los ejes en (0, 0) y (a, 0)) |
| Rueda conducida | disco de radio **r = 14**, 4 ranuras de 3,4 mm de ancho, y 4 **arcos de bloqueo** de radio 11,3 |
| Disco de bloqueo del conductor | radio **11** con una **muesca de ±45°** alrededor del brazo del pasador |
| Pasador | Ø3 (radio 1,5) |

La rueda gira **mientras el pasador está dentro de la ranura**: el conductor entre α = −45° y +45°. En ese intervalo el giro de la rueda es

> **β(α) = −atan( sin α / (a/r − cos α) )** (el signo menos: **la rueda gira al revés que el conductor**)

| α del conductor | β de la rueda |
|---|---|
| −44° | +44,99° |
| −35° | +43,95° |
| −20° | +35,78° |
| −10° | +22,02° |
| 0° | 0° |
| +10° | −22,02° |
| +20° | −35,78° |
| +35° | −43,95° |
| +44° | −44,99° |

Fuera de ese intervalo (|α| > 45°) el pasador no está en la ranura y la rueda **se queda parada** a −45° (después de α = +45°) o a +45° (antes de α = −45°); como las 4 ranuras son iguales, esas dos son la misma orientación.

## Paso a paso

Las piezas están en **dos capas**: rueda y disco de bloqueo a **Z de 0 a 4**; el **brazo** del pasador por encima (**Z de 4,4 a 8,4**), y el pasador **baja** desde el brazo hasta la capa de la rueda (para que no choque con la rueda cuando está fuera de la ranura).

### 1. La rueda conducida

1. **Cilindro** (**Mayús+C**) en XY, centro (**19.8**, 0), Z `0`, Ø`28`, Alto `4`, **Cuerpo nuevo** (`Rueda`).
2. **Arcos de bloqueo** (4 **Cilindros Ø22,6**, **Cortar**, Z `−0.5`, Alto `5`) con los centros a distancia a = 19,8 del centro de la rueda, a **45°, 135°, 225° y 315°**: (19,8 ± 14, ±14). Es decir: (5,8; 14), (33,8; 14), (5,8; −14), (33,8; −14).
   *Resultado:* en cada «costado» entre dos ranuras queda un **arco cóncavo** donde apoyará el disco de bloqueo.
3. **Ranuras** (4 **Cajas**, **Cortar**, Z `−0.5`, Alto `5`, ancho 3,4): la ranura **hacia el conductor** parte a **4,1 mm del centro** de la rueda (más adentro que el pasador, que a α = 0 pasa a 5,8 del centro, con su radio de 1,5 y 0,2 de aire) y sale por la periferia (hasta 16 mm del centro). Con la rueda en (19,8; 0):
   - hacia −X: X `3.8`, Y `−1.7`, Ancho `11.9`, Fondo `3.4`;
   - hacia +X: X `23.9`, Y `−1.7`, Ancho `11.9`, Fondo `3.4`;
   - hacia +Y: X `18.1`, Y `4.1`, Ancho `3.4`, Fondo `11.9`;
   - hacia −Y: X `18.1`, Y `−16`, Ancho `3.4`, Fondo `11.9`.
4. **Agujero:** **Cilindro** Ø`5` en (19,8; 0), Z `−0.5`, Alto `5`, **Cortar**.

### 2. El conductor

5. **Disco de bloqueo con muesca:** **Crear sketch** en XY. Con **Línea**, un **polígono** que sale del origen (0, 0), recorre el **arco de radio 11** desde +45° hasta −45° pasando por 180° (en pasos de 5°: (11 cos α, 11 sin α)) y vuelve al origen. **Extruir** `4`,
   **Cuerpo nuevo**. *Resultado:* un disco de radio 11 al que le falta un **cuña de 90°** (la muesca, centrada en +X: por donde pasa el pasador).
6. **Brazo:** **Crear sketch** en XY: rectángulo (−3, −2,5) → (16,5; −2,5) → (16,5; 2,5) → (−3; 2,5). **Extruir** `4`, **Cuerpo nuevo**, y **Mover** el brazo **Z `4.4`** (queda a Z de 4,4 a 8,4: por encima de la rueda).
7. **Cubo:** **Cilindro** Ø`8` en (0, 0), Z `0`, Alto `8.4`, **Unir** (se funde con el disco y con el brazo).
8. **Pasador:** **Cilindro** Ø`3` en (14, 0), Z `0.6`, Alto `7.8`, **Unir** (se funde con el brazo y baja hasta la capa de la rueda: **dentro de la ranura**).
9. **Agujero del conductor:** **Cilindro** Ø`5` en (0, 0), Z `−0.5`, Alto `9.4`, **Cortar** (solo toca al conductor, que está lejos de la rueda).

### 3. Ejes y uniones

10. **Eje del conductor:** **Cilindro** Ø`4.6` en (0, 0), Z `−6`, Alto `20.4`, **Cuerpo nuevo**, **Fijar** (su medio es Z = 4,2, el del conductor). **Eje de la rueda:** Ø`4.6` en (19,8; 0), Z `−8`, Alto `20`, **Cuerpo nuevo**, **Fijar** (medio Z = 2, el de la rueda).
11. **Dos uniones giratorias:** cada una con la **cara lateral de su eje** (fija) y la **cara del agujero Ø5** de su pieza (móvil). Distancia `0`.

### 4. Comprobar la tabla

12. **Conductor α, rueda β** (de la tabla) con **Interferencias…**: en **α = −44°, −35°, −20°, −10°, 0°, +10°, +20°, +35° y +44° no hay choques**. *Comprobado en una prueba automática.*
13. **Rueda parada** (|α| > 45°): conductor a α = 50°, 75°, 100°, 135°, 180°, 225°, 260° con la rueda a **β = −45°** (y a α = −50° y −90° con β = **+45°**): **ningún choque**. Y si en esas poses mueves la rueda **3°** de más, **sí** choca con el disco de
    bloqueo (en 8 de las 9 poses probadas; la de α = ±50°, justo a la salida del pasador, aún no llega a tocarse): el disco la **bloquea** de verdad.
14. Guarda como `34-ginebra.nuf`.

## Comprueba

- ¿Cuánto gira la rueda por cada vuelta del conductor? **90°** (un cuarto), y se queda quieta el **75 %** de la vuelta.
- ¿Y si hicieras **6 ranuras**? a = r / sin 30° = 2 r, la rueda gira 60° por vuelta y el pasador está dentro 120° de cada 360°. Para n ranuras: a = r / sin(180°/n) y el pasador entra durante 180° − 360°/n.
- Con la muesca más estrecha el disco de bloqueo **choca con los puntos de la rueda** mientras el pasador la empuja. Se probaron muescas de ±45°, ±60° y ±75° (todas sin choques con el pasador dentro, y la de ±45° la que mejor bloquea); con una muesca menor de ±45° (sin probar) lo esperable es que choque: compruébalo con Interferencias.

## Imprimirla

Las dos ruedas **tumbadas**; el brazo con el pasador **de pie** o impreso aparte y pegado. Las ranuras y los arcos tienen 0,2–0,3 mm de aire, justo para PLA/PETG. El pasador se desgasta: **si es de metal** (un tornillo M3 sin rosca) dura mucho más.

## Reto

**Ginebra de 6 ranuras** con a = 2 · r (r = 10: a = 20). Haz la tabla de β(α) de 10° en 10° y verifica con Interferencias, igual que aquí.

**Anterior:** [Ejercicio 33](33-muelles-impresos.md) · [Índice](README.md)
