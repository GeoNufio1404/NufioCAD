# Ejercicio 8 · Abrazadera de tubo en dos mitades

**Nivel:** avanzado · **Tiempo:** 40 min · **Herramientas:** Recortar, Agujero sobre una cara, Patrón, Espejo (cuerpo nuevo), Componentes, Interferencias

Una abrazadera de dos mitades para fijar un tubo de Ø25 (un tubo de PVC, una barra de cortina, una pata) con dos tornillos
M4. Se diseña **una sola mitad** y la otra se obtiene con **Espejo**: así las dos son idénticas y, si cambias una, la otra
la sigue. Es la primera pieza con **varios cuerpos**.

![Abrazadera: las dos mitades alrededor del tubo](img/e08-final.png)

## Medidas

| Qué | Valor |
|---|---|
| Tubo | Ø25 |
| Mitad | 60 × 20 mm de perfil, 15 mm de largo |
| Agujeros de tornillo | 2 × Ø4.4 (M4 pasante) a X = ±22 |

## Paso a paso

### 1. El perfil de una mitad

1. **Crear sketch** (**S**) en el **plano XY**. El tubo va a lo largo del eje Z, así que su sección es un círculo en el
   origen.
2. **Rectángulo** (**R**): clic en **(−30, −20)** y en **(30, 0)** (esquinas opuestas; con la rejilla de 10 mm se pegan).
   Debe medir 60 × 20.
3. **Círculo** (**C**): clic en el **origen** y `25` **Enter**. Su centro está sobre el lado de arriba del rectángulo.
4. **Recortar** (**T**): haz clic en la **mitad de arriba del círculo** (la que sobresale del rectángulo) y en el **trozo del
   lado de arriba del rectángulo** que queda dentro del círculo (entre X = −12.5 y X = 12.5). **Esc**.

   *Resultado:* un rectángulo con un hueco semicircular en el centro de su lado de arriba: la mitad de una abrazadera.

5. Para que sirva con otros tubos, liga el diámetro: crea el parámetro `tubo = 25` (**Ctrl+Mayús+P**) y acota el arco con `tubo`
   (cota de diámetro). **Terminar sketch**.

![Perfil de la mitad](img/e08-sketch.svg)

### 2. Extruir

6. Clic en el perfil y **E**: **Distancia** `15`. Acepta.

![Mitad extruida](img/e08-mitad.png)

### 3. Los agujeros de los tornillos

7. **Agujero** (**H**) sobre una cara: haz clic en la **cara de arriba de la oreja izquierda** (la superficie plana a un lado
   del hueco del tubo). Ø`4.4`, **Atravesar todo**. Ajusta **Posición X / Y** (medidas en el plano de esa cara) para que quede a **22 mm a la izquierda del centro
   del tubo** y a media longitud de la pieza (7,5 mm del borde). La vista previa lo enseña y **Medir** (**I**) lo
   confirma. Acepta.
8. **Patrón** (**Shift+A**): **Operación: Agujero**, **Lineal**, eje **X**, **cantidad** `2`, **distancia** `44`. Acepta.

   *Resultado:* un agujero en cada oreja, de arriba a abajo.

### 4. La otra mitad con Espejo

9. **Espejo** (**Shift+M**): cuerpo = la mitad, plano de simetría **XZ** (el que pasa por el centro del tubo), operación
   **Cuerpo nuevo**. Acepta.

   *Resultado:* una segunda mitad, boca abajo, y las dos juntas rodean el tubo.

10. **Componentes** (Sólido › Organizar): ponles nombre, `Abajo` y `Arriba`, y escribe `Abrazadera` como componente de los dos.
    En el Navegador aparece la carpeta «Abrazadera» con las dos mitades.

![Las dos mitades separadas para verlas mejor](img/e08-abierta.png)

> Esa imagen tiene la mitad de arriba levantada para que se vea; en tu modelo las dos mitades se tocan por el plano XZ
> (Y = 0).

### 5. Comprobar que encajan

11. **Interferencias…** (Sólido › Organizar): con las dos mitades elegidas no debe haber volumen común (solo se tocan por
    la cara de unión). Si sale alguno, algo está mal en el espejo.
12. Guarda como `08-abrazadera.nuf`.

## Comprueba

- **Medir** (**I**) entre las dos caras que se tocan: 0 mm.
- En **Parámetros**, cambia `tubo` a `20`: el hueco se achica y las dos mitades se actualizan juntas.

## Imprimirla

Cada mitad se imprime **apoyada sobre su cara de unión** (la plana, que da con la otra mitad). Con **Archivo › Imprimir…**
la revisión de voladizos no debe avisar. Imprime con 4 perímetros: la abrazadera trabaja a tensión.

## Reto

Agrega una **tuerca hexagonal empotrada** debajo de cada agujero de la mitad de abajo: un **Polígono** de 6 lados de 7 mm entre
caras, con **Extruir › Cortar** de 3 mm de profundidad. Así el tornillo aprieta sin necesidad de una llave en la tuerca.

**Anterior:** [Ejercicio 7](07-brida-parametrica.md) · **Siguiente:** [Ejercicio 9 · Gancho de pared](09-gancho-de-pared.md) · [Índice](README.md)
