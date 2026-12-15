# Ejercicio 32 · Engranajes cónicos (girar 90°)

**Nivel:** mecanismos 5 · **Tiempo:** 55 min · **Herramientas:** generador **Engranajes cónicos**, Cilindro (en XY y en YZ), Fijar, Unión giratoria, **Enlace de movimiento 1 : −0,5**, Interferencias

Los **engranajes cónicos** (o «de ángulo») **cambian la dirección del giro**: la manivela de un taladro de mano, el diferencial de un coche, el cambio de dirección de la transmisión de una bici de cardán. Los dos ejes se
**cortan a 90°**, y los dientes se tallan sobre **conos** que comparten el vértice. El generador ya hace las dos piezas; tú las **montas sobre sus ejes** y las **enlazas**.

![El piñón (azul) y la corona (verde) con los vértices de sus conos en el mismo punto (ilustración aproximada)](img/e32-conicos.png)

## Cómo funciona

El generador crea un **piñón** (eje Z) y una **corona** (eje X) con los **vértices de sus conos en el mismo punto**. Con los valores por defecto (módulo 2, 15 dientes y 30):

| Qué | Valor |
|---|---|
| Relación | 15 : 30 = **1 : 2** (la corona gira a la mitad) |
| Sentido | opuesto: el enlace va con razón **−0,5** |
| Piñón | Z de 0 a 7,16, con el agujero Ø5 en (15, 0) |
| Corona | X de 0 a 3,58, con el agujero Ø5 en el eje X a Z = 30 |

## Paso a paso

1. **Herramientas › Engranajes › Engranajes cónicos**, con los valores por defecto. **Aceptar.** *Resultado:* los cuerpos `Piñón` y `Corona` (en el componente «Engranajes cónicos 1»), con dientes cónicos aproximados.
2. **Eje del piñón** (cuerpo aparte, **Cuerpo nuevo**, **Fijar**): **Cilindro** Ø`4.6` en XY, centro (15, 0), Z `−6.42`, Alto `20` (de −6,42 a 13,58: su **medio es Z = 3,58**, el del agujero del piñón, de 0 a 7,16).
3. **Eje de la corona** (cuerpo aparte, **Fijar**): **Cilindro** Ø`4.6` en el plano **YZ** (la X del formulario es la **Y** del mundo, la Y del formulario es la **Z** y la **Posición Z** es la **X**): X `0`, Y `30`, Posición Z `−8.21`, Alto `20`
   (de X = −8,21 a 11,79: su **medio es X = 1,79**, el del agujero de la corona, de 0 a 3,58).
4. **Dos uniones giratorias:** piñón: fija = **cara lateral de su eje**, móvil = **cara de su agujero Ø5**; corona: igual con el suyo. Distancia `0`, **Ángulo** `0`. *Resultado:* ninguna de las dos salta.
5. **Enlace de movimiento › Nuevo:** unión del piñón, razón `1`; unión de la corona, razón `−0.5`.
6. **Posición** `90°`: el piñón da un cuarto de vuelta y la corona, **−45°**. **▶ Animar** y **Interferencias › Revisar el giro**.

   **Qué se comprobó (y por qué el signo importa).** Los dientes del generador **no llevan holgura**, así que en reposo ya hay un solape de ≈ 10 mm³ de volumen (sale 1 pareja en Interferencias; es de la
   forma «aproximada» del diente). Con la razón **−0,5** ese valor se queda en **≈ 10 mm³** a 3°, 6°, 9°, 18° y 30°. Con la razón **+0,5** (sentido equivocado) sube a **22–37 mm³**. Esa es la diferencia: el signo
   bueno es **−0,5**; con el malo los dientes de un engranaje caen sobre los del otro.

   > Prueba con ángulos que **no** sean múltiplos del paso de la corona (12°): con 12° los dos signos dan la misma fase y no se distinguen.
7. Guarda como `32-cónicos.nuf`.

## Comprueba

- Cuando la corona da una vuelta, ¿cuántas da el piñón? **2**.
- **Medir** (**I**) la distancia del vértice común al piñón y a la corona: son iguales a los **radios primitivos** de cada uno (el vértice es común).
- Cambia a 20 y 20 dientes (cónicos «miter», relación 1 : 1): ¿qué razón? **−1**.

## Imprimirlos

Cada engranaje **con la cara de la corona sobre la cama**. Los dientes cónicos del generador son una **aproximación**: para una transmisión que trabaje mucho conviene un perfil «de octoide» de un programa especializado; para una manivela de mano con PETG vale.

## Reto

**Cambio de dirección con eje largo:** añade una **manivela** (un cilindro de Ø20 y un mango de Ø6) al eje del piñón, haz una **base** que lo sujete y calcula cuántas vueltas de manivela hacen falta para dar **una vuelta** a la corona. (2.)

**Anterior:** [Ejercicio 31](31-pinza-de-accion-rapida.md) · **Siguiente:** [Ejercicio 33 · Muelles impresos](33-muelles-impresos.md) · [Índice](README.md)
