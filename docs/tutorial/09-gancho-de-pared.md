# Ejercicio 9 · Gancho de pared

**Nivel:** avanzado · **Tiempo:** 35 min · **Herramientas:** Barrido, Plano de construcción, Cilindro, Agujero avellanado

Un gancho redondo para colgar una toalla, una mochila o unas llaves: una placa circular que se atornilla a la pared y un
brazo curvo de Ø8. El brazo se hace con un **Barrido**: un perfil (un círculo) que se desplaza a lo largo de una
**trayectoria** (una línea, un arco y otra línea). Es la herramienta para tubos, cables, asas y barandas.

![Gancho terminado](img/e09-final.png)

## Medidas

| Qué | Valor |
|---|---|
| Brazo | tubo de Ø8; sale 30 mm de la placa, sube con un arco de R10 y vuelve 10 mm |
| Placa | Ø34 × 8 mm (4 mm a cada lado del plano YZ) |
| Agujeros | 2 × Ø4 avellanados (cabeza Ø8, 90°), a ±10 mm del centro, en la cara delantera de la placa |

## Paso a paso

### 1. La trayectoria

1. **Crear sketch** (**S**) en el **plano XZ** (X = hacia fuera de la pared, Z = hacia arriba).
2. **Línea** (**L**): del **origen** a **(30, 0)** (`30` **Tab** `0` **Enter**). **Esc**.
3. **Arco tangente** (en el desplegable de **Arco**): clic en el **extremo de la línea (30, 0)** y luego en **(30, 20)**.

   *Resultado:* un semicírculo de **R10** que sale tangente a la línea y vuelve hacia la pared. Acótalo con **Cota** (**D**):
   debe dar `R10`.
4. **Línea**: del **extremo del arco (30, 20)** a **(20, 20)** (`10` **Tab** `180` **Enter**).

![Trayectoria](img/e09-trayectoria.svg)

5. **Terminar sketch**.

### 2. El perfil

6. **Crear sketch** en el **plano YZ**, **círculo** en el **origen** de Ø`8`. **Terminar sketch**.

   > El perfil debe estar **donde empieza la trayectoria y perpendicular a ella**. La línea empieza en el origen y avanza
   > hacia +X; el plano YZ es perpendicular a X: es justo lo que hace falta.

![Perfil del brazo](img/e09-perfil.svg)

### 3. Barrido

7. **Barrido** (**Shift+W**): en «Perfil» elige el círculo; en «Trayectoria» haz clic en las **tres curvas** de la trayectoria
   (línea, arco y línea; tienen que formar un solo camino sin huecos). Deja **Seguir la trayectoria** activado. Acepta.

   *Resultado:* un tubo en forma de gancho.

![Brazo del gancho](img/e09-barrido.png)

   > Si te dice que el camino está roto, dos curvas no se tocan: revisa que cada una empiece justo donde acaba la anterior
   > (acércate a los empalmes en el sketch).

### 4. La placa

8. **Cilindro** (**Shift+C**): **plano YZ**, Posición **X** `0`, **Y** `0` (en el plano), **Posición Z** `-4` (a lo largo de la
   normal, +X), Diámetro `34`, Alto `8`, operación **Unir**. Acepta.

   *Resultado:* una placa que va de X = −4 a X = 4 y envuelve el arranque del brazo, que queda metido 4 mm en ella.

### 5. Agujeros avellanados con un plano de construcción

9. **Plano** (**Shift+N**): base **Plano YZ**, distancia `4`. Acepta (**Plano1**, en la cara delantera de la placa).
10. **Crear sketch** y haz clic en **Plano1**. Dibuja dos **círculos** en **(0, 10)** y **(0, −10)** (el eje horizontal de este
    sketch es Y; el vertical, Z). **Terminar sketch**.
11. **Agujero** (**H**): ese sketch, **Avellanado**, Ø`4`, cabeza `8`, ángulo `90°`, **Atravesar todo**. La normal de Plano1 es
    +X y la placa queda hacia −X: el agujero entra en la placa sin «Al otro lado». Acepta.
12. Guarda como `09-gancho.nuf`.

## Comprueba

- **Sección** (**Shift+S**) por el plano XZ: se ve el brazo entrando en la placa y los agujeros con su cono.
- **Medir**: el radio del arco (borde interior) es 6 y el hueco libre de la boca del gancho, 12.
- Doble clic en el **Barrido** y activa/desactiva **Seguir la trayectoria** para ver la diferencia (desactivado, el perfil
  se queda paralelo a sí mismo en vez de girar con la curva, y el tubo se deforma en el arco).

## Imprimirlo

De lado (apoyado sobre el plano del brazo) y con la placa en vertical: así las capas siguen la curva del gancho y no se
parte al tirar. Orienta con **Imprimir…** y revisa los avisos de voladizo.

## Reto

Haz que el brazo **se afine** hacia la punta: edita el Barrido y pon **Escala al final** `0.6`. Después prueba una
trayectoria en **S** (dos arcos tangentes opuestos).

**Anterior:** [Ejercicio 8](08-abrazadera-de-tubo.md) · **Siguiente:** [Ejercicio 10 · Jarrón](10-jarron.md) · [Índice](README.md)
