# Ejercicio 28 · Bisagra flexible (living hinge)

**Nivel:** mecanismos 5 · **Tiempo:** 25 min · **Herramientas:** Caja (Cortar), Medir, Interferencias

Una **bisagra flexible** no tiene piezas móviles: dos placas **unidas por una banda muy fina del mismo plástico** que se dobla. Es la bisagra de los botes de champú, de las cajas de
bolígrafos, de las carpetas de plástico. Se **imprime de una vez**, sin montar nada. Aquí aprendes a **dejar una banda de grosor controlado** y a imprimirla para que **no se parta**.

![La bisagra flexible: dos placas y una banda fina de 0,5 mm (ilustración aproximada)](img/e28-plana.png)

![Doblada 55°: aún no se tocan las placas (ilustración aproximada)](img/e28-doblada.png)

## Cómo funciona

Dos placas de 3 mm y entre ellas una banda de **0,5 mm**. Al doblar, la banda se **estira** y se **comprime**: solo funciona con plásticos **flexibles y dúctiles** (**PP**, **PETG**, **TPU**, nailon). El
**PLA** la aguanta una o dos veces y se rompe.

| Medida | Valor |
|---|---|
| Placas | 60 × 40 × 3 (una sola pieza con la banda) |
| Surco | 3 mm de ancho, por arriba, que deja **0,5 mm** de banda en el fondo |
| Banda | 0,5 mm de grueso, 40 mm de largo |

**Ángulo de doblado.** El surco de 3 mm de ancho con paredes **verticales** deja doblar unos **62°** antes de que se toquen las dos placas (el surco se cierra: 2 · atan(1,5 / 2,5)). *(Comprobado con **Mover**: una placa girada 55° alrededor de la banda no toca a la otra; a 68° sí.)* Para doblar **90°** el surco
tiene que ser un **V de 90°** (flancos inclinados a 45°: 5 mm de ancho arriba para 2,5 de profundidad).

## Paso a paso

1. **Caja** (**B**) en XY, no centrada: X `−30`, Y `0`, Z `0`, Ancho `60`, Fondo `40`, Alto `3`, **Cuerpo nuevo**.
2. **El surco:** otra **Caja** X `−1.5`, Y `−1`, Z `0.5`, Ancho `3`, Fondo `42`, Alto `3`, operación **Cortar**. El surco empieza a Z = 0,5 y sube: deja de **0 a 0,5** la banda. El `−1` y el
   `42` hacen que el corte **atraviese** de lado a lado.

   *Resultado (comprobado):* **un solo cuerpo** con un solo sólido, de volumen 60·40·3 − 3·40·2,5 = **6 900 mm³**.
3. **Medir** (**I**) entre el fondo del surco y la cara de abajo: **0,5 mm**.
4. **Comprobar el grosor de la banda con Interferencias** (truco): crea una **Caja de prueba** (cuerpo nuevo) de 2 × 5 × 0,45 pegada a la cama (Z = 0) en medio del surco: **sí** choca (la banda mide
   ≥ 0,45). Otra del mismo tamaño a Z = 0,5: **no** choca (por encima de 0,5 ya es aire). Borra las dos cajas de prueba.
5. Guarda como `28-bisagra-flexible.nuf`.

## Comprueba

- Si cambias el Alto del primer corte (el surco) para dejar **0,3 mm** de banda, ¿qué cambia en la impresión? Con una boquilla de 0,4 mm la banda ya **no se imprime** (menos de una línea). La banda debe
  medir **al menos 1,5 líneas** (0,6 mm) para ser fiable; 0,5 es el valor mínimo razonable con capas de 0,2.
- ¿Por qué una **banda larga** (40 mm) es mejor que varias cortas? Reparte la flexión: la deformación por mm es la misma, pero un defecto del filamento no rompe toda la bisagra.

## Imprimirla

**Plana sobre la cama** y con la banda **a lo largo de las líneas de impresión** (las capas son paralelas a la banda): las capas no se despegan al doblar. **Nunca** de pie. PP (con adhesivo especial), **PETG** o **TPU**. Dóblala **una vez justo al
sacarla** (en caliente, si puedes) para «acondicionar» el plástico, y después no la dobles más de lo que necesites.

## Reto

**Bisagra de rendijas:** en vez de una banda continua, haz una **fila de rendijas** (Caja de 1 × 30 × 3 mm repetida con **Patrón lineal**) que dejen **puentes** de 0,5: se dobla más con menos esfuerzo. Compara el volumen con la
banda continua.

**Anterior:** [Ejercicio 27](27-caja-con-tapa-deslizante.md) · **Siguiente:** [Ejercicio 29 · Bisagra con pasador cónico](29-bisagra-pasador-conico.md) · [Índice](README.md)
