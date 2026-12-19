# Ejercicio 17 · Trinquete y gatillo

**Nivel:** mecanismos 2 · **Tiempo:** 60 min · **Herramientas:** Cilindro, Sketch con ángulos, **Patrón circular de una operación**, Mover, Fijar, Unión giratoria con límite, Interferencias

El **trinquete** deja girar una rueda **en un solo sentido** y la bloquea en el otro: una llave de carraca, el cabestrante de una
barca, el freno de mano, la brida de nailon… Lo hace con una rueda de **dientes de sierra** y un **gatillo** (una pieza que se apoya
en el hueco entre dientes). Es tu primer mecanismo con **una pieza que bloquea a otra**, y te enseña a **comprobar un bloqueo**
con Interferencias, porque la app no simula el choque: lo **detecta**.

![Trinquete: rueda de 12 dientes y gatillo](img/e17-final.png)

## Cómo funciona

Cada diente tiene dos caras: una **cara radial** (recta, apunta al centro: es la que se apoya contra el gatillo) y una **rampa**
(inclinada). Si la rueda gira en el sentido de la rampa, el gatillo **sube** por ella, salta la punta del diente y **cae** en el
siguiente hueco (el «clic»). Si intenta girar al revés, el gatillo choca con la **cara radial** y la rueda no pasa.

![Un diente](img/e17-diente.svg)

Con **12 dientes**, la rueda avanza de **30° en 30°** (360 / 12). Más dientes = movimiento más fino, pero dientes más pequeños y frágiles.

> **Comprobado en una prueba automática** (con las medidas de abajo): con el gatillo quieto, la rueda se bloquea al girar **1,5°** en el sentido de
> bloqueo; en el sentido libre el gatillo solo necesita apartarse unos grados (de 0° a 6°) para que la rueda pase, y 30° y 60° más allá la punta vuelve
> a caer en el hueco siguiente sin chocar.

## Medidas

| Qué | Valor |
|---|---|
| Rueda | disco Ø50 × 6 mm, agujero Ø5, 12 huecos en forma de cuña |
| Gatillo | barra de 3 mm de ancho y 6 de grosor, de la punta (22,6; 1,6) al pivote (40; 15) (más 5 mm de cola); agujero de pivote Ø5 |
| Ejes | Ø4,6, fijos en la base |
| Base | 85 × 65 × 2 mm (X de −30 a 55, Y de −30 a 35, Z de −4 a −2) |

## Paso a paso

### 1. La rueda (los dientes salen de los huecos)

1. **Cilindro** (**Mayús+C**) en XY, centro (0, 0), Z `0`, Ø`50`, Alto `6`, **Cuerpo nuevo** (`Rueda`).
2. **Agujero:** otro **Cilindro** Ø`5`, centro (0, 0), Z `−1`, Alto `8`, operación **Cortar**.
3. **Crear sketch** (**S**) en XY y dibuja con **Línea** (**L**) el **hueco** (un triángulo): (20, 0) → (32, 0) → (22.97, 22.5) → cierra. Termina el
   sketch y **Extruir** `8` con **Cortar**. *Resultado:* una cuña que se come el borde de la rueda: un lado, el del eje X, queda como **cara radial** y el
   otro como **rampa** hacia el diente siguiente.
4. **Patrón** (**Mayús+A**): **Operación: Extruir** (la del corte de la cuña), **Circular**, eje **Z**, cantidad `12`, operación **Cortar**.

   *Resultado:* 12 huecos y 12 dientes de sierra alrededor del disco (el volumen baja de unos 11 400 a unos 8 900 mm³).

### 2. El gatillo

5. **Crear sketch** en XY y dibuja con **Línea** una **barra de 3 mm de ancho**: un rectángulo girado cuyo eje va de la punta (22,6; 1,6) al pivote
   (40; 15), con 5 mm de cola más allá del pivote. Teclea las cuatro esquinas:

   | Esquina | X | Y |
   |---|---|---|
   | 1 (cola) | 43.05 | 19.24 |
   | 2 (punta) | 21.68 | 2.79 |
   | 3 (punta) | 23.52 | 0.41 |
   | 4 (cola) | 44.88 | 16.86 |

   *Resultado:* una barra a unos 38° con la punta junto al borde de la rueda. **Extruir** `6`, **Cuerpo nuevo** (`Gatillo`).
6. **Agujero del pivote:** **Cilindro** Ø`5`, centro (40, 15), Z `−1`, Alto `8`, **Cortar** (solo toca al gatillo).

### 3. Base y ejes (un solo cuerpo fijo)

7. `Base`: **Caja** no centrada: X `−30`, Y `−30`, Z `−4`, Ancho `85`, Fondo `65`, Alto `2`, **Cuerpo nuevo**.
8. **Dos ejes:** **Cilindro** Ø`4.6`, Z `−3`, Alto `11` (hasta Z = 8), **Unir**, en (0, 0) y en (40, 15). El eje visible va de −2 a 8: **su medio es Z = 3**, el de
   la rueda y el del gatillo (Z de 0 a 6).
9. **Fija** la `Base`.

### 4. Las uniones

10. **Unión giratoria** de la rueda: cara **fija** = **cara lateral del eje** de (0, 0); cara **móvil** = **cara del agujero Ø5** de la rueda. Distancia `0`.
11. **Unión giratoria** del gatillo: fija = cara lateral del eje de (40, 15); móvil = **agujero del pivote** del gatillo. Distancia `0`. Pon un límite de
    **−8° a 8°** (el gatillo no necesita más).

    *Resultado (comprobado):* con las dos uniones a 0° no se pisa nada: la punta descansa en el hueco.

### 5. Comprobar el bloqueo

La app no hace chocar las piezas por sí sola, pero **Interferencias** te dice si se pisan. Eso demuestra el trinquete:

12. Gatillo a `0°`, rueda a `+1,5°` (el sentido de bloqueo): **Interferencias…** → **sí** se pisan: la rueda **no puede** pasar.
13. Rueda a `−4°` y `−8°` con el gatillo a `0°`: libre (la punta resbala por la rampa sin tocar). A `−16°` hace falta apartar el gatillo unos `3°` y a
    `−20°`, unos `5,5°`: muévelo hasta que **Interferencias** diga «nada».
14. Rueda a `−30°` y a `−60°` con el gatillo a `0°`: la punta **cayó** en el hueco siguiente: no se pisa nada (es el «clic»).
15. Guarda como `17-trinquete.nuf`.

## Comprueba

- **Medir** (**I**) del centro de la rueda a la punta del diente: 25 mm.
- ¿Cuántos «clics» hay por vuelta? 12 (uno cada 30°).
- Rueda a `+1°` con gatillo a `0°`: casi no se pisan; a `+2°` ya sí: así de rápido bloquea.

## Imprimirlo

**Tumbado**, rueda y gatillo con la cara plana sobre la cama. En una pieza real el gatillo **necesita un muelle** que lo empuje contra la
rueda (una goma elástica, un muelle de torsión o una lengüeta del propio plástico): sin él, el gatillo cae por su peso solo si la rueda
está vertical.

## Reto

1. **Invierte el sentido:** usa **Espejo** (**Mayús+M**) sobre el plano YZ para hacer la rueda que gira al otro lado.
2. **Trinquete de doble gatillo:** pasa a 24 dientes y pon **dos gatillos** desfasados medio diente (7,5°): el paso efectivo baja de 15° a 7,5°.
3. **Pestillo de seguridad:** un tercer cuerpo que, al girar, se mete bajo el gatillo y lo deja levantado: **trinquete reversible**.

**Anterior:** [Ejercicio 16](16-cremallera-y-pinon.md) · **Siguiente:** [Ejercicio 18 · Leva y seguidor](18-leva-y-seguidor.md) · [Índice](README.md)
