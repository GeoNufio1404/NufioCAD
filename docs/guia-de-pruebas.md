# Guía de pruebas manuales — NufioCAD

Para ir probando sección por sección cuando haya tiempo. Cada prueba dice **qué hacer** y **qué debería pasar**; si algo no es así (o no te gusta cómo se siente), anótalo con la plantilla del final y mándamelo.

> Las pruebas automáticas (unos 250 casos del núcleo y ~36 pasos de la prueba de interfaz) ya cubren la geometría, el archivo y el historial. Lo que esta guía busca es lo que no pueden ver: **si la interfaz es clara, si se siente fluida y si los resultados se ven bien**.

## Antes de empezar

- **Abrir el programa** (Windows, Debug): ejecutar `build\windows-debug\src\app\NufioCAD.exe` (hay que tener Qt en el PATH: `C:\Qt\6.8.3\msvc2022_64\bin`). Si lo compilas tú: `cmake --build build\windows-debug`.
- **Pieza de ejemplo**: si quieres empezar con un cuerpo hecho, Archivo › Abrir y elige cualquier `.nuf` tuyo, o crea una caja: Crear sketch → plano XY → Rectángulo (R) → escribe `40` Tab `25` Enter → Terminar sketch → clic dentro del rectángulo → **E** → escribe `10` Enter.
- **Si se cierra solo**: al volver a abrir te ofrece restaurar. Cuéntame qué hacías justo antes (el programa guarda un informe del cierre en `%APPDATA%\NufioCAD\NufioCAD\cierres`; no hace falta que me lo mandes, yo puedo leerlo).
- **Rendimiento**: esta build es *Debug* (más lenta que la final). Anota igualmente qué se siente lento, pero tenlo en cuenta (las roscas y los engranajes helicoidales son lo más pesado).

---

## Cómo está organizada esta guía

Va en el mismo orden que el programa: **1. General**, **2. Sketch**, **3. Sólido** y **4. Herramientas**. Cada subsección tiene un **código** de letras y sus pruebas se numeran seguidas con ese código (por ejemplo `SKC.12`); el código y el número son únicos en toda la guía, así que buscar un ID lleva a una sola prueba. Al final hay una tabla con los **IDs anteriores** y su equivalencia.

| Sección | Código |
|---|---|
| 1.1 Visor y navegación | `NAV` |
| 1.2 Interfaz general | `UI` |
| 1.2.1 Ayudas (tooltips) y barra de estado | `AYU` |
| 1.2.2 Temas claro y oscuro | `TEM` |
| 1.3 Unidades | `UNI` |
| 1.4 Cálculo en segundo plano | `CAL` |
| 1.5 Vista previa translúcida y «Calculando…» | `VPR` |
| 1.6 Errores de geometría en lenguaje claro | `ERR` |
| 1.7 Archivo: guardar, abrir, exportar e imprimir | `ARC` |
| 2.1 Dibujo y edición | `SKD` |
| 2.2 Figuras abiertas (editar la figura recién dibujada) | `SKF` |
| 2.3 Inferencias y guías | `SKI` |
| 2.4 Cotas | `SKC` |
| 2.5 Restricciones e iconos | `SKR` |
| 2.6 Rendimiento del sketch | `SKP` |
| 2.7 Pendientes del sketch (categoría S) | `SKS` |
| 2.8 Importar SVG: use, symbol, estilos y avisos | `SVG` |
| 3.1 Extruir y modelado básico | `EXT` |
| 3.2 Operaciones de acabado (modificar) | `ACA` |
| 3.3 Flecha de la medida que se edita (todas las herramientas con medidas) | `FLE` |
| 3.4 Mover y girar arrastrando (estilo Orca) | `MOV` |
| 3.5 Geometría de referencia y parámetros | `REF` |
| 3.6 Generadores de piezas (engranaje, rosca, barrido y loft) | `GEN` |
| 3.7 Multi-cuerpo y ensambles | `MUL` |
| 3.8 Inspeccionar: medir y sección | `INS` |
| 4.1 Lightbox | `LIG` |
| 4.2 Caja con tapa | `CAJ` |
| 4.3 Letrero o llavero | `LET` |
| 4.4 Par de engranajes | `PAR` |
| 4.4.1 Corrección de perfil en Interno y Cremallera, helicoidal más rápido | `ENG` |
| 4.5 Todos los generadores: reabrir, recordar y restablecer | `GRE` |
| 4.6 Familias de herramientas y largo de la cremallera | `CRE` |
| 5.4 Vigilante de paradas (`NUF_VIGILANTE`) | `VIG` |
| 5.5 Llamadas en segundo plano (exportar, importar, medir, recuperar) | `FLU` |
| 5.6 Dibujo en segundo plano (mallas, vista previa, generadores) | `FLU` |
| 5.7 Indicador de carga y cierre con trabajo en marcha | `FLU` |
| 5.8 Calcular menos (patrones, nombres, refresco y arrastre) | `FLU` |
| 5.9 Memoria al exportar | `FLU` |

---

## 1. General (interfaz, vista y archivos)

### 1.1 Visor y navegación

Código de las pruebas: **NAV**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| NAV.1 | Arrastrar con el botón izquierdo en el vacío | Orbita alrededor del modelo |
| NAV.2 | Arrastrar con el botón derecho (o el central) | Desplaza (pan) |
| NAV.3 | Rueda del ratón | Zoom hacia donde apunta el cursor |
| NAV.4 | Clic en una cara y en una arista; pasar el cursor | La cara/arista se resalta al pasar y se marca al hacer clic; la barra inferior dice qué hay seleccionado |
| NAV.5 | Shift + clic, y Shift + arrastrar | Agrega/quita de la selección; el rectángulo selecciona varios |
| NAV.6 | ViewCube (arriba a la derecha): clic en una cara, arista o esquina | La cámara gira a esa vista |
| NAV.7 | Barra flotante inferior: inicio, ajustar, y las herramientas Orbitar / Desplazar / Zoom | Cada una hace lo suyo; «ajustar» encuadra todo |

**Fíjate en:** ¿la órbita se siente natural (como Fusion)? ¿El zoom a veces «salta»? ¿Se entiende qué está seleccionado?

### 1.2 Interfaz general

Código de las pruebas: **UI**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| UI.1 | Abrir el programa | Lienzo vacío con cinta (pestaña SÓLIDO), navegador a la izquierda, timeline abajo |
| UI.2 | Pasar el cursor por los botones de la cinta | Tooltip con nombre y descripción |
| UI.3 | Ver › tema claro/oscuro (si está en el menú) | Los iconos y colores cambian en caliente |
| UI.4 | Archivo › Recientes… (Ctrl+Mayús+O) | Lista con miniaturas; Esc la cierra |
| UI.6 | Abre Lightbox, Caja con tapa y Letrero (Sólido › Generadores) | Las preguntas van en secciones plegables («Medidas de la caja», «Tapa y cierre», «Bisagra», «Texto», «Placa»…); al plegar una se ocultan sus preguntas y al desplegar vuelven; con la Caja redonda, la sección de la bisagra queda sin preguntas |
| UI.7 | Ver › «Comandos flotantes sobre el lienzo» activo: abre una herramienta, mueve y estira el panel, acepta; abre otra | El panel vuelve a donde lo dejaste (si esa posición ya no cabe en ninguna pantalla, sale arriba a la derecha) |
| UI.8 | Sketch › Desfase: clic en una elipse y mueve el cursor a un lado; luego en una spline | Se ve una curva paralela a la distancia del cursor (hacia dentro de una elipse más allá de su curvatura mínima no se deja); el resultado es una spline que pasa por puntos de la curva desplazada |
| UI.9 | Lightbox o Caja con tapa: pon el cursor en «Holgura del labio» y cambia el valor | Una flecha mide el aire entre la cara interior de la pared de la caja y el labio de la tapa |
| UI.5 | Con una herramienta activa (p. ej. Extruir) | El panel de Propiedades aparece a la derecha; sin herramienta se oculta |

**Fíjate en:** ¿encuentras las cosas sin buscarlas? ¿Algún botón no se entiende por su icono? ¿Falta algo que esperabas ver (lo pendiente está en la hoja de ruta, sección «Interfaz estilo Fusion 360»)?

#### 1.2.1 Ayudas (tooltips) y barra de estado

Código: **AYU**. Estado: fusionado, falta probar a mano.

| ID | Haz esto | Debe pasar |
|---|---|---|
| AYU.1 | Deja el ratón sobre **cada herramienta** de la barra SKETCH (y las de los desplegables) | Aparece su nombre, su tecla y una línea que dice qué hace |
| AYU.2 | Abre los **menús** (Sketch, Restricciones, Archivo, Editar) y deja el ratón sobre una entrada | También se ve la ayuda |
| AYU.3 | Activa una herramienta y cámbiala por otra | La **barra de abajo es siempre un banner azul** (no aparece ni desaparece, ni sin mensaje); al cambiar el mensaje **parpadea** un momento (se aclara y vuelve al azul) y la indicación sale en negrita |
| AYU.4 | Mira el banner con el tema claro y el oscuro | Se lee bien en ambos |

#### 1.2.2 Temas claro y oscuro

Código: **TEM**. Estado: en prueba. Cambia el tema en Ver › Tema.

| ID | Haz esto | Debe pasar |
|---|---|---|
| TEM.1 | Tema **claro**: mira la ventana con una pieza y un panel abierto (por ejemplo Caja) | Cada zona se distingue por su tono: el marco de la ventana (gris azulado), la cinta (casi blanca, elevada), el navegador y los campos (blancos), y los paneles tienen su barra de título en negrita |
| TEM.2 | Tema claro: lee el «mm» de los cuadros numéricos, los rótulos de la cinta y los textos apagados | Se leen sin esfuerzo (contraste suficiente) |
| TEM.3 | Tema **oscuro**: mira las casillas de verificación (Navegador y paneles) marcadas y sin marcar | Se ve su borde aunque no estén marcadas; marcadas salen en azul con la marca blanca |
| TEM.4 | Cambia entre claro, oscuro y sistema varias veces | Cambia al instante, sin parpadeos raros ni textos ilegibles, y se recuerda al reabrir |
| TEM.5 | En ambos temas, abre un menú (Sólido) y un cuadro de diálogo (Exportar) | Los menús y los diálogos se ven coherentes con el tema |
| TEM.6 | Con el tema claro y el oscuro, mueve y gira la vista con una pieza grande | Sigue igual de fluido que antes (los cambios son de color, no afectan al rendimiento) |
| TEM.7 | Tema claro: abre Exportar con una pieza que dé avisos (por ejemplo una pared de 0,3 mm) y Parámetros con una expresión errónea (`ancho +`) | El verde de «todo en orden», el ámbar de los avisos y el rojo de los errores se leen bien sobre el fondo gris, sin esfuerzo |
| TEM.8 | Tema claro: entra a un sketch con varias figuras y restricciones y activa «Mostrar todas» | Las medidas, iconos y trazos se leen bien (nada de gris muy claro sobre claro) |
| TEM.9 | Con un sketch abierto, cambia de tema (Ver › Tema) | El dibujo cambia de colores al instante (trazos, medidas e iconos), sin tener que salir y volver a entrar |

### 1.3 Unidades

Código: **UNI**.

#### 1.3.1 Unidad en los cuadros numéricos

| ID | Haz esto | Debe pasar |
|---|---|---|
| UNI.1 | Abre Sólido › Rosca y mira Diámetro, Paso y Largo | El «mm» sale como una etiqueta gris a la derecha del número, junto a las flechas; el número va solo |
| UNI.2 | Haz doble clic en el valor de un cuadro o pulsa Ctrl+A dentro | Solo se selecciona el número, no el «mm» |
| UNI.3 | Escribe `10` y Enter; luego `diametro*2` con un parámetro; luego `5 mm` | Las tres se aceptan |
| UNI.4 | Revisa Sección, Imprimir (impresora) y la altura del texto del sketch | También con la unidad como etiqueta |

#### 1.3.2 Unidades de longitud

| ID | Haz esto | Debe pasar |
|---|---|---|
| UNI.5 | Archivo › **Configuración…** y elige «Centímetros» | Al instante, los cuadros de las herramientas (con una abierta) muestran cm: M8 sale 0.800 cm |
| UNI.6 | Escribe `1` en un cuadro de longitud y Enter | Se entiende 1 cm (10 mm); escribe `5 mm` y se entiende 5 mm |
| UNI.7 | En un sketch, mira las cotas y el cursor (X/Y); pon una cota nueva | Todo en la unidad elegida; el cuadro de la cota dice «Valor (cm)» |
| UNI.8 | Cierra y abre la app | La unidad se recuerda |
| UNI.9 | Vuelve a «Milímetros» | Todo vuelve a mm; el archivo guardado no cambia |

### 1.4 Cálculo en segundo plano

Código: **CAL**.

La app ya no se cuelga mientras recalcula: lo lento (una rosca cortante, un engranaje, una booleana grande) corre en un hilo aparte.

| ID | Haz esto | Debe pasar |
|---|---|---|
| CAL.1 | Crea un **cilindro de 10 mm**, pon una **rosca** con operación «Cortar» encima de él y acepta | Al aceptar la ventana sigue respondiendo (puedes girar la vista); la barra de estado dice «Calculando el modelo…» y la rosca aparece al terminar |
| CAL.2 | Haz doble clic en el cilindro y pon **20 mm de diámetro**; acepta | La ventana no se congela; mientras calcula sigues viendo la pieza anterior; al terminar se ve el cilindro de 20 mm con su rosca |
| CAL.3 | Vuelve a editar el cilindro a **10 mm** y, sin esperar, cambia a 15 y a 12 | Solo vale el último: acaba en 12 mm; no se acumulan cálculos ni se cierra la app |
| CAL.4 | Mientras calcula (barra de estado «Calculando…») intenta abrir una herramienta o exportar | Avisa «El modelo todavía se está calculando; espera a que termine» y no hace nada; al terminar sí abre |
| CAL.5 | Mientras calcula pulsa **Ctrl+Z** | Se cancela lo que calculaba y se calcula el estado anterior (la ventana no se traba) |
| CAL.6 | Abre la herramienta **Rosca** (o **Engranaje** con muchos dientes) y cambia el diámetro varias veces seguidas | La ventana no se congela; aparece «Calculando…» si tarda; «Aceptar» se activa cuando la vista previa está lista; la vista previa final es la del último valor |
| CAL.7 | Abre un diseño grande (o uno con roscas) desde Archivo › Abrir | La ventana aparece enseguida; el modelo y el mensaje «Abierto …» salen al terminar de calcular |
| CAL.8 | Cierra la app mientras calcula | Se cierra limpia, sin error ni proceso colgado en el administrador de tareas |

### 1.5 Vista previa translúcida y «Calculando…»

Código: **VPR**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| VPR.1 | Herramientas › **Lightbox** (o cualquier generador) | La pieza de la vista previa se ve **azul y translúcida**, distinta de lo que ya hay en el diseño (gris) |
| VPR.2 | Cambia un valor del formulario | Sale «⏳ Calculando…» abajo a la izquierda de la vista si tarda, y desaparece al terminar |
| VPR.3 | Acepta el generador | Las piezas pasan a verse grises y opacas, como cualquier cuerpo |
| VPR.4 | Reabre el generador (clic derecho › Reabrir) | Lo anterior se oculta y se ve la vista previa azul en su lugar |
| VPR.5 | Cambia el diámetro de un cilindro con una rosca encima | Mientras recalcula sale «Calculando…» sobre la vista y desaparece al terminar |
| VPR.6 | Genera una Lightbox; abre una de sus extrusiones con su propio panel, cambia la distancia y acepta. Clic derecho › Reabrir «Lightbox»… y Aceptar el formulario | Sale «Rehacer «Lightbox» descartará los cambios hechos a mano en: «<la extrusión>». ¿Continuar?» con Aceptar y Cancelar |
| VPR.7 | En ese cuadro, Cancelar | No cambia nada y el formulario sigue abierto para seguir editando |
| VPR.8 | Repite y esta vez Aceptar | El diseño se rehace con las respuestas del formulario; Ctrl+Z devuelve lo editado a mano |
| VPR.9 | Genera otra Lightbox sin tocarla; Reabrir › Aceptar | No sale el cuadro: se rehace directamente |
| VPR.10 | Herramientas › **Caja con tapa**; doble clic en «Caja: cuerpo» del historial, cambia el ancho y acepta; clic derecho › Reabrir «Caja con tapa»…, cambia algo y Aceptar | Sale el cuadro nombrando «Caja: cuerpo» (antes, editar con el panel sacaba la operación del grupo y no salía nada) |

### 1.6 Errores de geometría en lenguaje claro

Código: **ERR**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| ERR.1 | **Redondeo** de una arista de una caja con un radio mayor que la caja | El panel (en rojo) dice «No se pudo redondear: prueba con un radio menor» (este y el de vaciado ya eran claros) |
| ERR.2 | **Vaciado** con un espesor mayor que la mitad de la pieza | «No se pudo vaciar: prueba con un espesor menor» |
| ERR.3 | Intenta provocar un fallo del kernel: **Unir** o **Cortar** dos cuerpos que solo se toquen por una arista, un **Barrido** con el perfil lejos del inicio de la trayectoria, o un **Agujero** enorme | Si el kernel falla, el mensaje empieza por «No se pudo …», dice qué probar y deja el detalle técnico al final entre paréntesis; ya no sale «Error del kernel…». Estos casos son difíciles de provocar (casi siempre una validación lo avisa antes), así que anótame si ves algún mensaje que siga siendo oscuro |
| ERR.4 | Mira el historial después de un error | La operación aparece con ⛔ y el mismo mensaje al pasar el ratón |

### 1.7 Archivo: guardar, abrir, exportar e imprimir

Código: **ARC**. Las pruebas **31–38** están en la hoja de ruta («Pruebas manuales al terminar (Fase 4)»): exportar STL/STEP, guardar y reabrir, cambios sin guardar, recuperación, importar un STEP real, recientes.

#### 1.7.1 Guardar, abrir y exportar

| ID | Haz esto | Debe pasar |
|---|---|---|
| ARC.1 | Archivo › Nuevo con cambios sin guardar | Pregunta si guardar |
| ARC.2 | Guardar como… con otro nombre, y luego abrirlo | Mismo modelo; el título de la ventana muestra el nombre |
| ARC.3 | Abrir un `.nuf` con doble clic desde el explorador (si lo asociaste) o arrastrándolo | Se abre (la asociación puede no estar hecha: anótalo) |
| ARC.4 | Exportar con «un archivo por cuerpo» | Un archivo por cada cuerpo elegido |
| ARC.5 | Guarda como `Prueba2.nuf`, ábrelo en otra sesión y también «Guardar como…» | El título de la ventana muestra el nombre del archivo |

**Fíjate en:** ¿los mensajes de error al abrir un archivo malo son comprensibles? ¿Alguna vez pierdes trabajo?

#### 1.7.2 Revisión para imprimir (Imprimir)

Desde la v0.2.1 la revisión y «Mi impresora» están solo en **Archivo › Imprimir…**; Exportar no habla de impresión (ARC.23).

| ID | Haz esto | Debe pasar |
|---|---|---|
| ARC.6 | Archivo › **Imprimir…** con una pieza normal | Debajo del resumen de triángulos aparece «✓ Todo en orden para imprimir con tu impresora» |
| ARC.7 | Hacer una extrusión de `0.3` mm de grosor y abrir Imprimir | Aviso naranja «Pared de 0.30 mm … más fina que tu boquilla … no se imprimirá» |
| ARC.8 | Grosor `0.6` | Aviso de «menos de dos líneas de boquilla … saldrá débil» |
| ARC.9 | Vaciar una caja con espesor `0.3` y abrir Imprimir | Aviso de pared fina en esa pieza |
| ARC.10 | Dos cuerpos que se solapan (copia desplazada 15 mm de una caja de 20) | Aviso «Cuerpo1 y Cuerpo2 se solapan (… mm³)»; si los separas, desaparece |
| ARC.11 | En «Mi impresora», poner la cama en `10 × 256 × 256` | Aviso «no cabe en tu cama» (el resumen se actualiza al cambiar el número); al volver a `256` desaparece |
| ARC.12 | Cerrar el diálogo y abrirlo de nuevo, o reiniciar el programa | La boquilla y la cama se recuerdan |
| ARC.13 | En Imprimir, mirar el formato | Siempre STL, y no se puede cambiar |
| ARC.14 | Pieza con muchos detalles (engranaje de 60 dientes) | La revisión no se queda colgada (puede tardar un poco) |

#### 1.7.3 Imprimir (slicer)

| ID | Haz esto | Debe pasar |
|---|---|---|
| ARC.15 | Archivo › **Imprimir…** (Ctrl+P) | Diálogo «Imprimir» con la misma revisión; el botón «Imprimir» está desactivado y dice «Elige el programa de tu slicer» |
| ARC.16 | «Elegir…» y señalar el `.exe` de tu slicer (Bambu Studio, Orca…) | El botón se activa; se recuerda la próxima vez |
| ARC.17 | Pulsar «Imprimir» | Tu slicer se abre con la pieza ya cargada (el STL queda en `%TEMP%\NufioCAD`) |
| ARC.18 | Imprimir con un cuerpo oculto desmarcado | Solo se manda lo marcado |
| ARC.19 | Exporta un cubo y un par de engranajes a STL y vuelve a traer el STL con Archivo › **Importar STEP, STL u OBJ…** (o arrastrándolo a la ventana) | El cubo aparece como un cuerpo con su volumen y las caras planas; el aviso dice que se tomó en milímetros. Sobre una cara plana grande se puede hacer un sketch y cortar |
| ARC.20 | Importa un STL con **huecos** (borra una cara en un programa de mallas) y uno de más de 30 000 triángulos | Un mensaje explica que no es hermética o que es demasiado grande; el diseño no cambia |
| ARC.21 | Exportar con la casilla **Un archivo por componente** (con un Lightbox y un cuerpo suelto en el diseño) | Elige una carpeta; salen `Lightbox 1.stl` con la caja y la tapa juntas y un archivo aparte para el cuerpo suelto; «Un archivo por cuerpo» y esta se desmarcan entre sí |
| ARC.23 | Archivo › **Exportar** con cualquier pieza (también una lámina de 0,3 mm) y pasa por los cuatro formatos | Ni revisión para imprimir, ni «Mi impresora», ni palabras de impresión: formato, calidad, cuerpos y triángulos. Solo sale un aviso si la malla que se va a escribir tiene un defecto (abierta, triángulos al revés o muy apartada del sólido) |
| ARC.PK5.1 | Con 3 cuerpos: Archivo › Exportar › formato **3MF** | Debajo de la lista de cuerpos sale «Filamentos:» con una muestra de color y el nombre de cada cuerpo marcado (naranja, azul, verde: la paleta de siempre); con otro formato desaparece |
| ARC.PK5.2 | Pulsa la muestra de un cuerpo, elige un rojo y acepta; luego «De fábrica» | La muestra cambia al rojo y aparece el botón «De fábrica», que la devuelve a su color de paleta; los otros cuerpos no cambian |
| ARC.PK5.3 | Exporta ese 3MF con un color elegido y otro sin tocar, y ábrelo en Bambu Studio u Orca | Cada cuerpo llega con el filamento del color pedido (el rojo en el que cambiaste y el de la paleta en el otro); sin tocar ningún color, todo sale igual que antes |
| ARC.PK5.4 | Exportar 3MF con «Un archivo por cuerpo» marcado | Las muestras de los cuerpos sin elegir enseñan el primer color de la paleta (cada archivo lleva un solo cuerpo); un color elegido sí se respeta en su archivo |
| IMP.PK5.1 | Archivo › Imprimir con una pieza de más de 1 500 caras (por ejemplo, una placa con unos 400 agujeros cuadrados, con tabiques de 0,3 mm entre ellos) | Sigue sin decir «demasiadas caras para revisar sus paredes»: avisa de la pared fina de 0,3 mm, con «ver en la vista» que resalta las dos caras; la revisión sigue en segundo plano sin bloquear la ventana |
| IMP.PK5.2 | Archivo › Imprimir con una pieza con un techo en voladizo (una placa ancha sobre un pie estrecho) | El aviso de voladizo trae «ver en la vista» y resalta el contorno de las caras que miran hacia abajo |
| ARC.22 | Guarda un diseño como `uno.nuf`, y luego **Guardar como** `dos.nuf` | El título pasa a «dos» y en Recientes sale «dos»; si antes le habías puesto otro nombre (Renombrar diseño), se queda con el tuyo |

**Fíjate en:** ¿los avisos se entienden sin explicación? ¿Hay falsos avisos (te avisa de una pared que no existe)? ¿Echas de menos que señale dónde está el problema en la vista? ¿Los valores de tu impresora son los correctos (anota tu modelo)?

---

### 1.8 Interfaz en cualquier pantalla (`RSP`, Fase 20)

Código: **RSP**. Conviene probarlo en tu pantalla pequeña **y** en la de diario. Para emular una pantalla más chica en la de diario: Configuración › Pantalla › Escala de Windows (125 %, 150 %, 200 %).

| ID | Haz esto | Debe pasar |
|---|---|---|
| RSP.1 | Sólido › **Engranaje** (o cualquier herramienta) | El panel de Propiedades se abre con todos sus campos; si no caben en alto, aparece una barra de desplazamiento y **Cancelar y Aceptar quedan siempre visibles abajo** |
| RSP.2 | Con el panel abierto, desplaza con la rueda del ratón sobre el panel | Los campos suben y bajan; los botones de abajo no se mueven |
| RSP.3 | Herramientas › **Par de engranajes** (también «Engranaje interno» y «Cremallera») | El panel se abre más ancho que los demás si hay sitio; ya no se cortan los campos por los lados (si la ventana es muy estrecha, sale una barra horizontal) |
| RSP.4 | Reduce la ventana al mínimo con una herramienta abierta | La ventana ya no crece sola ni se sale de la pantalla por culpa del panel |
| RSP.5 | Escribe en un campo y pulsa Tab hasta pasar el último | El panel se desplaza solo hasta mostrar el campo con el foco |
| RSP.6 | Acepta y cancela varias herramientas seguidas | Sin parpadeos ni paneles vacíos; Enter acepta y Esc cancela como antes |
| RSP.7 | Estrecha la ventana poco a poco (de 1500 px hacia 900 px de ancho) | Primero los botones de la cinta pierden su nombre y quedan solo los iconos; si aún no caben, los últimos grupos pasan al botón **«Más »»** (arriba a la derecha, junto a las pestañas) |
| RSP.8 | Abre «Más »» y elige una herramienta (por ejemplo Rosca o Medir) | Aparecen los grupos escondidos, con su nombre, y la herramienta se abre como si hubieras pulsado su botón; las familias (por ejemplo, Redondeo/Chaflán) salen como submenús |
| RSP.9 | Agranda la ventana otra vez | Los nombres y los grupos vuelven a verse en la cinta y desaparece «Más »» |
| RSP.10 | Con la ventana de menos de 1100 px de ancho | El Navegador se pliega solo; con Ver › Paneles vuelve a abrirse; al agrandar la ventana, vuelve solo si se había plegado solo |
| RSP.11 | Con la ventana de menos de 640 px de alto | La línea de tiempo se pliega sola y la cinta pierde los nombres de los grupos; al agrandar vuelve todo. Cierra el Navegador a mano, estrecha y agranda la ventana: **no** se vuelve a abrir solo |
| RSP.12 | Con escala de pantalla de 150 % o 200 %: abre un sketch con cotas y mira el cubo de vistas | El cubo, sus letras y los textos de las cotas tienen un tamaño proporcionado al resto de la interfaz (ni diminutos ni desbordados) |
| RSP.13 | Abre Archivo › Exportar, Sólido › Parámetros y el diálogo de Cuerpos; cambia el tamaño de uno, ciérralo y ábrelo otra vez | Ninguno es más grande que la pantalla; Exportar, Parámetros y Cuerpos se reabren con el tamaño en que los dejaste |
| RSP.14 | Cierra el programa con el Navegador plegado solo (ventana angosta) y ábrelo con la ventana grande | El Navegador aparece (no se guardó como cerrado) |

**Matriz resolución × escala** (marca lo que probaste: «ventana principal», «una herramienta», «un generador ancho (Par de engranajes)», «sketch con cotas»):

| Pantalla lógica | Escala de Windows | Ventana | Herramienta | Generador | Sketch |
|---|---|---|---|---|---|
| 1920×1080 | 100 % | [ ] | [ ] | [ ] | [ ] |
| 1536×864 | 125 % | [ ] | [ ] | [ ] | [ ] |
| 1280×720 | 150 % | [ ] | [ ] | [ ] | [ ] |
| 960×540 | 200 % | [ ] | [ ] | [ ] | [ ] |
| 1366×768 | 100 % | [ ] | [ ] | [ ] | [ ] |
| 1024×768 | 100 % | [ ] | [ ] | [ ] | [ ] |
| Otra (la tuya pequeña) | | [ ] | [ ] | [ ] | [ ] |

Para repetirlo sin tocar Windows: `NufioCAD --inventario <carpeta> --tamano 1280x680 --escala 1.5` y mirar `inventario.txt` y las capturas.

### 1.9 Usabilidad (`USA`, Fase 15)

Código: **USA**. Rama `feature/fase-15-usabilidad`.

| ID | Haz esto | Debe pasar |
|---|---|---|
| USA.1 | Mira la barra de estado (abajo a la derecha) y cambia el selector «mm» a «cm» y luego a «in» | Las cotas del sketch, los cuadros de las herramientas y Medir pasan a esa unidad; el mismo ajuste cambia en Archivo › Configuración |
| USA.2 | Con «in» elegido: Medir una cara y una distancia; Herramientas › Par de engranajes y mira el resumen | Medir y el resumen dicen pulgadas (in, in²), no mm |
| USA.3 | Guarda un diseño con «cm», ponle «mm», ábrelo | Al abrirlo, la unidad vuelve a «cm»; cambiar la unidad por sí solo no pregunta «¿guardar cambios?» al cerrar |
| USA.4 | Pulsa **B**, **Mayús+C**, **G**, **Mayús+T** (con la vista enfocada) | Se abren Caja, Cilindro, Engranaje y Rosca |
| USA.5 | **Alt+1**, **Alt+2**… | Abren las herramientas generadoras en el orden del menú Herramientas |
| USA.6 | Crea un sketch (**S**) | La pestaña HERRAMIENTAS desaparece de la cinta mientras dibujas y vuelve al terminar |
| USA.7 | Cierra el programa sin guardar (con trabajo hecho), vuélvelo a abrir | No sale un diálogo: sale una franja arriba del lienzo con «Restaurar», «Descartar» y «×». Restaurar abre el diseño; «×» la quita y la copia se conserva |
| USA.8 | En un sketch, mira arriba a la izquierda del lienzo | Hay una paleta «Mostrar» con Medidas, Medidas de todo, Restricciones de todo y Rejilla; las casillas se reflejan con el menú Ver y al revés |
| USA.9 | Mira arriba de la cinta | Guardar, Deshacer, Rehacer y el nombre del diseño (con « •» si hay cambios sin guardar); Deshacer y Rehacer se apagan cuando no hay nada |
| USA.10 | Mira el Navegador | La raíz es el nombre del diseño, con Origen, Rejilla, Cuerpos y Sketches dentro; renombrar el diseño cambia la raíz |
| USA.11 | Con varias operaciones: pulsa ⏮, ◀, ▶|, ⏭ de la línea de tiempo y luego ▶ (reproducir) | El marcador salta al principio, un paso atrás, un paso adelante y al final; reproducir avanza un paso cada ~0,7 s y se detiene al final o al pulsar ⏸ |
| USA.12 | Ver › **Comandos flotantes sobre el lienzo** activado; abre Extruir | El panel de la herramienta flota arriba a la derecha del lienzo; al aceptar o cancelar vuelve a quedar guardado como siempre |
| USA.13 | **Clic derecho** (sin arrastrar) sobre la vista | Sale el anillo del menú radial con 8 herramientas; elige una con un clic, cierra con el centro (×) o con Esc. Con clic derecho **arrastrando** sigue desplazando la vista |
| USA.14 | Haz el mismo clic derecho dentro de un sketch | El anillo trae las herramientas de dibujo (Línea, Rectángulo, Círculo, Arco, Recortar, Desfase, Cota, Terminar sketch) |
| USA.15 | Prueba **S**, **V**, **I** y con Mayús: **R**, **W**, **Y**, **F**, **M**, **A**, **N**, **X**, **G**, **U**, **J**, **S**; **Ctrl+Mayús+P** | Cada tecla abre su herramienta (Crear sketch, Vaciado, Medir, Revolución, Barrido, Loft, Chaflán, Espejo, Patrón, Plano, Eje, Mover cuerpo, Combinar, Unión, Sección, Parámetros) |
| USA.16 | Abre Extruir y, con la vista enfocada, escribe `25` y Enter | Aparece un cuadro «Distancia» junto al cursor; al dar Enter la distancia del panel pasa a 25 |
| USA.17 | Lo mismo con Revolución (ángulo), Caja (ancho) y Cilindro (diámetro) | Cada una pide su valor principal |
| USA.18 | Pide un cálculo largo (por ejemplo una rosca de mucha longitud) | El recuadro «Calculando…» trae un botón **Cancelar**; al pulsarlo se cierra la herramienta o se deshace el último cambio y el cálculo se abandona |
| USA.19 | Abre Herramientas › Par de engranajes | Las preguntas salen en dos secciones plegables («Medidas del engranaje» y «Ajustes de impresión»); pulsar el encabezado las pliega y las despliega |
| USA.20 | Sólido › Mover cuerpo: arrastra una flecha, y otra vez con **Ctrl** pulsado | Sin Ctrl el valor sale con dos decimales; con Ctrl se pega a una unidad entera (1 mm, 1 cm o 1 in según la unidad) y el estado lo dice |
| USA.21 | En un sketch, dibuja un texto (herramienta Texto), pulsa Esc, elige una de sus letras con un clic y usa **Sketch › Editar texto…** (o el botón «Editar texto» de la cinta) | Se abre el cuadro del texto con lo que escribiste, la fuente y la altura; al aceptar, las letras se sustituyen por las nuevas en el mismo sitio |
| USA.22 | Guarda el diseño, ábrelo, elige las letras y «Editar texto…» | Sigue abriendo con el texto original (viaja en el archivo). Sin letras elegidas, la barra dice «Elige primero las letras…» |
| USA.23 | Dibuja una elipse y una línea que la cruce; Recortar y clic en un tramo de la elipse | La elipse se convierte en un arco de elipse sin ese tramo; los extremos nuevos quedan sobre la línea (arrastra la línea y siguen pegados) |
| USA.24 | Recorta también un arco de elipse con dos líneas que lo crucen | Si el clic cae entre los dos cortes, el tramo se quita y quedan dos arcos; sin ningún corte, el arco se borra entero |
| USA.25 | Con un cuerpo con una cara cónica (por ejemplo, una revolución de un triángulo) y un sketch delante de ella: Extruir › «Hasta una cara» y elige la cara cónica | La extrusión llega a la pared del cono y se queda en ella (ya no sale el mensaje «cono o superficie libre») |
| USA.26 | Lo mismo con la pared de un loft suave entre dos círculos | La extrusión llega a la pared libre y se queda en ella |
| USA.27 | Cambia el tema a claro y abre una herramienta (por ejemplo Caja) | La vista previa translúcida se ve en un azul más profundo que en el tema oscuro; al cambiar de tema con la herramienta abierta, cambia de color |
| USA.28 | Provoca un error del kernel (por ejemplo, un redondeo con un radio enorme) | El mensaje del historial dice qué se intentaba, «Causa probable: …» en español y, al final, el detalle técnico |
| USA.29 | Con la ventana a 1366 × 768 (con una herramienta abierta, que ocupa el lado derecho), mira la cinta de Sólido | Se ven **todos los grupos** (Crear, Modificar, Organizar, Construir, Generar e Inspeccionar) solo con iconos, sin el botón «Más »» |
| UI.40 | Provoca un fallo del kernel (p. ej. Unir dos cuerpos que solo se tocan por una arista) y lee el historial o la barra | El mensaje empieza por «No se pudo …», dice «Causa probable: …» y «Qué probar: …» en español, y el texto técnico en inglés va al final tras «Detalle técnico:» |
| UI.41 | Archivo › Configuración…, marca «Vista previa opaca de los generadores y herramientas», cierra y abre una herramienta (Caja o un generador) | La vista previa se ve sólida, sin transparencia; desmarcada, vuelve a ser translúcida |
| UI.42 | Con la casilla marcada, cierra la aplicación, ábrela y mira Configuración | La casilla sigue marcada (se recuerda) |
| USA.30 | Pon varios pasos en el historial y pulsa **▶** de la línea de tiempo; deja que llegue al final (o pulsa ⏸); luego **Ctrl+Z** | El marcador vuelve **de una vez** a donde estaba al empezar (un solo paso de Deshacer para toda la reproducción) |
| USA.31 | Reduce la ventana a unos 560 px de alto | La barra de acceso rápido (guardar, deshacer, rehacer, nombre del diseño) **sigue a la vista**; por debajo de 520 px se esconde |
| USA.32 | Archivo › Imprimir: mira la sección «Mi impresora» | Los tres cuadros de la cama (X, Y, Z) tienen sitio para «256.00 mm» y sus flechas, sin apretarse |
| FLU.32 | Herramientas › Bote con tapa (rosca) y Aceptar; justo después mira el Navegador | La ventana no se congela al aceptar; los cuerpos salen primero como «Cuerpo1», «Cuerpo2» y, en cuanto termina el cálculo, pasan a «Bote» y «Tapa» dentro del componente «Bote con tapa». Deshacer enseguida (antes de que termine) no deja nombres sueltos |
| FLU.33 | Clic derecho en la vista, a unos píxeles del borde (arriba a la izquierda, abajo a la derecha, junto a un panel) | El centro del menú radial queda justo bajo el cursor, sin correrse; solo se corre si no cabe en la pantalla |
| FLU.31 | Diseño con piezas grandes: Archivo › Exportar › STL y, con la insignia «ocupado» visible, pulsa su botón Cancelar | La exportación se para, sale «Cancelado: el diseño no cambió», no queda archivo a medias y el diseño sigue igual |

### 1.10 Novedades de la v0.2.1 (`ARI`, `TL`, `AJU`, `REN`, `ACI`)

Elegir aristas, timeline, colocar con flechas, menús, bote con tapa, rendimiento y guardar sin perder nada.

| ID | Pasos | Qué debe pasar |
|---|---|---|
| ARI.1 | Redondeo o Chaflán: acerca el cursor a una línea del cuerpo (sin llegar a tocarla) | La arista más cercana se marca en naranja y en negrita, y un clic la elige aunque haya una cara detrás; otro clic la quita |
| ARI.2 | Elige una cara | Se eligen todas sus aristas (como antes) |
| ARI.3 | Elige una segunda cara vecina | Quedan solo las aristas que comparten (la unión entre las dos); quitar una de las caras (clic otra vez) vuelve a las de la otra |
| ARI.4 | Elige dos caras, luego una arista suelta con clic, y quita una cara | La arista suelta se conserva; «Quitar selección» limpia todo |
| ARI.5 | Dibuja un sketch en el plano XY, extrúyelo y abre Redondeo o Chaflán | El sketch ya usado **no** aparece (no tapa las aristas de la base); con el ojo del navegador puedes mostrarlo si lo quieres. Con Extruir sí se ven todos, para elegir perfiles |
| ARI.6 | Chaflán en varias aristas que se juntan en una esquina, con una medida grande (por ejemplo, las 3 aristas de una esquina de una caja de 10 mm con 6 mm) | Si el núcleo no puede resolver la esquina, sale «No se pudo hacer el chaflán…» en la barra de estado; el programa **no se cierra** |
| ARI.7 | Haz un redondeo en una arista de una caja, acéptalo y vuelve a abrirlo con doble clic en el historial | Sus aristas se ven marcadas en azul desde que se abre, sin cambiar nada |
| TL.1 | Con muchas operaciones (unas 20 o más), mira la timeline | Aparece una barra de desplazamiento abajo; la rueda del ratón también la mueve; con la última ficha a la vista se ve el marcador naranja |
| TL.2 | Añade una operación con la timeline desplazada a la izquierda | La timeline se mueve sola para dejar a la vista el marcador |
| TL.3 | Clic en una ficha, Mayús+clic en otra | Se eligen todas las de en medio (resaltadas); Ctrl+clic en la ficha de al lado suma o quita una del extremo; Ctrl+A elige todas; Esc las suelta |
| TL.4 | Con varias elegidas, pulsa Supr | Se borran juntas (si algo que se queda depende de ellas, pregunta antes) y un solo Deshacer las devuelve todas en su sitio |
| TL.5 | Arrastra una de las elegidas a otro hueco; o Alt+← / Alt+→ | Se mueve el bloque entero, en su orden; con un solo Deshacer vuelve. Si quedaría antes de lo que necesita, avisa en la barra de estado y no mueve |
| TL.6 | Clic derecho sobre una de varias elegidas | Menú con «Suprimir/Reactivar las N», «Mover el marcador tras la última» y «Borrar las N» |
| TL.7 | Arrastra una ficha hasta el borde derecho o izquierdo de lo visible | La timeline se desplaza sola mientras sigues cerca del borde |
| TL.8 | Mira los iconos de las fichas | Cada ficha lleva el mismo dibujo que su herramienta (Extruir, Redondeo, Caja…), con los colores del tema, y su número de orden arriba a la izquierda |
| TL.9 | Mira los botones de inicio, atrás, reproducir, adelante y final sobre la timeline; pulsa reproducir | Llevan iconos del mismo estilo que las herramientas; al reproducir el icono pasa a pausa y vuelve a reproducir al parar |
| AJU.1 | Abre Caja (o Engranaje) con algo ya en el origen y arrastra la flecha roja o la verde que sale en la vista | La sombra se mueve y los cuadros «Posición X/Y» cambian; al aceptar la caja queda aparte, sin fusionarse con la del origen. Con Ctrl se pega a la rejilla |
| AJU.2 | En Caja, cambia «Plano o cara» a otro plano | Las flechas desaparecen (solo salen sobre el plano XY) |
| AJU.3 | Mira la pestaña SÓLIDO | Las herramientas parecidas están en botones con desplegable (Extruir…, Caja/Cilindro, Redondeo/Chaflán…); el botón recuerda la última usada y todo sigue funcionando |
| AJU.4 | Genera un Bote con tapa de bayoneta, deja la tapa sobre el bote y gírala sin levantarla | No gira: hay que levantarla un poco; al girar hasta el final topa y cae en su hueco; seguir girando no la abre; para abrir se levanta y se gira de vuelta |
| AJU.5 | Abre Engranaje y arrastra la flecha roja o la verde | Aparece una sombra azul con la forma del engranaje que sigue al cursor; al soltar vuelve a dibujarse el engranaje en su sitio, con la posición X/Y de los cuadros |
| AJU.6 | Mira el menú «Sólido» de la barra superior | Tiene cinco submenús (Crear, Modificar, Organizar, Construir, Inspeccionar) y todas las herramientas siguen funcionando, también con su atajo (así se ve: [captura](capturas/menu-solido.png)) |
| AJU.7 | Bote con tapa de bayoneta: junta la tapa y gírala hasta el tope, suéltala, e intenta abrir solo girando | Los pines descansan en la grada junto al tope; girando sin levantar no se abre, hay que levantar la tapa (la «Altura de la grada») y girar de vuelta |
| REN.1 | Herramientas › Bote con tapa, con «Restablecer valores» | La vista previa sale en torno a un segundo, sin avisos; con Sección se ve hueco y con un hombro inclinado bajo el cuello |
| REN.2 | En el bote, entra en cada cuadro (diámetro, pared, base, rosca, pines, grada…), con los tres cierres | Aparece la flecha turquesa sobre esa medida |
| REN.3 | En Caja con tapa con patas, bisagra o clips, entra en sus medidas | La flecha cae sobre la pata, la bisagra o el clip |
| REN.4 | Doble clic en una operación generada (por ejemplo «Bote: cuerpo»), mira sus cuadros y acepta sin tocar nada | Los cuadros muestran la expresión (`diametro`, `alto - rosca_alto`) y siguen ligados: al cambiar el parámetro, la pieza cambia |
| REN.5 | Edita «Bote: hueco» y cambia el diámetro | Conserva el redondeo del fondo y el chaflán de arriba, que ahora salen en el panel |
| REN.6 | Abre Redondeo y, sin cerrarlo, pulsa Chaflán | Las aristas se siguen marcando en naranja al acercar el cursor |
| REN.7 | Un cilindro grande y, dentro de él, otro más pequeño con «Cortar» que no llegue a ninguna cara | Se corta (hueco cerrado) sin el aviso «No corta ningún cuerpo» |
| REN.8 | En el bote de bayoneta pon «Alto del cuello» 6 | Un mensaje dice que el cuello es corto y qué cambiar |
| REN.9 | Bote de bayoneta con pines de 4 mm (y con otros): mira la tapa por fuera y por dentro junto a las entradas | La pared no tiene agujeros ni cavidades más hondas que el carril; la grada y el tope siguen igual |
| REN.10 | Cilindro con «Diámetro interior» 12 y diámetro 20 | Sale un tubo, con la flecha en el diámetro interior; con 25 dice que debe ser menor que el diámetro |
| ACI.1 | Abre el mismo `.nuf` en dos ventanas; cambia y guarda en una; cambia y guarda en la otra | La segunda avisa de que cambió en el disco y ofrece guardar con otro nombre, sobrescribir o cancelar |
| ACI.2 | Herramientas › Caja con tapa, Aceptar y Ctrl+S enseguida; cierra y vuelve a abrir | Los cuerpos conservan sus nombres (Caja y Tapa) y su componente |
| ACI.3 | Exporta un STL encima de otro y cancélalo con la insignia de «ocupado» | El STL de antes sigue intacto y no queda ningún archivo `.exportando` |
| ACI.4 | Guarda un diseño en una carpeta sin permiso de escritura | Error claro; el archivo de antes sigue entero y no queda ningún `.guardando` |
| ACI.5 | Menú Sketch de la barra superior, y Alt + letra en los menús | Cuatro submenús (Dibujar, Modificar, Acotar y restringir, Insertar); ninguna letra repetida dentro de un menú |
| ACI.6 | Abre Engranaje y agarra una de sus flechas | La sombra es el engranaje (no una caja) y no se queda pensando |

## 2. Sketch

### 2.1 Dibujo y edición

Código: **SKD**.

Las pruebas **1–19** ya están escritas con detalle en `docs/hoja-de-ruta.md` (secciones «Pruebas manuales pendientes (2a y 2b)» y «(2c y 2d)»). Resumen de lo que cubren:

- Dibujo: línea, rectángulo, círculo, arco, polígono (con el cuadro de lados), elipse, ranura, spline, cónica, texto, imagen de referencia, importar DXF.
- Edición: recortar, extender, partir, empalme, chaflán, desfase, simetría, mover/copiar/girar/escalar, patrones.
- Restricciones y cotas (doble clic en una cota para cambiarla), medidas visibles, proyectar aristas.

Pruebas añadidas desde entonces:

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKD.1 | En un sketch, dibujar varias líneas y pasar el cursor por una | Solo se ven las medidas y restricciones de lo que tiene el cursor o está seleccionado (Ver › «Mostrar todas…» las muestra todas) |
| SKD.2 | Polígono: `8` Tab `30` Enter | Octógono de 30 mm; el cuadro de valores se puede escribir sin que se cierre |
| SKD.3 | Dibujar un sketch con muchas figuras (50 o más) y arrastrar un punto | Debe seguir fluido (anota si se traba) |
| SKD.4 | Entra a un sketch con el fondo **gris** y activa **Línea** | La cruz del cursor es blanca con borde oscuro y se ve en cualquier fondo |
| SKD.5 | **Anota** lo que siga mal (captura) | Son los pendientes |

**Fíjate en:** ¿el cursor y los valores escritos junto al dibujo son cómodos? ¿Se entiende cuándo una figura está «totalmente restringida»? ¿Hay textos que se tapan?

### 2.2 Figuras abiertas (editar la figura recién dibujada)

Código: **SKF**. Estado: en prueba.

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKF.1 | **Círculo**: clic en el centro y clic en el borde | El círculo queda dibujado y el recuadro sigue enseñando **Diámetro** con su valor |
| SKF.2 | Escribe otro diámetro y Enter | El mismo círculo cambia de tamaño (no aparece otro) y queda cotado |
| SKF.3 | **Rectángulo** (esquinas y por centro): dos clics; escribe solo el **alto** y Enter | Cambia el alto, el ancho se conserva |
| SKF.4 | **Polígono** (los tres modos): dos clics; escribe **8** en Lados y Enter; luego otro tamaño | Pasa a 8 lados y luego cambia de tamaño, sin figuras repetidas |
| SKF.5 | Con una figura abierta, haz **clic** en otro sitio | La figura se queda y empieza otra |
| SKF.6 | Con una figura abierta pulsa **Esc**; luego otra vez **Esc** | El primero cierra la edición (la figura se queda); el segundo sale de la herramienta |
| SKF.7 | Crea una figura, cámbiala y pulsa **Deshacer** | Vuelve al paso anterior; si sigues escribiendo no pasa nada raro |
| SKF.8 | **Círculo por 2 y 3 puntos**, **rectángulo por 3 puntos** y **ranura**: termina la figura y escribe un valor (diámetro, longitud/alto, ancho) | Cambia la misma figura; con Deshacer vuelve a antes de crearla (un solo paso) |
| SKF.9 | **Elipse** (no el arco): dibuja una y, sin hacer clic, escribe los semiejes mayor y menor | Cambia la misma elipse (también si solo escribes uno); con Deshacer vuelve a antes de crearla |
| SKF.10 | **Línea y un círculo o arco lejano:** dibuja un círculo, déjate sobre él un instante (sale un anillo en su centro) y empieza una línea lejos | Al apuntar hacia el centro sale ⊥ y la línea se endereza a esa recta; al apuntar a una tangente sale T. Al hacer clic se crea la restricción (pasa por el centro / tangente) |
| SKF.11 | **Punto medio despierto:** déjate sobre una línea un instante y dibuja otra línea hacia la altura de su punto medio | Se pega a la horizontal o vertical del punto medio con la guía naranja (solo alinea: no crea restricción) |
| SKF.12 | **Cotas juntas:** pon tres cotas lineales en segmentos paralelos muy juntos | Ningún texto cae sobre la línea de cota de otra; si hace falta, el texto se corre a lo largo de su línea |
| SKF.13 | **Anota** qué te falta o molesta | Son los pendientes |

### 2.3 Inferencias y guías

Código: **SKI**. Estado: en prueba. Aquí están las guías naranjas, los puntos «despertados», perpendicular, paralela y tangente.

#### 2.3.1 Alineación horizontal/vertical y guías naranjas

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKI.1 | Abre un sketch, elige **Línea** y mueve el cursor hacia la derecha, a la altura del origen (sin hacer clic) | El cursor se **pega** a la altura del origen y aparece una **línea discontinua naranja** del origen al cursor; con el cursor a más de ~6 px de esa altura la guía desaparece |
| SKI.2 | Haz lo mismo hacia arriba, sobre la vertical del origen | Igual, con la guía vertical |
| SKI.3 | Haz clic estando pegado a la horizontal del origen | La línea empieza ahí; en el sketch hay una restricción **horizontal entre ese punto y el origen** (selecciona el punto: se ve el icono H) |
| SKI.4 | Dibuja una línea; con **Línea** o **Rectángulo** pasa el cursor sobre su extremo (se marca amarillo) y aléjate hacia la derecha a su misma altura | Aparece la guía naranja desde ese extremo (el punto quedó «despierto»); un clic crea la restricción con él |
| SKI.5 | Despierta dos puntos distintos y lleva el cursor a la altura de uno y la vertical del otro | El cursor se pega al **cruce** y salen **dos guías** |
| SKI.6 | Mantén **Mayús** mientras mueves el cursor | No hay alineaciones ni guías (como en Onshape); al soltarla vuelven |
| SKI.7 | Mantén **Ctrl** | Dibujo libre, sin guías (como antes) |
| SKI.8 | Cerca de un punto existente (a menos de 8 px) | Gana el punto: el cursor se pega a él, sin guía |
| SKI.9 | Línea cuyo inicio ya está a la altura del origen y que acabas **horizontal** | Una sola restricción horizontal en la línea; el sketch no marca restricciones redundantes ni en conflicto |
| SKI.10 | Deshacer (Ctrl+Z) tras un clic con guía; guardar y reabrir | Desaparece la línea y su restricción; el archivo guarda las restricciones como cualquier otra |
| SKI.11 | **Anota** qué te falta o molesta (sobre todo: si la guía aparece demasiado, si «tiembla» al pegarse y se suelta, si querías ver un anillo en el punto despierto) | Una nota por caso: son los pendientes de la entrega |
| SKI.12 | Dibuja una línea inclinada y un punto aparte; con **Línea**, lleva el cursor **hacia la línea** hasta quedar a la altura del punto | Sale la guía naranja discontinua y el cursor se pega a la línea en esa altura; al clic, queda sobre la línea y alineado |
| SKI.13 | Igual con un **eje** (X o Y) y con un círculo | También sale la guía y se pega |
| SKI.14 | Pasa el cursor por el **punto medio** de una línea | Punto amarillo y **cuadrado naranja discontinuo** a su alrededor, bien visible |
| SKI.15 | Lleva el cursor despacio hasta la guía naranja horizontal de un punto y sepárate poco a poco | La guía se queda pegada hasta unos 10 px y luego se suelta, sin parpadear en el borde |

#### 2.3.2 Puntos «despertados»

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKI.16 | Con **Línea**, pasa el cursor **rápido** por un punto y sigue; luego quédate **medio segundo** sobre otro | El primero no despierta; el segundo muestra un **anillo amarillo** y desde lejos se alinea con él |
| SKI.17 | Aleja el cursor del todo y vuelve a la herramienta | El anillo solo se ve con una herramienta de dibujo activa |
| SKI.18 | **Anota** qué te falta o molesta | Son los pendientes |

#### 2.3.3 Perpendicular y paralela

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKI.19 | Con **Línea**, dibuja un primer tramo inclinado (por ejemplo a 30°) y, desde su final, lleva el cursor casi a **90°** de él (a menos de 3°) | El segundo tramo se endereza a 90°, el primer tramo se resalta en **naranja discontinuo** y aparece el símbolo **⊥** en medio del tramo; al clic, la restricción **perpendicular** (icono ⊥ en el sketch) |
| SKI.20 | Igual, pero llevando el cursor casi en **la misma dirección** que el primer tramo | Se endereza, se resalta el primero y sale **∥**; al clic, restricción **paralela** |
| SKI.21 | Con un ángulo claramente distinto (45°, 60°…) | Sin símbolo ni guía, el tramo sigue al cursor |
| SKI.22 | Empieza una línea nueva desde el **extremo de otra** línea que ya existe y haz lo de SKI.19 | También infiere con esa línea |
| SKI.23 | Cerca de la horizontal o la vertical, o cerca de un punto existente, o con **Mayús/Ctrl** pulsada | Mandan la horizontal/vertical y los puntos antes que ⊥/∥; Mayús y Ctrl las suprimen |
| SKI.24 | Dibuja una línea inclinada. Con «Rectángulo 3 puntos» empieza en su extremo y lleva el primer lado casi perpendicular (o paralelo) | Se endereza, la línea se resalta en naranja y sale ⊥ (∥); termina el rectángulo y el sketch queda sin conflictos |

#### 2.3.4 Tangente

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKI.25 | Dibuja un arco; con **Línea**, empieza en uno de sus extremos y lleva el cursor casi en la dirección en que seguiría el arco (a menos de 3°) | El tramo se endereza a la tangente y sale una **T**; al clic, restricción **tangente** (icono T) |
| SKI.26 | Lo mismo yendo hacia atrás (hacia el arco) o con un ángulo claro | Sin T; el tramo sigue al cursor |
| SKI.27 | Dibuja una línea; con «Arco» empieza en su extremo, marca el final y pasa el tercer punto cerca de la curva que seguiría la línea | La curva se endereza, sale «T» y el arco queda tangente a la línea (sin conflicto al arrastrar) |
| SKI.28 | Con **Línea**, deja el cursor medio segundo sobre una línea inclinada que esté lejos (sale un anillo amarillo en su punto medio); luego dibuja un tramo nuevo desde otro sitio, casi paralelo o perpendicular a ella (a menos de 3°) | El tramo se endereza, la línea lejana se resalta en naranja y sale ∥ o ⊥; al clic, la restricción queda con esa línea (sin conflictos al arrastrar) |
| SKI.29 | Lo mismo con **Rectángulo de 3 puntos** (su primer lado) y sin haber dejado el cursor sobre ninguna línea | Con la línea despierta se endereza; sin ella no hay inferencia |

### 2.4 Cotas

Código: **SKC**. Estado: en prueba.

#### 2.4.1 Cota de un clic sobre el lienzo (estilo Onshape)

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKC.1 | En un sketch, dibuja un **círculo con dos clics** (centro y un punto del borde), sin escribir nada | Queda dibujado sin cota |
| SKC.2 | Pulsa **D** (o el botón Cota) sin nada seleccionado | La barra de estado dice «Cota: clic en un círculo, arco o línea…»; al pasar el cursor se resalta lo que se acotaría |
| SKC.3 | Haz clic en el círculo | Sale un **campo pequeño junto al cursor** («Ø 20.000 mm») con el valor actual seleccionado. Escribe 30 y Enter: el diámetro pasa a 30 y se ve la cota «Ø30» |
| SKC.4 | Escribe una expresión con un parámetro (por ejemplo `grosor * 2`) | Se acepta igual que antes (si el parámetro existe) |
| SKC.5 | Con el modo Cota activo, haz clic en la cota «Ø30» | Se reabre el campo con su valor; cámbialo y Enter |
| SKC.6 | Abre el campo y pulsa Esc, o haz clic fuera | No cambia nada (el clic fuera solo cierra el campo) |
| SKC.7 | Dibuja **tres círculos con el mismo centro** y radios parecidos y acótalos con un clic cada uno | Las cotas salen en **ángulos distintos** (cada una 30° más que la anterior) y los textos no se pisan |
| SKC.8 | Haz clic en una **línea**, y luego (con la primera elegida) en otra línea | La primera abre el campo de su longitud (Esc para no acotarla); con dos líneas elegidas sale el ángulo o la distancia entre ellas |
| SKC.9 | Haz clic en **dos puntos** (o un punto y una línea) | Sale el campo de la distancia entre ellos |
| SKC.10 | Pulsa Esc con algo elegido, y otra vez Esc | La primera quita lo elegido; la segunda sale del modo Cota |
| SKC.11 | Selecciona una línea normalmente y pulsa D | Funciona como antes (acota lo seleccionado), ahora con el campo sobre el lienzo |
| SKC.12 | Deshacer (Ctrl+Z) tras acotar | Quita la cota |
| SKC.13 | Abre el campo de una cota y, sin cerrarlo, haz zoom o gira la vista | Anota qué pasa: el campo se queda donde estaba (sabido: no sigue a la vista); que no se cierre el programa ni se pierda el valor |
| SKC.14 | **Lo de antes sigue igual:** con la herramienta Círculo, marca el centro y **escribe** el diámetro antes del segundo clic (y lo mismo con Línea: longitud y ángulo) | Se crea la figura con su cota, como siempre |
| SKC.15 | Guarda, cierra, abre el diseño y edita el sketch | Las cotas siguen ahí con su valor; un clic en una (modo Cota) o doble clic (sin herramienta) la reabre con el campo |
| SKC.16 | **Anota dónde se pisan las cotas** (esto es para la siguiente entrega, no es un fallo de esta): un rectángulo pequeño con sus cuatro cotas, dos líneas paralelas a 1–2 mm acotadas, una cota junto a un icono de restricción (H, V…), y acercando y alejando la vista | Una captura de cada caso en que dos textos o un texto y un icono se tapen; servirán de casos de prueba para «cotas sin solaparse» |

**Antes de fusionar esta rama:** pasar SKC.1–SKC.16 en Windows (y, cuando se pueda, en Fedora). Lo que falle se anota con la plantilla del final; después viene la auditoría de código del sketch (ver la hoja de ruta, «Sketch al estilo Onshape»).

#### 2.4.2 Cotas que no se pisan

Usa los casos que anotaste en **SKC.16**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKC.17 | Dibuja un **rectángulo pequeño** (unos 6 × 4 mm) y acota sus cuatro lados | Los cuatro números se leen sin taparse (los que chocarían se alejan un renglón de la geometría) |
| SKC.18 | Dibuja **dos líneas paralelas a 1–2 mm** y acota cada una | Los dos números no se pisan |
| SKC.19 | Una línea con restricción **horizontal** (icono H) y su cota | El icono y el número no se pisan |
| SKC.20 | **Diez círculos con el mismo centro** y acótalos | Cada diámetro en un ángulo distinto, sin tapar a otro |
| SKC.21 | Con cualquiera de los casos anteriores, **acerca y aleja** la vista con la rueda | Siempre se ven sin pisarse (las distancias son en píxeles); las cotas no «bailan» al mover el cursor |
| SKC.22 | Acota un **ángulo** entre dos líneas cerca de otra cota | El arco del ángulo se aleja si su texto chocaría |
| SKC.23 | Un sketch grande (por ejemplo 15–20 cotas) | Se sigue moviendo con fluidez |
| SKC.24 | **Anota** dónde aún se pisa algo (un texto con una línea del dibujo, con un punto o con la línea de otra cota) | Una captura por caso: son los pendientes (esas colisiones aún no se evitan) |
| SKC.25 | Acota **5–6 círculos** juntos (distintos centros y concéntricos) | Los textos y las líneas de cota no se pisan entre sí |
| SKC.26 | Acota ángulos de 90° y otros (dibujando las líneas en ambos sentidos: llegando al vértice y saliendo de él) | El arco y el número están en la **esquina** de las dos líneas, dentro del ángulo que se mide |
| SKC.27 | Con una cota o un icono cuyo sitio natural cae sobre otra línea del dibujo | El texto se aparta de esa línea si hay hueco |

| SKC.30 | Dibuja muchas líneas paralelas y muy juntas (unas 20 a 0,3 mm) y acótalas todas | Las cotas que no caben en ningún renglón sacan su texto a un hueco libre con una **línea de llamada** hasta su cota; ningún número queda encima de otro |

#### 2.4.3 Cotas estables y cota seleccionada

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKC.28 | Dibuja dos líneas paralelas muy juntas y acótalas; arrastra un extremo | Las cotas no saltan de sitio mientras arrastras |
| SKC.29 | Selecciona la cota que quedó apartada | Pasa a su sitio natural y la otra se aparta; ninguna se pisa |

### 2.5 Restricciones e iconos

Código: **SKR**. Estado: en prueba.

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKR.1 | Aplica una restricción con la selección (por ejemplo **Horizontal** sobre una línea) y luego otra distinta sobre otra línea, sin activar «Mostrar todas las restricciones» | El icono de cada restricción que aplicaste **se queda a la vista** aunque no pases el cursor ni la selecciones, para saber en cuáles ya pusiste restricción y en cuáles no; si la deshaces (Ctrl+Z) o la borras, su icono desaparece |
| SKR.2 | Pon restricciones horizontal, vertical, paralela, perpendicular, tangente, igual, concéntrica, punto medio, simetría y fija; muestra las restricciones | Cada una lleva su icono dibujado (no letras) y se distingue a simple vista |
| SKR.3 | Pasa el cursor y selecciona un icono | Cambia de color y se puede seleccionar con clic como antes |
| SKR.4 | Dibuja una línea casi perpendicular/paralela a otra, y un arco casi tangente | La insignia ⊥ / ∥ / T naranja se ve nítida junto al cursor |
| SKR.5 | Acerca y aleja la vista | Los iconos mantienen su tamaño en pantalla |

### 2.6 Rendimiento del sketch

Código: **SKP**. Estado: en prueba.

Rama `feature/auditoria-sketch`. Hace falta un sketch grande: dibuja una **rejilla de unas 20 × 20 casillas** (por ejemplo, un rectángulo con patrón rectangular, o importa un DXF grande).

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKP.1 | Con el sketch grande y **sin herramienta**, pasa el cursor por encima | El resaltado sigue al cursor sin tirones |
| SKP.2 | Termina el sketch y extruye el perfil | Los perfiles salen sin esperas largas |
| SKP.3 | Acerca y aleja la vista con muchas cotas en pantalla | Las cotas se recolocan con fluidez |

### 2.6 bis Figuras que se tocan o se cruzan con elipses (tangencias)

Código: **TAN**. Estado: **sin probar** (rama `feature/perfiles-tangencias`, sin fusionar hasta que se pruebe). Pruebas automáticas: `nuf_tests "[tangencias]"`.

| ID | Haz esto | Debe pasar |
|---|---|---|
| TAN.1 | Círculo de radio 10 en (0, 0) y elipse de centro (2,9948, 0), semiejes 9 y 7,00517, girada 90° (el caso del usuario: toca el círculo en (10, 0) y lo cruza en (5,2; ±8,54)); termina y extruye | Salen **4 regiones** (la parte común, lo del círculo fuera de la elipse y dos puntas finas fuera del círculo que se tocan en (10, 0)); cada una se extruye a su altura |
| TAN.2 | Elipse que cruza una recta (o un círculo) en cualquier punto; extruye cada región | Todas las regiones forman cara y sólido (antes ninguna región con un tramo de elipse o spline cortado lo hacía) |
| TAN.3 | Círculo de radio 10 y otro de radio 5 en (5, 0) (tocándolo por dentro en un punto); extruye la «luna» y el círculo pequeño a alturas distintas. Repite con el círculo pequeño en (−5, 0) y en (3,54; 3,54) (el contacto mirando a otro lado) | Dos regiones que no se solapan; el círculo pequeño siempre da sólido; la luna da sólido o el aviso «Las figuras se tocan casi en un punto: sepáralas o solápalas un poco» (con (−5, 0) sale el aviso), nunca un sólido roto ni otro error |
| TAN.4 | Lo mismo con el círculo pequeño en (4,9999, 0) (separado 1e-4), y girado | El círculo grande con un agujero y el pequeño, los dos extruibles |
| TAN.5 | Dibuja un círculo, cópialo y pégalo en el mismo sitio (o dibuja 20 elipses de semieje mayor 10 y menor 10; 9,999; 9,998…) | Un círculo duplicado da 1 región; las elipses responden enseguida (menos de 1 s) |
| TAN.6 | Dos círculos de radio 10 en (0, 0) y (0, 19,99) (una lente muy fina) | Salen 3 regiones (la lente incluida), en cualquier giro |
| TAN.7 | Círculo de radio 5 en (0, 0) y una sola recta horizontal mucho más larga (de −200 a 200) a y = 4 (o a 0 para el diámetro); termina | Salen 2 regiones (el círculo partido por la recta), no 1, aunque la recta sea 40 veces más larga que el círculo |
| TAN.8 | Rectángulo de (−8, −8) a (8, 4,9) y círculo de radio 5 en (0, 0), que asoma 0,1 por el lado de arriba; repite con 0,01 y con 1 | Salen 3 regiones (el casquete que asoma, el círculo dentro del rectángulo y el rectángulo con la muesca), nunca 0 |

### 2.7 Pendientes del sketch (categoría S de la hoja de ruta)

Código: **SKS**. Estado: **sin probar** (rama `feature/pendientes-s-sketch`, sin fusionar hasta que se pruebe). Cada prueba tiene su prueba automática, pero ninguna se ha hecho con el ratón.

| ID | Haz esto | Debe pasar |
|---|---|---|
| SKS.1 | Con un sketch abierto, usa **Punto** (familia Punto, en CREAR) y haz clic en tres sitios libres | Aparece un punto en cada clic y la herramienta sigue activa; Esc sale. Los puntos se ven como en el resto del sketch |
| SKS.2 | Con **Punto**, haz clic sobre una línea, y luego sobre un extremo que ya existe | En la línea queda un punto unido a ella (arrástrala o muévela: el punto la sigue); sobre el extremo no se pone otro encima |
| SKS.3 | Pon un punto, termina el sketch y abre **Agujero**; elige ese sketch | El agujero queda donde pusiste el punto (los puntos valen como los centros de círculos) |
| SKS.4 | Dibuja una **elipse** y una **línea** que la cruce; con **Recortar**, haz clic en el trozo de línea de fuera de la elipse | La línea se acorta justo hasta el borde de la elipse y queda unida a ella |
| SKS.5 | Con una línea corta apuntando a una elipse, usa **Extender** haciendo clic junto a su extremo | La línea se alarga hasta tocar la elipse |
| SKS.6 | Dibuja un **arco de elipse** y una línea que cruce la elipse más allá de su final; con **Extender**, haz clic junto a ese final | El arco crece hasta la línea (por el extremo que tocaste) |
| SKS.7 | Dibuja una **spline** y una línea vertical más allá de su final; con **Extender**, haz clic junto a ese final | La spline se prolonga con su misma curvatura hasta la línea y queda unida a ella. Repite por el otro extremo |
| SKS.8 | Cruza una spline con dos líneas verticales; con **Recortar**, haz clic en el tramo del medio | Quedan dos splines, cada una acabada en su línea. Con una sola línea, queda el tramo del otro lado |
| SKS.9 | Una spline por puntos (con sus puntos de paso) recortada: mira los puntos de paso | Los puntos de paso del tramo que se quitó dejan de sujetar la curva; los del tramo que queda siguen sobre ella |
| SKS.10 | Pon un **texto**, une un punto suelto a una letra (coincidente) y edita el texto (**Sketch › Editar texto…**) solo cambiando la altura | El punto sigue unido a la letra equivalente. Si cambias el texto o la fuente, el estado avisa de cuántas restricciones o cotas se perdieron |
| SKS.11 | En **Cota**, haz clic en una línea (se abre el campo de valor) y luego, **sin cerrar el campo**, haz clic en otra línea | El campo se cierra y a la vez se elige la segunda línea: se abre el campo del ángulo (o de la distancia, si son paralelas) con un solo clic más |
| SKS.12 | En **Cota**, haz clic en un círculo, cancela con Esc y haz clic en otra cosa | No pasa nada raro: el clic en el vacío limpia la selección |
| SKS.13 | En **Cota**, **Mayús + clic** en una línea | Se crea una cota de referencia (entre paréntesis) sin preguntar el valor, y sigue la medida si la pieza cambia |
| SKS.14 | Dibuja varios **arcos con el mismo centro** (por ejemplo, una ranura curva) y acótalos con radio | Cada cota va a un ángulo distinto: los textos no se pisan. Las cotas de **radio y diámetro se ven siempre**, aunque el cursor esté lejos (antes se ocultaban) |


### 2.8 Importar SVG: `use`, `symbol`, estilos y avisos (`SVG`)

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| SVG.1 | Sketch › **Importar DXF o SVG…** con un SVG que define una forma en `<defs>` y la dibuja con varios `<use>` (con `x`, `y` y `transform`) | La forma de `defs` no aparece sola; salen tantas copias como `use`, cada una en su sitio; un `use` dentro de otro también funciona |
| SVG.2 | Importa un SVG con un `<symbol>` con `viewBox` y un `<use width height>` | El símbolo se escala al ancho y alto del `use`; si el símbolo tiene `viewBox` pero no hay tamaño, el aviso dice que se dibujó sin escalar |
| SVG.3 | Importa un SVG cuyo `use` se apunta a sí mismo (o dos que se apuntan entre sí) y otro que multiplica copias (cada nivel con 10 `use` del anterior) | El programa no se cuelga: se importa el resto y el aviso dice «el SVG se referencia a sí mismo…» o «multiplica sus «use»…» (el tope es de un millón de elementos copiados) |
| SVG.4 | Importa un SVG con elementos con `display:none`, `visibility:hidden` (en atributo o en `style="…"`, con mayúsculas y espacios) y un trazado con `fill:none` | Lo oculto y sus hijos no se importan; el trazado con `fill:none` sí sale (el relleno no cambia la geometría); un hijo con `visibility:visible` dentro de un grupo oculto sí se importa |
| SVG.5 | Importa un SVG con `<text>`, `<image>` y algún elemento raro | Se importa lo demás y el aviso cuenta cuántos se omitieron y de qué tipo (los textos: «conviértelos en trazados») |
| SVG.6 | Importa un archivo vacío, uno que no es SVG, uno cortado a mitad, uno con 10 000 grupos anidados y uno con coordenadas como `1e400` o `nan` | Nunca falla el programa: o un mensaje claro (no es un SVG, codificación no entendida) o una importación parcial con el aviso de que está incompleto, de la anidación o de las curvas no válidas |
| SVG.7 | Importa un SVG de unos 500 KB con un trazado larguísimo (cientos de miles de comandos) en `<defs>` y una cadena de cinco niveles de 10 `<use>` que lo copia | La importación termina en un par de segundos como mucho (la ventana no se queda congelada) y no se cuelga el programa |
| SVG.8 | Importa un SVG con `transform="scale(0)"`, otro con `viewBox="0 0 0 100"` y otro con `<svg style="display:none">` | Cada uno dice en el mensaje qué pasó (curvas sin forma por la transformación, viewBox no válido, etiqueta «svg» oculta); ninguno habla de «texto» ni de «no es un SVG» |
| SVG.9 | Importa un SVG que no es SVG (un `.txt` renombrado) y uno guardado en una codificación rara (UTF-32) | El mensaje de la barra de estado dice lo que pasó («el archivo no es un SVG», «la codificación del archivo no se entiende…») en vez de un texto fijo sobre trazados |

---

## 3. Sólido

### 3.1 Extruir y modelado básico

Código: **EXT**. Las pruebas **20–30** están en la hoja de ruta («3a y 3b», «3c»). Cubren: extruir (unir/cortar/simétrica/dos lados/a través de todo/hasta una cara/ángulo/desfase), empujar una cara, revolución, editar con doble clic en el timeline, deshacer/rehacer, mover el marcador, suprimir/renombrar/borrar/reordenar operaciones, navegador con casillas, proyección vinculada y avisos.

**Fíjate en:** ¿editar una operación pasada es claro? ¿Los avisos (`!`) explican bien el problema? ¿El timeline se entiende?

#### 3.1.1 Extruir hasta una cara curva

Extruir › «Hasta una cara» admite caras planas, cilíndricas, esféricas y toroidales. En una cara curva la extrusión llega
hasta el primer cruce que cae en el trozo **real** de la cara (los cruces con la superficie fuera de ese trozo se
atraviesan) y termina sobre la superficie completa. En una cara plana sigue usando todo el plano. No admite conos ni
superficies libres.

| ID | Haz esto | Debe pasar |
|---|---|---|
| EXT.1 | Cilindro de 20 mm de diámetro. Sketch en un plano lateral (por ejemplo XZ desplazado 30 mm), un cuadrado de 4 mm → Extruir → Extensión «Hasta una cara» → «Elegir cara de destino» y clic en la pared curva | La vista previa llega justo hasta la pared del cilindro y se queda antes de ella (no entra) |
| EXT.2 | Lo mismo con el sketch en el plano que pasa por el eje del cilindro (el perfil empieza dentro) | El sólido crece desde dentro hasta la pared |
| EXT.3 | Repite con una esfera y con un toro (Revolución de un semicírculo y de un círculo fuera del eje) | Llega a la superficie; en el toro, a su cara exterior |
| EXT.4 | Elige un cono como destino | Mensaje claro («admite caras planas, cilíndricas, esféricas y toroidales…»); la operación no se aplica |
| EXT.5 | Extruye en sentido contrario a la pared, o paralelo al eje del cilindro | Mensaje «La extrusión no llega a la cara de destino…», sin un sólido con un extremo cortado a la mitad |
| EXT.6 | Acepta, guarda, cierra y abre el `.nuf`; mueve el cilindro y mira la extrusión | Sigue llegando a la pared, y se recalcula al editar el cilindro |
| EXT.7 | Medio cilindro (Revolución de un rectángulo, 180°). Un cuadrado que sale del eje, desde cada lado, hasta su pared curva | Desde el lado de la pared llega a ella; desde el otro lado cruza el cilindro por dentro y termina en la pared de enfrente (no se detiene en el aire donde no hay pared) |
| EXT.8 | Un cuarto o un octavo de cilindro y un cuadrado que cruza la superficie solo por donde no hay pared | Mensaje «cruza la superficie de la cara de destino, pero no en el trozo que forma la cara» |

#### 3.1.2 Regiones que comparten curvas se extruyen por separado (`REG`)

Un círculo cruzado por una recta, dos círculos solapados o un círculo con una elipse dan regiones limitadas por las mismas curvas. Cada región se reconoce por sus curvas y por un punto que contiene.

| ID | Haz esto | Debe pasar |
|---|---|---|
| REG.1 | Abre `Error.nuf` (o dibuja un círculo de 20 mm y una elipse que lo cruce). Extruir › elige solo una de las regiones y acepta; luego otra Extruir con otra región y otra altura | Cada extrusión crea el sólido de la región elegida, no el de la primera; las alturas son las que pusiste |
| REG.2 | Extruir › elige a la vez las tres regiones (círculo y elipse solapados) con una altura | Sale el sólido completo con las tres partes, no tres veces la misma |
| REG.3 | Dibuja un círculo y una recta que lo cruce sin ser diámetro. Extruir la parte menor a 5 mm y la mayor a 8 mm (dos operaciones) | Cada parte con su altura |
| REG.4 | Guarda, cierra y abre el `.nuf` de REG.1; edita la operación con doble clic | Los mismos sólidos; al editar, solo la región elegida aparece marcada en la vista |
| REG.5 | Abre un `.nuf` guardado antes de este cambio con una extrusión de regiones que comparten curvas (`Error2.nuf` viejo) | La operación muestra un aviso («no se distingue de otra…» o «elige más de una vez la misma región»); al editarla y volver a elegir las regiones el aviso desaparece |
| REG.6 | Con las regiones de REG.1 ya extruidas, mueve la elipse o cambia su tamaño un poco | Cada extrusión sigue a su región; Deshacer y Rehacer devuelven los mismos sólidos |

### 3.2 Operaciones de acabado (modificar)

Código: **ACA**.

Necesitas un cuerpo (la caja de 40×25×10 de «Antes de empezar»). Los botones están en el grupo **MODIFICAR** de la cinta y quedan desactivados si no hay cuerpos.

| ID | Operación | Haz esto | Debe pasar |
|---|---|---|---|
| ACA.1 | **Redondeo** (F) | Clic en una arista (se marca azul); más aristas con clics sucesivos; escribe el radio `3` | Vista previa en vivo; las aristas elegidas se redondean; Aceptar crea «Redondeo1» |
| ACA.2 | Redondeo con radio imposible | Radio `500` | Aviso en rojo en el panel, sin romper nada; Aceptar desactivado |
| ACA.3 | **Chaflán** | Igual con la distancia `2` | Cortes planos en las aristas |
| ACA.4 | Editar el redondeo | Doble clic en su ficha del timeline; cambiar el radio | El modelo se recalcula; las operaciones posteriores se mantienen |
| ACA.5 | **Vaciado** | Elegir la cara superior; espesor `2` | Cuerpo hueco abierto por arriba; probar «Hacia fuera» |
| ACA.6 | **Agujero** | Crear sketch en la cara superior, dibujar 2 círculos, Terminar; Sólido › Agujero (H); elegir el sketch; diámetro `5`, «Atravesar todo» | Dos agujeros pasantes; probar Abocardado y Avellanado (aparecen sus campos) |
| ACA.7 | **Espejo** | Sólido › Espejo; plano YZ; «Unir» | Cuerpo simétrico de 80 mm de ancho; con «Cuerpo nuevo» queda una copia aparte |
| ACA.8 | Espejo sobre una cara | Elegir «Cara plana elegida» y clic en una cara lateral | Se refleja sobre esa cara |
| ACA.9 | **Patrón lineal** | Sólido › Patrón; Lineal, eje X, cantidad `3`, distancia `60` | Tres copias separadas; con distancia `20` se funden en una pieza |
| ACA.10 | **Patrón circular** | Circular, eje Z, cantidad `4`, 360° | Cuatro copias alrededor del eje Z |
| ACA.11 | Editar la pieza original después | Cambiar la altura de la extrusión | Redondeos, agujeros, espejo y patrón siguen a la pieza |
| ACA.12 | **Cantidad ligada** | Crea el parámetro `n = 4` (Sólido › Parámetros); en el Patrón escribe `n` en «Cantidad» y Enter | El cuadro acepta la expresión y calcula 4 copias; el tooltip muestra el valor |
| ACA.13 | Cambiar el parámetro | Cambia `n` a `6` en Parámetros | El patrón se rehace con 6 copias; Ctrl+Z vuelve a 4 |
| ACA.14 | Resultado no entero | Escribe `n/2` o `n*0.4` en «Cantidad» | La cantidad se redondea al entero más cercano (mínimo 2) y no hay error |

**Fíjate en:** ¿las aristas elegidas se ven claramente? ¿El panel explica qué falta elegir? ¿Algún resultado queda «raro» (caras de más, huecos)? Lo pendiente de esta fase: ver «Pendiente de 5a–5e» en la hoja de ruta.

### 3.3 Flecha de la medida que se edita (todas las herramientas con medidas)

Código: **FLE**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| FLE.1 | Sólido › **Caja**; haz clic en «Ancho» (o entra con el teclado) | En la vista sale una flecha turquesa **de doble punta** a lo largo del ancho de la caja; al escribir otro valor la flecha se alarga con la vista previa |
| FLE.2 | Pasa a «Fondo», «Alto» y «Posición Z» | La flecha cambia a cada medida (fondo, alto, y la separación del plano en Z) |
| FLE.3 | Haz clic fuera del cuadro (por ejemplo en el vacío del panel o en la vista) | La flecha desaparece |
| FLE.4 | **Extruir** un perfil: haz clic en «Distancia», «Distancia 2» y «Desfase inicial» | Una flecha de doble punta por cada una, desde el perfil a lo largo de la normal (centrada si la dirección es Simétrica); sigue existiendo la flecha naranja para arrastrar |
| FLE.5 | **Cilindro** (diámetro y alto), **Plano** (distancia), **Mover cuerpo** (X/Y/Z), **Patrón** (distancia entre copias) y **Rosca** (diámetro y largo) | La flecha marca la medida que editas; en Mover y Patrón sale desde el centro del cuerpo |
| FLE.6 | Cambia de plano o elige una cara en Caja/Cilindro/Rosca | La flecha sigue al plano (gira con él) |
| FLE.7 | **Herramientas › Caja con tapa** (o Lightbox, Letrero): haz clic en Ancho, Fondo, Alto, Pared, Base, Grosor de la tapa… | La flecha turquesa marca esa medida sobre la pieza (el grosor de la pared en el borde derecho, la base en el fondo, etc.); en el Letrero solo el grosor de la placa |
| FLE.8 | **Ángulos**: Plano (ángulo, con un valor distinto de 0), Mover cuerpo (ángulo) y Patrón circular (ángulo total) | En vez de una flecha recta sale un **arco de doble punta** alrededor del eje de giro, con la apertura del ángulo |
| FLE.9 | **Revolución** con un ángulo (no vuelta completa): haz clic en «Ángulo» (y en «Ángulo 2» con «Dos lados») | Un arco de doble punta alrededor del eje, pasando por el perfil; con «Simétrica» el arco queda repartido a ambos lados del perfil |
| FLE.10 | **Extruir** con «Ángulo» (conicidad) distinto de 0, en el lado 1 y en el 2 | Un arco en la base de la extrusión entre la dirección recta y la pared inclinada |
| FLE.11 | **Unión**: elige dos caras y haz clic en «Distancia», «Ángulo» (Giratoria) y «Desplazamiento» (Deslizante) | Flechas sobre la cara fija: la distancia a lo largo de su normal, el desplazamiento a lo largo de su eje X y un arco alrededor de su normal |
| FLE.12 | **Engranaje**: haz clic en «Giro inicial», «Ángulo de presión» y «Ángulo de hélice» (con hélice distinta de 0) | Un arco alrededor del eje (giro inicial, desde el eje X), otro en el punto primitivo (presión) y otro entre el eje y el diente (hélice) |
| FLE.13 | **Caja**: radio de esquinas con un valor distinto de 0; **Rosca** con «Cortar»: «Holgura» | Una flecha del tamaño del radio desde la esquina; en la rosca, una flecha con el diámetro del agujero resultante (diámetro + 2 × holgura) |
| FLE.14 | **Generadores** (Caja con tapa, Lightbox, Letrero, Par de engranajes): haz clic en radio de esquinas, grosor del labio, diámetro de postes y agujeros (cierre con tornillos), margen, anilla y agujero de la anilla (llavero), módulo, dientes y agujeros del par | Cada medida tiene su flecha sobre la pieza: los postes y los agujeros en la esquina de arriba a la derecha, los agujeros del par en el centro de la rueda, el módulo y los dientes como Ø primitivo |
| FLE.15 | **Redondeo / Chaflán** (tamaño), **Vaciado** (espesor), **Agujero** (diámetro, profundidad, cabeza), **Engranaje** (módulo y dientes = diámetro primitivo, ancho, agujero), **Rosca** (paso) y **Posición X / Y** de Caja, Cilindro, Rosca y Engranaje | Cada medida tiene su flecha: el tamaño del redondeo desde la arista hacia dentro (aristas rectas, circunferencias y arcos), el espesor desde la cara abierta, el agujero en el primero de los círculos del sketch, X e Y desde el origen del plano |
| FLE.16 | Acepta o cancela la herramienta | No queda ninguna flecha en la vista |
| FLE.17 | Crea un **Cilindro**, abre **Redondeo**, elige el borde de la tapa superior (una circunferencia) y haz clic en «Radio» | Sale la flecha turquesa del radio desde un punto del borde (su punto medio) y hacia dentro de la pieza; antes, en una arista curva, no salía ninguna |
| FLE.18 | En el mismo Redondeo con el borde circular, cambia el radio y pasa a **Chaflán** con el mismo borde | La flecha sigue al valor (más larga con un radio mayor) y en Chaflán sale igual desde el borde circular |

### 3.4 Mover y girar arrastrando (estilo Orca)

Código: **MOV**. Estado: en prueba.

| ID | Haz esto | Debe pasar |
|---|---|---|
| MOV.1 | Crea una caja, Sólido › **Mover cuerpo** | Sobre la caja salen tres flechas (X rojo, Y verde, Z azul) en su centro; el panel tiene botones **Mover** y **Girar** |
| MOV.2 | Arrastra la flecha roja con el ratón | Una **sombra azul translúcida** de la caja se desplaza por X; la caja de verdad se queda; el cuadro «Mover en X» va cambiando; la app no se pausa |
| MOV.3 | Suelta el ratón | La sombra desaparece, la caja se coloca ahí (se recalcula) y las flechas se van con ella |
| MOV.4 | Pulsa **Girar** | Aparecen tres anillos con marcas cada 45° (más largas en 0°, 90°, 180°, 270°) |
| MOV.5 | Arrastra un anillo despacio (puedes agarrarlo en cualquier punto) | Cada anillo tiene una **perilla** (el 0°). El ángulo que se aplica es el del cursor sobre el anillo medido desde esa perilla; la sombra gira y se dibuja un **arco** desde la perilla hasta el cursor. Cuando el cursor pasa sobre una marca (a menos de 3°) la pieza queda **exactamente** en ese ángulo y el panel dice «(marca)»; entre marcas gira libre |
| MOV.6 | Arrastra un anillo y pasa el cursor despacio sobre una marca (por ejemplo la de 90°) | Al acercarte (a menos de 4°) el giro se **pega** a la marca y se dibuja una **recta amarilla** por el centro del anillo, en el plano del anillo y en la dirección de esa marca: «estás alineado con 90°». Sigue pegado aunque muevas el cursor un poco (hasta unos 9° de distancia); al alejarte más se suelta, la recta desaparece y el giro vuelve a ser libre |
| MOV.7 | Agarra un anillo (o una flecha) y arrastra | Los **otros dos** desaparecen mientras arrastras, para ver el giro (o el movimiento) sin estorbos; al soltar vuelven los tres |
| MOV.8 | Mientras arrastras una flecha o un anillo | La **sombra azul translúcida** se ve y sigue al ratón (la pieza real se queda donde estaba hasta que sueltas) |
| MOV.9 | Con cualquier herramienta abierta (Caja, Mover…), gira la vista y arrastra un anillo rápido | La vista va fluida (antes, con cualquier panel abierto, iba a unas 9 imágenes por segundo aunque no tocaras nada); la barra de estado dice el ángulo mientras arrastras; el ventilador/CPU no se dispara con la herramienta abierta y quieta |
| MOV.10 | Agarra un anillo lejos de la perilla, por ejemplo en 90° | La pieza salta a ese ángulo al empezar a mover (como Orca Slicer); dime si el salto te molesta |
| MOV.11 | Da una vuelta completa o más con el anillo | No se rompe: el valor se mantiene entre −180° y 180° |
| MOV.12 | Gira con el anillo azul (Z) 45° y luego con el rojo (X) 30° y con el verde (Y), sin aceptar | Cada anillo gira la pieza sobre **su propio eje del mundo** (el que dibuja el anillo), aunque ya esté girada por otro; la pieza no «se tuerce» sobre ejes que no son los del anillo. Los cuadros «Girar en X/Y/Z» muestran los tres giros equivalentes (pueden cambiar los tres a la vez) |
| MOV.13 | Teclea valores en los cuadros (Mover en X…, Girar en Z…) | La vista previa se actualiza como siempre; las flechas o los anillos siguen al cuerpo |
| MOV.14 | Con otro cuerpo en la escena, mueve el primero | El otro cuerpo se queda a la vista como referencia |
| MOV.15 | Gira la vista con el ratón fuera de las flechas y los anillos | La vista orbita normal (no se agarra el gizmo) |
| MOV.16 | Haz zoom con la rueda con los anillos (o las flechas) puestos, rápido y despacio | La vista va fluida; las flechas o los anillos **desaparecen mientras haces zoom** y reaparecen (con su tamaño de siempre) cerca de 1 s después de parar el último zoom; si haces zoom a ráfagas, no reaparecen entre una y otra |
| MOV.17 | Acepta, guarda, cierra, abre y haz doble clic en el Mover del historial | Vuelven los mismos valores de movimiento y giro; deshacer deja el cuerpo como estaba |
| MOV.18 | Abre un diseño de antes con un Mover que giraba (ángulo) sobre Z | Se ve ese giro en «Girar en Z» y el cuerpo queda igual |
| MOV.19 | Un cuerpo con rosca: mover o girar arrastrando | La sombra es una caja (no se dibuja la rosca mientras arrastras) y no se cuelga |
| MOV.20 | Haz un **Llavero** (Herramientas › Letrero o llavero), selecciona la placa y el texto con **Shift + clic** en una cara de cada uno y abre **Mover cuerpo** | La lista «Cuerpos» tiene marcados los dos y dice «Se mueven 2 cuerpos juntos»; las flechas salen en el centro de los dos |
| MOV.21 | Arrastra una flecha y suelta | Placa y texto se mueven **juntos** (la sombra los muestra a los dos) |
| MOV.22 | Gira con un anillo | Los dos giran como un bloque, por el centro de los dos |
| MOV.23 | Marca y desmarca cuerpos en la lista de «Cuerpos» | La vista previa y el gizmo se ajustan a los marcados; con más de uno la casilla de «Crear una copia» queda desactivada |
| MOV.24 | Guarda, cierra, abre y edita el Mover del historial | Vuelven marcados los mismos cuerpos |

| GIZ.1 | Abre **Mover** sobre una caja, acerca y aleja con la rueda (rápido y lento) | Las flechas no desaparecen ni parpadean en ningún momento y miden lo mismo en pantalla a cualquier zoom; lo mismo con los anillos de **Girar** |
| GIZ.2 | Con otro zoom (muy cerca y muy lejos), agarra una flecha con el ratón y arrástrala | Se agarra siempre y el cuerpo sigue al cursor: el cuadro X cambia lo que corresponde a lo que mueves el ratón |
| GIZ.3 | Con dos cajas separadas en X, arrastra la flecha X de la primera hacia la segunda | A unos 8 px de tocarse salta y la cara coincide con la de la otra caja; la barra de estado dice «pegado a la cara … de «Caja 2»» |
| GIZ.4 | Ya pegada, sigue arrastrando el cursor un poco más lejos y luego mucho más | Se queda pegada hasta unos 18 px (softblock) y luego se suelta y sigue libre |
| GIZ.5 | Repite GIZ.3 manteniendo **Alt** | No se pega: la caja queda donde la sueltas; al soltar Alt no se abre el menú de Windows |
| GIZ.6 | Repite GIZ.3 con **Ctrl** | Manda la rejilla (valores enteros), no el ajuste a la otra caja |
| GIZ.7 | Con la caja girada (un anillo) arrastra una flecha | No se pega a otros cuerpos (la barra no dice «pegado»); el giro sigue pegándose a las marcas de 45° |
| GIZ.8 | Con **Mover** abierto (vista isométrica), busca el cuadradito entre las flechas X e Y (color del eje Z) y arrástralo | Mueve X e Y a la vez, lo que vale el cursor (los dos cuadros cambian y Z no); lo mismo con el cuadrado XZ (X y Z) y el YZ (Y y Z) |
| GIZ.9 | Con dos cajas, arrastra un cuadrado de plano acercando la primera a la cara de la segunda; luego repite con **Ctrl** y con **Alt** | Cada eje se pega por separado a la cara o la caja de la otra (la barra dice «pegado a X: …»); con Ctrl, rejilla de unidades enteras; con Alt, libre |
| GIZ.10 | Pulsa **Girar**, agarra el anillo exterior gris (más grande que los de color) y gíralo, con la vista de frente y luego desde otra dirección | La pieza gira alrededor de la dirección de la vista (contra el reloj en pantalla = giro positivo hacia ti); con **Ctrl** va de 15° en 15°; al aceptar queda una sola operación (un solo deshacer) y los cuadros de giro muestran los tres giros equivalentes |
| GIZ.11 | Arrastra una flecha, un cuadrado de plano y un anillo (de color y el exterior) sin soltar | Junto al cursor sale una etiqueta con el valor (por ejemplo «X +12,50 mm», «X +3,00 mm   Y -8,00 mm» o «23,5°»), que sigue al cursor y desaparece al soltar |
| GIZ.12 | Abre **Colocar** un cuerpo nuevo (solo X e Y) y comprueba las flechas | No salen los cuadrados de plano ni el anillo exterior; todo funciona como antes |

### 3.5 Geometría de referencia y parámetros

Código: **REF**.

#### 3.5.1 Planos y ejes de construcción

| ID | Haz esto | Debe pasar |
|---|---|---|
| REF.1 | Sólido › **Plano** (grupo CONSTRUIR); base «Plano XY», distancia `25` | Cuadrado turquesa a 25 mm; Aceptar → «Plano1» en el timeline y en el navegador (carpeta «Planos de construcción») |
| REF.2 | Crear sketch → clic en el plano turquesa | «Sketch en Plano1»: dibuja y extruye; el cuerpo nace a 25 mm de altura |
| REF.3 | Editar Plano1 (doble clic): distancia `40` | Todo lo que se apoya en él sube |
| REF.4 | Plano con ángulo: ángulo `45`, girar alrededor del «Eje X del plano» | Plano inclinado |
| REF.5 | Casilla del plano en el navegador | Lo oculta y lo muestra |
| REF.6 | **Espejo** con un plano de construcción | El plano aparece en la lista «Plano de simetría» |
| REF.7 | Sólido › **Eje**; primer plano XY, segundo XZ | Línea turquesa a lo largo del eje X; «Ninguno» da la perpendicular al primero |
| REF.8 | Revolución y Patrón circular con ese eje | El eje aparece en las listas de «Eje» |

#### 3.5.2 Parámetros y expresiones

| ID | Haz esto | Debe pasar |
|---|---|---|
| REF.9 | Sólido › **Parámetros**; Añadir; nombre `alto`, expresión `3*4` | Valor `12` al lado; nombre repetido o inválido → aviso rojo y Aceptar desactivado |
| REF.10 | En **Extruir** (o Plano, Redondeo…) escribir en «Distancia» `alto*2` y Enter | Se calcula `24`; el tooltip del cuadro muestra el valor |
| REF.11 | Volver a Parámetros y cambiar `alto` a `20` | La pieza se recalcula (distancia 40) |
| REF.12 | Escribir `sin(30)*10`, `2 in`, `1,5 + alto` | `5`, `50.8`, `21.5` |
| REF.13 | Referencia circular: `a = b+1`, `b = a+1` | Aviso «Referencia circular» |
| REF.14 | Borrar un parámetro que se usa | La operación pasa a error con un mensaje claro |
| REF.15 | Guardar y reabrir | Parámetros y expresiones siguen; cambiar un parámetro sigue recalculando |
| REF.16 | Ctrl+Z tras cambiar parámetros | Vuelve al valor anterior |
| REF.17 | Con `alto` usado en una extrusión y en otro parámetro (`doble = alto*2`): Parámetros → renombrar `alto` a `espesor` → Aceptar | La fila `doble` pasa sola a `espesor*2` mientras escribes; la pieza no cambia ni queda en error; al reabrir la operación, su campo dice `espesor` |
| REF.18 | Ctrl+Z tras renombrar | Vuelven el nombre `alto` y la expresión de la operación; la pieza sigue igual |
| REF.19 | Renombrar a un nombre que ya existe | Aviso «repetido» y Aceptar desactivado; al corregirlo, las expresiones se actualizan con el nombre final |
| REF.20 | Parámetro `radio = 5`. Sketch con un círculo acotado (Ø o R) → doble clic en la cota → escribir `radio` (o `radio*2` en un Ø) → Aceptar → Terminar sketch | La medida es la del parámetro; el cuadro de la cota mostraba la expresión al reabrirla |
| REF.21 | Sólido › Parámetros → cambiar `radio` a `8` | El sketch y la pieza se recalculan (el círculo crece); Ctrl+Z lo devuelve |
| REF.22 | Poner `radio = -2` (o un valor que haga imposible el sketch) | La operación del sketch queda en «!» con el motivo («debe ser mayor que cero» o «no tiene solución»); al corregir, vuelve a la normalidad |
| REF.23 | Cota angular con `ang = 30` y expresión `ang` (o `ang + 15`) | Se entiende en grados; guardar y reabrir conserva la expresión |
| REF.24 | Renombrar `radio` a `r` en Parámetros | La cota sigue ligada (reabrirla muestra `r`) y la pieza no cambia |
| REF.25 | Con una cota ligada a un parámetro (REF.20), mira el sketch | El texto de la cota lleva una **ƒ** delante («ƒ10»); las cotas de número fijo no |
| REF.26 | Doble clic en una cota ligada y escribe un número suelto | Al aceptar, el estado dice «La cota ya no sigue a «…»: ahora es un número fijo» y la ƒ desaparece |
| REF.27 | En Parámetros, crea `a = 5` y `b = 7`, y `c = a + b*2`; cambia el nombre de `a` a `b` y luego el de `b` a `a` | Mientras están repetidos sale «repetido» y Aceptar se desactiva; al terminar, los nombres quedan intercambiados y la expresión de `c` pasa a `b + a*2` (siguen las mismas operaciones de antes) |
| REF.28 | Con la unidad en cm o in (Configuración), pasa el ratón por el valor de un parámetro | El tooltip dice «Si es una longitud: …» con el valor en esa unidad |
| REF.29 | Abre Extruir (o Caja) y, con la vista enfocada, escribe `2*` seguido del nombre de un parámetro (por ejemplo `2*grosor`) y Enter | El cuadro de la distancia toma esa expresión (se ve el valor y se recuerda la expresión); al cambiar el parámetro, se recalcula |
| REF.30 | Con la unidad en cm, abre una **Caja con tapa** y pasa el ratón por la ayuda del pasador de la bisagra y por la de los tornillos | Los tooltips hablan en cm («0,03 cm más ancho»), no en mm |
| REF.31 | Con la unidad en in, provoca un error de geometría con una medida (por ejemplo, un redondeo de radio enorme) | El mensaje da las medidas en pulgadas |
| REF.32 | Con la unidad en cm, abre **Interferencias** con dos cuerpos que se pisen | La columna dice «Volumen común (cm³)» y el número está en cm³ |

**Fíjate en:** ¿se entiende que un cuadro «tiene una expresión»? ¿Escribir un nombre de parámetro es natural? ¿Falta algo (las cotas del sketch aún no se ligan; ver «Pendiente de 6c»)?

### 3.6 Generadores de piezas (engranaje, rosca, barrido y loft)

Código: **GEN**.

#### 3.6.1 Engranaje

| ID | Haz esto | Debe pasar |
|---|---|---|
| GEN.1 | Sólido › **Engranaje** (grupo GENERAR); valores por defecto | Engranaje de 20 dientes, módulo 2, Ø primitivo 40 mm, con agujero de 5 mm |
| GEN.2 | Cambiar dientes a `12`, `40`, `100` | Se rehace cada vez; con muy pocos dientes (< 6) o ángulos raros, mensaje claro |
| GEN.3 | Ángulo de hélice `20` | Dientes inclinados (helicoidal); es más lento |
| GEN.4 | Aceptar y mirar de cerca | Flancos lisos, sin dientes «rotos»; probar el volumen con Archivo › Exportar STL en un slicer |
| GEN.5 | Dos engranajes del mismo módulo: crear uno, mover el otro con un plano de construcción desplazado | Los dientes deberían poder encajar (distancia entre ejes = módulo × (z1+z2)/2) |

#### 3.6.2 Rosca

| ID | Haz esto | Debe pasar |
|---|---|---|
| GEN.6 | Sólido › **Rosca**; medida M8 × 1.25, largo `10` | Varilla roscada; el panel dice el diámetro menor (6.47 mm) |
| GEN.7 | Cambiar «Medida» a M6; luego tocar el diámetro a mano | La medida pasa a «Personalizada» |
| GEN.8 | «Rosca a izquierdas» | La hélice gira al otro lado |
| GEN.25 | Caja con tapa › **Forma: Redonda** (diámetro 100) y, aparte, «Cierre: Tornillos» | La caja es un cilindro hueco con la tapa redonda al lado; con tornillos, los cuatro postes quedan sobre la circunferencia, a 45° |
| GEN.26 | Caja con tapa rectangular › **Bisagra atrás** (nudillos de 7 mm, largo 40) | La tapa queda cerrada sobre la caja (0,2 mm por encima) y unida por tres nudillos al borde de atrás; cada cuerpo sigue siendo suyo (Navegador: Caja y Tapa); el agujero del pasador cruza los tres; mete un trozo de filamento y la tapa gira |
| GEN.27 | Caja con tapa › «Ranuras por pared» 3 y «Paredes con ranuras: Las cuatro» | Salen tres ranuras de 2 mm una sobre otra, a media altura, en cada pared |
| GEN.28 | Caja con tapa › **Clips para cerrarla**, solos y con bisagra | Dos resaltes en los lados cortos de la caja y dos lengüetas con gancho en la tapa; al cerrar la tapa los ganchos quedan justo bajo los resaltes (imprime y prueba que encajan con un clic) |
| MOD.1 | Sólido › Chaflán: elige una arista y el tipo **Dos distancias** (2 y 4) | El chaflán sale asimétrico (2 por una cara, 4 por la otra); «Medir desde la otra cara» lo gira al revés; con **Distancia y ángulo** (3 y 60°) el otro lado sale de 3·tan 60° |
| MOD.2 | Sólido › Redondeo o Chaflán: haz clic en **una cara** del cuerpo | Se eligen todas sus aristas a la vez; otro clic en la misma cara las quita |
| MOD.3 | Sólido › Vaciado: marca **Vaciado cerrado** y haz clic en una cara de una caja | El panel pide solo un clic; la caja queda con una cavidad cerrada por dentro (úsala con la Sección para verla) y el volumen baja en lo que mide el hueco |
| MOD.4 | Sólido › Sección: elige «Cara plana elegida» (con una cara marcada antes) o un plano de construcción | El corte pasa por esa cara o ese plano; la posición lo mete hacia dentro y «Ver el otro lado» lo invierte |
| MOD.5 | Sólido › Medir: elige dos caras y pulsa **Ctrl+C**, luego pega en un editor | Se copia el resultado (distancia, ángulo…); la barra de estado dice «Medida copiada» |
| MOD.6 | Con dos cuerpos: Sólido › Espejo, elige uno y marca el otro en «Reflejar también» | Salen los dos reflejados (con «Cuerpo nuevo», dos cuerpos nuevos); cambiar uno de los originales rehace su copia |
| MOD.7 | Con dos cuerpos: Sólido › Patrón, elige uno y marca el otro en «Repetir también» | Los dos se repiten con el mismo patrón (con «Unir», cada uno junta sus copias; con «Cuerpo nuevo», salen dos cuerpos nuevos) |
| MOD.8 | Sólido › Redondeo: elige una arista y marca **Radio variable** (1 y 3) | El redondeo empieza fino en un extremo de la arista y termina más grueso en el otro |
| MOD.9 | Sólido › **Dividir cuerpo**: elige una caja, el plano YZ y una posición de 5 | La caja se parte en dos cuerpos (el original y «Parte 1»); cambiar la posición los rehace; un plano que no la atraviesa da un error claro |
| MOD.10 | Sólido › Barrido con «Escala al final» 0,5 | El perfil se va afinando a lo largo de la trayectoria hasta la mitad de su tamaño |
| MOD.11 | Sólido › Medir: elige dos caras | Además del panel, se dibuja en la vista la línea de la distancia más corta entre ellas |
| MOD.12 | Imprimir (Ctrl+P) un cuerpo con una pieza en voladizo (un escalón ancho sobre una base estrecha) | La revisión de abajo avisa de «cm² de voladizo» y de que necesitará soportes o girar la pieza |
| MOD.13 | Exportar › Calidad de malla **Personalizada…** | Salen dos casillas (desviación y giro máximos); al bajar la desviación sube el número de triángulos; se acuerdan |
| MOD.14 | Guarda un diseño con la vista girada y con zoom, ciérralo y ábrelo | Se abre mirando igual que cuando lo guardaste (sin «encuadrar todo»); un diseño anterior se abre encuadrado como siempre |
| MOD.15 | Importa un STEP, cámbialo en tu programa de CAD y usa Archivo › **Actualizar importación desde su archivo…** | El sólido se sustituye por el nuevo, lo que hiciste encima se rehace solo y se puede deshacer; si el archivo ya no está en la ruta, te pregunta dónde está |
| MOD.16 | Archivo › Imprimir con un cuerpo que tenga un escalón en voladizo; en «Mi impresora» cambia **Voladizo máximo** de 45° a 80° | A 45° avisa del voladizo; a 80° (solo techos casi planos) el aviso cambia o desaparece, y el valor se acuerda al reabrir |
| MOD.17 | Modelo › Cuerpos y componentes: doble clic en la columna **Color** de un cuerpo y elige uno | El cuerpo se ve de ese color en la vista; se guarda al guardar y vuelve al abrir; clic derecho en la celda lo quita; deshacer lo revierte |
| MOD.18 | Sólido › Redondeo: elige una arista larga, marca **Radio variable** (1 y 1) y pon **Radio en el centro** 4 | El redondeo es fino en los extremos y se abulta en el centro de la arista |
| MOD.19 | Sólido › **Agujero** sin sketch: deja «Clic en una cara…», haz clic en una cara plana de la caja | El agujero se pone justo donde hiciste clic (con su vista previa); puedes ajustar «Posición X/Y» y el diámetro; deshacer y guardar/abrir lo conservan |
| MOD.20 | Con un agujero hecho: Sólido › **Rosca** y haz clic en la pared del agujero | Se esconden plano, posición, diámetro y largo; la rosca interior se hace en todo el largo del agujero con la medida métrica más cercana (puedes cambiar el paso) |
| MOD.21 | Con un cilindro macizo (un perno): Sólido › Rosca y clic en su pared | Se talla una rosca exterior en todo su largo |
| MOD.22 | Con un cuerpo con un agujero: Sólido › **Patrón**, en «Cuerpo» elige «Operación: Agujero» y pon 3 copias con distancia | Se repite el agujero (no el cuerpo); en Espejo también sale «Operación: …» |
| MOD.23 | Dibuja una recta o curva en un sketch y Patrón › «A lo largo de una trayectoria»: elige la curva en la vista y 4 copias | Las copias quedan repartidas a distancias iguales a lo largo de la curva (sin girar); el primero queda donde está el cuerpo |
| MOD.24 | Una caja y un cilindro que la atraviesa (otro cuerpo): Sólido › Dividir cuerpo › «Cara de otro cuerpo» y clic en la pared del cilindro | La caja se parte en el trozo de dentro y el de fuera; con una cara que no la atraviesa da un error claro |
| MOD.25 | Patrón › «A lo largo de una trayectoria» con una curva (un arco o una spline) y marca **«Girar las copias siguiendo la curva»** | Cada copia queda inclinada como la curva en su punto (la vista previa se actualiza al marcar y desmarcar); sin marcar quedan sin girar (MOD.23) |
| MOD.26 | Patrón › «A lo largo de una trayectoria» con **Girar las copias** sobre dos líneas que forman una esquina (una L) y tantas copias que una caiga justo en la esquina | La copia de la esquina queda girada a medias (la bisectriz de las dos líneas), no con la dirección de una sola |
| MOD.27 | Con dos o tres cuerpos, abre **Combinar cuerpos**, elige el destino en la lista y haz **clic en la cara de otro cuerpo** de la vista | Ese cuerpo se marca en la lista de herramientas y la vista previa cambia; otro clic en él lo desmarca; un clic en el destino no hace nada |
| DIS.1 | En Windows: `cmake --install build/windows-release --prefix C:\temp\nufiocad` y abre `C:\temp\nufiocad\bin\NufioCAD.exe` | El programa arranca con ventana (si no, falta una DLL en `bin\`), con las herramientas, el visor y los diálogos como siempre |
| DIS.2 | `cd build/windows-release` y `cpack -G ZIP`; descomprime el ZIP en otra carpeta y ábrelo | Funciona sin instalar nada más (sin Qt ni vcpkg en el PATH: prueba con un PC limpio si puedes); lleva `AVISOS-DE-TERCEROS.txt` |
| DIS.3 | Con NSIS instalado (`choco install nsis`): `cpack -G NSIS` e instala el `.exe` resultante | Instala en Archivos de programa, crea el acceso del menú Inicio y del escritorio, y la página de licencia muestra los avisos de terceros |
| DIS.4 | Tras instalar: doble clic en un archivo `.nuf` | Se abre en NufioCAD; el icono de los `.nuf` es el de la aplicación |
| DIS.5 | Desinstala desde Configuración › Aplicaciones | Se quita todo, y los `.nuf` dejan de estar asociados |
| DIS.6 | Lanza el flujo **Publicar** a mano en GitHub (Actions › Publicar › Run workflow) | Termina bien en Windows y en Linux y deja los instaladores y los SHA-256 como artefactos (nunca se ha ejecutado: arregla lo que falle) |
| DIS.7 | En Fedora o Ubuntu: `packaging/linux/crear-appimage.sh` y ejecuta el AppImage; instala el `.deb` o el `.rpm` | Arrancan, con su icono en el menú y la asociación de `.nuf` |
| ASM.1 | Con dos cuerpos: clic derecho en uno en el Navegador › **Duplicar** (o `Ctrl+D`) | Sale una copia al lado, llamada con el siguiente número («Caja 1» → «Caja 2»); es una sola operación Mover en el historial; Ctrl+Z la quita |
| ASM.2 | Con un componente (por ejemplo un par de engranajes): clic derecho en el componente › Duplicar | Salen todos sus cuerpos, en un componente nuevo con el siguiente número |
| ASM.3 | Clic derecho en un cuerpo › **Fijar** | Aparece un candado en el Navegador; **Soltar** lo quita; sobrevive a guardar y abrir |
| ASM.4 | Elige dos o más cuerpos (Ctrl o Mayús en el Navegador) › clic derecho › **Crear componente con la selección…** | Piden un nombre y los cuerpos pasan a una carpeta; **Sacar del componente** los devuelve |
| ASM.5 | Dos piezas separadas: **Alinear** (`A`): elige la cara de abajo de una y la de arriba de otra | La primera salta y queda apoyada y centrada sobre la otra, con vista previa antes de aceptar |
| ASM.6 | Alinear el **eje de un agujero** de una pieza con el **eje de un cilindro** de otra (clic en las caras cilíndricas, o en dos aristas circulares) | Quedan coaxiales (por ejemplo un engranaje metido en su eje); «Del otro lado» y «Girar 90°» cambian la posición |
| ASM.7 | Fija la pieza que iba a moverse y repite el alineado | Se mueve la otra pieza; con las dos fijas, error claro |
| ASM.8 | **Unión** entre una placa y un bloque: prueba los tipos Giratoria, Deslizante, Cilíndrica, Plana y Esférica y cambia sus valores | Cada tipo deja mover solo lo suyo; con «Límite de giro» (0° a 90°) pedir 180° se queda en el tope y avisa en naranja |
| ASM.9 | En la herramienta de una unión giratoria o deslizante: **▶ Animar** | La pieza se mueve sola entre los límites; al parar, vuelve a su valor |
| ASM.10 | Sin activar nada, pulsa un cuerpo suelto y arrastra (con `Ctrl`, a la rejilla) | Una sombra azul lo sigue; al soltar queda guardado como una operación **Mover** (un paso de deshacer); sobre el vacío la vista se orbita como siempre; una pieza fija no se agarra y lo dice |
| ASM.10c | Coloca una caja en el aire (p. ej. con un Mover de 30 mm en Z). Con **Vista › Dejar caer al plano XY al arrastrar** encendido, arrástrala | Solo se mueve en X e Y y baja al plano: su base queda en z = 0 (la barra de estado lo dice); un solo paso de deshacer la devuelve a su sitio y altura |
| ASM.10d | Apaga Dejar caer y arrastra la caja elevada; a mitad del arrastre mantén `Mayús`, muévela y suéltala | Sin `Mayús` se mueve en X e Y conservando la altura; con `Mayús` mantenido solo sube o baja, sin saltos al pulsar y soltar la tecla. Con Dejar caer encendido `Mayús` no cambia la altura. Con la vista de canto (casi horizontal) no se dispara. `Mayús` al pulsar sigue siendo el rectángulo de selección |
| ASM.10e | Con la caja elevada, **mantén `Alt`**, pulsa sobre ella y arrastra arriba/abajo (con Dejar caer apagado y también encendido); suelta el botón y luego `Alt` | Desde el primer movimiento solo sube o baja (X e Y quietos; la barra de estado dice «mantén Alt: solo altura»); con Dejar caer encendido la pieza parte ya caída al plano y queda a la altura que elijas (no se vuelve a dejar caer); `Mayús` durante el arrastre sigue funcionando con Dejar caer apagado; al soltar `Alt` **no** se abre el menú de Windows; un deshacer la devuelve |
| MR.1 | Clic derecho (sin arrastrar) en un punto de la vista; mueve el ratón por los sectores del anillo | El anillo queda centrado en el cursor, el sector resaltado es siempre el que está bajo el cursor y la vista no se desplaza al abrirlo |
| ASM.10b | Clic sin mover sobre un cuerpo; clic derecho; con una herramienta o un sketch abiertos, arrastrar un cuerpo | El clic selecciona como siempre; el menú contextual sale; con la herramienta abierta no se arrastra (se orbita). Ya no existe el botón ni la tecla `G` de Arrastrar |
| ASM.11 | Con una unión giratoria puesta, arrastra la pieza que coloca | Solo gira sobre su eje (en vivo, respetando los límites); al soltar, el ángulo queda en la propia unión; Ctrl+Z lo deshace |
| ASM.12 | Con dos uniones giratorias: **Enlace de movimiento**: marca las dos, razón 1 y −2, y gira la posición o pulsa ▶ Animar | Las dos giran a la vez, la segunda al revés y al doble |
| ASM.13 | **Interferencias…** con dos cuerpos que se pisan | La lista da la pareja y el volumen común; al elegir la fila se ve en rojo en la vista |
| ASM.14 | Interferencias › «A lo largo del giro de» un enlace › Revisar el giro | Da, de cada pareja que se pisa, el peor momento; con **Parar** corta; sin interferencias lo dice |
| ASM.15 | Herramientas › Engranajes › **Tren planetario** (valores por defecto) | Sale el sol, 3 planetas, la corona, el portasatélites y los ejes en un componente «Tren planetario 1», con la corona fija |
| ASM.16 | En el tren planetario: Sólido › **Enlace de movimiento** › elige el enlace › **▶ Animar** | Gira el sol, los planetas giran sobre su eje y el portasatélites con ellos, y los dientes engranan sin pisarse; Interferencias › Revisar el giro no encuentra nada |
| ASM.17 | Tren planetario con 5 planetas (12, 12 y 36 dientes) | El formulario avisa de que (dientes del sol + de la corona) ÷ planetas no es entero |
| ASM.18 | Con un cuerpo elegido en el Navegador (o una cara en la vista): `Ctrl+C`; luego `Ctrl+V` en la vista | En el mismo diseño pasa como siempre: sale una copia paramétrica al lado («Caja 1» → «Caja 2») y la barra de estado dice «Copiado: Ctrl+V lo pega, aquí o en otro diseño» al copiar |
| ASM.19 | Copia un cuerpo con color y nombre (`Ctrl+C`), abre **otro diseño** (o una ventana nueva con Archivo › Nuevo) y pulsa `Ctrl+V` en su vista | Aparece el cuerpo con el mismo aspecto, volumen, nombre y color, como **importado** (sin historia paramétrica); la barra de estado lo dice; un solo `Ctrl+Z` lo quita y `Ctrl+Y` lo devuelve |
| ASM.20 | Copia texto en otro programa y pulsa `Ctrl+V` en la vista de NufioCAD | No pasa nada: la barra de estado dice «El portapapeles no trae cuerpos de NufioCAD…»; el diseño no cambia |
| ASM.21 | Enlace de movimiento (dos uniones deslizantes): en la fila de la segunda escribe `10*sin(p)` en vez de la razón; mueve la **Posición** del enlace (o ▶ Animar) | La segunda pieza oscila ±10 mm mientras la primera avanza lineal; la ayuda del panel explica que `p` está en grados y manda sobre un parámetro llamado «p»; al aceptar y reabrir el diseño (o guardarlo y abrirlo) la expresión sigue en la fila |
| ASM.22 | En el mismo enlace crea un parámetro `amp = 10`, escribe `amp*sin(p)` y cámbialo a 20 en Parámetros; luego escribe una expresión mal escrita (`2*`) | El movimiento se recalcula con el parámetro; con la expresión mala el enlace queda en error con «Enlace, miembro 2: …» y el resto del modelo no se mueve; desmarcar una unión apaga su cuadro y lo vuelve a 1 |
| GEN.9 | **Rosca interior**: caja, agujero de Ø 6.47 con la herramienta Agujero, y rosca M8 con operación «Cortar» | El agujero queda roscado |
| GEN.20 | Sólido › **Rosca**; abre la lista «Medida» | Además de las M, salen las **UNC** (#6-32 a 3/4-10) y las **Tr** (Tr8 a Tr24). Al elegir una UNC o una M, el perfil queda en «Métrica / unificada»; al elegir una Tr, en «Trapezoidal» |
| GEN.21 | Medida **Tr10 × 2**, largo `12`, y compara con la misma M10 × 1.5 | La trapezoidal tiene los dientes más anchos y cuadrados (cresta y fondo planos de casi la misma anchura); el panel dice Ø menor 8 mm (Ø − paso) |
| GEN.22 | Rosca M8 con **Chaflán de entrada** `1` (cuerpo nuevo) | La punta de la varilla por donde empieza la rosca queda achaflanada a 45°, sin crestas afiladas; el otro extremo no cambia. La varilla sigue siendo un solo sólido |
| GEN.23 | Rosca con operación **Cortar (rosca interior)** | La fila «Chaflán de entrada» desaparece (no se usa al cortar) y aparece «Holgura» |
| GEN.24 | Agujero › **Avellanado**: pasa por «Ángulo del cono» con el cuadro enfocado; guarda y abre la rosca trapezoidal con chaflán (GEN.21 y GEN.22) | Sale un arco entre las dos paredes del cono, con el vértice en el eje del agujero (si sale del lado equivocado, avísame); la rosca guardada se abre con su perfil y su chaflán |

#### 3.6.3 Barrido y loft

| ID | Haz esto | Debe pasar |
|---|---|---|
| GEN.10 | Sólido › **Barrido**: sketch A (perfil, un cuadrado en el plano XZ centrado en el origen), sketch B (trayectoria: una línea y otra en L en el plano XY desde el origen); elegir el cuadrado y las líneas | Barra cuadrada que sigue la L; prueba también «Fija» |
| GEN.11 | Barrido con una trayectoria rota (dos líneas sin tocarse) | Mensaje de error claro |
| GEN.12 | Sólido › **Loft**: cuadrado de 10 en XY y otro de 4 en un plano de construcción a 20 mm; elegirlos **en ese orden** | Tronco de pirámide; probar «Suave» y «Recto» y tres perfiles |

**Fíjate en:** ¿el cálculo de engranajes/roscas tarda demasiado (anota cuánto)? ¿La elección del perfil y la trayectoria en el barrido/loft es clara o confusa? ¿Los textos del panel guían? Esto es lo menos probado en la interfaz (ver «Pendiente de 7c/7d»).

#### 3.6.4 Colocar rosca y engranaje sobre una cara

| ID | Haz esto | Debe pasar |
|---|---|---|
| GEN.13 | Con una pieza hecha, Sólido › Rosca y haz clic en una cara plana de la pieza | «Plano o cara» pasa a «Cara elegida» y X/Y se ponen en el centro de la cara; la rosca aparece sobre la cara |
| GEN.14 | Cambia Posición X o Y | La rosca se mueve en el plano de esa cara |
| GEN.15 | Cambia la operación a «Cortar (rosca interior)» | Aparece «Holgura»; el largo pasa a negativo y la rosca se corta hacia dentro de la pieza |
| GEN.16 | Sube la holgura (0,3 – 0,5) | El agujero sale más ancho (el texto dice el Ø del agujero) |
| GEN.17 | Haz un tornillo M8 con «Cuerpo nuevo» y pruébalo (impreso) en esa tuerca | Entra sin forzar con holgura ≈ 0,15–0,2 mm |
| GEN.18 | Haz lo mismo con Sólido › Engranaje (clic en una cara, X/Y, «Cortar») | Se coloca en la cara; con «Cortar» deja un hueco con la forma del engranaje |
| GEN.19 | Guarda, cierra y abre el diseño | Posición, cara y holgura se conservan |

### 3.7 Multi-cuerpo y ensambles

Código: **MUL**.

#### 3.7.1 Mover y combinar cuerpos

| ID | Haz esto | Debe pasar |
|---|---|---|
| MUL.1 | Con un cuerpo, Sólido › **Mover cuerpo** (grupo MODIFICAR); Mover en X `60` | Vista previa del cuerpo desplazado; Aceptar → ficha «Mover1» |
| MUL.2 | Ángulo `45` con el eje Z «Centro del cuerpo» y luego «Origen» | Gira sobre sí mismo o alrededor del origen |
| MUL.3 | Marcar «Crear una copia» | El original se queda y aparece «Cuerpo2» |
| MUL.4 | Con dos cuerpos, clic en una cara del segundo mientras Mover está abierto | El desplegable «Cuerpo» cambia a ese cuerpo |
| MUL.5 | Sólido › **Combinar cuerpos**; destino Cuerpo1, marcar Cuerpo2, Unir (que se toquen o solapen) | Un solo cuerpo; con «Cortar» queda el destino con el hueco; «Intersecar» deja solo lo común |
| MUL.6 | Combinar con «Conservar los cuerpos herramienta» | Los dos cuerpos siguen en el navegador |
| MUL.7 | Editar la pieza original (cambiar la altura de su extrusión) | Mover y Combinar se rehacen sobre ella |

#### 3.7.2 Componentes (organizar)

| ID | Haz esto | Debe pasar |
|---|---|---|
| MUL.8 | Con dos cuerpos, Sólido › **Componentes** (grupo ORGANIZAR): ponle nombre a cada uno (`Base`, `Tapa`) y escribe `Carcasa` como componente de los dos | En el navegador aparece la carpeta «Carcasa» con los dos cuerpos con sus nombres nuevos |
| MUL.9 | Casilla de «Carcasa» en el navegador | Oculta y muestra los dos cuerpos a la vez |
| MUL.10 | Guardar, cerrar y abrir; luego Ctrl+Z tras cambiar nombres | Nombres y componentes se conservan; deshacer los revierte |
| MUL.11 | Borrar el texto de un nombre | El cuerpo recupera su nombre de fábrica (Cuerpo1) |

#### 3.7.3 Unión entre cuerpos

| ID | Haz esto | Debe pasar |
|---|---|---|
| MUL.12 | Dos cajas separadas (una con **Mover** → «Crear una copia»). Sólido › **Unión** (grupo ORGANIZAR). Clic en la cara **superior** de la primera y luego en la cara **inferior** de la segunda (hay que girar la vista para ver el fondo) | El panel dice «Fija: … — Móvil: …» y la segunda caja se apoya sobre la primera, centrada |
| MUL.13 | Distancia `5` | Quedan separadas 5 mm |
| MUL.14 | Tipo «Giratoria» con ángulo `90` | La segunda gira sobre la normal de la cara |
| MUL.15 | Tipo «Deslizante» con desplazamiento `10` | Se corre 10 mm sobre la cara |
| MUL.16 | Botón «Intercambiar fija y móvil» | Ahora se mueve la otra caja |
| MUL.17 | Clic en una cara ya elegida | La quita de la elección |
| MUL.18 | Elegir dos caras del mismo cuerpo | Error claro en el panel |
| MUL.19 | Cambiar la altura de la caja fija y volver a la Unión | La caja móvil sube con ella |
| MUL.20 | Con dos cuerpos, Sólido › **Alinear**: elige una cara de uno y una cara del otro | Cada cara elegida se ve **resaltada en azul** sobre su cuerpo (también la primera, antes de elegir la segunda); al quitar una (otro clic en ella) deja de verse. **Sin confirmar:** las capturas automáticas no lo vieron; dime si no sale |
| MUL.21 | Herramientas › **Lightbox** (o la Caja con tapa, o el Par de engranajes) y mira el Navegador | Salen **«Lightbox 1»** con sus cuerpos **«Caja»** y **«Tapa»** dentro (no «Caja 1» y «Caja 2» sueltos), y no hay una carpeta «Cuerpos» vacía. Rehacerlo con clic derecho › Reabrir mantiene los nombres y el componente |

**Fíjate en:** ¿se entiende qué cuerpo se mueve y cuál es la pieza fija y cuál la móvil en una unión? ¿Las caras elegidas se distinguen en la vista (hoy no se resaltan)? ¿Mover con números es suficiente o echas de menos arrastrar con el ratón? (ver «Pendiente de 8a–8c»).

### 3.8 Inspeccionar: medir y sección

Código: **INS**.

#### 3.8.1 Medir

| ID | Haz esto | Debe pasar |
|---|---|---|
| INS.1 | Con un cuerpo, SÓLIDO › INSPECCIONAR › **Medir** | Aparece un panel arriba a la izquierda de la vista: «Elige una cara o una arista» |
| INS.2 | Clic en una cara plana | Área y normal |
| INS.3 | Clic en una arista recta; luego en el borde de un agujero | Longitud; radio, diámetro y centro |
| INS.4 | Clic en dos caras paralelas | Distancia mínima y «Paralelas, separadas X mm» |
| INS.5 | Clic en dos agujeros del mismo tipo | «Distancia entre ejes/centros» |
| INS.6 | Esc, o iniciar un sketch o una herramienta | El panel desaparece y Medir se apaga |

#### 3.8.2 Sección

| ID | Haz esto | Debe pasar |
|---|---|---|
| INS.7 | Con un cuerpo, Sólido › **Sección** | Aparece un panel con el plano, la posición y «Ver el otro lado»; la pieza se corta por la mitad y el corte se ve tapado en azul |
| INS.8 | Cambiar la posición | El corte se mueve a lo largo del eje |
| INS.9 | Cambiar de plano XY / XZ / YZ | El corte vuelve al centro de la pieza en ese eje |
| INS.10 | «Ver el otro lado» | Se ve la mitad contraria |
| INS.11 | Esc, o iniciar un sketch | La pieza vuelve entera; el modelo no cambió |
| INS.12 | Una lámina fina (por ejemplo, una caja de 20 × 10 × 0,3) → Archivo › **Imprimir…** y mira el aviso de la pared | El aviso «Pared de 0,3 mm…» lleva el enlace **«ver en la vista»**; al pulsarlo, se dibuja en azul el contorno de las dos caras de la pared sobre el modelo (mueve el diálogo si lo tapa). Al cerrar el diálogo se quita |
| INS.13 | Sólido › **Medir** sobre una cara circular o dos caras (con el idioma del sistema en español) | Los números del panel salen con **coma** decimal («12,50 mm²») y Ctrl+C copia lo mismo |

---

## 4. Herramientas (generadores)

### 4.1 Lightbox

Código: **LIG**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| LIG.1 | Pestaña HERRAMIENTAS (o menú Herramientas) › **Lightbox** | Se abre el formulario a la derecha y se ve una caja abierta por delante con su tapa (placa y labio, un solo sólido) al lado |
| LIG.2 | Cambia Ancho, Alto, Pared… | La vista previa se actualiza (con «Calculando…» un momento) |
| LIG.3 | Cambia «Forma» a Redonda | Desaparecen Ancho y Alto, aparece Diámetro, y la caja es redonda |
| LIG.4 | Pon Ancho 20 y Pared 20 (un hueco imposible) | Avisa en rojo de la operación que falla y no deja aceptar, sin cerrar la herramienta |
| LIG.5 | Aceptar | Navegador: componente «Lightbox» con solo dos cuerpos, «Caja» y «Tapa»; el historial muestra las 6 operaciones «Lightbox: …» |
| LIG.6 | Sólido › Parámetros | Aparecen ancho, alto, profundidad, pared, frente, tapa, labio, holgura y cable; al cambiar uno, todo se recalcula |
| LIG.7 | Ctrl+Z | Desaparece todo de una vez (operaciones, parámetros y componente) |
| LIG.8 | Genera un segundo Lightbox | Sus parámetros salen como ancho_2, alto_2… y no pisan los del primero |
| LIG.9 | Abre Imprimir con los dos cuerpos | La revisión no avisa de paredes finas con los valores por defecto |
| LIG.10 | Sólido › Caja / Cilindro | Primitivas con posición, centradas o no, con alto ± y operación; doble clic en una operación «Lightbox: …» del historial abre su panel |
| LIG.11 | Compara con tus lightboxes de referencia (Illescas, Aguilar) | Las medidas son las de `docs/generadores.md`: 175 × 131 × 37 con pared 2; para igualar la de Illescas pon ancho 174,664, alto 132,036, profundidad 37 y holgura 0 |
| LIG.12 | Aceptar y selecciona la tapa en el Navegador o con un clic en ella | Se marca **toda** la tapa (placa y labio) como un solo cuerpo; no hay marco, labio ni cara sueltos |
| LIG.13 | Forma «Redonda», Aceptar | También salen solo «Caja» y «Tapa»; Ctrl+Z lo deshace todo de una vez |
| LIG.14 | Cambia «Frente», «Alto del labio» y «Grosor del labio» con el formulario abierto | La flecha turquesa mide la placa de la tapa, el labio desde su borde de arriba y el grosor de su pared |
| LIG.15 | Lightbox con **Canal para tira LED** y un **Alto del muro del canal** grande (por ejemplo 30), y «Salida del cable» en una pared (derecha, por ejemplo) con un agujero de 6 | El cable sale por la pared **y** el muro del canal tiene un agujero en ese mismo sitio (no queda tapado); con el muro bajo (8) no cambia nada porque el agujero está más arriba |

### 4.2 Caja con tapa

Código: **CAJ**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| CAJ.1 | Herramientas › **Caja con tapa** | Se ve una caja abierta por arriba y su tapa al lado; por defecto con labio |
| CAJ.2 | Cambia «Cierre» a «Tornillos en las esquinas» | Aparecen cuatro postes con agujero en la caja y cuatro agujeros en la tapa; desaparecen los campos del labio y salen los de los postes |
| CAJ.3 | Aceptar y abrir Sólido › Parámetros | Ancho, fondo, alto, pared… como parámetros; al cambiar «alto» la caja y los postes crecen |
| CAJ.4 | Imprime la tapa con labio sobre la caja | Entra a presión sin forzar con holgura 0,2 (subir a 0,3 si queda dura) |
| CAJ.5 | Prueba un tornillo M3 en un poste y en la tapa | Se enrosca en el poste (Ø2,5) y pasa libre por la tapa (Ø3,4) |
| CAJ.6 | Aceptar con cada cierre y mira el Navegador | Solo hay dos cuerpos, «Caja» y «Tapa»; la tapa (placa, labio y agujeros) es uno solo. No cambia nada respecto a antes (la Caja con tapa ya era así) |
| CAJ.PK2.1 | Caja con tapa › **Clips: 2 clips en los lados** y, en «Holgura de los clips», prueba 0,2 y luego 0,5 (con la bisagra, la tapa sale cerrada) | Con 0,5 el gancho queda más delgado por dentro y más separado de la pared; al enfocar el cuadro sale una flecha con la holgura, a la altura del gancho |
| CAJ.PK2.2 | Con los clips, pon «Chaflán de entrada del gancho» en 0,6 (y luego 0) | El gancho gana una rampa de tres escalones en la punta, del lado de la pared (la que toca el resalte al cerrar); con 0 vuelve a ser un bloque; la flecha sale en la punta del gancho. Imprime la tapa y cierra: encaja sin forzar |
| CAJ.PK11.1 | Caja con tapa › **Clips: 2 clips en los lados**, con la bisagra, y mira un clip de cerca (con el cuadro de Medir o girando la vista) | El brazo es más grueso junto a la tapa que en la punta; el rincón entre el brazo y la tapa es un arco, no una esquina viva; el gancho tiene la cara que mira a la tapa inclinada a 45° |
| CAJ.PK11.2 | Con «Tipo de clips» en **Desmontables** (de fábrica), mira la punta de cada brazo | Cada brazo lleva por fuera una cuña (plana arriba, a 45° abajo) de unos 2 mm; imprime la caja y la tapa: cierra con un clic y se suelta tirando de la pestaña con el dedo o haciendo palanca con una uña, sin romperse |
| CAJ.PK11.3 | Cambia «Tipo de clips» a **Fijos** | Desaparecen las pestañas y el gancho tiene la cara recta (90°); la raíz sigue redondeada y el brazo en cuña. Agarra más: casi no se suelta a mano |
| CAJ.PK11.4 | Pon «Largo de los clips» en 5 (intenta bajarlo) y luego en 6, 8 y 12 | El mínimo es 6; con más largo el clip flexa con menos esfuerzo (con 8 mm la deformación calculada es ~2 %). Comprueba que con cada largo el gancho queda bajo el resalte al cerrar |
| CAJ.PK11.5 | Caja con tapa › cierre **Tornillos**, «Medidas a mano»: poste 5 y agujero 3,5; en la bisagra, nudillos de 5 y pasador 3,5; en un Llavero, anilla 8 y agujero 6,5; en un Bote rectangular, pared 2 y hondo de la guía 1,4 | Cada una da un mensaje en español que dice qué pared queda fina (menos de 1,2 mm; 0,8 en la guía) y qué cambiar; con los valores de fábrica vuelve a generar |

### 4.2b Bote con tapa y redondeo del fondo (`BOT`)

Código: **BOT**. Imprime con tu impresora: la holgura de ajuste por defecto (0,3 mm) es solo un punto de partida.

| ID | Haz esto | Debe pasar |
|---|---|---|
| BOT.1 | Herramientas › **Bote con tapa** | Un bote redondo con cuello roscado y su tapa (un vaso) al lado; el formulario pide Forma, medidas, tapa y ajuste, y cierre |
| BOT.2 | Cambia «Forma» a Rectangular | Desaparecen el diámetro y el cierre; salen ancho, fondo, radio de esquinas, hondo de la guía y labio |
| BOT.3 | Forma redonda, «Cierre» Bayoneta | Salen los campos de los pines y el cuello, y desaparecen los de la rosca; el bote lleva cuatro pines y la tapa una guía redonda con cuatro entradas |
| BOT.4 | Imprime bote y tapa de rosca y enrosca la tapa | Entra y gira sin forzar; si queda dura sube la «Holgura de ajuste» (0,4), si baila bájala |
| BOT.5 | Imprime la de bayoneta: alinea los pines con las entradas, empuja y gira | Entra, gira y queda retenida; al volver a alinear sale |
| BOT.6 | Imprime la rectangular y mete la tapa por delante | Entra por la ranura de delante, desliza por las guías y topa con la pared de atrás; levantada no sale |
| BOT.7 | Cambia «Holgura de ajuste» y mira la tapa | La tapa cambia en las tres formas (el hueco es más ancho con más holgura) |
| BOT.8 | Forma redonda: «Redondeo del fondo por dentro» a 4 y mira un corte (Sólido › Sección) | La unión de la pared con el fondo es un arco, no una esquina viva; con 0 vuelve la esquina |
| CAJ.7 | Caja con tapa, forma Redonda: mira el campo «Redondeo del fondo por dentro» | Sale solo con la forma redonda (2 mm por defecto); la caja rectangular no lo muestra |

### 4.3 Letrero o llavero

Código: **LET**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| LET.1 | Herramientas › **Letrero o llavero** | Se ve una placa con «Nufio» en relieve |
| LET.2 | Escribe otro texto, cambia la fuente y el tamaño | Las letras y la placa se actualizan (la placa se ajusta al texto) |
| LET.3 | Cambia «Tipo» a Llavero | Aparece la anilla con su agujero a la izquierda y los campos de la anilla |
| LET.4 | Cambia «Texto» a Grabado | Las letras quedan hundidas en la placa (un solo cuerpo) |
| LET.5 | Prueba letras con hueco (O, A, B, 8) | El hueco queda libre, no se rellena |
| LET.6 | Aceptar | Navegador: «Placa» y «Texto» en el componente; el historial tiene el sketch «…: letras» y sus operaciones |
| LET.7 | Cambia «Texto» a «En relieve (otro cuerpo)», acepta e imprime con el texto en otro color | El cuerpo «Texto» se asigna a otro filamento sin tocar la placa |
| LET.8 | Por defecto («En relieve (un solo cuerpo)») acepta | Navegador: un solo cuerpo «Placa» en el componente; el texto está unido a la placa, sin juntas visibles |
| LET.9 | Igual con «Tipo» Llavero | Placa, texto y anilla (con su agujero) son un solo cuerpo; mover o girar lo lleva todo junto |
| LET.10 | Reabre el letrero (doble clic en una operación) y cambia el grosor, el relieve o el modo | Se rehace en su sitio; Ctrl+Z lo deshace de una vez; un diseño guardado antes sigue abriendo con su modo |
| LET.PK2.1 | Letrero con dos líneas: mira «Interlineado (%)» (100 de fábrica) y pon 150 y luego 60 | Las líneas se separan o se juntan en proporción al tamaño del texto (100 % = línea normal, 1,2 veces el tamaño); la flecha mide de una línea base a la siguiente |
| LET.PK2.2 | Abre un diseño de letrero guardado antes de este cambio (con espacio entre líneas en mm) | Las líneas están igual de separadas que antes (no se mueve nada al abrirlo) |

### 4.4 Par de engranajes

Código: **PAR**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| PAR.1 | Herramientas › **Par de engranajes** | Se ven dos ruedas (12 y 24 dientes) con los dientes encajados, sin tocarse; el panel dice la relación 12:24 y la distancia 36,15 mm |
| PAR.2 | Cambia los dientes (por ejemplo 15 y 30) y el módulo | Las ruedas se recolocan solas a la nueva distancia y siguen encajadas |
| PAR.3 | Pon un ángulo de hélice de 15° | Las dos ruedas llevan la hélice en sentido contrario |
| PAR.4 | Aceptar y abrir Sólido › Parámetros | `modulo`, `dientes_1`, `dientes_2`… y `giro_rueda_2` (calculado); al cambiar un parámetro, todo se recalcula |
| PAR.5 | Imprime las dos ruedas con sus ejes | Giran juntas sin atascarse con el juego de 0,15 mm (subirlo a 0,25 si rozan) |
| PAR.6 | Haz doble clic en «Engranaje: rueda 2» del historial | Se abre su panel con Posición X, Giro inicial y los demás campos ligados |
| PAR.7 | Herramientas › **Engranaje interno** | Se ve una corona (aro con los dientes hacia dentro, 36 dientes) y un piñón de 12 dientes dentro, tocando por el lado derecho, con los dientes encajados y sin solaparse; el panel dice 12:36 y distancia 23,85 mm |
| PAR.8 | Pon 30 dientes al piñón | El panel avisa «con menos de 8 dientes de diferencia los dientes se estorban» |
| PAR.9 | Con el piñón de 12: corta una sección (Inspeccionar) o mira de cerca el engrane | Los dientes del piñón entran en los huecos de la corona sin atravesarla |
| PAR.10 | Aceptar, abrir Sólido › Parámetros y cambiar `dientes_corona` a 48 | La corona crece y el piñón se recoloca a la nueva distancia; Ctrl+Z deshace todo de una vez |
| PAR.11 | Doble clic en «Engranaje: corona» del historial | Se abre el panel del Engranaje con Tipo «Interno (corona)» y el campo «Aro»; al cambiar el aro, el grosor exterior cambia |
| PAR.12 | Imprime la corona y el piñón | El piñón gira dentro de la corona sin atascarse con el juego de 0,15 mm (0,25 si roza) |
| PAR.13 | Herramientas › **Cremallera** | Se ve una barra dentada (10 dientes) debajo de una rueda de 20 dientes; un diente de la rueda cae en un hueco de la barra, sin tocarse; el panel dice cuánto avanza la barra por vuelta (125,66 mm) |
| PAR.14 | Cambia los dientes de la rueda a 21 y el módulo a 3 | La barra se recoloca y sigue engranando (un diente de la rueda sobre un hueco de la barra) |
| PAR.15 | Pon el ángulo de presión en 30° y luego intenta 35° | Con 30° sale la barra con dientes finos; el campo no pasa de 30° |
| PAR.16 | Aceptar, guardar y reabrir el archivo | La cremallera y la rueda vuelven igual; doble clic en «Engranaje: cremallera» muestra Tipo «Cremallera» y el grosor de la base |
| PAR.17 | Abre un diseño guardado antes de este cambio (con un par de engranajes) | Las ruedas siguen siendo exteriores y se ven igual |
| PAR.18 | Sólido › **Engranaje** (20 dientes, módulo 2): pon «Chaflán de la base» en 0,2 | La vista previa se rehace sin error y, de cerca, el borde de la cara de abajo (la que queda sobre la cama) tiene un chaflán pequeño en el contorno de los dientes y **no** en el agujero central. Con una medida grande (0,5 o más) o en algunas medidas sueltas sale un aviso en español («prueba con otra cercana»); con hélice distinta de 0 también avisa |
| PAR.19 | Pon «Juego del diente» en 0,2 y compara con 0 (Inspeccionar › Medir el grueso de un diente, o a ojo) | Los dientes quedan más delgados; el diámetro exterior no cambia. Con la corona y la cremallera pasa igual. Imprime dos ruedas con juego 0,2 en cada una: engranan sin atascarse sin separar los ejes |
| PAR.20 | Aceptar, guardar y reabrir; luego un diseño anterior | Los dos campos vuelven con su valor; un diseño viejo abre con juego 0 y chaflán 0 |
| PAR.21 | Herramientas › **Par de engranajes**: pon «Adelgazar el diente» en 0,2; luego prueba «Engranaje interno» y «Cremallera» | Los dientes de las ruedas (y de la barra o la corona) quedan más delgados y los ejes no se mueven; el parámetro `adelgazar` aparece en Sólido › Parámetros |
| PAR.22 | En los mismos tres generadores pon «Chaflán de la base» en 0,2 (con hélice 0) | Se achaflana la cara de abajo de cada pieza. Si sale el aviso «prueba con otra cercana», prueba 0,18 o 0,25 y anota los dientes y la medida |
| PAR.23 | Sólido › Engranaje: pon un ángulo de hélice de 20° y marca «Espina de pescado (doble hélice)» | La rueda sale con la hélice en V: la mitad de abajo gira hacia un lado y la de arriba hacia el otro, y las dos tapas quedan alineadas. Sin ángulo de hélice sale un aviso en español |
| PAR.24 | Herramientas › Par de engranajes: hélice de 15° y «Dientes helicoidales» = Espina de pescado | Las dos ruedas salen en espina de pescado y engranan; guarda, reabre y la opción sigue marcada |
| PAR.25 | Imprime una rueda en espina de pescado y haz girar el par a mano | Giran juntas sin empuje lateral (la rueda no se corre hacia un lado) |
| PAR.26 | Herramienta Engranaje con 8 dientes: pulsa «Usar la recomendada» | La corrección sube (≈0,4) y el diente se ve más grueso y menos puntiagudo que con 0; guarda y reabre: conserva la corrección |
| PAR.27 | Generador «Par de engranajes» con 10 dientes en la rueda 1 y 30 en la 2 | La rueda 1 sale más gruesa de diente (corrección) y la 2 más delgada; los ejes siguen a la distancia de siempre y las ruedas giran sin chocar |
| PAR.28 | Coloca un Engranaje de módulo 2 y, tocándolo, otro de módulo 3 | El panel del segundo muestra «⚠ No engranará bien con un engranaje cercano: el módulo…»; con el mismo módulo y presión desaparece el aviso |
| PAR.29 | Herramientas › **Tornillo sin fin y rueda** con los valores de fábrica (módulo 2, 1 entrada, 30 dientes) | Salen dos cuerpos: la rueda (helicoidal) y el tornillo, con los ejes a 90°; el tornillo cruza por el lado, a media altura de la rueda; el resumen da «Reducción 30:1» y el ángulo de avance (5,7°) |
| PAR.30 | Gira a mano el tornillo en un visor o con «Mover y girar» (o imprímelos) | Los filetes caen en los huecos de la rueda sin chocar; al cambiar a «A izquierdas» la rueda también cambia de sentido y siguen encajando |
| PAR.31 | Pon 3 entradas y diámetro 14 | El avance sube (≈23°), la reducción baja a 10:1 y el resumen ya no dice «autobloqueante» |
| PAR.32 | Herramientas › **Engranajes cónicos** con 15 y 30 dientes | Salen el piñón (eje vertical) y la corona (de lado) tocándose en un punto; los conos comparten el vértice; los dientes encajan sin chocar |
| PAR.33 | Pon «Ancho de cara» 60 en los cónicos | La herramienta avisa de que el ancho de cara es demasiado grande y da el máximo recomendado |
| PAR.34 | Sólido › Engranaje: abre la lista «Tipo» y recorre las cinco opciones | Cada tipo enseña solo sus campos (Tornillo sin fin: Entradas, Largo, Diámetro, Hélice a izquierdas; Cónico: Dientes de la rueda pareja y Ancho de cara; Cremallera e Interno: Aro o base) |
| PAR.35 | Engranaje exterior con ángulo de hélice 20° y la casilla «Espina de pescado»: pon un surco central de 1 | Aparece un surco anular en el medio, del ancho pedido, que llega hasta la raíz de los dientes y no parte la rueda |
| PAR.36 | Sólido › Engranaje: pon un ancho de cara imposible en el tipo Cónico (60) | El mensaje rojo de abajo dice el problema **y el cuadro del ancho se marca con borde rojo**; al corregirlo, el borde vuelve a la normalidad. Con un ángulo y una longitud que no son congruentes, se marcan los dos |
| PAR.37 | Sólido › Engranaje: cambia entre Exterior, Interno, Cremallera, Tornillo sin fin y Cónico | Cada tipo parte de sus valores de fábrica (Cónico: 15 dientes, pareja de 30, ancho de cara 8). El botón **«Valores por defecto de este tipo»** (bajo la lista «Tipo») los vuelve a poner cuando quieras |
| PAR.38 | En Engranaje exterior marca «Espina de pescado» con la hélice en 0 | Se pone sola una hélice de 20°; abajo sale un **aviso naranja** y el cuadro de la hélice se marca con borde naranja; al cambiarlo a mano, el aviso desaparece. Lo mismo en el Par de engranajes con «Espina de pescado» |
| PAR.39 | Clic derecho corto en la vista (sin arrastrar) y, con el menú radial abierto, clic derecho o izquierdo dentro del anillo; luego mueve el ratón | El menú actúa (o se cierra con el centro) y la vista **no se queda girando ni desplazando** al mover el ratón. Pulsar fuera del anillo lo cierra. Si giras con el clic izquierdo y tocas el derecho, no se abre el menú |
| PAR.40 | Sólido › Engranaje con tipo **Interno (corona)** y hélice de 20°; luego con «Espina de pescado». Lo mismo con tipo **Cremallera** | La corona sale con los dientes inclinados (o en «V») y la cremallera también; los campos «Ángulo de hélice» y «Espina de pescado» aparecen en esos dos tipos |
| PAR.41 | Herramientas › **Engranaje interno** y **Cremallera**: pon un ángulo de hélice de 20° y «Espina de pescado» | Las dos piezas de cada generador salen con la hélice, del mismo sentido (en el interno y en la cremallera engranan con el mismo ángulo y signo), y encajan sin chocar. Con espina y sin ángulo, se pone 20° y avisa en naranja |
| PAR.42 | Crea dos «Par de engranajes» seguidos y mira el Navegador | Salen **«Par de engranajes 1»** con «Engranaje 1» y «Engranaje 2» dentro, y **«Par de engranajes 2»** con los suyos; lo mismo con la Lightbox («Lightbox 1» con «Caja» y «Tapa»), la Caja con tapa, el Letrero, el Tornillo sin fin y rueda, etc. |
| PAR.44 | Par de engranajes › **Dientes helicoidales: Espina de pescado**, hélice 20°, y en «Ajustes de impresión» **Surco central** `1` | Cada rueda lleva un surco de 1 mm en el medio, entre la raíz y la cabeza de los dientes, donde se juntan las dos mitades; con «Una hélice» el surco no cuenta |
| PAR.45 | Lo mismo con **Engranaje interno** (la corona) y con **Cremallera** | En la corona, un anillo ranurado a media altura sobre los dientes; en la barra, una ranura a lo largo de todos los dientes, a media altura. Ninguno se parte en dos piezas |
| PAR.46 | Par de engranajes › **Colocación de las ruedas: Separadas, para imprimir** | La rueda 2 queda al lado de la 1, sin tocarla (unos 5 mm entre las puntas); con «Engranadas» vuelven a encajar |
| ENG.1 | Herramientas › **Engranaje interno** con **piñón de 11 dientes**, corona de 40 (el resto por defecto) y mira el piñón de cerca | El piñón sale más grueso y sin socavar (con 12 dientes, el diente no se ve «cortado» en la raíz) y engrana con la corona sin pisarla al girar la vista de un lado a otro; la distancia entre ejes sigue siendo `módulo·(40 − 11)/2` menos el juego |
| ENG.2 | Lo mismo con piñón de 20 dientes | Sale como antes (sin corrección): el cuerpo no cambia |
| ENG.3 | Engranaje interno con piñón de 10 y corona de 14 | El resumen de arriba avisa de que hay que dejar al menos 9 dientes de diferencia; pon 25 y el aviso desaparece |
| ENG.4 | Herramientas › **Cremallera** con rueda de **10 u 11 dientes** | La rueda sale con corrección y la barra queda un poco más lejos del centro que `módulo·dientes/2` (x·módulo); el diente de la rueda cae en un hueco de la barra sin tocarla |
| ENG.5 | Sólido › **Engranaje**, tipo **Interno**: abre el panel | Aparece «Corrección de perfil (x)»; pon 0,3: el hueco de la corona se ensancha y el aro crece 0,3·módulo hacia fuera |
| ENG.6 | Con un piñón exterior de 12 dientes puesto y otra corona de 15 dientes colocada alrededor (tipo Interno), módulo y ángulo iguales | El panel avisa «No engranará bien…: la corona tiene solo 3 dientes más que el piñón y con ese piñón hacen falta al menos 8»; con 40 dientes no avisa |
| ENG.7 | Sólido › Engranaje con **ángulo de hélice 20°** y 80 dientes; cambia los dientes de 20 a 80 | La vista previa tarda alrededor de la mitad que antes; al aceptar, el engranaje se ve igual y se pueden elegir sus caras (flancos, cabeza, raíz) |
| ENG.8 | Sólido › **Engranaje**: al abrir, mira la vista | Sale una flecha naranja como la de Extruir, sobre el eje del engranaje, con la punta en el ancho (10 mm) |
| ENG.9 | Arrastra la flecha del Engranaje hacia fuera, luego hacia el otro lado del plano; suelta y acepta; luego Ctrl+Z | El cuadro «Ancho (±)» sigue al cursor en décimas; al cruzar el plano el ancho pasa a negativo y el engranaje crece hacia el otro lado; la vista previa se rehace al soltar (no a cada paso como en Extruir, a propósito: un engranaje tarda en calcularse); un solo Ctrl+Z quita el engranaje. Cambia la posición X/Y o elige una cara: la flecha se mueve con la pieza |
| ROS.1 | Sólido › **Rosca** (cuerpo nuevo): al abrir, mira la vista; arrastra la flecha hasta pasar el plano; suelta | Misma flecha naranja que en Extruir en el eje de la rosca con la punta en el largo; el cuadro «Largo (±)» la sigue en décimas y cambia de signo al cruzar el plano; la vista previa se calcula al soltar (no a cada paso como en Extruir, a propósito: una rosca tarda en calcularse) |
| ROS.2 | Con una cara plana elegida y «Altura Z» distinta de 0, y luego con una cara cilíndrica (agujero) | La flecha sale de la altura Z sobre la normal de la cara; con la cara cilíndrica elegida no hay flecha. Aceptar y Ctrl+Z: un solo paso |
| PAR.43 | Crea con las herramientas sueltas una Caja, un Cilindro, una Extrusión y un Engranaje | Los cuerpos se llaman «Caja 1», «Cilindro 1», «Extrusión 1», «Engranaje 1» (en lugar de «Cuerpo1», «Cuerpo2»…), y la segunda caja «Caja 2» |
| GEN.31 | Sketch › **Importar DXF o SVG…** y elige un SVG con un logotipo hecho de trazados (con curvas) | El dibujo aparece en el primer cuadrante, con el tamaño en mm del archivo y el eje Y hacia arriba; las curvas son splines; el mensaje dice cuántas entidades y qué se omitió (texto, imágenes) |
| GEN.32 | Con ese dibujo cerrado: Extruir | Sale el sólido con la forma del logotipo; un SVG con esquinas redondeadas o círculos sale con arcos y círculos reales |
| GEN.33 | Crea una caja y un cilindro; Exportar › formato **3MF** y ábrelo en Bambu Studio u Orca Slicer | Salen dos objetos con sus nombres y un filamento de color cada uno, sin avisos de malla abierta; se puede asignar otro filamento a cada cuerpo |
| GEN.34 | Herramientas › **Letrero o llavero**: escribe dos líneas (Intro) y cambia la alineación | El texto sale en dos líneas, centrado, a la izquierda o a la derecha según elijas; «Interlineado (%)» las separa más; la vista previa se actualiza al escribir |
| GEN.35 | Herramientas › **Lightbox** con «Canal para tira LED» y una tira de 10 mm | Aparece un muro bajo dentro de la caja, a 10 mm de las paredes, que deja un canal para la tira; con una tira demasiado ancha el formulario avisa |
| GEN.36 | Herramientas › **Caja con tapa**: 2 divisiones, patas, 5 ranuras de ventilación y «Cierre: Tornillos» con M4 | Dos paredes parten la caja; cuatro patas salen por debajo; la tapa lleva 5 ranuras; los postes y agujeros son los de M4 (poste 10, roscar 3,3, tapa 4,5) |
| GEN.37 | Abre el programa con un diseño nuevo y vacío | Sale la tarjeta **«Empieza un diseño»** sobre el lienzo con los comandos a un clic; desaparece al abrir una herramienta y vuelve si se cancela; «×» la cierra; con «No mostrar más» no vuelve a salir |
| GEN.38 | Exportar un engranaje con calidad **Baja** y luego **Alta** | La revisión de abajo avisa con calidad baja de que la malla se aparta del volumen del sólido (más del 2 %) y con alta ya no |
| PAR.PK2.1 | Par de engranajes: enfoca «Juego entre dientes» | Sale una flecha en el eje de la rueda 2, a lo largo de la línea de ejes, que mide el juego (0,15 mm) |
| PAR.PK2.2 | Enfoca «Ángulo de presión» y luego «Ángulo de hélice» | Sale un arco: el de presión en el punto primitivo de la rueda 1 (entre la tangente y la línea de acción), el de hélice entre el eje de la rueda y el diente; los dos crecen al subir el valor |

### 4.5 Todos los generadores: reabrir, recordar y restablecer

Código: **GRE**.

| ID | Haz esto | Debe pasar |
|---|---|---|
| GRE.1 | Con el Lightbox ya aceptado, clic derecho en cualquiera de sus operaciones del historial › **Reabrir «Lightbox»…** | Se abre el formulario con las **mismas respuestas** con que se generó; la vista previa sustituye al diseño anterior (no se ve duplicado) |
| GRE.2 | Cambia solo medidas (Pared, Ancho…) y acepta | El diseño cambia **en su sitio**: las operaciones conservan su nombre y su orden, los cuerpos conservan sus nombres y el componente; los parámetros cambian de valor; Ctrl+Z lo devuelve todo |
| GRE.3 | Reabre y cambia algo que añade operaciones (por ejemplo «Agujero del cable» de 0 a 6) | Se rehace el grupo entero en el mismo sitio del historial; Ctrl+Z / Ctrl+Y funcionan |
| GRE.4 | Antes de reabrir, añade un Patrón o Redondeo sobre un cuerpo del generador y reabre cambiando algo que añade operaciones | Aviso en la barra de estado explicando que otra operación depende de las actuales; el formulario sigue abierto. Con cambios que no alteran la estructura sí se aplica |
| GRE.5 | Guarda, cierra y abre; reabre el generador | Sigue disponible con las respuestas de antes (también en el Letrero, el Par de engranajes y la Caja con tapa) |
| GRE.6 | Deja el ratón sobre un campo de un formulario de generador | Sale un tooltip con la explicación del campo (no hay texto fijo bajo el campo) |
| GRE.7 | Genera un Lightbox cambiando medidas, acepta; abre de nuevo Lightbox (o Caja con tapa, etc. con el suyo) | El formulario nuevo parte de las **últimas respuestas aceptadas** de ese generador; cada generador recuerda las suyas; al reabrir uno ya hecho (GRE.1) manda lo guardado en ese diseño |
| GRE.8 | Abre un generador (Caja con tapa, Lightbox, Letrero), cambia varios valores y acepta; abre el mismo generador otra vez | El formulario parte de lo último que aceptaste |
| GRE.9 | Pulsa **Restablecer valores** (al final del formulario) | Todas las respuestas vuelven a las de fábrica y la vista previa se actualiza |
| GRE.10 | Cancela, y abre el generador otra vez | Parte de los valores de fábrica (se olvidó lo recordado) |
| GEN.39 | Con una caja de 60 × 60 × 60 en el origen, abre **Caja con tapa** (o Lightbox, Par de engranajes…) con los valores de fábrica | La vista previa sale **a la derecha** de tu caja, sin tocarla (X de lo generado mayor que el borde de tu caja más 10 mm), y el formulario dice «Colocado en X = … mm para no pisar lo que ya hay» (el texto puede aparecer tras la primera edición) |
| GEN.40 | Acepta y mira el volumen de tu caja (Medir o propiedades del cuerpo); luego Ctrl+Z y Ctrl+Y | Tu caja conserva su volumen exacto (216 000 mm³): el hueco que corta el generador solo afecta a lo generado; deshacer quita lo generado y rehacer lo pone en el mismo sitio |
| GEN.41 | Guarda, cierra y abre el archivo; reabre el generador (clic derecho › Reabrir…) | La pieza sigue en el mismo sitio (no salta al origen ni más lejos); cambiar una medida la rehace allí. Con el diseño **vacío**, o con cuerpos que no pisan el origen (por ejemplo, a 500 mm), el generador sale en el origen como siempre y el formulario no dice nada |

---

### 4.6 Familias de herramientas y largo de la cremallera (`CRE`)

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| CRE.1 | Abre la pestaña **HERRAMIENTAS** y el menú **Herramientas** | Las herramientas salen en **tres grupos**: **CAJAS** (Lightbox, Caja con tapa), **LETREROS** (Letrero o llavero) y **ENGRANAJES** (Par de engranajes, Engranaje interno, Cremallera); el menú tiene un título por familia |
| CRE.2 | Herramientas › Cremallera: mira las preguntas | Hay «**Largo de la barra**» (Por número de dientes / Largo exacto / Largo con dientes completos); con «Por número de dientes» se ven los dientes, como antes |
| CRE.3 | Elige «**Largo exacto**»; escribe 100 y acepta | Aparece «Largo exacto de la barra» (y se ocultan los dientes); la barra mide **justo 100 mm** (compruébalo con Medir) y el último diente sale cortado; el resumen dice los dientes y que el último va cortado |
| CRE.4 | Repite con 77,7 y con 40 | Siempre mide lo pedido; la barra y la rueda siguen engranando bien (el hueco bajo la rueda) |
| CRE.5 | Elige «**Largo con dientes completos**» con 100 mm | La barra se ajusta al entero de dientes más cercano (16 dientes, 100,5 mm con módulo 2) y el último diente sale entero |
| CRE.6 | Con el diseño hecho, en Sólido › Parámetros cambia `largo` | La barra se rehace con el largo nuevo (los dientes se recalculan solos) |
| CRE.7 | Guarda, cierra, abre; clic derecho en la cremallera › Reabrir | El largo y el modo siguen puestos; un diseño de cremallera **hecho antes de este cambio** se reabre por dientes, igual que estaba |
| CRE.8 | Pon un largo mayor que el que cabe (módulo 20 y largo 2000: más de 300 dientes) | El panel avisa con un mensaje claro, sin cerrar nada |

## 5. Pruebas automáticas y transversales

### 5.1 Prueba automática de la interfaz

No hace falta tocar nada: abre la ventana real, recorre las herramientas y los generadores y escribe un informe.

```
NufioCAD.exe --prueba-interfaz [--informe ruta.txt] [--umbral-ms 20000]
```

Variables de entorno útiles al depurar la prueba: `NUF_PRUEBA_SOLO=<texto>` (solo los pasos cuyo nombre lo contiene), `NUF_PRUEBA_PILA_MS=<ms>` (desde cuántos ms de parada se anota la pila, por defecto 1000) y `NUF_PRUEBA_CAPTURAS=<carpeta>` (guarda la captura de la vista previa translúcida).

- Abre cada generador (Lightbox, Caja con tapa, Letrero o llavero, Par de engranajes), cambia un valor, acepta y deshace; hace lo mismo con Rosca, Engranaje, Caja y Cilindro; cancela una herramienta; cambia las unidades a cm y vuelve a mm; activa y desactiva Sección y Medir con un cuerpo; cambia el diámetro de un cilindro con una rosca cortante encima (debe volver al instante y calcular en segundo plano); y comprueba que al final no queda nada.
- **Pasos de medición de fluidez (Fase 13, F1):** reproducen lo que hoy se hace en el hilo de la interfaz y puede tardar: exportar STL/OBJ/STEP y contar triángulos de una pieza con rosca; abrir el diálogo de Exportar con 5 cuerpos, marcar y desmarcar y cambiar la calidad; importar un STEP con un engranaje; medir caras de una rosca; recargar la pantalla de inicio con 10 recientes; y un patrón lineal de 50 copias. No fallan por tiempo (solo por el umbral): las llamadas de más de 100 ms salen en el informe con su duración y sirven de línea base para comprobar cada rama de la Fase 13 (ver [`auditoria-3-fluidez.md`](auditorias/auditoria-3-fluidez.md)).
- Falla si algo no se abre o no se cierra, si deshacer deja restos, o si la interfaz se para más del umbral (por defecto 20 s: en Debug OpenCASCADE es lento).
- El informe (por defecto `%TEMP%\NufioCAD-prueba-interfaz.txt`) dice la parada más larga de cada paso y qué la provocó, y, si hubo paradas de más de un segundo, **dónde estaba el programa** (la pila de llamadas).
- Usa ajustes y carpetas propios (no toca tus ajustes, tus recientes ni las copias de recuperación). Devuelve 0 si todo va bien.

### 5.4 Vigilante de paradas (`NUF_VIGILANTE`)

Para encontrar, **usando la aplicación de verdad**, lo que deja la ventana congelada. Un hilo aparte mira si la interfaz sigue dando señales de vida; si se queda parada más de 200 ms anota cuánto duró y, en Windows, dónde estaba (la pila de llamadas).

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| VIG.1 | En PowerShell: `$env:NUF_VIGILANTE = 1; .\NufioCAD.exe` (en Linux: `NUF_VIGILANTE=1 ./NufioCAD`) | La aplicación abre y se usa igual que siempre, sin notar el vigilante |
| VIG.2 | Trabaja unos minutos con lo más pesado: exportar un STL de una pieza con rosca, abrir **Exportar** con varios cuerpos y marcar y desmarcar, importar un STEP, **Medir** sobre una rosca, abrir un generador con texto. Cierra la aplicación | Cierra con normalidad |
| VIG.3 | Abre `%APPDATA%\NufioCAD\NufioCAD\cierres\paradas.txt` | Hay una línea `=== Sesión … · umbral 200 ms ===` y, por cada parada, la hora, `parada de N ms` y (Windows) las funciones donde estaba. Las paradas que tú notaste aparecen |
| VIG.4 | Repite con `$env:NUF_VIGILANTE = 500` | La sesión dice `umbral 500 ms` y solo salen las paradas de medio segundo o más |
| VIG.5 | Abre la aplicación **sin** la variable | No se escribe nada nuevo en `paradas.txt` |

El informe se acumula entre sesiones; bórralo cuando quieras empezar de cero. Mientras se arrastra o se redimensiona la ventana, Windows puede retrasar un instante los eventos y salir alguna parada falsa y corta.

### 5.5 Llamadas en segundo plano: exportar, importar, medir, recuperar (`FLU`)

Fase 13, F2. Todas estas acciones ya no deben dejar la ventana sin responder. Usa una pieza con rosca (Sólido › Rosca sobre un cilindro) o un engranaje de muchos dientes para que tarden.

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| FLU.1 | Archivo › Exportar, STL, calidad Alta; mientras escribe, gira la vista y mueve el ratón | La ventana responde; la barra dice «Exportando a …» y al terminar «Exportado a …». El archivo abre bien en el slicer |
| FLU.2 | Lanza una exportación y, sin esperar, otra | La segunda dice «Ya se está exportando; espera a que termine» |
| FLU.3 | Abre Exportar con varios cuerpos; marca y desmarca cuerpos y cambia la calidad (Baja, Media, Alta) | Aparece «Contando los triángulos…» y luego «Unos N triángulos». Marcar y desmarcar no congela el diálogo; repetir una combinación ya contada es instantáneo |
| FLU.4 | En Archivo › Imprimir, cambia la boquilla o la cama | «Revisando la pieza para imprimir…» y después el resultado, sin congelar |
| FLU.5 | Archivo › Imprimir con un slicer configurado | «Preparando el STL para el slicer…» y luego se abre el slicer con el archivo |
| FLU.6 | Importa un STEP grande (de otro programa); mientras importa, mueve la vista | La ventana responde y dice «Importando …»; al terminar aparece la ficha «Importación» y el cuerpo, igual que antes |
| FLU.7 | Importa un STEP y, antes de que termine, abre otro diseño (Archivo › Nuevo o Abrir) | Al terminar avisa «Se descartó la importación…» y no añade nada al diseño nuevo. Otra prueba: con un sketch abierto al terminar, avisa que lo cierres y vuelvas a importar |
| FLU.8 | Sólido › Medir; elige una cara de una rosca y luego otra, rápido | El panel dice «midiendo…» y luego el resultado de la **última** selección; no se cuelga |
| FLU.9 | `NUF_RECOVERY_SECONDS=5`, abre un diseño con un STEP importado grande, edita algo y espera varios ciclos | No hay tirón cada 5 s. Mata el proceso: al abrir ofrece restaurar. Con un cierre normal no queda ninguna copia en `recuperacion` |
| FLU.10 | Guarda 10 diseños distintos y reinicia con la pantalla de inicio | La lista sale al instante (con «Cargando…») y las miniaturas aparecen de una en una |
| FLU.11 | Con OneDrive «archivos a petición», que un reciente esté solo en la nube | Sale como «Solo en la nube» y no se descarga para dibujar la lista |

### 5.6 Dibujo en segundo plano: mallas, vista previa y generadores (`FLU`, continuación)

Fase 13, F3. Los cuerpos nuevos ya no se dibujan hasta tener su malla (se prepara aparte): mientras tanto se sigue viendo lo anterior, y la ventana responde. Usa un par de engranajes, una rosca o un patrón de muchas copias.

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| FLU.12 | Herramientas › Par de engranajes (o Engranaje interno); cambia el módulo o el número de dientes varias veces seguidas | La ventana responde (se puede girar la vista); la vista previa azul se actualiza al terminar de calcular, sin parpadear ni mostrar piezas a medias |
| FLU.13 | Abre un generador con la vista vacía | La vista previa **queda encuadrada** (se ve entera, sin salirse por los bordes), igual que antes |
| FLU.14 | Abre un diseño guardado con varias piezas; con el diseño ya abierto, Archivo › Abrir otro | Tras abrirlo, la vista queda **encuadrada** sobre todas las piezas |
| FLU.15 | Extruir (o Agujero) en modo «Cortar» sobre una pieza; cambia la distancia | El volumen que se quita aparece en **rojo translúcido** poco después del cuerpo, sin congelar la ventana; al aceptar sale lo mismo que se veía |
| FLU.16 | Letrero o llavero: cambia el texto y la fuente; acepta | El diseño aceptado es idéntico a la vista previa; aceptar no tarda más que antes (la receta de la vista previa se reutiliza) |
| FLU.17 | Con piezas ya hechas (una caja, un cilindro, un engranaje), compara el aspecto con la versión anterior (`develop`) | Mismo sombreado, **misma línea de borde entre cada par de caras** (también en los cilindros) y misma suavidad de curvas; las roscas igual de lisas |

Si la vista previa de una herramienta tarda más de 150 ms en dibujarse, en la barra de estado debe aparecer «Preparando el dibujo de la pieza…» y desaparecer al terminar; con piezas sencillas no debe parpadear.

### 5.7 Indicador de carga y cierre con trabajo en marcha (`FLU`, continuación)

Fase 13, F4. Mientras algo carga, la barra de estado se pone **ámbar** y gira un **spinner**; al terminar, vuelve al azul.

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| FLU.18 | Crea un cilindro y una rosca cortante encima; cambia el diámetro del cilindro | La barra de abajo se pone **ámbar** con un spinner girando en su parte derecha, y sobre la vista sale «Calculando…» con otro spinner. Al terminar todo vuelve al **azul** y los spinners desaparecen |
| FLU.19 | Exporta una pieza con rosca (Archivo › Exportar) | Mientras escribe, banner ámbar y spinner; al terminar, azul y el mensaje «Exportado a …» |
| FLU.20 | Importa un STEP grande | Lo mismo mientras importa |
| FLU.21 | Con un patrón de 50 copias recién agregado (tarda), cambia algo antes de que termine | El cálculo anterior se abandona; el banner sigue ámbar hasta que termina el último; nunca queda ámbar con todo parado |
| FLU.22 | Con una rosca larga calculándose (cilindro y rosca de largo 80), cierra la ventana | La ventana **desaparece al instante**; el proceso se va en un par de segundos como mucho (antes esperaba a que terminara la rosca) |
| FLU.23 | Edita varias veces seguidas el diámetro de un cilindro con una rosca encima | Solo vale el último; nunca se ve un resultado viejo después de uno nuevo |

Los colores: azul `#0B5CAD` en reposo y ámbar `#A85A00` mientras carga; el parpadeo al cambiar el mensaje se aclara con el color de cada estado. Si el spinner te molesta, es un indicador pequeño (16 px) y solo gira mientras se ve.

### 5.8 Calcular menos: patrones, nombres, refresco y arrastre del sketch (`FLU`, continuación)

Fase 13, F5. Estas pruebas buscan que lo de siempre siga igual (mismos resultados) y que ahora sea más rápido.

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| FLU.24 | Crea una caja y un **patrón lineal de 50 copias** (Sólido › Patrón), con una distancia mayor que la caja (separadas) y luego menor (solapadas) | Sale la misma pieza de siempre en ambos casos (las solapadas, unidas en una sola); tarda mucho menos que antes. Guárdalo, ábrelo y comprueba que un sketch sobre una cara de una copia sigue funcionando |
| FLU.25 | Une un cuerpo con varios que toca (extruir en «Unir» sobre dos cuerpos) | Quedan unidos como antes, con los nombres de las caras estables: un sketch sobre una de sus caras sigue enganchado tras editar una operación anterior |
| FLU.26 | Abre la aplicación y, **sin esperar**, abre el primer generador (Lightbox) | No hay parón al abrirlo (la búsqueda de fuentes se hace sola al abrir la ventana; la propia ventana puede tardar hasta un segundo más en quedar fluida nada más arrancar) |
| FLU.27 | Agrega un sketch, extruye, deshaz y rehaz varias veces | El navegador y el timeline se actualizan bien en cada paso y no queda nada a medias; con el cálculo en segundo plano, al terminar aparece el resultado y el navegador está al día |
| FLU.28 | En un sketch con muchas figuras (50 o más líneas cerradas formando regiones), arrastra un punto | El sombreado de las regiones se actualiza unas diez veces por segundo mientras arrastras y queda **exacto** al soltar; el arrastre no se siente más lento |

### 5.9 Memoria al exportar (`FLU`, continuación)

Fase 13, F6. Mismos archivos que antes, con menos memoria.

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| FLU.29 | Exporta a STL, OBJ y STEP una pieza con muchas curvas (un engranaje de 100 dientes helicoidal) en calidad **Alta**, mirando el uso de memoria en el Administrador de tareas | La exportación termina bien; los archivos abren en tu slicer, **cerrados, en mm y con el mismo aspecto que antes**; la memoria sube menos que antes |
| FLU.30 | Abre Exportar, elige calidad Alta con varios cuerpos y mira «Unos N triángulos» | El número sale igual que antes (misma cuenta) y el diálogo no se queda sin responder |

### 5.10 Recuperación con varias copias y archivo ya abierto (`REC`)

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| REC.1 | Con dos ventanas abiertas con trabajo sin guardar y distintos nombres, mata los dos procesos y abre NufioCAD | El aviso ofrece la copia más reciente y dice «Hay 1 copia más antigua» |
| REC.2 | Pulsa «Descartar» | Se borra solo esa copia y aparece el aviso de la otra; no se pierde ninguna |
| REC.3 | Con dos copias, pulsa «Restaurar», cierra sin guardar y reabre | La restaurada se abrió; la otra sigue ofreciéndose en la siguiente ejecución |
| REC.4 | Abre `x.nuf` en una ventana; abre otra instancia de NufioCAD y abre el mismo `x.nuf` | Avisa «“x.nuf” ya está abierto en otra ventana de NufioCAD» con «Abrir en solo lectura» y «Cancelar» |
| REC.5 | En REC.4 elige «Abrir en solo lectura» y pulsa Guardar | Se abre el diseño; Guardar pide un nombre nuevo (no pisa `x.nuf`) |
| REC.6 | Cierra la primera ventana y abre `x.nuf` desde la otra | Abre normal, sin aviso (el bloqueo se soltó) |
| REC.7 | Abre `x.nuf`, mata el proceso desde el Administrador de tareas y abre `x.nuf` de nuevo | Abre normal, sin aviso (el bloqueo de un proceso muerto se recupera solo) |
| REC.9 | Abre `x.nuf` en solo lectura (REC.5), mira el título; luego Guardar y elige el nombre `x.nuf` del archivo abierto en la otra ventana | El título dice «x (solo lectura)». Avisa «está abierto en otra ventana de NufioCAD: guarda con otro nombre o ciérralo allí» y no escribe |
| REC.10 | Restaura una copia cuyo original está abierto en otra ventana | Queda sin ruta y con «(solo lectura)» en el título; Guardar pide nombre |
| REC.8 | Abre `x.nuf` y, sin cerrarlo, usa Archivo › Nuevo; luego abre `x.nuf` en otra instancia | Abre normal: Nuevo soltó el bloqueo |

### 5.11 Varios diseños a la vez (pestañas, piezas 1 y 2: `PES`)

Los pasos automáticos son «Pestañas 1.1 … 1.8» y «Pestañas 2.1 … 2.6» de `--prueba-interfaz` (los corre quien integra). A mano:

| ID | Qué hacer | Qué debería pasar |
|---|---|---|
| PES.1 | Archivo › **Nueva pestaña** (Ctrl+T); en la primera haz una Caja y en la segunda un Cilindro | Cada pestaña tiene solo lo suyo; la segunda no hereda la caja. Las dos se ven fluidas |
| PES.2 | Deshaz en la primera | Solo cambia la primera; la pestaña de cada diseño tiene su «●» de «sin guardar» aparte |
| PES.3 | En la pestaña con diseño, Archivo › **Abrir…** y elige otro `.nuf` | Se abre en una pestaña nueva; el diseño de la primera sigue ahí, intacto |
| PES.4 | En una pestaña en blanco (recién abierta, sin nada), Abrir un `.nuf` | Se abre en esa misma pestaña (no sobra una pestaña vacía). Lo mismo al arrastrar un `.nuf` o con Recientes |
| PES.5 | Guarda `x.nuf` en la primera; en la segunda abre el mismo `x.nuf` (Abrir o Recientes) | Salta a la pestaña de la primera, sin pestaña nueva y sin aviso. (El aviso «ya está abierto en otra ventana» solo sale si lo tiene otra instancia de NufioCAD) |
| PES.6 | Con dos ventanas, esconde el Navegador en la primera y cierra la segunda; cierra y reabre el programa | El Navegador sigue escondido en las ventanas nuevas (la distribución es común y no la pisa quien cierra) |
| PES.7 | Con dos ventanas con trabajo sin guardar, espera un minuto, cierra la segunda diciendo «No guardar» y mata la primera desde el Administrador de tareas; reabre | Se ofrece la copia de la primera (la de la segunda se borró al cerrarla bien) |
| PES.9 | En la primera ventana, Parámetros: crea `ancho = 40`; abre una segunda ventana (Archivo › Nueva ventana) y vuelve a la primera: Caja con ancho `ancho/2`. Cierra la segunda y reabre la caja de la primera (doble clic) | La caja mide 20 de ancho; con la segunda abierta y tras cerrarla, el campo sigue mostrando `ancho/2` = 20 y el programa no se cierra |
| PES.8 | Archivo › Salir con dos pestañas abiertas, una con cambios | Pone delante y pregunta en la que tiene cambios; si cancelas, el programa sigue con las dos abiertas |
| PES.10 | Pulsa «+» (esquina derecha de la barra de pestañas) y luego Ctrl+T | Cada uno añade una pestaña con un diseño vacío y la pone delante |
| PES.11 | Haz una Caja en la pestaña 2 | Solo la pestaña 2 lleva «●» delante del nombre; el título de la ventana dice «Sin título — NufioCAD» y sigue a la pestaña de delante. Con el ratón encima de una pestaña con archivo, la ayuda da la ruta completa |
| PES.12 | Con cambios sin guardar en la pestaña 2: Ctrl+W (o su ✕) y «Cancelar»; otra vez Ctrl+W y «No guardar» | La primera vez la pestaña se queda; la segunda se quita y queda delante la vecina |
| PES.13 | Con una sola pestaña, Ctrl+W (o su ✕) | Se cierra (preguntando si hay cambios) y queda una pestaña vacía; el programa no se cierra |
| PES.14 | Con dos pestañas con una Caja cada una y la 2 delante, Ctrl+Z; luego pasa a la 1 y Ctrl+Z | Cada Ctrl+Z deshace solo en la pestaña de delante |
| PES.15 | Con tres pestañas: Ctrl+Tab, Ctrl+Mayús+Tab, Ctrl+AvPág y Ctrl+RePág | Recorren las pestañas en orden y dan la vuelta en los extremos |
| PES.16 | Arrastra una pestaña a otro lugar de la barra | Se reordena; cada pestaña conserva su diseño |
| PES.17 | Archivo › Salir con dos pestañas con cambios: «No guardar» en la primera y «Cancelar» en la segunda; espera un minuto y mata el proceso | Las dos pestañas siguen abiertas con sus cambios; al reabrir se ofrece la copia de recuperación de las dos (cancelar no descartó nada) |
| PES.18 | Abre `x.nuf` desde la línea de órdenes (`NufioCAD x.nuf`) y, si queda una copia de una sesión cerrada mal, la oferta de recuperación | El archivo y la oferta salen en la primera pestaña. Cambia el tamaño de la ventana y cierra el programa: al abrir recuerda el tamaño (lo guarda la ventana, no las pestañas) |

### 5.2 Letrero con fuentes decorativas

1. Generadores → Letrero o llavero, texto «Nufio», fuente **Ravie** (o Jokerman, Curlz, etc.).
2. Debe aparecer la placa con las letras; si algo falla, el panel muestra el motivo en rojo (nunca en blanco).

### 5.3 Pruebas transversales (cuando tengas tiempo)

1. **Flujo completo**: diseña algo tuyo (por ejemplo una carcasa con tapa y tornillos) usando varias fases a la vez; guarda, cierra, abre, edita algo del principio del historial.
2. **Estrés**: sketches con muchas figuras, piezas con 10+ operaciones, patrones de 20+ copias. Anota qué se siente lento.
3. **Errores**: intenta romper cosas (radios enormes, borrar cosas de las que dependen otras, abrir un archivo vacío renombrado a `.nuf`).
4. **Impresión 3D**: exporta STL de varias piezas y ábrelas en tu slicer (¿cerradas, en mm, sin caras invertidas?).
5. **Claridad**: ¿qué cosa te costó descubrir sin ayuda? Eso es feedback de UX muy valioso.

### 5.z Sección con varios cortes y guardada en el archivo (MD6)

Automática: `nuf_tests "[section]"` (sin ventana). Pasos de la prueba de interfaz (la corre quien integra): `NUF_PRUEBA_SOLO="Sección (MD6)"`.

| ID | Qué hacer | Qué debe pasar |
|---|---|---|
| `SEC.1` | Con una caja, Sólido › Sección y pulsa **+** | Aparece «Corte 2» (otro eje) y la caja pierde un «cuarto»: se ve el interior desde la esquina, con el corte tapado en azul en las dos caras. El título dice «2 cortes». |
| `SEC.2` | Pulsa **+** otra vez; luego intenta una cuarta vez | Con tres cortes (XY, XZ, YZ) se ve el octante quitado; el botón **+** se desactiva en 3 y **−** en 1. |
| `SEC.3` | Elige otro corte en la lista, cambia su plano, su posición y «Ver el otro lado» | Solo ese corte cambia; los demás siguen donde estaban. |
| `SEC.4` | Pulsa **−** en un corte intermedio | Quedan los otros y se renumeran (Corte 1, Corte 2). |
| `SEC.5` | Con dos cortes, el título de la ventana | Aparece el punto de «cambios sin guardar»; en Editar › Deshacer no hay nada nuevo (la sección no es una operación). |
| `SEC.6` | Guarda, cierra el diseño y ábrelo | La sección vuelve activa, con los mismos cortes y posiciones, y el diseño abierto no figura con cambios. |
| `SEC.7` | Apaga la sección (Esc), guarda y abre | Se abre sin sección (los cortes siguen guardados: al encenderla vuelven). |
| `SEC.8` | Abre un archivo hecho antes de esta versión | Se abre sin sección, sin avisos. |
| `SEC.9` | Con la sección puesta, empieza un sketch | La sección se apaga sola, sin dejar el diseño con cambios nuevos. |

### 5.y Navegador incremental y dibujo sin destello (MD4)

Automática: `nuf_tests "[navigator]"` (sin ventana; `[.nav-bench]` mide). Pasos de la prueba de interfaz (la corre quien integra): `NUF_PRUEBA_SOLO="MD4"`.

| ID | Qué hacer | Qué debe pasar |
|---|---|---|
| `DIB.1` | Diseño con varias operaciones: pliega la carpeta «Sketches», elige un cuerpo en el navegador y añade otra operación (por ejemplo una caja). | «Sketches» sigue plegada, el cuerpo sigue elegido y el navegador no salta al principio de la lista. |
| `DIB.2` | Con muchas operaciones (200) y el navegador desplazado a mitad, añade o borra una. | El navegador no parpadea ni se desplaza; solo aparece o desaparece esa fila. |
| `DIB.3` | Renombra un cuerpo, ocúltalo con su casilla, fíjalo (clic derecho › Fijar): | La fila cambia de texto, casilla y candado sin que se pierda la elección de las demás. |
| `DIB.4` | Mueve una operación del historial (arrastrando su ficha) que cambie el orden de los cuerpos. | Los cuerpos del navegador se reordenan; los componentes y lo elegido se conservan. |
| `DIB.5` | Abre Rosca (M20×60) o un engranaje de 80 dientes y mueve un valor varias veces. | La vista previa antigua se ve hasta que sale la nueva: nunca desaparece la pieza entre medias. |
| `DIB.6` | Cambia el diámetro de un cilindro con una rosca encima. | Durante el cálculo se sigue viendo la pieza anterior; la nueva la reemplaza de golpe. |

### 5.x Aceptar sin recalcular (MD3 / M1)

Automática: `nuf_tests "[m1]"` (sin ventana). Manual, con la interfaz:

| ID | Qué hacer | Qué debe pasar |
|---|---|---|
| `ACE.1` | Abre Rosca o Engranaje, espera a que salga la vista previa y pulsa Aceptar. | La pieza aparece al instante, igual que la vista previa; Deshacer y Rehacer la quitan y la devuelven iguales. |
| `ACE.2` | Abre Extruir, cambia la distancia y pulsa Aceptar **antes** de que acabe «Calculando…». | Sale la pieza con la distancia nueva (no la anterior). |
| `ACE.3` | Con una herramienta abierta, cambia un parámetro (tabla de parámetros) que usa su campo, y acepta. | El resultado usa el valor nuevo del parámetro. |
| `ACE.4` | Edita una operación del medio del historial (Redondeo con varias operaciones detrás), cambia el radio y acepta. | La operación editada y las posteriores quedan bien (sin errores nuevos). |
| `ACE.5` | Elige una cara distinta o cambia una opción (Unir/Cortar) justo antes de aceptar. | Manda lo último elegido, nunca lo de la vista previa anterior. |

---

## Plantilla para darme feedback

```
Sección / prueba:      (por ejemplo ACA.6 Agujero)
Qué hice:
Qué esperaba:
Qué pasó:
Tipo:               [ ] error  [ ] se ve mal  [ ] confuso / poco intuitivo  [ ] lento  [ ] falta algo  [ ] me gusta
Gravedad:           [ ] bloquea  [ ] molesta  [ ] detalle
Captura / archivo .nuf (opcional):
```

Con una captura de pantalla y los pasos suele bastar. Si algo se cierra, no hace falta que copies nada: el informe queda guardado y lo leo yo.

---

## Equivalencias con los IDs anteriores

Los IDs antiguos se repetían entre secciones (por ejemplo había tres `R.1`); la tabla dice a qué prueba nueva corresponde cada uno, junto con el nombre que tenía su sección. Los documentos viejos (hoja de ruta, registro de cambios) siguen usando los IDs anteriores.

| Antes | Sección anterior | Ahora |
|---|---|---|
| `1.1` | Fase 1 | `NAV.1` |
| `1.2` | Fase 1 | `NAV.2` |
| `1.3` | Fase 1 | `NAV.3` |
| `1.4` | Fase 1 | `NAV.4` |
| `1.5` | Fase 1 | `NAV.5` |
| `1.6` | Fase 1 | `NAV.6` |
| `1.7` | Fase 1 | `NAV.7` |
| `I.1` | Interfaz general | `UI.1` |
| `I.2` | Interfaz general | `UI.2` |
| `I.3` | Interfaz general | `UI.3` |
| `I.4` | Interfaz general | `UI.4` |
| `I.5` | Interfaz general | `UI.5` |
| `2.A` | Fase 2 (añadidas) | `SKD.1` |
| `2.B` | Fase 2 (añadidas) | `SKD.2` |
| `2.C` | Fase 2 (añadidas) | `SKD.3` |
| `H.1` | Extruir hasta una cara curva | `EXT.1` |
| `H.2` | Extruir hasta una cara curva | `EXT.2` |
| `H.3` | Extruir hasta una cara curva | `EXT.3` |
| `H.4` | Extruir hasta una cara curva | `EXT.4` |
| `H.5` | Extruir hasta una cara curva | `EXT.5` |
| `H.6` | Extruir hasta una cara curva | `EXT.6` |
| `H.7` | Extruir hasta una cara curva | `EXT.7` |
| `H.8` | Extruir hasta una cara curva | `EXT.8` |
| `4.A` | Fase 4 | `ARC.1` |
| `4.B` | Fase 4 | `ARC.2` |
| `4.C` | Fase 4 | `ARC.3` |
| `4.D` | Fase 4 | `ARC.4` |
| `5.1` | Fase 5 | `ACA.1` |
| `5.2` | Fase 5 | `ACA.2` |
| `5.3` | Fase 5 | `ACA.3` |
| `5.4` | Fase 5 | `ACA.4` |
| `5.5` | Fase 5 | `ACA.5` |
| `5.6` | Fase 5 | `ACA.6` |
| `5.7` | Fase 5 | `ACA.7` |
| `5.8` | Fase 5 | `ACA.8` |
| `5.9` | Fase 5 | `ACA.9` |
| `5.10` | Fase 5 | `ACA.10` |
| `5.11` | Fase 5 | `ACA.11` |
| `5.12` | Fase 5 | `ACA.12` |
| `5.13` | Fase 5 | `ACA.13` |
| `5.14` | Fase 5 | `ACA.14` |
| `F.1` | Flecha de la medida | `FLE.1` |
| `F.2` | Flecha de la medida | `FLE.2` |
| `F.3` | Flecha de la medida | `FLE.3` |
| `F.4` | Flecha de la medida | `FLE.4` |
| `F.5` | Flecha de la medida | `FLE.5` |
| `F.6` | Flecha de la medida | `FLE.6` |
| `F.8` | Flecha de la medida | `FLE.7` |
| `F.9` | Flecha de la medida | `FLE.8` |
| `F.11` | Flecha de la medida | `FLE.9` |
| `F.12` | Flecha de la medida | `FLE.10` |
| `F.13` | Flecha de la medida | `FLE.11` |
| `F.14` | Flecha de la medida | `FLE.12` |
| `F.15` | Flecha de la medida | `FLE.13` |
| `F.16` | Flecha de la medida | `FLE.14` |
| `F.10` | Flecha de la medida | `FLE.15` |
| `F.7` | Flecha de la medida | `FLE.16` |
| `6.1` | Fase 6 | `REF.1` |
| `6.2` | Fase 6 | `REF.2` |
| `6.3` | Fase 6 | `REF.3` |
| `6.4` | Fase 6 | `REF.4` |
| `6.5` | Fase 6 | `REF.5` |
| `6.6` | Fase 6 | `REF.6` |
| `6.7` | Fase 6 | `REF.7` |
| `6.8` | Fase 6 | `REF.8` |
| `6.9` | Fase 6 | `REF.9` |
| `6.10` | Fase 6 | `REF.10` |
| `6.11` | Fase 6 | `REF.11` |
| `6.12` | Fase 6 | `REF.12` |
| `6.13` | Fase 6 | `REF.13` |
| `6.14` | Fase 6 | `REF.14` |
| `6.15` | Fase 6 | `REF.15` |
| `6.16` | Fase 6 | `REF.16` |
| `6.17` | Fase 6 | `REF.17` |
| `6.18` | Fase 6 | `REF.18` |
| `6.19` | Fase 6 | `REF.19` |
| `6.20` | Fase 6 | `REF.20` |
| `6.21` | Fase 6 | `REF.21` |
| `6.22` | Fase 6 | `REF.22` |
| `6.23` | Fase 6 | `REF.23` |
| `6.24` | Fase 6 | `REF.24` |
| `7.1` | Fase 7 | `GEN.1` |
| `7.2` | Fase 7 | `GEN.2` |
| `7.3` | Fase 7 | `GEN.3` |
| `7.4` | Fase 7 | `GEN.4` |
| `7.5` | Fase 7 | `GEN.5` |
| `7.6` | Fase 7 | `GEN.6` |
| `7.7` | Fase 7 | `GEN.7` |
| `7.8` | Fase 7 | `GEN.8` |
| `7.9` | Fase 7 | `GEN.9` |
| `7.10` | Fase 7 | `GEN.10` |
| `7.11` | Fase 7 | `GEN.11` |
| `7.12` | Fase 7 | `GEN.12` |
| `8.1` | Fase 8 | `MUL.1` |
| `8.2` | Fase 8 | `MUL.2` |
| `8.3` | Fase 8 | `MUL.3` |
| `8.4` | Fase 8 | `MUL.4` |
| `8.5` | Fase 8 | `MUL.5` |
| `8.6` | Fase 8 | `MUL.6` |
| `8.7` | Fase 8 | `MUL.7` |
| `8.8` | Fase 8 | `MUL.8` |
| `8.9` | Fase 8 | `MUL.9` |
| `8.10` | Fase 8 | `MUL.10` |
| `8.11` | Fase 8 | `MUL.11` |
| `8.12` | Fase 8 | `MUL.12` |
| `8.13` | Fase 8 | `MUL.13` |
| `8.14` | Fase 8 | `MUL.14` |
| `8.15` | Fase 8 | `MUL.15` |
| `8.16` | Fase 8 | `MUL.16` |
| `8.17` | Fase 8 | `MUL.17` |
| `8.18` | Fase 8 | `MUL.18` |
| `8.19` | Fase 8 | `MUL.19` |
| `9.1` | Fase 9 | `ARC.6` |
| `9.2` | Fase 9 | `ARC.7` |
| `9.3` | Fase 9 | `ARC.8` |
| `9.4` | Fase 9 | `ARC.9` |
| `9.5` | Fase 9 | `ARC.10` |
| `9.6` | Fase 9 | `ARC.11` |
| `9.7` | Fase 9 | `ARC.12` |
| `9.8` | Fase 9 | `ARC.13` |
| `9.9` | Fase 9 | `ARC.14` |
| `9.10` | Fase 9 | `ARC.15` |
| `9.11` | Fase 9 | `ARC.16` |
| `9.12` | Fase 9 | `ARC.17` |
| `9.13` | Fase 9 | `ARC.18` |
| `9.14` | Fase 9 | `INS.1` |
| `9.15` | Fase 9 | `INS.2` |
| `9.16` | Fase 9 | `INS.3` |
| `9.17` | Fase 9 | `INS.4` |
| `9.18` | Fase 9 | `INS.5` |
| `9.19` | Fase 9 | `INS.6` |
| `9.20` | Fase 9 | `INS.7` |
| `9.21` | Fase 9 | `INS.8` |
| `9.22` | Fase 9 | `INS.9` |
| `9.23` | Fase 9 | `INS.10` |
| `9.24` | Fase 9 | `INS.11` |
| `U.1` | Unidades | `UNI.1` |
| `U.2` | Unidades | `UNI.2` |
| `U.3` | Unidades | `UNI.3` |
| `U.4` | Unidades | `UNI.4` |
| `U.5` | Unidades | `UNI.5` |
| `U.6` | Unidades | `UNI.6` |
| `U.7` | Unidades | `UNI.7` |
| `U.8` | Unidades | `UNI.8` |
| `U.9` | Unidades | `UNI.9` |
| `R.1` | Rosca interior y colocación | `GEN.13` |
| `R.2` | Rosca interior y colocación | `GEN.14` |
| `R.3` | Rosca interior y colocación | `GEN.15` |
| `R.4` | Rosca interior y colocación | `GEN.16` |
| `R.5` | Rosca interior y colocación | `GEN.17` |
| `R.6` | Rosca interior y colocación | `GEN.18` |
| `R.7` | Rosca interior y colocación | `GEN.19` |
| `G.1` | Lightbox | `LIG.1` |
| `G.2` | Lightbox | `LIG.2` |
| `G.3` | Lightbox | `LIG.3` |
| `G.4` | Lightbox | `LIG.4` |
| `G.5` | Lightbox | `LIG.5` |
| `G.6` | Lightbox | `LIG.6` |
| `G.7` | Lightbox | `LIG.7` |
| `G.8` | Lightbox | `LIG.8` |
| `G.9` | Lightbox | `LIG.9` |
| `G.10` | Lightbox | `LIG.10` |
| `G.11` | Lightbox | `LIG.11` |
| `G.12` | Lightbox | `GRE.1` |
| `G.13` | Lightbox | `GRE.2` |
| `G.14` | Lightbox | `GRE.3` |
| `G.15` | Lightbox | `GRE.4` |
| `G.17` | Lightbox | `GRE.6` |
| `G.18` | Lightbox | `GRE.7` |
| `G.16` | Lightbox | `GRE.5` |
| `C.1` | Caja con tapa | `CAJ.1` |
| `C.2` | Caja con tapa | `CAJ.2` |
| `C.3` | Caja con tapa | `CAJ.3` |
| `C.4` | Caja con tapa | `CAJ.4` |
| `C.5` | Caja con tapa | `CAJ.5` |
| `T.1` | Letrero o llavero | `LET.1` |
| `T.2` | Letrero o llavero | `LET.2` |
| `T.3` | Letrero o llavero | `LET.3` |
| `T.4` | Letrero o llavero | `LET.4` |
| `T.5` | Letrero o llavero | `LET.5` |
| `T.6` | Letrero o llavero | `LET.6` |
| `T.7` | Letrero o llavero | `LET.7` |
| `E.1` | Par de engranajes | `PAR.1` |
| `E.2` | Par de engranajes | `PAR.2` |
| `E.3` | Par de engranajes | `PAR.3` |
| `E.4` | Par de engranajes | `PAR.4` |
| `E.5` | Par de engranajes | `PAR.5` |
| `E.6` | Par de engranajes | `PAR.6` |
| `E.7` | Engranaje interno y cremallera | `PAR.7` a `PAR.17` |
| `B.1` | Cálculo en segundo plano | `CAL.1` |
| `B.2` | Cálculo en segundo plano | `CAL.2` |
| `B.3` | Cálculo en segundo plano | `CAL.3` |
| `B.4` | Cálculo en segundo plano | `CAL.4` |
| `B.5` | Cálculo en segundo plano | `CAL.5` |
| `B.6` | Cálculo en segundo plano | `CAL.6` |
| `B.7` | Cálculo en segundo plano | `CAL.7` |
| `B.8` | Cálculo en segundo plano | `CAL.8` |
| `M.1` | Errores de geometría | `ERR.1` |
| `M.2` | Errores de geometría | `ERR.2` |
| `M.3` | Errores de geometría | `ERR.3` |
| `M.4` | Errores de geometría | `ERR.4` |
| `C.1` | Cotas sobre el lienzo | `SKC.1` |
| `C.2` | Cotas sobre el lienzo | `SKC.2` |
| `C.3` | Cotas sobre el lienzo | `SKC.3` |
| `C.4` | Cotas sobre el lienzo | `SKC.4` |
| `C.5` | Cotas sobre el lienzo | `SKC.5` |
| `C.6` | Cotas sobre el lienzo | `SKC.6` |
| `C.7` | Cotas sobre el lienzo | `SKC.7` |
| `C.8` | Cotas sobre el lienzo | `SKC.8` |
| `C.9` | Cotas sobre el lienzo | `SKC.9` |
| `C.10` | Cotas sobre el lienzo | `SKC.10` |
| `C.11` | Cotas sobre el lienzo | `SKC.11` |
| `C.12` | Cotas sobre el lienzo | `SKC.12` |
| `C.13` | Cotas sobre el lienzo | `SKC.13` |
| `C.14` | Cotas sobre el lienzo | `SKC.14` |
| `C.15` | Cotas sobre el lienzo | `SKC.15` |
| `C.16` | Cotas sobre el lienzo | `SKC.16` |
| `I.1` | Alineaciones con línea naranja | `SKI.1` |
| `I.2` | Alineaciones con línea naranja | `SKI.2` |
| `I.3` | Alineaciones con línea naranja | `SKI.3` |
| `I.4` | Alineaciones con línea naranja | `SKI.4` |
| `I.5` | Alineaciones con línea naranja | `SKI.5` |
| `I.6` | Alineaciones con línea naranja | `SKI.6` |
| `I.7` | Alineaciones con línea naranja | `SKI.7` |
| `I.8` | Alineaciones con línea naranja | `SKI.8` |
| `I.9` | Alineaciones con línea naranja | `SKI.9` |
| `I.10` | Alineaciones con línea naranja | `SKI.10` |
| `I.12` | Alineaciones con línea naranja | `SKI.19` |
| `I.13` | Alineaciones con línea naranja | `SKI.20` |
| `I.14` | Alineaciones con línea naranja | `SKI.21` |
| `I.15` | Alineaciones con línea naranja | `SKI.22` |
| `I.16` | Alineaciones con línea naranja | `SKI.23` |
| `I.11` | Alineaciones con línea naranja | `SKI.11` |
| `R.1` | Iconos de restricciones | `SKR.2` |
| `R.2` | Iconos de restricciones | `SKR.3` |
| `R.3` | Iconos de restricciones | `SKR.4` |
| `R.4` | Iconos de restricciones | `SKR.5` |
| `Q.1` | Cotas estables | `SKC.28` |
| `Q.2` | Cotas estables | `SKC.29` |
| `Q.4` | Cotas estables | `SKI.27` |
| `Q.3` | Cotas estables | `SKI.24` |
| `P.1` | Auditoría del sketch | `SKP.1` |
| `P.2` | Auditoría del sketch | `SKP.2` |
| `P.3` | Auditoría del sketch | `SKP.3` |
| `O.1` | Ayuda en las herramientas | `AYU.1` |
| `O.2` | Ayuda en las herramientas | `AYU.2` |
| `O.3` | Ayuda en las herramientas | `AYU.3` |
| `O.4` | Ayuda en las herramientas | `AYU.4` |
| `N.1` | Pendientes del sketch | `SKC.27` |
| `N.2` | Pendientes del sketch | `SKI.16` |
| `N.3` | Pendientes del sketch | `SKI.17` |
| `N.4` | Pendientes del sketch | `SKI.18` |
| `M.1` | Figuras abiertas | `SKF.1` |
| `M.2` | Figuras abiertas | `SKF.2` |
| `M.3` | Figuras abiertas | `SKF.3` |
| `M.4` | Figuras abiertas | `SKF.4` |
| `M.5` | Figuras abiertas | `SKF.5` |
| `M.6` | Figuras abiertas | `SKF.6` |
| `M.7` | Figuras abiertas | `SKF.7` |
| `M.8` | Figuras abiertas | `SKF.8` |
| `M.9` | Figuras abiertas | `SKF.9` |
| `M.10` | Figuras abiertas | `SKF.13` |
| `L.1` | Tangente e histéresis | `SKI.25` |
| `L.2` | Tangente e histéresis | `SKI.26` |
| `L.3` | Tangente e histéresis | `SKI.15` |
| `J.1` | Ajustes tras la primera prueba | `SKD.4` |
| `J.2` | Ajustes tras la primera prueba | `SKI.12` |
| `J.3` | Ajustes tras la primera prueba | `SKI.13` |
| `J.4` | Ajustes tras la primera prueba | `SKI.14` |
| `J.5` | Ajustes tras la primera prueba | `ARC.5` |
| `J.6` | Ajustes tras la primera prueba | `SKC.25` |
| `J.7` | Ajustes tras la primera prueba | `SKC.26` |
| `J.8` | Ajustes tras la primera prueba | `SKD.5` |
| `K.1` | Cotas que no se pisan | `SKC.17` |
| `K.2` | Cotas que no se pisan | `SKC.18` |
| `K.3` | Cotas que no se pisan | `SKC.19` |
| `K.4` | Cotas que no se pisan | `SKC.20` |
| `K.5` | Cotas que no se pisan | `SKC.21` |
| `K.6` | Cotas que no se pisan | `SKC.22` |
| `K.7` | Cotas que no se pisan | `SKC.23` |
| `K.8` | Cotas que no se pisan | `SKC.24` |
| `O.1` | Mover y girar arrastrando | `MOV.1` |
| `O.2` | Mover y girar arrastrando | `MOV.2` |
| `O.3` | Mover y girar arrastrando | `MOV.3` |
| `O.4` | Mover y girar arrastrando | `MOV.4` |
| `O.5` | Mover y girar arrastrando | `MOV.5` |
| `O.5d` | Mover y girar arrastrando | `MOV.6` |
| `O.5f` | Mover y girar arrastrando | `MOV.7` |
| `O.5e` | Mover y girar arrastrando | `MOV.8` |
| `O.5c` | Mover y girar arrastrando | `MOV.9` |
| `O.5b` | Mover y girar arrastrando | `MOV.10` |
| `O.6` | Mover y girar arrastrando | `MOV.11` |
| `O.7` | Mover y girar arrastrando | `MOV.12` |
| `O.8` | Mover y girar arrastrando | `MOV.13` |
| `O.9` | Mover y girar arrastrando | `MOV.14` |
| `O.10` | Mover y girar arrastrando | `MOV.15` |
| `O.10b` | Mover y girar arrastrando | `MOV.16` |
| `O.11` | Mover y girar arrastrando | `MOV.17` |
| `O.12` | Mover y girar arrastrando | `MOV.18` |
| `O.13` | Mover y girar arrastrando | `MOV.19` |
| `O.14` | Mover y girar arrastrando | `MOV.20` |
| `O.15` | Mover y girar arrastrando | `MOV.21` |
| `O.16` | Mover y girar arrastrando | `MOV.22` |
| `O.17` | Mover y girar arrastrando | `MOV.23` |
| `O.18` | Mover y girar arrastrando | `MOV.24` |
| `R.1` | Restablecer valores | `GRE.8` |
| `R.2` | Restablecer valores | `GRE.9` |
| `R.3` | Restablecer valores | `GRE.10` |
| `T.1` | Vista previa translúcida | `VPR.1` |
| `T.2` | Vista previa translúcida | `VPR.2` |
| `T.3` | Vista previa translúcida | `VPR.3` |
| `T.4` | Vista previa translúcida | `VPR.4` |
| `T.5` | Vista previa translúcida | `VPR.5` |
