# Tutorial de NufioCAD: 34 ejercicios, de las piezas a los mecanismos

Treinta y cuatro ejercicios en dos partes. La **parte 1** (ejercicios 1 a 12) enseña el CAD haciendo piezas reales (placas, escuadras, soportes, clips, un gancho, un tornillo con su
tuerca, una caja para electrónica…), en el estilo de los tutoriales de Fusion 360: ves la pieza terminada, la haces paso a
paso y al final tienes un reto para cambiarla tú. Cada ejercicio usa lo que aprendiste en los anteriores y suma una o dos
herramientas nuevas. La **parte 2** (13 a 34) pasa a los **mecanismos**: bisagras, correderas, engranajes, cremalleras,
trinquetes, levas, bielas, tornillos sin fin, trenes planetarios, ajustes a presión, cuatro barras, pinzas, engranajes cónicos,
muelles, la rueda de Ginebra y una caja que se abre y se cierra con un toque.

> **Sobre las imágenes.** Las figuras (la pieza terminada, los pasos intermedios y los sketches con sus cotas) están
> dibujadas con un visor aparte (`docs/tutorial/_generador/`), no son capturas de la ventana de NufioCAD. Enseñan lo que
> debe salir, no cómo se ve la interfaz. Los pasos están escritos a partir de la guía de pruebas y del código del
> programa; si algún botón se llama distinto en tu versión o algo sale al revés, es un fallo de este tutorial: anótalo
> (ver «Si algo no sale como aquí», más abajo).

## Los ejercicios

| # | Pieza | Nivel | Herramientas nuevas | Tiempo |
|---|---|---|---|---|
| [1](01-placa-de-montaje.md) | Placa de montaje con 4 agujeros | Fundamentos | Sketch, rectángulo, círculo, cotas, Extruir, Redondeo | 20 min |
| [2](02-escuadra-en-l.md) | Escuadra en L con agujeros avellanados | Fundamentos | Línea con longitud y ángulo, Extruir simétrico, Agujero (abocardado y avellanado) | 25 min |
| [3](03-organizador.md) | Organizador con divisiones | Fundamentos | Vaciado, Caja, Patrón | 25 min |
| [4](04-pomo.md) | Pomo con tornillo | Intermedio | Revolución, Agujero ciego, Sección | 25 min |
| [5](05-soporte-de-celular.md) | Soporte de celular | Intermedio | Sketch con ángulos, Caja que corta, Redondeo por cara | 30 min |
| [6](06-clip-para-cables.md) | Clip para cables | Intermedio | Recortar, Cota punto–línea, Agujero sobre una cara, Patrón de un agujero | 30 min |
| [7](07-brida-parametrica.md) | Brida con parámetros | Intermedio | Parámetros, desfase inicial, Patrón circular | 30 min |
| [8](08-abrazadera-de-tubo.md) | Abrazadera de tubo en dos mitades | Avanzado | Espejo, Componentes, Interferencias | 40 min |
| [9](09-gancho-de-pared.md) | Gancho de pared | Avanzado | Barrido, Plano de construcción, Cilindro | 35 min |
| [10](10-jarron.md) | Jarrón | Avanzado | Loft, Vaciado sobre una forma libre | 30 min |
| [11](11-tornillo-y-tuerca.md) | Tornillo y tuerca roscados | Avanzado | Rosca exterior e interior, Alinear | 40 min |
| [12](12-caja-para-electronica.md) | Caja para electrónica | Proyecto | Generador Caja con tapa, Parámetros, Mover, Exportar | 40 min |

El orden importa: del 1 al 3 aprendes el flujo básico; del 4 al 7 las herramientas de uso diario; del 8 al 11 las que
hacen falta para piezas con varias partes o formas difíciles; el 12 junta todo con un generador.

## Parte 2 · Mecanismos

Aquí las piezas **se mueven**. Antes del 13 lee los **[fundamentos de mecanismos](mecanismos-fundamentos.md)** (uniones, la regla del
centro, holguras, receta); es corto y todo lo demás se apoya en él. Del 15 en adelante necesitas haber hecho el 13 y el 14.

| # | Mecanismo | Idea que aprendes | Herramientas nuevas | Tiempo |
|---|---|---|---|---|
| [13](13-bisagra-con-pasador.md) | Bisagra con pasador | La unión **giratoria** | Fijar, Unión giratoria, Límite, Animar | 35 min |
| [14](14-corredera-cola-de-milano.md) | Corredera de cola de milano | La unión **deslizante** y los ajustes | Perfil con ángulos, Mover, Unión deslizante | 45 min |
| [15](15-par-de-engranajes.md) | Par de engranajes | Módulo, relación, sentido | Generador de engranajes, **Enlace de movimiento** | 50 min |
| [16](16-cremallera-y-pinon.md) | Cremallera y piñón | Giro → recta (mm por radián) | Generador de cremallera, enlace con razón en mm/rad | 55 min |
| [17](17-trinquete-y-gatillo.md) | Trinquete y gatillo | Bloquear un sentido | Patrón circular de una operación, comprobar un bloqueo | 60 min |
| [18](18-leva-y-seguidor.md) | Leva y seguidor | El perfil dibuja el movimiento | Cálculo del recorrido, Interferencias | 55 min |
| [19](19-biela-manivela.md) | Biela-manivela (pistón) | Mecanismo de lazo cerrado | Alinear con ejes, cinemática a mano | 70 min |
| [20](20-tornillo-sin-fin.md) | Tornillo sin fin y rueda | Reducción grande y autobloqueo | Generador, Cilindro en YZ | 70 min |
| [21](21-tren-planetario.md) | Tren planetario | Tres modos con la fórmula de Willis | Reabrir un generador, revisar el giro | 60 min |
| [22](22-caja-con-bisagra-y-clips.md) | Caja con bisagra y clips | Imprimir mecanismos en su sitio | Eje de construcción, Mover alrededor de un eje | 55 min |
| [23](23-cajon-con-cremallera.md) | Cajón con cremallera y manivela | Juntar cuatro mecanismos | Vaciado, Combinar, Sección | 90 min |
| [24](24-corazon-push-push.md) | El corazón del push-push | Cómo se enclava «un toque / otro toque» | Ranura grabada, iteración con una pieza de prueba | 80 min |
| [25](25-caja-push-push.md) | **Caja push-push** | Todo junto | Plano de construcción, estados con Mover | 2 h |
| [26](26-gancho-a-presion.md) | Gancho a presión (snap-fit) | La viga en voladizo y su deformación | Perfil con coordenadas, Interferencias a media inserción | 35 min |
| [27](27-caja-con-tapa-deslizante.md) | Caja con tapa deslizante | Guía por ranuras | Caja (Cortar), Unión deslizante con desfase | 45 min |
| [28](28-bisagra-flexible.md) | Bisagra flexible (living hinge) | Una banda fina que se dobla | Corte con grosor controlado | 25 min |
| [29](29-bisagra-pasador-conico.md) | Bisagra «impresa en su sitio» con pasador cónico | Unión sobre caras cónicas | Revolución (Unir/Cortar), orden de las operaciones | 50 min |
| [30](30-cuatro-barras.md) | Mecanismo de cuatro barras | Lazo cerrado calculado | Tabla de poses, Interferencias como prueba de cierre | 80 min |
| [31](31-pinza-de-accion-rapida.md) | Pinza de acción rápida | El punto muerto | Cuatro barras y su límite | 70 min |
| [32](32-engranajes-conicos.md) | Engranajes cónicos | Cambiar la dirección del giro | Generador, ejes en XY y en YZ, enlace 1 : −0,5 | 55 min |
| [33](33-muelles-impresos.md) | Muelles impresos | Rigidez de una viga | Cajas unidas, truco de la Rosca | 45 min |
| [34](34-rueda-de-ginebra.md) | Rueda de Ginebra | Movimiento intermitente | Poses calculadas, bloqueo comprobado | 2 h |

### Qué está verificado y qué no

Los ejercicios 13 a 23 y 26 a 34 (menos las partes que dicen lo contrario) se **replicaron paso a paso en una prueba automática** (`tests/test_tutorial.cpp`, se lanza con `nuf_tests "[tutorial]"`)
que construye las piezas con las mismas operaciones, pone las uniones, mueve cada posición de las tablas y comprueba con Interferencias que **no chocan donde no deben** y que **sí chocan donde deben** (error de cálculo, signo malo del enlace…). Eso
confirma las medidas, las caras que se eligen en cada unión y los signos. **No** se ha probado pulsando en la ventana (los clics, el teclear en un sketch) ni imprimiendo.

| Estado | Ejercicios |
|---|---|
| ✅ Comprobado por prueba automática | 13, 14, 15, 16, 17, 18, 19, 20, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34 |
| ✅ Comprobado por la prueba del generador (`test_assembly.cpp`) | 21 (tren planetario) |
| ⚠️ Con una salvedad | 24 y 25 (push-push): el recorrido del pasador está simulado (`_generador/pushpush.py`, `nuf_tests "[t24]"`, `"[t25]"`) pero **sin rozamiento**; hay que imprimir el cajón y afinar |

Orden: 13–14 las uniones; 15–16 los engranajes; 17–19 los mecanismos clásicos de movimiento; 20–21 la reducción; 22–25 los proyectos
completos; 26–29 los ajustes y bisagras para imprimir; 30–31 los mecanismos de barras; 32–34 engranajes cónicos, muelles y la rueda de Ginebra. Los ejercicios 17 a 19 y 24 a 25 incluyen **cuentas a mano** (tablas de ángulos y posiciones): la app mueve cada unión, pero
**entender el mecanismo** es calcular dónde debe estar cada pieza.

## Antes de empezar

1. Abre NufioCAD. Si lo compilas tú, mira [docs/desarrollo.md](../desarrollo.md). Si es la primera vez, abre un diseño
   nuevo con **Ctrl+N**.
2. Unidades en **milímetros** (Archivo › Configuración). Todas las medidas de este tutorial son mm.
3. Guarda cada ejercicio con **Ctrl+S** (por ejemplo `01-placa.nuf`). Puedes cerrar y seguir otro día: el historial se
   guarda dentro del archivo.
4. Para mirar la pieza: botón izquierdo en el vacío orbita, derecho (o central) desplaza, la rueda hace zoom hacia el
   cursor, y el ViewCube de arriba a la derecha lleva la cámara a una vista concreta.

## La idea básica: sketch, perfil, operación

Casi todo en NufioCAD sigue el mismo camino:

```mermaid
flowchart LR
    A["Crear sketch<br/>(S) en un plano"] --> B["Dibujar figuras<br/>y acotarlas (D)"] --> C["Terminar sketch"] --> D["Clic dentro de un perfil<br/>+ operación (E, Shift+R…)"] --> E["Pieza en el timeline<br/>(editable con doble clic)"]
```

- **Sketch:** dibujo 2D sobre un plano (XY, XZ, YZ, una cara o un plano de construcción). Las líneas, círculos y
  demás se dibujan con la herramienta correspondiente; puedes escribir valores en vez de usar el ratón.
- **Perfil:** cada zona cerrada del sketch. Un círculo *dentro* de un rectángulo hace un agujero en el perfil.
- **Operación:** Extruir, Revolución, Barrido, Loft… convierten un perfil en sólido. Quedan en el **timeline** (abajo):
  doble clic en una ficha reabre su panel para cambiar los valores, y lo que viene después se recalcula.
- **Cotas y parámetros:** una cota fija una medida; si en vez de un número escribes el nombre de un parámetro
  (`Sólido › Parámetros`, **Ctrl+Mayús+P**), cambiar el parámetro cambia la pieza.

### Planos de origen: hacia dónde miran

Esto evita el 90 % de las confusiones al dibujar en XZ o YZ.

| Plano | El eje horizontal del sketch es… | El eje vertical del sketch es… | La normal (donde extruye «Una dirección») |
|---|---|---|---|
| **XY** | X | Y | +Z |
| **XZ** | X | **Z** (arriba) | **−Y** |
| **YZ** | Y | Z (arriba) | +X |

El eje Z del visor apunta hacia arriba. La extrusión **Simétrica** reparte a los dos lados **la distancia que escribas en
cada lado**: con 12,5 sale una pieza de 25 de espesor total.

### Hacia dónde taladra un agujero

La herramienta **Agujero** entra **en contra de la normal** del plano del sketch (empieza 1 mm fuera de la superficie).
Si el material queda del lado de la normal, el agujero sale «al aire»: activa **Al otro lado**. Si haces el agujero con un
clic sobre una cara del cuerpo, ya entra hacia dentro y no hace falta.

## Atajos que usarás

| Tecla | Qué hace | | Tecla | Qué hace |
|---|---|---|---|---|
| **S** | Crear sketch | | **E** | Extruir |
| **L** | Línea | | **Shift+R** | Revolución |
| **R** | Rectángulo (por 2 esquinas) | | **Shift+W** | Barrido |
| **C** | Círculo | | **Shift+Y** | Loft |
| **P** | Polígono circunscrito | | **F** / **Shift+F** | Redondeo / Chaflán |
| **T** | Recortar | | **V** | Vaciado |
| **D** | Cota | | **H** | Agujero |
| **X** | Alternar línea de construcción | | **B** / **Shift+C** | Caja / Cilindro |
| **Esc** | Soltar la herramienta | | **Shift+M** / **Shift+A** | Espejo / Patrón |
| **Ctrl+Z / Ctrl+Y** | Deshacer / rehacer | | **Shift+N** | Plano de construcción |
| **I** | Medir | | **Shift+S** | Sección |
| **A** | Alinear (fuera de un sketch) | | **Shift+G** | Mover cuerpo |
| **Shift+T** | Rosca | | **Ctrl+P** | Imprimir (revisión) |

Al escribir valores en el lienzo: **Tab** pasa al siguiente campo y **Enter** acepta. Los clics del sketch se pegan a la
rejilla y a los puntos y guías que ya existen (**Mayús** o **Ctrl** los desactivan).

## Cómo leer los ejercicios

- **Resultado:** lo que debes ver después de un paso, para comprobar que vas bien.
- Las cifras de posición están elegidas para caer en la **rejilla de 10 mm** cuando se puede. Si la rejilla de tu vista es
  otra o un punto cayó en otro sitio, corrígelo con una **Cota** (clic en la cota con la herramienta Cota para cambiar su
  valor).
- «**Reto**» al final de cada ejercicio: una variación para hacer sin guía. Si no sale, repasa el paso en que se usa la
  herramienta.

## Si algo no sale como aquí

| Síntoma | Qué mirar |
|---|---|
| Un círculo dentro del rectángulo sale macizo al extruir | Haz clic en la zona entre el círculo y el borde, no dentro del círculo |
| «Falta cerrar el perfil» o no se puede elegir el perfil | Hay un punto sin cerrar: acércate a las esquinas y busca un hueco; las líneas deben terminar exactamente en el punto de la siguiente |
| El agujero no corta nada | Activa **Al otro lado** (ver «Hacia dónde taladra un agujero») |
| La pieza sale al lado contrario del plano | Pasa por el sketch XZ (su normal es −Y); cambia el signo de la distancia o usa «Dos lados» |
| Un valor escrito no se acepta | Revisa que el punto decimal sea `.` o `,` según tu idioma, y que el campo sea el que querías (Tab cambia de campo) |
| Una operación aparece con `!` en el timeline | Pasa el ratón por encima: dice qué medida es imposible |
| Algo se ve raro y no sabes por qué | **Ctrl+Z** hasta el paso anterior y repite despacio |

Si encuentras un paso que no coincide con el programa, apunta el ejercicio, el paso y lo que viste con la plantilla del
final de la [guía de pruebas](../guia-de-pruebas.md) (la sección «Tutorial», `TUT`).

## Cómo se hicieron las imágenes

`docs/tutorial/_generador/` contiene el script (`python generar.py`) que dibuja todas las figuras con un modelador por
campos de distancia (solo necesita `numpy`). Cada medida del ejercicio está en el script: si cambias una cifra del
tutorial, cambia también la del script y vuelve a generar.

**Siguiente:** [Ejercicio 1 · Placa de montaje](01-placa-de-montaje.md)
