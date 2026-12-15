# Ejercicio 30 · Mecanismo de cuatro barras

**Nivel:** mecanismos 5 · **Tiempo:** 80 min · **Herramientas:** Caja, Cilindro, Mover, Fijar, **Unión giratoria** (×3), Interferencias, hoja de cálculo mental

El **cuadrilátero articulado** es el mecanismo más usado después de la rueda: el limpiaparabrisas, el pedal de la máquina de coser, la grúa de una mesa de dibujo, las patas de un robot. Cuatro barras (una de ellas, la
**bancada**, fija) unidas por cuatro articulaciones. Lo interesante: **al mover una barra, las demás se colocan solas**… y en la app **no lo hacen solas** porque el mecanismo es un **lazo cerrado** (ver
[Fundamentos](mecanismos-fundamentos.md)). Tú calculas las posiciones con **geometría** (una cuenta que te da el ejercicio) y las comprobas con **Interferencias**: si los pasadores caben en sus agujeros, el lazo cierra.

![Las cuatro barras con la manivela a 60°: manivela (naranja), acoplador (verde), balancín (azul) y la base (ilustración aproximada)](img/e30-cuatro-barras.png)

## Cómo funciona

| Barra | Qué es | Longitud |
|---|---|---|
| Bancada | entre los dos apoyos fijos O₂ y O₄ | **d = 40** (O₂ en (0, 0), O₄ en (40, 0)) |
| Manivela | gira completa alrededor de O₂ | **a = 15** |
| Acoplador | une la manivela y el balancín | **b = 40** |
| Balancín | oscila alrededor de O₄ | **c = 30** |

Es una **manivela-balancín** (de Grashof): la barra **más corta** (a = 15) más la **más larga** (b = 40) suman **55**, **menos** que las otras dos (30 + 40 = 70), así que la manivela **da vueltas enteras** y el balancín solo oscila.

**La cuenta (se repite por cada ángulo θ de la manivela).** El pasador de la manivela está en A = (a cos θ, a sin θ). El del balancín, B, está a **b** de A y a **c** de O₄: es la intersección de dos
círculos. Con D = distancia de A a O₄: l = (b² − c² + D²)/(2D) y h = √(b² − l²); B = punto medio ± h perpendicular. Se elige la solución **más cercana a la anterior** (así el mecanismo no «salta de rama»).

| θ de la manivela | B (X; Y) | Giro del acoplador φ | Giro del balancín ψ |
|---|---|---|---|
| 0° | (41,50; 29,96) | 0° | 0° |
| 30° | (46,54; 29,28) | −15,5° | −9,7° |
| 60° | (43,82; 29,76) | −23,7° | −4,4° |
| 90° | (37,14; 29,86) | −26,7° | +8,3° |
| 120° | (29,53; 28,11) | −26,3° | +23,3° |
| 150° | (23,09; 24,78) | −22,9° | +37,2° |
| 180° | (18,86; 21,29) | −16,4° | +47,7° |
| 210° | (16,87; 19,11) | −6,8° | +53,3° |
| 240° | (16,68; 18,87) | +4,3° | +53,9° |
| 270° | (18,21; 20,62) | +14,4° | +49,5° |
| 300° | (22,25; 24,19) | +19,8° | +39,1° |
| 330° | (30,51; 28,46) | +15,5° | +21,3° |

φ y ψ son los giros respecto de la pose **dibujada** (θ = 0°).

## Paso a paso

### 1. Dibujar las barras en la pose θ = 0°

Todas las barras se dibujan con la manivela hacia +X: A = (15, 0) y B = (41,5; 29,96).

1. **Manivela:** **Crear sketch** en XY y dibuja un **rectángulo girado** de 8 mm de ancho cuyo eje va de O₂ (0, 0) a A (15, 0), alargado 5 mm por cada extremo: esquinas (−5, −4), (20, −4), (20, 4), (−5, 4). **Extruir** `6`, **Cuerpo nuevo**.
2. **Acoplador:** el mismo tipo de barra, de A (15, 0) a B (41,5; 29,96) (alargada 5 mm por cada extremo; la dirección es 48,5°). **Extruir** `4`, **Cuerpo nuevo** y **Mover** la barra **Z `8.4`** (queda a Z de 8,4 a 12,4: **por encima** de la manivela).
3. **Balancín:** barra de O₄ (40, 0) a B (41,5; 29,96) (por ejemplo con las esquinas calculadas con la misma fórmula). **Extruir** `6`, **Cuerpo nuevo**; queda en la **misma capa** que la manivela (Z 0–6).

   > Ayuda: una barra de 8 mm de ancho de P a Q se dibuja con las cuatro esquinas P ± 5·u ± 4·n, Q ± 5·u ± 4·n, donde u es el vector unitario de P a Q y n el perpendicular.
4. **Agujeros Ø5** (todos **Cortar**, y **antes** de poner los pasadores): **Cilindro** en O₂ (0, 0) y en O₄ (40, 0), Z `−0.5`, Alto `7` (agujerean la manivela y el balancín, no el acoplador); y en A (15, 0) y B (41,5; 29,96), Z `8.2`, Alto `4.4` (agujerean solo el acoplador).

### 2. Base, ejes y pasadores

5. **Base:** **Caja** X `−20`, Y `−40`, Z `−4`, Ancho `80`, Fondo `100`, Alto `2`, **Cuerpo nuevo**. **Ejes fijos**: **Cilindro** Ø`4.6` en O₂ y O₄, Z `−3`, Alto `11`, **Unir** (a la base). Su parte visible (de −2 a 8) tiene el medio en **Z = 3**, el de la manivela y el balancín.
6. **Pasadores de las barras:** **Cilindro** Ø`4.6` en A y en B, Z `3`, Alto `11.8`, **Unir**: el de A se funde con la **manivela** y el de B con el **balancín**. Lo que sobresale (de Z = 6 a 14,8) tiene el medio en **Z = 10,4**, el del acoplador.
7. **Fija** la `Base`.

### 3. Las uniones

8. **Giratoria** de la manivela: fija = cara lateral del eje de O₂; móvil = agujero Ø5 de la manivela en O₂. **Giratoria** del balancín: fija = eje de O₄; móvil = agujero del balancín en O₄. **Giratoria** del acoplador: fija = **cara lateral del
   pasador de la manivela** (en A); móvil = **agujero del acoplador en A**. *No hagas la unión del acoplador con B:* cerraría el lazo, y la app no resuelve lazos.

   *Comprobado:* con las tres uniones a 0° no se pisa nada.

### 4. Cada pose: tres números

9. Para cada fila de la tabla: **Ángulo** de la unión de la manivela = θ; **Ángulo** de la unión del acoplador = φ; **Ángulo** del balancín = ψ. Con **Interferencias…** no debe aparecer nada: **0 choques en las 12 poses** de la tabla.
10. **La prueba del error:** pon ψ con 3° de más: el pasador de B **sí** choca con el agujero del acoplador (el aire es solo 0,2 mm): así se ve si tu cuenta cierra el lazo.
11. Guarda como `30-cuatro-barras.nuf`.

## Comprueba

- En la tabla el balancín oscila entre **−9,7° y +53,9°** (más de 60°) mientras la manivela da la vuelta completa.
- **Calcula tú** con la fórmula la posición para θ = 45° y comprueba con Interferencias.
- Cambia el acoplador a **b = 20**: ¿sigue siendo manivela-balancín? 15 + 40 = 55, 20 + 30 = 50: **no** (55 > 50): la manivela ya no da vueltas enteras. En la tabla, el cálculo deja de tener solución para algunos θ.

## Reto

**Calculadora con el sketch.** El **solver de restricciones** de los sketches puede hacer esta cuenta por ti: dibuja las cuatro barras como líneas, ponles las cotas (a, b, c, d) y una cota de **ángulo** para la manivela, y lee el
ángulo de las otras dos (como cota de referencia). Cambia el ángulo de la manivela y apunta los otros dos: es la tabla de arriba sin fórmula. *(Comprobado por prueba automática: con cuatro líneas, las cotas a = 15, b = 40, c = 30, d = 40 —la bancada con una de sus puntas en el origen y horizontal— y una cota de **ángulo** entre la bancada y la manivela, el solver da la posición del pasador B de la tabla en los 12 ángulos probados, de 0° a 180°, con una diferencia menor que 0,001 mm. Cambia la cota de ángulo y vuelve a leer: la manivela se mueve y el resto sigue.)*

**Anterior:** [Ejercicio 29](29-bisagra-pasador-conico.md) · **Siguiente:** [Ejercicio 31 · Pinza de acción rápida](31-pinza-de-accion-rapida.md) · [Índice](README.md)
