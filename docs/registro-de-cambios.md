# Registro de cambios — NufioCAD

Qué cambió en cada entrega, en qué archivos y **cómo volver atrás** si algo sale mal. Las entregas nuevas van arriba. Para el detalle de lo pendiente, ver la [hoja de ruta](hoja-de-ruta.md); para probarlas, la [guía de pruebas](guia-de-pruebas.md).

**Cómo se vuelve atrás, en general**
- **Si la rama aún no está fusionada** en `develop`: no se fusiona y listo (se puede borrar con `git branch -D feature/<nombre>`; `develop` no se entera).
- **Si ya está fusionada:** `git revert -m 1 <commit de la fusión>` en `develop` crea un commit que deshace toda la entrega sin reescribir la historia (y se puede volver a aplicar después con otro `revert` de ese revert).
- **Si solo hay que quitar una parte:** cada entrada dice qué funciones o bloques cambió cada parte, para deshacerla a mano en una rama `feature/` nueva.
- **Versiones publicadas:** la etiqueta `v0.1.0` (rama `main`) es la primera versión estable; `git switch --detach v0.1.0` la deja a mano para comparar.

---

## 6 dic. 2026 — Integración de las grandes (2): pestañas completas y Linux al día
En `integracion/grandes` (sin fusionar en develop; sin probar a mano). Pieza 2 de las pestañas unida tras la revisión R-PE2.
- **Pestañas:** los paneles flotantes de una pestaña se ocultan al pasar a otra y vuelven al regresar (`MainWindow::hideEvent/showEvent`; paso «Pestañas 2.7»). «Pestañas 1.7» prueba ahora Archivo › Nueva pestaña.
- **Linux (Fedora 45, GCC 16, OCCT 7.9.3, Qt 6.11):** compila sin avisos y pasan las 496 pruebas (comprobado en un contenedor de Fedora). El fallo de fondo: `findProfiles` movía un elemento de un vector sobre sí mismo al quitar curvas encimadas; con MSVC no pasa nada, con libstdc++ vaciaba la polilínea y caían 186 pruebas (todo lo que usa perfiles). Además: mensaje de `Standard_Failure` en OCCT 7, y avisos de GCC tratados como errores (campos sin iniciar, nombres que tapan a otros, una asignación ambigua a `std::optional`, código sin usar).
- **Para volver atrás:** `Profiles.cpp` (bloque «Curvas encimadas»), `Exchange.cpp` (importar malla), `Features.hpp` (`MotionLinkFeature::Member`); el resto son cambios de una línea.

## 5 dic. 2026 — PE2: pestañas, pieza 2 (el anfitrión de pestañas)
En `feature/pestanas-2` (sin fusionar; sin probar a mano: pasos de interfaz «Pestañas 2.1…2.6» y filas `PES.10…PES.18` de la guía).
- **Qué cambia:** NufioCAD abre en una ventana con pestañas (`TabHost`); cada pestaña es una `MainWindow` completa con su propio diseño. «+» (esquina) y Ctrl+T abren una pestaña vacía; Ctrl+W y la ✕ cierran (preguntan si guardar); Ctrl+Tab / Ctrl+Mayús+Tab / Ctrl+AvPág / Ctrl+RePág cambian de pestaña; se reordenan arrastrándolas. La pestaña muestra el nombre (con «●» si hay cambios sin guardar) y su ayuda da la ruta completa. Abrir un archivo que ya está en otra pestaña salta a ella (ya no avisa «abierto en otra ventana»); otro archivo, desde una pestaña con contenido, va a una pestaña nueva. Salir pregunta pestaña por pestaña (poniendo delante cada una con cambios) y, si se cancela, no descarta nada. Al cerrar la última pestaña queda una vacía.
- **Cambios de menú:** Archivo › «Nueva ventana» (Ctrl+Mayús+N) pasa a «Nueva pestaña» (Ctrl+T); nuevo Archivo › «Cerrar pestaña» (Ctrl+W).
- **`MainWindow`:** señal `closeRequested`; `confirmClose()`/`markClosed()` (maybeClose en dos tiempos); `flushLayout()`, `filePath()`, `hasFile()`, `needsSaveQuestion()`, `setOpenElsewhereFinder()`; `openFromCommandLine` devuelve si abrió. El archivo de la línea de órdenes y la oferta de recuperación van en la primera pestaña.
- **Archivos:** `TabHost.hpp/.cpp` (nuevos), `main.cpp`, `MainWindow.hpp/.cpp`, `MainWindowFiles.cpp`, `MainWindowMenus.cpp`, `InterfaceCheck_pe2.cpp` (nuevo; enlaza `Qt6::Test` para enviar teclas de verdad), `src/app/CMakeLists.txt`, documentación. **Volver atrás:** `main.cpp` vuelve a crear una `MainWindow` suelta; las señales de `MainWindow` sin oyente funcionan como antes.

## 5 dic. 2026 — Integración de las grandes (1): parámetros por ventana y prueba de interfaz que no se cuelga
En `integracion/grandes` (sin fusionar en develop; sin probar a mano).
- **Arreglado (fallo de PE1 visto al integrar):** los cuadros con expresiones tomaban los parámetros de un solo documento global, el de la última ventana creada. Con dos ventanas, la primera usaba los de la segunda y, al cerrar la segunda, reabrir una operación con expresiones (p. ej. un generador) cerraba el programa. Ahora cada cuadro usa el diseño de su ventana (`ExpressionSpinBox::setScopeDocument`), y el contorno de las letras de los generadores con texto (`Viewport::textOutline`, ahora estático) ya no queda atado a una ventana. Paso nuevo «Pestañas 1.8» y fila `PES.9`.
- **Prueba de interfaz:** si sale «¿Guardar los cambios…?» y ningún paso lo contesta en 3 s, se contesta «No guardar» y el paso falla con el aviso (antes la prueba se quedaba parada ahí). Cada paso se anota al empezar en `<informe>.progreso` (si el programa se cierra de golpe, dice dónde). `NUF_PRUEBA_SOLO` admite varios textos separados por `|`. El paso «Copiar y pegar cuerpos…» ya no hereda cambios de vista de pasos anteriores.

## 5 dic. 2026 — PE1: pestañas, pieza 1 (varias ventanas de diseño a la vez, sin pisarse, y empotrables)
En `feature/pestanas-1` (sin fusionar; sin probar a mano: pasos de interfaz «Pestañas 1.1…1.7» y filas `PES.1…PES.8` de la guía). Prepara `MainWindow` para el anfitrión de pestañas (pieza 2).
- **Qué cambia:** pueden existir varias `MainWindow` a la vez en el mismo proceso (cada una con su documento, historial, visor, copia de recuperación y bloqueo de archivo) y una `MainWindow` puede vivir dentro de otro widget (`MainWindow(parent, Qt::Widget)`). Nuevo: señal `titleChanged(nombre, sinGuardar)`, `bool maybeClose()` (pregunta si guardar; la usa `closeEvent` y la puede llamar el anfitrión), `displayName()`, `isModified()`. Archivo › **Nueva ventana** (Ctrl+Mayús+N). Abrir un archivo (Abrir, Recientes, arrastrar) estando la ventana con otro diseño ya **no lo sustituye**: lo abre en otra ventana (si la actual está en blanco, lo abre ahí). Salir cierra todas las ventanas (cada una pregunta).
- **Arreglos de fondo:** (1) la distribución de paneles (`ui/layout`) se guarda al cambiarla el usuario y no al cerrar, así que cerrar una ventana ya no pisa lo que dejó otra; (2) la geometría (`ui/geometry`) solo la restaura y guarda una ventana de nivel superior; (3) el bloqueo de la copia de recuperación se daba por «viejo» a los 30 s (por defecto de `QLockFile`), de modo que otra ventana o instancia que buscaba copias huérfanas podía tomar el de una ventana viva y ofrecer (y al restaurar, borrar) su copia: ahora solo es viejo si su proceso ya no existe (`setStaleLockTime(0)`, como ya hacía `DocumentLock`).
- **Vuelta 2:** una ventana cerrada con «No guardar» (`closed_`) ya no escribe copia de recuperación; Salir cierra solo las `MainWindow` (no los paneles flotantes); la distribución también se guarda al mover un panel flotante y al cambiar de pestaña en un grupo de paneles.
- **No se comparte** el controlador gráfico de OpenCASCADE entre visores (ver informe PE1): cada visor sigue con el suyo.
- **Archivos:** `MainWindow.hpp/.cpp`, `MainWindowFiles.cpp`, `MainWindowMenus.cpp`, `Recovery.cpp`, `InterfaceCheck_pe1.cpp`, `src/app/CMakeLists.txt`, documentación.
- **Volver atrás:** no fusionar la rama, o `git revert -m 1 <fusión>`. Solo lo de abrir en otra ventana: `openFile` en `MainWindowFiles.cpp` (volver a `maybeSave` + `openPath`).

---

## 5 dic. 2026 — GZ1: gizmo de Mover y Girar, parte 1 (cuadrados de plano, giro libre en pantalla y valor junto al cursor)
En `feature/gizmo-avanzado-1` (sin fusionar; sin probar a mano: pasos de interfaz «Gizmo: arrastrar el cuadrado del plano XY…», «Gizmo: el giro libre en pantalla…» y «Gizmo: mientras se arrastra, el valor sale junto al cursor…», y filas GIZ.8 a GIZ.12 de la guía).
- **Qué cambia:** al mover, un cuadradito entre cada par de flechas (XY, XZ, YZ) mueve en ese plano a la vez, con el ajuste a otros cuerpos de MD2 (cada eje por separado) y la rejilla con `Ctrl`; al girar, un anillo exterior gris que siempre mira a la cámara gira alrededor de la dirección de la vista (`Ctrl`: pasos de 15°); y mientras se arrastra una flecha, un cuadrado o un anillo, el valor (mm o grados, con signo) sale en una etiqueta junto al cursor y desaparece al soltar.
- **Cómo:** `Viewport` guarda 7 formas de gizmo (0-2 flechas o anillos, 3-5 cuadrados, 6 anillo de pantalla con `Graphic3d_TMF_ZoomRotatePers`); señales nuevas `gizmoPlaneDragged(plano, a, b)` y `gizmoPressed(3..6)`, `gizmoScreenAxis()` y `setGizmoValueText()`. La matemática pura (corte rayo-plano, ángulo envuelto, giro de Rodrigues) está en `nuf/render/GizmoMath.hpp` con pruebas sin ventana. **Cómo se guarda el giro libre:** `MoveFeature` solo guarda tres giros X, Y, Z, así que el giro alrededor de la dirección de la vista se compone con la orientación de antes y se convierte a esos tres giros (`toTurns`), igual que ya hacían los anillos; no cambia el formato del archivo. Los cuadrados y el anillo de pantalla solo se dibujan con los tres ejes (Colocar un cuerpo nuevo, con X e Y, no cambia). El ajuste a cuerpos pasó de un solo juego de objetivos a uno por eje (`SnapSet`) para que un cuadrado ajuste dos ejes a la vez.
- **Archivos:** `render/include/nuf/render/GizmoMath.hpp` (nuevo), `Viewport.hpp`, `Viewport.cpp`, `ViewportImpl.hpp`, `ViewportHandles.cpp`, `app/src/FeatureTools.hpp` y `FeatureToolsMore.cpp` (`MoveTool`), `InterfaceCheck_gz1.cpp` (nuevo) y su línea en `src/app/CMakeLists.txt`, `tests/test_gizmo_math.cpp` y su línea en `tests/CMakeLists.txt`.
- **Volver atrás:** no fusionar la rama, o `git revert -m 1 <fusión>`.

---

## 4 dic. 2026 — MD7: flecha arrastrable del largo en Rosca y Engranaje
En `feature/md7-flecha` (sin fusionar; sin probar a mano: pasos de interfaz «MD7 flecha del largo…» y filas ROS.1, ROS.2, ENG.8 y ENG.9 de la guía).
- **Qué cambia:** Rosca (largo) y Engranaje (ancho de cara) sacan en la vista la misma flecha naranja de Extruir, sobre el eje de la pieza y con la punta en el valor con signo. Al arrastrarla, el cuadro sigue al cursor (décimas, un valor por cuadro), cruzar el plano cambia el signo, la vista previa se calcula al soltar y aceptar es un solo paso de deshacer.
- **Cómo:** ayudante común `FeatureTool::enableDistanceArrow` (el mecanismo de Extruir, que queda intacto) que la herramienta llama una vez con su cuadro y una función que da el eje; la flecha se recoloca sola tras cada vista previa (`syncDistanceArrow`) y `updatePreview` no recalcula mientras se arrastra. Con una cara cilíndrica elegida en Rosca no hay flecha. **Decisión:** en Rosca y Engranaje la vista previa se calcula al soltar, no a cada paso como en Extruir: una rosca o un engranaje tardan cientos de milisegundos y recalcularlos durante el arrastre haría la flecha a tirones; mientras se arrastra se ve solo la flecha y el cuadro.
- **Archivos:** `FeatureTools.hpp/.cpp`, `FeatureToolsConstruct.cpp` (`GearTool`), `FeatureToolsMore.cpp` (`ThreadTool`), `InterfaceCheck_md7.cpp`, `src/app/CMakeLists.txt`.
- **Volver atrás:** no fusionar la rama, o `git revert -m 1 <fusión>`; quitar la llamada `enableDistanceArrow` de las dos herramientas basta para desactivar la flecha.

---

## 4 dic. 2026 — MD5: enlaces de movimiento con una expresión
En `feature/md5-enlaces` (sin fusionar).
- **Qué cambia:** cada miembro de un enlace de movimiento puede llevar, en vez de la razón, una expresión de `p` (la posición del enlace en grados) y de los parámetros del diseño (`0.5*sin(p)`, `paso/360*p`); el resultado va en grados si la unión gira y en mm si desliza. `p` manda sobre un parámetro llamado igual. Sin expresión, todo igual que antes. Errores (vacía, mal escrita, parámetro inexistente, división entre cero): «Enlace, miembro N: …» y el modelo queda como antes.
- **Cómo:** la expresión se guarda en `Feature::expressions` con la clave `member<id de la unión>` (el archivo, el renombrado de parámetros y la huella ya la cubren); `MotionLinkFeature::numericFields` crea un campo por miembro con expresión y una `ExpressionVariable` «p» (nueva, local por hilo, en `Expression.hpp`) que vive mientras se ligan; el panel usa `ExpressionSpinBox` en la columna de razón.
- **Archivos:** `Expression.hpp/.cpp`, `Features.hpp` (solo `MotionLinkFeature`), `FeaturesMore.cpp`, `FeatureTools.hpp` y `FeatureToolsMore.cpp` (`MotionLinkTool`), `tests/test_motion_link_expression.cpp`.
- **Volver atrás:** no fusionar la rama, o `git revert -m 1 <fusión>`. Un archivo con expresiones abierto en una versión anterior usa la razón de ese miembro.

---

## 4 dic. 2026 — MD6: Sección con varios cortes, guardada en el archivo
En `feature/md6-seccion` (sin fusionar).
- **Qué cambia:** Sólido › Sección admite hasta 3 cortes (botones **+** y **−** y una lista «Corte 1, 2, 3» en el panel); cada uno con su plano (XY, XZ, YZ, una cara o un plano de construcción), posición y «Ver el otro lado». Los cortes se **encadenan**: solo se quita lo que cae del lado quitado de TODOS (dos cortes quitan un «cuarto» y se ve el interior desde la esquina; un corte quita la mitad, como siempre). La sección (activa o no, con sus cortes) se **guarda en el archivo** y vuelve al abrirlo; los archivos anteriores se abren sin sección y uno nuevo abierto con una versión anterior se abre igual (el lector ignora la clave `section` de la vista, y la huella del archivo se calcula sobre el texto guardado). Es un dato de vista: no entra en el historial ni en deshacer, no cambia la huella `featureFingerprint` ni el modelo, pero deja el diseño «con cambios sin guardar» (como ocultar un cuerpo). Al empezar un sketch o una herramienta la sección se apaga sin marcar cambios.
- **Cómo:** `io::ViewState::sections` y `sectionActive` (nuevos; `SectionCut`, `sectionPlaneOf`, `readSection`) se guardan en el JSON de la vista; `Viewport::setSectionPlanes` encadena los `Graphic3d_ClipPlane` (la cabeza va a los cuerpos) y `sectionPlaneCount`; `MainWindow` guarda los cortes en `sectionCuts_` (`sectionToView`, `sectionFromView`, `resumeSection`).
- **Archivos:** `DocumentFile.hpp/.cpp`, `Viewport.hpp/.cpp`, `ViewportImpl.hpp`, `ViewportBodies.cpp`, `MainWindow.hpp`, `MainWindowView.cpp`, `MainWindowMenus.cpp`, `MainWindowFiles.cpp` (3 líneas), `InterfaceCheck_md6.cpp`, `tests/test_section_file.cpp`.
- **Volver atrás:** no fusionar la rama, o `git revert -m 1 <fusión>`. Un archivo guardado con sección abierto en una versión anterior se abre sin ella.

---

## 4 dic. 2026 — MD4: navegador incremental y vista previa sin destello
En `feature/md4-dibujo` (sin fusionar).
- **Navegador incremental (M8):** `NavigatorWidget::refresh` ya no vacía el árbol: arma el árbol que se quiere (`buildNavigatorModel`), lo compara con el que hay (`navdiff::planChildren`, función pura sin Qt) y solo da de alta, de baja, actualiza o mueve lo que cambió. Se conserva lo desplegado, lo elegido, el desplazamiento y los objetos de los elementos que no cambiaron. Medido con 215 operaciones (Qt offscreen, `refresh` + diseño): antes 4,1–4,4 ms de media por refresco, ahora 2,4 ms; la comparación sola cuesta ~0,35 ms.
- **`activateBody` fuera del hilo de la interfaz (investigado, sin cambio):** preparar la selección de caras y aristas de un engranaje de 80 dientes cuesta 2–3 ms (+6 ms de BVH) y la de una rosca M20×60 1 ms (+24 ms de BVH), contra 120–400 ms del mallado, que ya va en segundo plano. `SelectMgr`/`AIS` no son seguros entre hilos, así que no compensa moverlo.
- **Sin destello (C):** `showToolPreview` quitaba la vista previa anterior antes de que la malla de la nueva estuviera lista: con un sólido pesado la pieza desaparecía unos cuadros en cada paso de un arrastre. Ahora la anterior se ve hasta que la nueva está lista y se cambia en la misma llamada (`showPendingTool`). Los cuerpos del modelo (`showBodies`) ya cambiaban de golpe.
- **Archivos:** nuevo `src/app/src/NavigatorDiff.hpp`, `ModelPanels.cpp`/`.hpp` (solo `NavigatorWidget`), `src/render/src/ViewportBodies.cpp` y `ViewportImpl.hpp` (vista previa de herramientas), nuevo `InterfaceCheck_md4.cpp` (3 pasos), `tests/test_navigator_diff.cpp`.
- **Volver atrás:** no fusionar la rama, o `git revert -m 1 <fusión>`.

## 4 dic. 2026 — MD8: los generadores crean sus piezas en un sitio libre
En `feature/md8-sitio-libre` (sin fusionar).
- **Qué cambia:** si el diseño ya tiene cuerpos y lo que va a generar pisaría su huella en planta (XY), el generador lo corre a la derecha de lo que hay (+X) con un margen de 10 mm o el 10 % del tamaño de lo generado, el mayor; si alguna operación no se puede correr en X (un engranaje sobre un plano lateral, como la corona cónica), lo corre hacia +Y. Así el hueco de una caja ya no agujerea una pieza del usuario. Con el diseño vacío, o sin pisarse, todo queda exactamente como antes (misma receta y mismas respuestas guardadas).
- **Cómo:** `Generator::make` ahora es común y llama a `build` (la receta alrededor del origen que arma cada generador, antes `make`); `placeClear` mide lo generado en un documento aparte y suma el desplazamiento a las posiciones (`x`/`y`/`z`, o a su expresión) de cajas, cilindros, engranajes y roscas, a las curvas del boceto del Letrero y a sus perfiles. El sitio se guarda con las respuestas (cuatro números `colocar_x0…`: la caja de lo ocupado al crear), de modo que guardar/abrir, deshacer/rehacer y reabrir dan el mismo sitio. El formulario dice «Colocado en X = … mm para no pisar lo que ya hay» y las flechas de medida se corren igual.
- **Archivos:** `src/document/src/Generators.cpp` y `include/nuf/document/Generators.hpp` (colocación común; los 10 generadores solo cambian de nombre `make` a `build`), `src/app/src/GeneratorTool.cpp`/`.hpp` (`values`, `recipe`, `inputsText`, flechas), nuevo `tests/test_generator_placement.cpp`.
- **Volver atrás:** no fusionar la rama, o `git revert -m 1 <fusión>`.

## 4 dic. 2026 — MD2: gizmo de tamaño constante y ajuste del movimiento a otros cuerpos
En `feature/md2-gizmo` (sin fusionar).
- **Gizmo de tamaño constante:** las flechas y los anillos se dibujan una sola vez en unidades de píxel con `Graphic3d_TMF_ZoomPers` (punto fijo = su centro), así que miden lo mismo en pantalla a cualquier zoom y ya no desaparecen ni se rehacen (antes: se quitaban al cambiar el zoom y volvían a los 900 ms). Mover el gizmo es mover el punto fijo (`Viewport::Impl::placeGizmoShape`). Se quitan el temporizador y el estado de «rehacer por zoom» (`ViewportHandles.cpp`, `ViewportImpl.hpp`). Nuevo `Viewport::worldToPixel` (proyección de un punto del modelo, para las pruebas).
- **Ajuste a otros cuerpos (U8):** al arrastrar una flecha de Mover, las caras extremas del cuerpo (en el eje, con `Shape::tightBounds`) se pegan a las caras planas perpendiculares de otros cuerpos y a su caja (mínimo, centro, máximo) si quedan a menos de 8 px; con «softblock» (se despega a los 18 px) y la barra de estado dice a qué se pegó. `Alt` lo desactiva; `Ctrl` (rejilla) manda sobre él. Los candidatos se reúnen una vez al agarrar la flecha (`MoveTool::collectSnapTargets`). Sin ajuste si el cuerpo tiene giros. Soltar `Alt` tras un arrastre del gizmo ya no abre el menú de Windows.
- **Archivos:** `src/render/src/ViewportHandles.cpp`, `ViewportImpl.hpp`, `Viewport.cpp`, `include/nuf/render/Viewport.hpp`, `src/app/src/FeatureToolsMore.cpp` y `FeatureTools.hpp` (solo `MoveTool`), nuevo `InterfaceCheck_md2.cpp` (2 pasos de interfaz).
- **Volver atrás:** no fusionar la rama, o `git revert -m 1 <fusión>`.

---

## Aceptar sin recalcular lo que la vista previa ya calculó (M1) y validez de la booleana (M6) (4 dic. 2026, rama `feature/md3-aceptar`)
En `feature/md3-aceptar` (sin fusionar).
- **M1:** al pulsar Aceptar en una herramienta (Extruir, Redondeo, Rosca…) el documento instala el resultado que la vista previa ya calculó, en vez de calcularlo otra vez, **solo si** la revisión del documento es la misma, no hay un cálculo en segundo plano pendiente, la posición es la misma y la huella de la operación coincide (vuelta 2: `io::featureFingerprint`, la operación serializada entera como se guarda en el archivo, calculada en `MainWindow::finishTool` y pasada al documento como texto opaco) y la vista previa no dejó ningún mensaje o aviso; si algo difiere, recalcula como siempre. Tras instalar, lo que sigue en el historial se recalcula. La herramienta guarda el resultado solo si la vista previa terminó sin que nada cambiara (`updatePreview` lo invalida). Deshacer/rehacer recalculan como antes (el resultado es de un solo uso). Los generadores NO lo usan (su vista previa es un documento aparte con ids distintos y las piezas generadas pueden cortar lo que ya hay).
- **M6:** sin cambios: `boolean()` comprueba la topología una vez sobre el sólido unificado (la segunda comprobación, del sólido sin unificar, solo corre si la primera falla y es de otra forma); el `isValid()` completo de `Modeling.cpp` va una vez por operación y ninguna llamada lo repite sobre el resultado de `boolean()`.
- **Archivos:** `Document.hpp/.cpp` (`Precomputed`, `computationCount`, `claim`), `io/DocumentFile.hpp/.cpp` (`featureFingerprint`), `FeatureCommands.hpp/.cpp`, `FeatureTools.hpp/.cpp`, `MainWindow.cpp` (`finishTool`), `tests/test_accept_reuse.cpp`, `tests/test_acid.cpp`.
- **Volver atrás:** no fusionar la rama, o `git revert -m 1 <fusión>`.

---

## Engranajes: corrección de perfil en Interno y Cremallera, helicoidal más rápido (4 dic. 2026, rama `feature/md1-engranajes`)

- **Corrección de perfil automática (E3/E7):** con pocos dientes (menos de 17 a 20°) el piñón de **Engranaje interno** y la rueda de **Cremallera** llevan la corrección recomendada (`recommendedProfileShift`, punta de al menos 0,4 módulos de ancho). En el interno la corona lleva la **misma** x (su hueco se ensancha lo que engruesa el diente del piñón; en un par exterior serían opuestas), así los ejes siguen a `m·(z corona − z piñón)/2`; en la cremallera la barra se aleja `x·m` de la rueda. `GearSpec::profileShift` ahora vale también para la corona (antes se rechazaba). Aviso nuevo con `minimumInternalTeethDifference` (8 dientes de diferencia, 9 con un piñón de 10 u 11 dientes, 12 con uno de 9, 16 con uno de 8; con menos de 8 dientes avisa siempre que el piñón se pisa: hallazgo de la revisión, medido con 48 fases por paso) en el resumen del generador y en el panel del Engranaje (corona y piñón cercanos). Archivos: `Modeling.cpp/.hpp` (gearSolid, `minimumInternalTeethDifference`), `Generators.cpp` (`InternalGear`, `RackAndPinion`), `FeatureToolsConstruct.cpp` (`GearTool`). Volver atrás: revertir la rama.
- **Engranaje helicoidal más rápido (E8):** `gearSolid` hace el loft de UN diente (tramo abierto del contorno) y repite sus caras giradas, en vez de un loft del contorno entero: 35 a 49 % menos de tiempo (20 dientes 220 → 119 ms, 40 dientes 482 → 248 ms, 80 dientes 755 → 493 ms) con el mismo volumen, las mismas caras y los mismos nombres.

---

## 4 dic. 2026 — Tareas cortas de la tanda de medianas (R1 y M2)
Rama `feature/or-cortas`.
- **R1, rosca en Release:** unir o cortar con una rosca tarda entre 0,2 y 0,6 s en Release (en Debug ~2 s); no hace falta la rosca de 4 caras. Prueba oculta `[.][perf]` en `tests/test_perf.cpp` y tabla en `docs/rendimiento/mediciones.md`.
- **M2, aristas al editar un redondeo:** ya se marcaban al abrirlo; queda un paso de interfaz que lo vigila (`InterfaceCheck_or2.cpp`) y `Viewport::toolEdgesShown()` para comprobarlo. Guía: ARI.7.
- Para volver atrás: no fusionar la rama.

---

## Versión 0.2.3: mejoras pequeñas y arreglos de la prueba manual (3 dic. 2026)

Resumen para quien la instala (las notas completas están en la Release de GitHub):
- **Ensamblar:** arrastrar piezas siempre activo (sin tecla `G`), Dejar caer al plano XY, Alt para subir y bajar, Mayús para la altura con la opción apagada; copiar y pegar cuerpos entre diseños; menú radial alineado.
- **Generadores:** aviso al reabrir si se pierde lo editado a mano; clips de la Caja con tapa en cuña y desmontables; flechas y arcos del Par; interlineado en % del Letrero; avisos de paredes que se rompen.
- **Exportar e imprimir:** color por cuerpo en el 3MF; revisión de paredes hasta 20 000 caras y voladizos.
- **Interfaz:** errores del kernel en español con causa y consejo; vista previa opaca; flechas de Extruir, Revolución, Agujero y Unión; varias copias de recuperación y aviso de archivo abierto en otra ventana.
- **Correcciones:** el chaflán que cerraba el programa en algunas esquinas; los sketches usados que tapaban las aristas en Redondeo, Chaflán y Vaciado; editar una pieza de un generador la sacaba de su grupo.
- Suite del núcleo 451 casos; prueba de interfaz 79 de 79 pasos.
- **Formato `.nuf`:** sin cambios de formato; los generadores guardan respuestas nuevas (`clip_tipo`, `clip_holgura`, `interlinea_pct`…) que la 0.2.2 ignora.
- **Volver atrás:** instalar la 0.2.2 desde las Releases; en el código, `git revert -m 1 e35a279` (fusión de `integracion/mejoras`).

---

## 3 dic. 2026 — Arreglos tras la prueba manual: el chaflán ya no cierra el programa y los bocetos usados no tapan las aristas
En `integracion/mejoras`.
- **Cierre al hacer un chaflán** (informe de cierre del 3 dic.): OpenCASCADE leía un puntero nulo en `ChFi3d_Builder::PerformOneCorner` (esquina donde se juntan varias aristas) y el programa se cerraba. Ahora `edgeOperation` (`src/geometry/src/Modeling.cpp`, usado por Redondeo y Chaflán) ejecuta `Build` dentro de `guarded()` (nuevo `nuf/geometry/Guarded.hpp` + `src/geometry/src/Guarded.cpp`, `__try/__except` solo para fallos de memoria; las excepciones de C++ pasan igual): el fallo sale como el error de siempre («No se pudo…: … el núcleo geométrico falló en una esquina…») y el constructor de OCCT se deja sin liberar (su estado ya no es fiable). Prueba `[guarded]` en `tests/test_modeling.cpp`.
- **Bocetos durante Redondeo, Chaflán y Vaciado:** al abrir cualquier herramienta se mostraban todos los bocetos (pensado para elegir perfiles en Extruir o Revolución), y en estas tres tapaban las aristas de la base y se elegían por error. Nuevo `FeatureTool::usesSketches()` (false en `EdgeTool` y `ShellTool`); `MainWindowView.cpp` solo fuerza todos visibles si la herramienta los usa. Paso de interfaz nuevo `InterfaceCheck_bocetos.cpp` (falla sin el arreglo y pasa con él). Guía: ARI.5 y ARI.6.
- Para volver atrás: quitar `guarded(...)` en `edgeOperation` (volver a `buildCancellable(maker)` con el constructor en la pila) y el override `usesSketches()`.

---

## 3 dic. 2026 — PK11: clips de la Caja con tapa más resistentes y fáciles de quitar; auditoría de resistencia de los generadores
Rama `feature/pk11-clips`. Para volver atrás: no fusionarla, o `git revert -m 1` de su fusión.
- **Clip de la Caja con tapa** (`BoxWithLid::make`, sección «3. Los clips»): el brazo pasa de una lengüeta plana de 1,2 mm a una **cuña** de 1,8 mm en la raíz y 1,0 en la punta (cuatro tramos), con el **rincón interno de la raíz redondeado** (radio 0,8, un relleno y un cilindro restado) y el gancho con la **cara de retención a 45°**; los desmontables llevan además una **pestaña en cuña** de 2 mm en la punta para soltarlos con el dedo o una uña. Pregunta nueva «Tipo de clips» (`clip_tipo`: desmontables de fábrica / fijos con cara recta y sin pestaña). El resalte de la caja sube 0,7 mm (hacia la tapa) para dejar sitio al gancho más grueso; «Largo de los clips» sube su mínimo de 5 a 6 mm (con el redondeo a menos largo tocaría el resalte). **Cambian a propósito** los volúmenes por omisión de la tapa con clips (`test_generators_audit.cpp`, `test_worm.cpp`: la tapa llega ahora a X = 54,85 por la pestaña).
- **Auditoría** (tabla en `docs/generadores.md` y el informe PK11): cuatro avisos con palabras donde una medida dejaba una pared que se rompe: poste de tornillo con menos de 1,2 mm de pared, nudillo de bisagra con el pasador demasiado grueso, anilla del llavero con menos de 1,2 mm alrededor del agujero, y guía del bote deslizante que dejaba 0,4 mm de pared (ahora mínimo 0,8, como decía su ayuda).
- Archivos: `src/document/src/Generators.cpp`, `tests/test_generators_audit.cpp` (pruebas `[pk11]`), `tests/test_worm.cpp` (valor actualizado), `docs/generadores.md`, `docs/guia-de-pruebas.md`, `docs/hoja-de-ruta.md`.

---

## 2 dic. 2026 — PK12: Alt para subir y bajar al arrastrar, y el menú radial ya no se ve desfasado

- **Alt al arrastrar:** mantener `Alt` al pulsar un cuerpo (o durante el arrastre) lo mueve solo en Z desde el primer movimiento, con «Dejar caer» apagado y encendido (encendido: la pieza parte ya caída al plano y queda a la altura que elijas; no se vuelve a dejar caer). `Mayús` durante el arrastre sigue igual con «Dejar caer» apagado. Soltar `Alt` tras el arrastre no abre el menú de Windows. Archivos: `Viewport.hpp/.cpp`, `ViewportImpl.hpp` (modo `GroundOrAltVertical`, `keyReleaseEvent`), `MainWindowAssembly.cpp` (modo y mensajes).
- **Menú radial desfasado (causa real):** el anillo dibujaba cada sector un paso (45° con 8 sectores) girado en sentido horario respecto de los iconos y de `sectorAt`; al mover el ratón se resaltaba el sector vecino. Además, un clic derecho con el temblor de la mano desplazaba la vista (OpenCASCADE desplazaba con el primer píxel); ahora el visor no le pasa el clic derecho hasta que el ratón se mueve más de 6 px. Archivos: `RadialMenu.cpp/.hpp`, `Viewport.cpp`.
- Pruebas de interfaz: «Arrastrar: Dejar caer…» (ampliado, paso 5 con Alt) y «Menú radial: centrado en el cursor…» (nuevo, `InterfaceCheck_pk12.cpp`).
- **Volver atrás:** no fusionar la rama `feature/pk12-alt-menu`, o `git revert` de su fusión.

---

## 2 dic. 2026 — PK7c: arrastrar piezas con «Dejar caer al plano XY» y altura con Mayús (A6)
Rama `feature/pk7c-dejar-caer`. Para volver atrás: no fusionarla, o `git revert -m 1` de su fusión.
- Al arrastrar un cuerpo suelto ya no se mueve sobre el plano de la pantalla (se hundía bajo el plano XY): se mueve **solo en X e Y**, cortando el rayo del ratón con el plano horizontal del punto agarrado (con la vista casi de canto, < 10°, se proyecta el movimiento de pantalla sobre X/Y). Opción **Vista › Dejar caer al plano XY al arrastrar** (encendida por omisión, se recuerda en QSettings `assembly/dropToPlane`): la base (z mínima) queda en z = 0, también si la pieza estaba en el aire (la barra de estado lo dice); la bajada va en el mismo Mover (un solo paso de deshacer). Apagada: conserva la altura y, con **Mayús mantenido durante el arrastre**, solo sube o baja (se vuelve a anclar al cambiar, sin saltos); con Dejar caer encendido Mayús no cambia la altura (la barra de estado dice que apagues la opción). Mayús al pulsar sigue siendo el rectángulo de selección; las uniones, los fijos y el clic sin mover no cambian.
- Archivos: `Viewport.hpp/.cpp`, `ViewportImpl.hpp` (`setBodyDragMotion`, `Impl::bodyDragDelta`), `MainWindowAssembly.cpp` (`beginBodyDrag`, `moveBodyDrag`), `MainWindowMenus.cpp`, `MainWindow.hpp`, paso `DropToPlaneDrag` en `InterfaceCheck_pk7.cpp`.

---

## 2 dic. 2026 — G1 (arreglo tras la prueba manual): editar con su panel una operación de un generador la deja en su grupo
En `integracion/mejoras`. La prueba manual vio que al reabrir una Caja con tapa después de cambiar a mano el ancho no salía el aviso.
Causa: `FeatureTool::make()` (`src/app/src/FeatureTools.cpp`) construye la operación nueva desde cero y no copiaba `origin` (la marca de
generador), así que la operación editada salía del grupo y `ReplaceRecipe::handEdited` no la veía. Ahora copia `origin` del original
(mismo tipo). La prueba del núcleo de G1 editaba con `clone()`, que sí la conserva: por eso no lo vio. Paso de interfaz nuevo
`InterfaceCheck_g1.cpp` (edita con el panel de verdad; falla sin el arreglo y pasa con él). Guía: VPR.10.
Para volver atrás: quitar las 4 líneas de `origin` en `FeatureTool::make()` y el paso (archivo y su línea en `src/app/CMakeLists.txt`).

---

## 2 dic. 2026 — PK10: cierre de la hoja de ruta tras las mejoras pequeñas (solo documentación)
Rama `feature/pk10-docs`. Para volver atrás: no fusionarla, o `git revert -m 1` de su fusión.
- `hoja-de-ruta.md`: las casillas de cotas sin valor y de expresiones con cm (categoría P) se cierran como «No se hace»; M1 asimétrico, M3, U1, V3 y V4 pasan a «X — Más adelante»; se marcan como hechas E9, A6, A7, T2/AU4, F4, U3 y la cancelación de exportar, y como hechas en parte (con «Hecho … Pendiente de …») G1, G4, G5, F2, F3, I1, U4, AU4 y AU5; se corrigen los textos viejos (flecha del cable y del tamaño del texto, tecla `G`, reproducir de la timeline).
- `registro-de-cambios.md`: separador `---` entre todas las entradas (faltaba en 13 sitios, p. ej. tras PK0). `guia-de-pruebas.md`: sin IDs repetidos; no se tocó.

---

## 2 dic. 2026 — PK7b: copiar y pegar cuerpos entre diseños con el portapapeles del sistema (A7)
Rama `feature/pk7b-portapapeles`. Para volver atrás: no fusionarla, o `git revert -m 1` de su fusión.
- `Ctrl+C` deja además en el portapapeles del sistema (tipo `application/x-nufiocad-cuerpos`) la **forma final** de cada cuerpo elegido (BREP ya reparado, el mismo que guarda un STEP importado) con su nombre y color; se prepara en segundo plano (`MainWindowAssembly.cpp`: `copyBodies`). `Ctrl+V` en el mismo diseño y ventana sigue duplicando con la historia (`duplicateBodies`); en otro diseño u otra ventana (o tras abrir otro archivo) pega los cuerpos como **importados**, en un solo paso de deshacer (`PasteBodies`, `pasteBodies`). Datos ajenos o rotos: mensaje en la barra de estado, el diseño no cambia.
- Formato y validación en `io::makeClipboardEntry`, `encodeBodyClipboard`, `bodyClipboardOrigin` y `decodeBodyClipboard` (`DocumentFile.hpp/.cpp`); los datos se leen con límites (nunca se sale de la memoria) y cada BREP se abre para validarlo.
- Pruebas nuevas en `tests/test_document_file.cpp` (`[portapapeles]`) y paso de interfaz nuevo `InterfaceCheck_pk7b.cpp`.

---

## 2 dic. 2026 — PK7: arrastrar piezas siempre activo, como en Fusion (A6)
Rama `feature/pk7-arrastrar`. Para volver atrás: no fusionarla, o `git revert -m 1` de su fusión.
- **Arrastrar piezas ya no es un modo:** se quitan el botón «Arrastrar piezas», su entrada de menú y la tecla `G` (`MainWindowMenus.cpp`, `MainWindowView.cpp`, `MainWindow.hpp`). Pulsar un cuerpo y mover más de 3 píxeles lo arrastra (`Viewport::mousePressEvent/mouseMoveEvent/mouseReleaseEvent`); un clic sin mover sigue seleccionando (la pulsación se repite a OpenCASCADE al soltar); sobre el vacío, el botón derecho/central y con una herramienta o un sketch abiertos, todo sigue como antes (se orbita).
- Un cuerpo fijo no se agarra (se orbita) y al mover avisa en la barra de estado (nueva señal `Viewport::bodyDragRefused`). El plano del arrastre sigue siendo el de la pantalla; `Ctrl` pega a la rejilla; con una unión solo se mueve como ella permite; cada arrastre es un paso de deshacer.
- Paso de interfaz nuevo `InterfaceCheck_pk7.cpp`.

---

## 2 dic. 2026 — PK5: color por filamento al exportar 3MF y revisión de impresión de piezas grandes
- **Color por filamento (F3):** el diálogo de Exportar, con formato 3MF, enseña «Filamentos:» con una muestra de color por cada cuerpo marcado (la paleta de fábrica de 8 como valor inicial); un clic abre el selector de color y «De fábrica» vuelve a la paleta. El 3MF escribe el color elegido en el material de cada cuerpo (`displaycolor`); el que no se toca sale igual que antes. Archivos: `ExportDialog.cpp/.hpp` (`filamentColors()`, `rebuildFilaments()`), `MainWindow.hpp` (`ExportJob::colors`, un color opcional por cuerpo) y `MainWindowView.cpp`, `Exchange.cpp/.hpp` (`defaultFilamentColor()`, la paleta). Los ajustes de impresión de Bambu/Orca quedan fuera. «Sin elegir» es un `std::optional` vacío (`ThreeMfPart::rgb`): el negro puro se guarda como negro.
- **Revisión de impresión (I1):** `Printability.cpp` no revisaba paredes ni voladizos con más de 1 500 caras. Las paredes comparaban todas las caras con todas (cuadrático); ahora cada cara solo se compara con las de normal opuesta, repartidas por celdas de normal y ordenadas por distancia (casi lineal). Los voladizos se medían mallando todo el cuerpo; ahora las caras planas se miden sobre el sólido (normal y área exactas) y solo las curvas se mallan, y el informe dice qué caras son (`OverhangReport::faces`): el aviso de voladizo lleva «ver en la vista». La validez (`isValid`) se calculaba dos veces por cuerpo: ahora una. Topes nuevos: paredes hasta 20 000 caras, voladizos hasta 5 000; más allá, un aviso dice que no se revisó. Archivos: `Printability.cpp`, `Exchange.cpp/.hpp` (`analyzeOverhang`).
- **Medida** (este equipo, build de publicación; cajas de 0,3 × 1 × 1 mm sueltas, 6 caras cada una; prueba oculta `nuf_tests "[.medida-impresion]"`): paredes 16 ms con 1 536 caras y 204 ms con 19 494; voladizos 81 ms con 1 536 y unos 250 ms con 4 700. Antes, con el tope de 1 500, la revisión no hacía ni lo uno ni lo otro. Lo que más tarda ya no es nuestro: `Shape::isValid` (BRepCheck de OpenCASCADE) cuesta ~0,19 ms por cara con cajas sueltas (0,3 s con 1 536 caras) y mucho más con una cara de cientos de contornos (1,4 s con una placa de 1 606 caras y 400 agujeros; 10 s con 4 906), y la comprobación de aristas abiertas se suma a eso: por eso la revisión completa de una pieza de miles de caras pasa de 300 ms aunque paredes y voladizos no. Va en un hilo de trabajo, sin bloquear la ventana.
- **Volver atrás:** revertir la fusión; no cambia el formato de ningún archivo `.nuf`.

---

## 2 dic. 2026 — PK1: flecha del redondeo en aristas curvas y pasos de prueba de las flechas de Extruir, Revolución, Agujero y Unión
- **Redondeo / chaflán de una arista curva:** `EdgeTool::dimensionArrow` ya no devuelve nada si la arista es una circunferencia o un arco (el borde de la tapa de un cilindro): la flecha sale del punto medio de la curva, perpendicular a su tangente y hacia el centro de la pieza, igual que en una arista recta. Una curva que no es círculo ni arco (elipse, spline) sigue sin flecha. La detección del punto y la tangente está en la función `edgeSpot` (sin tocar la geometría). Archivos: `src/app/src/FeatureToolsProfile.cpp`; `FeatureTools.hpp` (solo `friend struct InterfaceCheckSteps`, que obliga a compilar con `/limpio`).
- **Pruebas de interfaz:** `src/app/src/InterfaceCheck_flechas.cpp` (nuevo, listado en `src/app/CMakeLists.txt`): «Flechas de Extruir, Revolución, Agujero y Unión» (cada medida visible tiene flecha o arco, la flecha tiene largo y no queda un cuadro numérico sin registrar; Extruir y Revolución con «Dos lados», Agujero simple, abocardado, avellanado y sobre una cara, Unión en cinco tipos) y «Redondeo: flecha del radio en el borde curvo de un cilindro».
- **Hueco conocido:** la inclinación X/Y de la unión esférica (`tiltX`, `tiltY`) se registra como medida pero no tiene flecha ni arco (`FeatureToolsMore.cpp`, fuera de este encargo); el paso la exime a propósito.
- **Volver atrás:** revertir la fusión de `feature/pk1-flechas`.

---

## 2 dic. 2026 — G1: avisar antes de perder lo editado a mano al reabrir un generador
- Al aceptar un generador reabierto (clic derecho › «Reabrir «…»…»), si alguna operación del grupo (o un parámetro de la receta) se cambió a mano desde que se generó, sale un cuadro «Rehacer «…» descartará los cambios hechos a mano en: … ¿Continuar?» con Aceptar y Cancelar (hasta 5 nombres y «y N más»). Cancelar no cambia nada y el formulario sigue abierto; Aceptar rehace como antes (y se deshace igual). Sin cambios a mano no sale el cuadro.
- Detección (`ReplaceRecipe::handEdited`): compara cada operación con la que daría la receta con las respuestas guardadas, sin recalcular geometría: números sin expresión, expresiones, dependencias y, en los sketches, curvas y cotas. No detecta cambios en opciones sin número (dirección, tipo de operación…). Archivos: `src/commands/src/ReplaceRecipe.cpp` y su `.hpp`, `src/app/src/MainWindow.cpp` (`finishTool`); pruebas en `tests/test_edge_ops.cpp` y `tests/test_generators_audit.cpp` (`[reopen]`). Para volver atrás: revertir el commit.

---

## Varias copias de recuperación y aviso de archivo ya abierto (2 dic. 2026, rama `feature/pk4-recuperacion`)

- **F4:** `offerRecovery` ofrecía solo la copia huérfana más reciente. Ahora, al «Descartar», borra solo esa y ofrece la siguiente (el aviso dice cuántas más antiguas hay); «Restaurar» y «×» no tocan las demás. Archivos: `MainWindowFiles.cpp`.
- **AU5:** nueva clase `DocumentLock` (`Recovery.hpp/.cpp`): un `QLockFile` por documento en `AppData/bloqueos/doc-<hash de la ruta>.lock` (nada junto al archivo del usuario). Al abrir un `.nuf` que otra ventana o instancia tiene abierto, `openPath` avisa y ofrece «Abrir en solo lectura» (el diseño queda sin ruta: «Guardar» pide otro nombre) o «Cancelar». El bloqueo se suelta al abrir otro, crear uno nuevo y al cerrar; «Guardar como» lo mueve al archivo nuevo. Un bloqueo de un proceso que murió se recupera solo (sin caducidad por edad). Si la carpeta de datos no se puede escribir, se abre normal. `MainWindow.hpp`: un miembro (`// PK4`).
- **Guardar (vuelta 2):** `writeTo` comprueba el bloqueo del destino antes de escribir; si otra ventana lo tiene, avisa y no escribe. Una copia restaurada toma el bloqueo de su ruta de origen (si está ocupada, queda como solo lectura). El título muestra «(solo lectura)» (cambio mínimo en `MainWindow::updateTitle`, fuera de la lista de archivos del encargo).
- **Límite:** la clave del bloqueo es la ruta canónica en minúsculas: no distingue enlaces duros ni la misma carpeta vista como unidad de red/UNC y como ruta local, ni protege entre equipos.
- **Prueba:** pasos de interfaz en `InterfaceCheck_pk4.cpp`.
- **Volver atrás:** revertir la fusión de `feature/pk4-recuperacion`.

---

## 2 dic. 2026 — PK2: flechas del Par de engranajes, interlineado en % y clips con holgura y chaflán
- **Flechas del Par (E9):** el juego tiene flecha (a lo largo de la línea de ejes, desde el eje de la rueda 2 sin juego) y los ángulos de presión y de hélice tienen arco, con el mismo dibujo que la herramienta Engranaje. Nueva interfaz en `Generators.hpp`: `Generator::arcs()` (`ArcSpec`: eje, dirección de salida, centro y radio del arco); `GeneratorTool::dimensionArc` lo dibuja. Archivos: `src/document/src/Generators.cpp` (`GearPair::arrows`, `GearPair::arcs`), `src/app/src/GeneratorTool.cpp/.hpp`; paso nuevo de la prueba de interfaz en `src/app/src/InterfaceCheck_pk2.cpp`.
- **Interlineado en % (G5):** el Letrero pregunta «Interlineado (%)» (`interlinea_pct`, 50 – 300, 100 de fábrica; 100 % = 1,2 veces el tamaño del texto). Los diseños viejos traen `interlinea` en mm y siguen dando lo mismo (`lineSpacingMm`). Un diseño nuevo parte de 100 %: con el texto de 20 mm de fábrica son 24 mm de base a base, igual que antes (1,1 × 20 + 2); con otros tamaños la separación de fábrica cambia un poco (ahora es proporcional).
- **Clips con holgura y chaflán (G4):** la Caja con tapa pregunta «Holgura de los clips» (`clip_holgura`, 0,2 de fábrica = lo que había) y «Chaflán de entrada del gancho» (`clip_chaflan`, 0 de fábrica: sin cambio); el chaflán se hace con tres escalones. Los diseños anteriores se leen con 0,2 y sin chaflán.
- Pruebas (`tests/test_generators_audit.cpp`, etiqueta `[pk2]`). Para volver atrás: revertir el commit; los diseños guardados con las claves nuevas las ignoran los generadores anteriores.

---

## 2 dic. 2026 — PK6: errores del kernel en español y vista previa opaca
- **Errores (U3):** el mensaje de un fallo del kernel ahora es «No se pudo …. Causa probable: …. Qué probar: ….» y el texto técnico de OpenCASCADE (en inglés) pasa a un texto secundario al final, «Detalle técnico: …». El consejo depende de la causa (vector de longitud cero, valor negativo, ángulo fuera de rango, perfil abierto…) y solo cuando no hay uno propio se usa el fijo de la operación. Archivo: `src/geometry/src/Modeling.cpp` (`kernelFailureMessage`, nueva, y `kernelFailure`); prueba en `tests/test_modeling.cpp`. Para volver atrás: revertir el commit.
- **Vista previa opaca (U4):** casilla en Archivo › Configuración, «Vista previa opaca de los generadores y herramientas»; se guarda en `view/opaquePreview` y se recuerda al reabrir. Archivos: `src/app/src/SettingsDialog.cpp`, `src/render/src/ViewportBodies.cpp`. Pendiente: los segundos transcurridos en «Calculando…» (el distintivo está en `MainWindow.cpp`, fuera de esta entrega).

---

## Andamio de la prueba de interfaz: pasos en archivos propios (2 dic. 2026, rama `feature/pk0-andamio`)

- **Qué:** `InterfaceCheckExtras.hpp` registra pasos extra (`NUF_EXTRA_STEP`) que `InterfaceCheck::run()` ejecuta antes del paso final; cada paquete añade el suyo en `InterfaceCheck_<paquete>.cpp` sin tocar `InterfaceCheck.cpp`. Una línea `friend` en `MainWindow.hpp`. El paso «Coste de dibujar la vista vacía» se movió a `InterfaceCheck_ejemplo.cpp` (mismo nombre, mismo orden). Cómo añadir uno: `docs/desarrollo.md`.
- **Volver atrás:** revertir la fusión de `feature/pk0-andamio`.

---

## Regiones con las mismas curvas se extruyen por separado (2 dic. 2026, rama `feature/regiones-distintas`)

- **Causa:** `ProfileRef` identificaba una región solo por el conjunto de curvas de su contorno exterior. Un círculo cruzado por una recta, dos círculos solapados, un círculo sobre el lado de un cuadrado o el círculo con la elipse de `Error2.nuf` dan regiones que usan las mismas curvas: todas tenían la misma referencia y `resolveProfile` devolvía siempre la primera (se extruía dos veces la misma, sin aviso). No era un fallo de OpenCASCADE ni de la detección de regiones.
- **Arreglo (`Features.hpp/.cpp`, `Profiles.hpp/.cpp`):** `ProfileRef` guarda además un **punto interior** de la región (el del polígono más lejos de todos los bordes, calculado por `sketch::interiorPoint`), su **área** y su **centroide**. La nueva `matchProfile` toma las regiones con las mismas curvas (o, si el sketch se editó, las que comparten más, al menos la mitad) y entre ellas elige la que **contiene el punto**; si ninguna lo contiene, la de centroide más cercano y área más parecida; un empate exacto se marca `ambiguous`. `resolveProfile` sigue existiendo y usa `matchProfile`.
- **Avisos (`FeaturesCommon.hpp`, `regionsOf`):** «Una región elegida en “Extrusión2” no se distingue de otra con las mismas curvas: edita la operación y vuelve a elegirlas» (archivos viejos con varias regiones iguales; se usa la primera), y «“Extrusión2” elige más de una vez la misma región: se usa una sola vez» (dos referencias que dan a la misma región, p. ej. el `Error2.nuf` viejo). Un archivo viejo con una sola región posible se abre sin aviso, igual que antes.
- **Herramientas (`FeatureTools.cpp`):** al editar una operación solo se marca en la vista la región elegida (antes se marcaban todas las que compartían curvas); una región no se elige dos veces.
- **Formato del archivo `.nuf` (`DocumentFile.cpp`):** cada perfil de una extrusión, revolución, barrido, loft o vaciado guarda, además de `sketch` y `outer`, los campos `point` (`[x, y]`), `area` y `centroid` (`[x, y]`). Los tres van juntos y son opcionales al leer: un archivo sin ellos se abre como antes. Un archivo nuevo en la 0.2.1 sigue abriendo (los campos extra se ignoran), pero ahí vuelve el comportamiento viejo con regiones que comparten curvas.
- **Pruebas:** `tests/test_profile_ref.cpp` (etiqueta `[perfil-ref]`): seis casos del adversario (círculo y recta, cuerda, círculo en cuatro, Venn, círculo sobre el lado de un cuadrado, elipse cortada) más Sketch1 y Sketch2 de `Error2`: referencias distintas, `resolveProfile` devuelve cada región, extruir todas suma las áreas, cada una por separado, ida y vuelta por archivo, sketch editado, avisos y referencia vieja. Guía: filas `REG.1` a `REG.6` (3.1.2).
- **Volver atrás:** revertir la fusión de `feature/regiones-distintas`; los archivos guardados con los campos nuevos siguen abriendo (se ignoran).

---

## Versión 0.2.2: regiones del sketch que se tocan o comparten curvas (2 dic. 2026)

Versión de corrección. Resumen para quien la instala:
- **Cada región se extruye por separado.** Un círculo cruzado por una elipse o por una línea (o dos círculos que se solapan) daba regiones con las mismas curvas alrededor: al elegir una segunda región se extruía otra vez la primera. Ahora cada región elegida se recuerda por sus curvas, un punto de su interior, su área y su centro (`feature/regiones-distintas`). Un archivo guardado con la 0.2.1 que tenga ese caso avisa «no se distingue de otra…»: edita la operación y vuelve a elegir la región.
- **Figuras que se tocan en un punto o se cortan con elipses y splines** forman sus regiones y se extruyen (antes un tramo de elipse cortado no daba cara). Si OpenCASCADE no puede construir una región que solo se toca en un punto, avisa «Las figuras se tocan casi en un punto: sepáralas o solápalas un poco» en vez de dar un sólido roto (`feature/perfiles-tangencias`).
- **Importar SVG:** `use`, `defs`, `symbol` y los estilos `display:none` / `visibility:hidden`; avisa de lo que no importa; no se cuelga con archivos hostiles (`feature/svg-use-estilos`).
- Trabajo hecho con agentes trabajadores y revisores independientes (informes en el registro de cada rama abajo); suite del núcleo 434 casos y prueba de interfaz 67 de 67 pasos.
- **Formato `.nuf`:** las regiones guardan campos nuevos opcionales (`point`, `area`, `centroid`); la 0.2.1 abre los archivos nuevos (los ignora).
- **Volver atrás:** instalar la 0.2.1 desde las Releases; en el código, `git revert -m 1` de la fusión de `integracion/auditoria-sketch`.

---

## Importar SVG: `use`, `symbol`, estilos de visibilidad y avisos (2 dic. 2026, feature/svg-use-estilos)

- **`<use>`, `<defs>` y `<symbol>`** (`Svg.cpp`): el archivo se lee ahora en un árbol sin recursión (las etiquetas y los atributos son posiciones en el texto, sin copiar cadenas) y se dibuja siguiendo los `use` (`href` y `xlink:href`), con `x`, `y`, `transform` y el `viewBox` de `symbol` y `svg` anidado. Lo de `defs` no se dibuja solo.
- **Protección por trabajo, no por elementos:** ciclos de `use` (directos o indirectos), 1 000 000 de elementos visitados a través de `use` (cada copia cuenta), 1 000 000 de curvas (el tope se aplica mientras se lee cada trazado, no después), 128 MB de datos de trazado (`d`) y puntos (`points`) analizados (si se pasa, se lee hasta el tope y se avisa); los atributos vacíos `=""` no se guardan y cada atributo cuenta 8 bytes para decidir si un elemento es «pesado», 200 niveles al dibujar y 100 al leer se cortan con un aviso en español. Los elementos con atributos largos se analizan una sola vez aunque se copien mil veces; así un SVG de 500 KB que copia un trazado cien mil veces tarda unos 70 ms (antes, 6 minutos) y uno de 50 MB con 10 millones de segmentos usa unos 370 MB de pico con la cadena de entrada incluida (antes, 1,5 GB). **Decisión del usuario:** el tope de curvas es de 1 000 000 (en `develop` no había: un dibujo mayor se importaba entero a costa de varios GB); se sube en `kMaxCurves` si hace falta.
- **Estilos:** `display:none` y `visibility:hidden` (atributo o `style`, con espacios y mayúsculas; `visibility` se hereda y un hijo puede volver a `visible`). Relleno, trazo y opacidad no cambian la geometría.
- **Avisos:** textos, imágenes y elementos sin soporte (cuántos y de qué tipo), `use` sin destino o externos, SVG incompleto, números fuera de rango (`1e400`, `nan`, más de 10 km), curvas que una transformación deja sin forma (`scale(0)`, viewBox enorme), `viewBox` no válido, `use` con ancho o alto negativo, raíz `display:none` y codificaciones no entendidas (UTF-16 con o sin marca sí se lee; el archivo se abre en binario, porque en modo texto un byte 0x1A de UTF-16 cortaba la lectura). Todo en un `try/catch` de «todo o nada». Si no sale ninguna geometría, Sketch › Importar muestra esos avisos (antes, un texto fijo sobre el texto del SVG).
- **Rendimiento:** SVG de 5000 elementos, 10 ms (23 ms en `develop`); 50 000 círculos con id, class y style, 45 ms (125 ms en `develop`); 1 millón de círculos, 250 MB de pico y 0,6 s (323 MB y 2 s en `develop`).
- **Pruebas:** `tests/test_svg.cpp` (etiquetas `[svg-use]`, `[svg-estilo]`, `[svg-robustez]`, `[svg-limites]`, y `[.svg-rendimiento]` oculta). Guía: filas `SVG.1` a `SVG.9` en su propia sección (2.8).
- **Sin comprobar en la aplicación:** la lectura de un `.svg` UTF-16 por `ifstream` en binario (el revisor la comprobó fuera de la interfaz); las pruebas leen de `istringstream`.
- **Volver atrás:** revertir la fusión de `feature/svg-use-estilos`; solo toca `Svg.cpp`, el aviso de `SketchSession::importDxf` y las pruebas.

---

## Perfiles con tangencias y elipses que se cruzan (2 dic. 2026, rama `feature/perfiles-tangencias`)

- **Arreglo:** las regiones con un tramo de elipse, arco de elipse o spline cortado por otra curva no formaban cara («Un perfil no forma una cara válida»): el corte se calculaba entre las polilíneas y caía hasta 0,03 fuera de la curva. Ahora los cruces y los contactos (tangencias exactas o a menos de la tolerancia, 1e-6) se afinan sobre las curvas exactas (`src/sketch/src/CurveContacts.cpp`, nuevo); un círculo tangente a otro entra en el grafo con un vértice en el contacto (la «luna» y el círculo pequeño ya no se solapan); en un vértice las curvas salen con su tangente exacta y, si son tangentes, se ordenan por curvatura; el área de cada región se integra sobre las curvas (`Profiles.cpp`). Pruebas: `tests/test_sketch_tangent.cpp`.
- **Segunda vuelta (revisión R-T1):** las escenas se prueban giradas (0; 0,3; π/2; π; 1,234) y en orden inverso, con áreas exactas. Las semillas de los contactos salen por subdivisión de las curvas, con tope por pareja, y el tramo donde dos curvas van juntas (≤ tolerancia) se recorre una sola vez: con curvas encimadas, 20 elipses casi iguales pasan de 5,8 s a 0,38 s y una spline duplicada de 50 s a 3 ms (la spline se evalúa sin reservar memoria: `BSpline::pointAt`). Una curva redibujada encima de otra (`liesOn`) se cuenta una vez: un círculo duplicado da 1 región, no 0. Un agujero casi tocando el borde se decide con la curva exacta, no con la polilínea. La lente fina entre dos círculos que casi se tocan ya no se pierde al girar (un tramo corto de curva no se tomaba como una recta repetida). En `SketchFaces.cpp`, el vértice de una región que pasa dos veces por un punto (la «luna») toma una tolerancia de 1e-5; si aun así el modelador no da cara o prisma válidos, se intenta reparar (`ShapeFix_Face`) y, si no, extruir avisa: «Las figuras se tocan casi en un punto: sepáralas o solápalas un poco».
- **Tercera vuelta (revisión R-T1b, regresiones de la segunda):** una recta mucho más larga que el círculo (semilargo 50 y 200 con radio 5) volvía a no partirlo, y un círculo que asoma por un lado de un rectángulo (de 2e-6 a 0,1) hacía desaparecer el rectángulo: el alcance con el que se da por encontrado un contacto usaba el trozo más largo (la recta entera) y tapaba el otro cruce, y el recorrido de un tramo casi tangente atravesaba la otra curva sin ver su segundo cruce (`CurveContacts.cpp`). Ahora una recta se parte por su longitud hasta que su trozo es comparable al de la otra curva, el alcance es un cuarto del trozo más corto, el recorrido amplio de un contacto no atraviesa la otra curva (el cruce que hay al otro lado conserva su punto) y un cruce limpio (cuerdas que se cortan con ángulo ancho y flecha pequeña) se afina sin partir hasta la tolerancia, con un solo punto de flecha en el primer nivel: el banco `[.bench-tangencias]` baja de 28,5 ms a 16,5 ms (develop 13,1 ms, ×1,26). `BSpline::pointAt(NaN)` devuelve NaN, como antes, en vez de salirse de los polos. Pruebas nuevas en `tests/test_sketch_tangent.cpp` (recta larga, círculo que asoma, cuadrado con un círculo a 1e-4, los dos casos del adversario con semilla 20261202 y `pointAt(NaN)`).
- **Límites que quedan:** (1) la luna de dos figuras tangentes por dentro es válida según hacia dónde mire el contacto: en las escenas giradas, el aviso «Las figuras se tocan casi en un punto» sale en cerca de la mitad de las lunas puras medidas (32 de 64 en las 8 lunas girando 8 ángulos: el círculo de radio 6 a 130°, la separación 1e-9 o 1e-7, el círculo de radio 9,9, la elipse…) y en ningún caso da un sólido roto al extruir recto. Pero la comprobación solo cubre el prisma recto: con desmoldeo (0,05 rad) o con una revolución, algunas de esas caras dan un sólido no válido sin aviso (ya pasaba en develop, que daba 50 y 8 sólidos rotos). Además, el aviso depende de que quien llama pase `origins` a `profileFace` (hoy solo lo hace `Modeling.cpp` al modelar); lo correcto sería un parámetro explícito, pero eso toca `Modeling.cpp`, fuera de esta tarea. Hace falta otra forma de construir la cara en el modelador. (2) 20 elipses casi iguales tardan ~0,4 s (40 tardan 1,6 s) frente a 11 ms en develop (que no daba esas regiones bien); la búsqueda en los tramos paralelos sigue siendo lo caro. (3) Dos curvas que van a menos de 4·1e-6 a lo largo de un tramo cuentan como un solo contacto en ese tramo. (4) Con la tolerancia de 1e-6, una recta que corta un círculo a una profundidad menor de 1e-6 no lo parte; de 2e-6 en adelante sí, y aparece la región fina que develop perdía.
- **Cuarta vuelta (T1d):** dos círculos tangentes por dentro (separación 0 o 1e-9) volvían a dar el aviso «Las figuras se tocan casi en un punto» en 4 de 7 giros, cuando `develop` extruía bien; ahora, antes del aviso, se prueba el contorno partido en sus contornos simples (exterior y agujero que lo toca) sin tolerancias ampliadas, como lo construía `develop`, y solo si falla también eso se avisa (además, la reparación con `ShapeFix_Face` tenía el contexto sin crear y se caía al usarlo). Prueba nueva en `tests/test_sketch_tangent.cpp`. Toda cara de un contorno con punto doble (ensanchada, reparada o partida) solo se acepta si su área coincide con la exacta del perfil: un contorno en «ocho» de lóbulos no anidados ya no puede extruir un solo lóbulo sin avisar.
- **Volver atrás:** revertir la fusión de la rama.

---

## Flujo Publicar solo manual y con comprobaciones (2 dic. 2026)

- `.github/workflows/publicar.yml` reescrito a partir de un análisis (informe P1): solo `workflow_dispatch` (nada de etiquetas ni `push`), `permissions: contents: read` salvo el job de la Release, `concurrency`, `timeout`s, vcpkg propio con caché que se guarda justo después de configurar (un fallo tardío no tira 70 min de OpenCASCADE), comprobación del ZIP desempaquetado (`comprobar-dependencias.ps1`, sin `vc_redist`, `--self-check` con PATH limpio), AppImage probado con `--self-check`, y la Release en borrador solo con `publicar` y desde `main`.
- **Primera ejecución (2 dic. 2026, Windows desde `main`, sin Release):** correcta; guardó la caché de vcpkg, compiló, pasó las pruebas del núcleo, empaquetó instalador y ZIP y el ZIP desempaquetado pasó la comprobación de dependencias. Linux sigue sin probar.
- **Volver atrás:** `git revert` de la fusión; el flujo anterior está en el historial.

---

## Versión 0.2.1 y auditoría 5: rendimiento, usabilidad, ACID y documentación (25 nov. 2026)

Resumen de la 0.2.1 respecto de la 0.2.0: menú radial centrado, aristas fáciles de elegir, timeline nueva, colocar con flechas y sombra, cinta y menús ordenados, bayoneta con tope y grada, auditorías 4 y 5. Detalle de la 5 en [`auditorias/auditoria-5-acid-usabilidad.md`](auditorias/auditoria-5-acid-usabilidad.md).

- **ACID:** órdenes todo o nada (`Batch`, `AddRecipe`, `CommandStack`), `SafeApplication` (`main.cpp`), archivo comprobado y con huella (`DocumentFile.cpp`, `NufFile.cpp`), temporal propio, reemplazo que espera al disco, abrir en solo lectura, exportar a un temporal (`Exchange.cpp`), aviso si el archivo cambió en el disco y nombres de los cuerpos incluidos aunque se guarde enseguida (`MainWindowFiles.cpp`).
- **Rendimiento:** una herramienta cerrada deja de escuchar al visor; la sombra usa la malla que ya existe (`ViewportHandles.cpp`): agarrar la flecha de un engranaje pasa de 270–1470 ms a 31 ms y con su forma real. Parada máxima de la prueba de interfaz: 117–208 ms según la pasada.
- **Usabilidad:** menú Sketch en cuatro submenús, letras de acceso sin repetir, ayuda en todas las acciones, y un paso de la prueba de interfaz que lo vigila.
- **Hotfix del paquete (25 nov. 2026, mismo número):** la primera 0.2.1 publicada llevaba `vc_redist.x64.exe` pero nadie lo ejecutaba: en un Windows sin las bibliotecas de Visual C++ el programa no arrancaba (ni con el instalador ni con el ZIP). Ahora van junto al programa (1,4 MB) y `vc_redist.x64.exe` ya no se copia: instalado pasa de 154 a 131 MB. `packaging/windows/comprobar-dependencias.ps1` lo vigila.
- **Exportar sin impresión 3D** (pedido del usuario: que sirva igual a quien solo modela): Archivo › Exportar ya no revisa la pieza para imprimir, ni muestra «Mi impresora», ni habla de impresión en los formatos (`ExportDialog.cpp`). Todo eso sigue en Archivo › Imprimir (Ctrl+P). Al exportar solo se avisa si la malla tiene un defecto. La prueba de interfaz comprueba que no quede ninguna palabra de impresión.
- **Documentación:** códigos de prueba únicos, sección 1.10 de la guía, enlaces y estado al día, opciones de línea de comandos que faltaban.
- **Pruebas:** `tests/test_acid.cpp` (8) y dos pasos más de interfaz (67 en total).
- **Volver atrás:** revertir la fusión de `feature/auditoria-rendimiento-consistencia` (lleva las auditorías 4 y 5). Un archivo guardado con tubos (versión 2 del esquema) no se abre en la 0.2.0, y lo dice.

---

## Auditoría 4: rendimiento, fiabilidad y consistencia (25 nov. 2026)

Detalle y medidas en [`auditorias/auditoria-4-rendimiento-consistencia.md`](auditorias/auditoria-4-rendimiento-consistencia.md).

- **El bote de rosca salía macizo y tardaba 5,3 s:** ahora sale hueco, con un hombro a 45° y en 0,83 s. La causa (`touches`, en `Modeling.cpp`) afectaba a cualquier operación con una rosca y a cualquier hueco cerrado. El chaflán de entrada de las roscas se hace en la propia superficie (5 ms en vez de 623).
- **Editar no desliga de los parámetros** (`ExpressionSpinBox`) ni pierde campos (`FeatureTool::make`, Cilindro y Rosca con sus campos completos; `CylinderFeature::topChamfer` nuevo, se guarda en el archivo).
- **Flechas en todas las medidas** (`Generator::ArrowSpec` con puntos del diseño, `GeneratorTool::dimensionArrow`; Engranaje, Dividir, Agujero, Redondeo, Cilindro y Rosca).
- **Herramientas:** `leaveViewport` al cerrar; el sufijo de parámetros se busca en el hilo de trabajo; los cuerpos fijos no se pierden al aceptar; el bote avisa de las medidas imposibles.
- **Pruebas:** `tests/test_generators_audit.cpp` y tres pasos en la prueba de interfaz (65 en total). La comprobación de las flechas con foco se omite, y lo dice, si Windows no da el primer plano a la ventana.
- **La grada de la bayoneta ya no abre la pared de la tapa** (pedido en la prueba): era una caja recta cuyas esquinas llegaban más afuera que el carril, que es redondo (con pines de 4 mm quedaban 0,05 mm de pared, y con otras medidas, un agujero). Ahora acaba justo en el fondo del carril («Tapa: pared de la guía»); la grada, el tope y las entradas no cambian. Para eso el Cilindro tiene **Diámetro interior** (un tubo; 0 = macizo), también en su panel, con su flecha y guardado en el archivo. Prueba con seis tamaños de pin, pared y bote, que falla con el código anterior.
- **Volver atrás:** revertir la fusión de `feature/auditoria-rendimiento-consistencia`.

---

## Segunda tanda de ajustes: menú Sólido, grada de la bayoneta y sombra al colocar (25 nov. 2026)

- **Menú «Sólido» de la barra superior en submenús** (`MainWindowMenus.cpp`): Crear, Modificar, Organizar, Construir e Inspeccionar, en vez de treinta entradas seguidas. Las acciones y sus atajos son los mismos.
- **Bayoneta con grada** (`Generators.cpp`): el hueco de cierre pasa a ser una grada de cierre, pegada al tope y del ancho justo de un pin, más hondo que la guía. Los pines descansan en ella al cerrar; para abrir hay que levantar la tapa por encima del escalón. Campo nuevo «Altura de la grada» (1,5 mm por defecto) que es lo que hay que levantar. Prueba de ajuste ampliada (`test_edge_ops.cpp`).
- **Sombra al arrastrar las flechas de colocación** (`FeatureTools.cpp`): al agarrar una flecha de Caja, Cilindro, Engranaje, Rosca… el cuerpo nuevo se quita de su sitio y queda una sombra translúcida que sigue al arrastre, sin recalcular; al soltar se calcula en su sitio nuevo. Un cuerpo con más de 60 caras (un engranaje) usa como sombra su caja envolvente, para que agarrar la flecha no se quede pensando; el mallado de las sombras es más grueso (`ViewportHandles.cpp`).
- Al abrir Mover y girar se piden los tres ejes del gizmo aunque una colocación los hubiera dejado en dos.
- Prueba de interfaz: paso nuevo que arrastra las flechas en Engranaje y comprueba que la posición sigue al arrastre y que al soltar queda una vista previa válida.
- **Documentación:** README del proyecto con una captura; `docs/capturas/` (ventana con la herramienta Caja y las flechas, menú Sólido en submenús); el apartado de la bayoneta en `generadores.md`; un bloque «AJ» en la hoja de ruta con lo pendiente; `desarrollo.md` dice de dónde salen las capturas.
- **Volver atrás:** revertir la fusión de `feature/menu-solido-grada`.

---

## Ajustes: colocar con flechas, cinta con desplegables y bayoneta con tope (24 nov. 2026)

- **Colocar un cuerpo nuevo con flechas** (`FeatureTools.cpp`: `syncPlacementGizmo`; `Viewport::setGizmoAxes`): en Caja, Cilindro, Engranaje, Rosca y las demás herramientas con «Plano o cara» y posición X/Y, mientras el plano es el XY de origen aparecen las flechas X (roja) e Y (verde) del gizmo de mover (sin la Z). Arrastrar una cambia la posición X o Y (con Ctrl se pega a la rejilla) y la sombra se mueve con ella, así el cuerpo nuevo se aparta del origen sin que se fusione con lo que haya ahí. Los cuadros de posición siguen valiendo.
- **Cinta SÓLIDO con desplegables** (`MainWindowMenus.cpp`): las herramientas parecidas van juntas en un botón con menú que recuerda la última usada: Extruir/Revolución/Barrido/Loft, Caja/Cilindro, Redondeo/Chaflán, Simetría/Dividir/Patrón, Alinear/Unión/Vínculo y Plano/Eje. De 30 botones pasa a 20.
- **Bayoneta del bote con tapa** (`Generators.cpp`, `JarWithLid`): la guía de la tapa va un peldaño más arriba que las entradas, así que para girar hay que levantar la tapa un poco; al final del giro hay un tope (un muro junto a cada entrada) que no deja seguir hasta la entrada siguiente, y un hueco de cierre donde el pin cae al soltar. Para abrir hay que levantar la tapa y girar de vuelta hasta las entradas. Prueba de ajuste actualizada (`test_edge_ops.cpp`).
- Se incluye la rama de la timeline (`feature/timeline-mejoras`) porque aún no estaba en `develop`.
- **Volver atrás:** revertir la fusión de `feature/ajustes-colocacion-menus-bayoneta`.

---

## Hotfix: elegir aristas en Redondeo y Chaflán (24 nov. 2026)

- `Viewport::setEdgeAssist` (`ViewportHandles.cpp`, `ViewportScene.cpp`): mientras Redondeo o Chaflán están abiertos, la zona donde el cursor agarra una arista es más ancha (7 px en vez de 2; las aristas pesan más que las caras, así que ganan a la cara de detrás) y la arista más cercana se marca en naranja y en negrita (una arista temporal encima, que no se puede agarrar).
- `EdgeTool` (`FeatureToolsProfile.cpp`): se recuerdan las caras elegidas; con una, todas sus aristas (como antes); con dos o más, solo las que comparten (la unión entre ellas). Las aristas elegidas a mano no se tocan al rehacer.
- Prueba de interfaz: dos caras vecinas dejan solo su arista común y quitar una vuelve a las de la otra; al barrer el cursor se marca una arista y se ve naranja en pantalla.
- Nota de compilación: tras cambiar un `.hpp` de la interfaz hay que tocar (o recompilar) todos los `.cpp` que lo incluyen; con una compilación parcial la prueba se cayó por corrupción de memoria (tamaños distintos de `EdgeTool`).
- **Volver atrás:** revertir la fusión de `feature/hotfix-seleccion-aristas`.

---

## Timeline: barra de desplazamiento, selección múltiple e iconos nuevos (24 nov. 2026)

- `ModelPanels.cpp/.hpp` (`TimelineWidget`): el ancho mínimo es el de todas las fichas, así que el área de desplazamiento saca su barra horizontal (antes las de la derecha se perdían); rueda del ratón de lado, desplazamiento automático al arrastrar cerca de un borde y al añadir operaciones.
- Selección de varias fichas **seguidas** (Mayús+clic rango, Ctrl+clic suma o quita un extremo, Ctrl+A, flechas, Esc); Supr las borra, arrastrar o Alt+←/→ las mueve juntas y el menú del clic derecho actúa sobre todas.
- `FeatureCommands`: `Batch` (varias órdenes como un solo paso de Deshacer). `MainWindow`: `deleteFeatures`, `moveFeatures` (comprueba que el bloque no cruce lo que necesita o lo que lo usa), `showSelectionMenu`.
- Los botones de reproducción (inicio, atrás, reproducir/pausa, adelante, final) usan iconos SVG nuevos (`timeline-*.svg`) en vez de símbolos de texto.
- Iconos: cada ficha usa el icono de su herramienta (`resources/icons/ui`) en vez de un símbolo de texto, más su número de orden. Solo se pintan las fichas visibles.
- Pruebas: `Batch` en `test_command_stack.cpp`; en la interfaz, un paso con 24 operaciones (barra, borrar y mover bloques con un solo Deshacer).
- **Volver atrás:** revertir la fusión de `feature/timeline-mejoras`.

---

## Hotfix: el menú radial se abre centrado en el cursor (24 nov. 2026)

- `RadialMenu.cpp`: ahora es una ventana emergente propia; como hijo de la vista se corría para no salirse de ella (a menos de ~142 px de un borde), y se veía desfasado del cursor. Solo lo limita la pantalla.
- `InterfaceCheck.cpp`: el centro del anillo coincide con el cursor, en el centro y junto al borde (59 pasos, 0 fallidos en Release).
- **Volver atrás:** revertir la fusión de `feature/hotfix-menu-radial`.

---

## Versión 0.2.0 y primera Release (24 nov. 2026)

- `CMakeLists.txt` y `vcpkg.json` pasan a 0.2.0; los instaladores de Windows (`.exe` y `.zip`) se publican como Release de GitHub con sus SHA-256.
- **Volver atrás:** revertir la fusión de `feature/version-0-2-0` y borrar la etiqueta `v0.2.0`.

---

## Aceptar un generador sin esperar el cálculo (24 nov. 2026)

- `Document::afterCompute`: una acción que se hace cuando el resultado ya es el vigente (en el acto si no hay cálculo en curso).
- `AddRecipe` y `ReplaceRecipe` nombran los cuerpos nuevos con ella en vez de `waitForCompute` (bloqueaba la interfaz hasta 53 s en Debug con el bote de rosca); deshacer antes de que llegue el resultado anula el nombrado.
- Prueba de interfaz en Release: 59 pasos, 0 fallidos, parada máxima 133 ms (el bote de rosca acepta en 53 ms).
- **Volver atrás:** revertir la fusión de `feature/aceptar-sin-esperar`.

---

## Instalador NSIS: arreglo de la asociación de `.nuf` (24 nov. 2026)

- `cmake/Packaging.cmake`: las órdenes de registro de `.nuf` (instalar y desinstalar) van entre corchetes de CMake y con comillas simples de NSIS; con comillas dobles escapadas, CPack las estropeaba y NSIS no compilaba el instalador.
- Probado: con NSIS 3.13 se generan el instalador (65 MB) y el ZIP; el ZIP descomprimido pasa la prueba de interfaz. La instalación del `.exe` queda por probar (pide administrador).
- **Volver atrás:** revertir la fusión de `feature/instalador-nsis`.

---

## Licencia MIT (24 nov. 2026)

- `LICENSE` (MIT) en la raíz; se instala junto al programa (`LICENSE.txt` en Windows, en la carpeta de documentación en Linux) y es la página de licencia del instalador (`cmake/Packaging.cmake`). README, avisos de terceros y `distribucion.md` la citan.
- **Volver atrás:** revertir la fusión de `feature/licencia-mit`.

---

## Pruebas (categoría T, 2.ª parte): flechas de Redondeo y Vaciado

- `InterfaceCheck.cpp`: `arrowCheck` acepta una elección de cara; dos pasos nuevos (58 en total). `FeatureTools.hpp`: `EdgeTool` y `ShellTool` declaran amiga a `InterfaceCheck`.
- Solo pruebas. **Volver atrás:** revertir la fusión de `feature/pendientes-t-flechas`.

---

## Bote con tapa y redondeo del fondo (24 nov. 2026)

- `Generators.cpp`: generador nuevo **Bote con tapa** (`JarWithLid`): forma redonda (rosca o bayoneta) o rectangular (tapa deslizante) con holgura de ajuste editable; y el campo «Redondeo del fondo por dentro» (`interior`) en la Caja con tapa redonda.
- `Features.hpp` / `FeaturesMore.cpp` / `DocumentFile.cpp`: el cilindro redondea el borde de su base (`baseRound`) y la rosca se puede empezar a una altura (`z`); los archivos anteriores abren igual.
- `GeneratorTool.cpp`: las preguntas dependen unas de otras en cadena (forma, luego cierre, luego sus medidas).
- Pruebas: `test_edge_ops.cpp` (estructura de las tres formas, redondeo del fondo y, ocultas con `[.fit]`, el ajuste real: la rosca sin solape con una fase de giro, la bayoneta que entra, gira y queda retenida, y la deslizante que entra en las guías y topa).
- **Volver atrás:** revertir la fusión de `feature/bote-con-tapa`.

---

## Fluidez (categoría V): cancelar exportar, importar y medir

- `Exchange.cpp`: `forEachMeshedFace` comprueba `cancelRequested()` entre cuerpos y caras (lanza «Exportación cancelada»; los escritores borran el archivo a medias).
- `MainWindow.cpp`: el botón Cancelar de la insignia cancela primero `exportRun_`, `importRun_` y `measureRun_` si alguno corre; si no, deshace o cierra la herramienta como antes.
- Prueba: `test_exchange.cpp` («Una exportación cancelada…»).
- **Volver atrás:** revertir la fusión de `feature/pendientes-v-fluidez`.

---

## Pruebas (categoría T): recuperación en la prueba de interfaz

- `InterfaceCheck.cpp`: paso nuevo «Recuperación: copia huérfana, ofrecida y descartada» (56 pasos).
- Solo pruebas; no cambia el programa. **Volver atrás:** revertir la fusión de `feature/pendientes-t-pruebas`.

---


## Pendientes por categoría, S (sketch y cotas) — 23 nov. 2026

- **Qué:** herramienta **Punto**; recortar, extender y partir contra **elipses, arcos de elipse y splines**; extender un arco de elipse y una spline, y recortar una spline; las cotas y restricciones ligadas a las letras de un texto se vuelven a ligar al editar solo su altura; el clic que cierra el campo de una cota se atiende (ángulo con un solo clic más), **Mayús + clic** crea una cota de referencia y los arcos concéntricos reparten sus cotas. Además, `test_assembly.cpp` ya compila con Catch2 3.16 (aviso C4702 tras `FAIL`).
- **Dónde:** `ShapeTools.cpp` y `Tools.hpp` (`PointTool`, `makePointTool`), `SketchSession` (herramienta `Point`, `pendingClick_`, Mayús + clic, rehacer lo ligado al editar texto), `MainWindowMenus.cpp` y `resources.qrc` (familia y icono Punto), `Edit.cpp` y `Edit.hpp` (`isPolylineCurve`, `polylineIntersections`, `trimSpline`, `extendSpline`, `extendEllipseArc`, `constraintsOn`, `restoreConstraints`), `Annotations.cpp` (`concentricRank`), `Viewport` (`sketchPointAtGlobal`). Pruebas en `test_sketch_point_tool.cpp`, `test_sketch_edit_curves.cpp` y `test_annotations_overlap.cpp`; la prueba manual es `SKS.1` a `SKS.14`.
- **Volver atrás:** rama `feature/pendientes-s-sketch` sin fusionar: se borra con `git branch -D`; ya fusionada, `git revert` de la fusión. No cambia el formato de los archivos.

---


## Corrección: cotas de radio y diámetro ocultas, y capturas de casos del sketch — 23 nov. 2026

- **Qué:** las cotas de **radio y diámetro se ocultaban siempre** salvo con el cursor encima o seleccionadas: el visor medía «lo que acotan» con la tercera línea de la cota, que en un radio es el trazo de una flecha, y las daba por diminutas. Ahora cada cota trae `Annotation::extent` (lo que acota, en mm) y el visor usa ese. Los arcos concéntricos reparten además sus cotas dentro del propio arco antes de girarlas. Nuevo modo `NufioCAD --captura-sketch carpeta` que arma casos del sketch (punto, recortar y extender con elipse y spline, cota con ƒ, arcos concéntricos) y guarda una captura de cada uno, para mirarlos.
- **Dónde:** `Annotations.hpp`/`.cpp` (`extent`), `ViewportSketchDraw.cpp` (`extentPx`), `InterfaceCheck.cpp` (`captureSketchCases`), `SketchSession.hpp` (amiga de `InterfaceCheck`), `main.cpp`. Pruebas: `test_annotations_overlap.cpp`.
- **Volver atrás:** `git revert` del commit; no cambia el formato de los archivos.

---


## Pendientes por categoría, M (operaciones de modelado) — 23 nov. 2026

- **Qué:** en el patrón por trayectoria, la copia que cae justo en una esquina viva se orienta con la bisectriz de las dos curvas; en Combinar cuerpos, un clic en un cuerpo de la vista lo marca o desmarca como herramienta.
- **Dónde:** `Modeling.cpp` (`pathPoints`), `FeatureToolsMore.cpp` y `FeatureTools.hpp` (`CombineTool::selectionChanged`). Prueba en `test_edge_ops.cpp`; manual: `MOD.26` y `MOD.27`.
- **Volver atrás:** rama `feature/pendientes-m-modelado` sin fusionar: `git branch -D`; ya fusionada, `git revert` de la fusión. No cambia el formato de los archivos.

---


## Pendientes por categoría, U (interfaz) — 23 nov. 2026

- **Qué:** a 1366 px caben todos los grupos de la cinta (se medían mal, un 50 % de más); reproducir la línea de tiempo es un solo paso de Deshacer; la barra de acceso rápido solo se esconde con menos de 520 px de alto; los cuadros de la cama en Exportar tienen ancho mínimo; el kernel explica en español más errores.
- **Dónde:** `Ribbon.cpp` (`iconsWidth` en `adapt`), `MainWindow.cpp` y `MainWindow.hpp` (`stopPlayback`, `playStartMarker_`, `adaptToSize`), `ExportDialog.cpp`, `Modeling.cpp` (`explainKernelError`). Manual: `USA.29` a `USA.32`; comprobado con capturas (`--captura-temas --tamano 1366x768`) y con `--inventario` a tres tamaños.
- **Volver atrás:** rama `feature/pendientes-u-interfaz` sin fusionar: `git branch -D`; ya fusionada, `git revert` de la fusión. No cambia el formato de los archivos.

---


## Pendientes por categoría, I (impresión e inspección) — 23 nov. 2026

- **Qué:** el aviso de una **pared fina** en la revisión para imprimir sabe qué caras la forman y lleva un enlace «ver en la vista» que resalta su contorno; Medir usa la coma decimal del idioma. Alinear y Unión resaltan también el contorno de las caras elegidas. **Descubierto:** el relleno translúcido de caras (`showToolFaces`) no se ve cuando la cara coincide con la del cuerpo.
- **Dónde:** `Printability.hpp`/`.cpp` (`PrintIssue::body` y `faces`), `ExportDialog` (`facesRequested`, enlace), `MainWindowView.cpp` (`connectReviewHighlight`, decimales de Medir), `FeatureToolsMore.cpp` (`JointTool::afterPreview`), `Viewport` (`showToolPicks`). Prueba en `test_edge_ops.cpp` («El aviso de una pared fina…»); manual: `INS.12` e `INS.13`.
- **Volver atrás:** rama `feature/pendientes-i-impresion` sin fusionar: `git branch -D`; ya fusionada, `git revert` de la fusión. No cambia el formato de los archivos.

---


## Pendientes por categoría, F (archivos) — 23 nov. 2026

- **Qué:** **importar mallas STL (binario o de texto) y OBJ** como sólido si son herméticas; exportar **un archivo por componente**; «Guardar como» cambia también el nombre del diseño cuando seguía al del archivo. **Corrección de un efecto de la categoría A:** el resaltado de lo elegido en Alinear se pedía también en la rama «sin operación» de todas las herramientas y Mover redibujaba los anillos de más (hasta 9,5 s al abrirlo en la prueba de interfaz); ahora solo lo usan Alinear y Unión (`FeatureTool::afterEmptyPreview`).
- **Dónde:** `Exchange.hpp`/`.cpp` (`readMesh`), `MainWindowFiles.cpp` (`isMeshFile`, filtros, arrastrar, `saveDocumentAs`), `MainWindowMenus.cpp`, `ExportDialog` (`onePerComponent`), `MainWindowView.cpp` (`exportBodies`). Pruebas en `test_exchange.cpp`; manual: `ARC.19` a `ARC.22`.
- **Volver atrás:** rama `feature/pendientes-f-archivos` sin fusionar: `git branch -D`; ya fusionada, `git revert` de la fusión. No cambia el formato de los archivos (la malla importada se guarda como una importación de STEP).

---


## Pendientes por categoría, A (ensamblar y componentes) — 23 nov. 2026

- **Qué:** **corrección de un fallo real:** al aceptar o rehacer un generador, los cuerpos nuevos salían sin el nombre ni el componente de la receta (el comando leía el resultado antes de que acabara el cálculo en segundo plano, desde la Fase 13); el Navegador ya no muestra la carpeta «Cuerpos» vacía cuando todos los cuerpos están en componentes; Alinear y Unión resaltan en la vista las caras o aristas elegidas (sin confirmar a ojo).
- **Dónde:** `AddRecipe.cpp` y `ReplaceRecipe.cpp` (`waitForCompute`), `ModelPanels.cpp`, `Viewport` (`showToolPicks`), `FeatureToolsMore.cpp` (`JointTool::afterPreview`), `FeatureTools.cpp` (`afterPreview` también sin operación), `InterfaceCheck.cpp` (más casos de `--captura-sketch`). Manual: `MUL.20` y `MUL.21`.
- **Volver atrás:** rama `feature/pendientes-a-ensamblar` sin fusionar: `git branch -D`; ya fusionada, `git revert` de la fusión. No cambia el formato de los archivos.

---


## Pendientes por categoría, E (engranajes) — 23 nov. 2026

- **Qué:** el **surco central** de la espina de pescado funciona también en la corona y en la cremallera, y los generadores del Par, la corona, la cremallera y el tren planetario lo ofrecen; el Par puede dejar las **ruedas separadas** para imprimirlas.
- **Dónde:** `Modeling.cpp` (`gear`: surco por tipo), `Generators.cpp` (`tuningFields`, `addTuningParameters`, `applyTuning`, `placementField`, `GearPair`). Pruebas en `test_gear_tuning.cpp`; manual: `PAR.44` a `PAR.46`.
- **Volver atrás:** rama `feature/pendientes-e-engranajes` sin fusionar: `git branch -D`; ya fusionada, `git revert` de la fusión. Los diseños anteriores (sin surco ni colocación) se rehacen igual.

---


## Pendientes por categoría, R (roscas y agujeros) — 23 nov. 2026

- **Qué:** la rosca tiene perfil **trapezoidal (Tr)** además del métrico/unificado, medidas **UNC** y **Tr** en la lista, y **chaflán de entrada** para tornillos; el cuadro del ángulo del cono del Agujero (avellanado) dibuja su arco en la vista.
- **Dónde:** `Modeling.hpp` y `Modeling.cpp` (`ThreadProfile`, `ThreadSpec::profile` y `entryChamfer`, `threadDepth`, `thread`, `threadOnCylinderTool`), `FeaturesMore.cpp` (campo `entryChamfer`), `DocumentFile.cpp` (`profile` y `entryChamfer`, opcionales), `FeatureToolsMore.cpp` y `FeatureTools.hpp` (`ThreadTool`), `FeatureToolsProfile.cpp` (`HoleTool::dimensionArc`). Prueba en `test_edge_ops.cpp` («Una rosca trapezoidal…»); manual: `GEN.20` a `GEN.24`.
- **Volver atrás:** rama `feature/pendientes-r-roscas` sin fusionar: `git branch -D`; ya fusionada, `git revert` de la fusión. Los archivos nuevos con perfil trapezoidal o chaflán se abren en versiones anteriores como roscas métricas sin chaflán.

---


## Pendientes por categoría, P (parámetros y unidades) — 23 nov. 2026

- **Qué:** la cota ligada lleva una «ƒ» y avisa si pierde su expresión; los nombres de parámetros se pueden intercambiar (a↔b); el valor de un parámetro da su longitud en la unidad elegida en el tooltip; las ayudas de los generadores y los mensajes de la geometría pasan los «mm» a la unidad elegida; el volumen de Interferencias sigue la unidad; el cuadro rápido de valor admite expresiones que empiecen por número. Antes, y ya en `develop`: el CI solo se ejecuta a mano (`workflow_dispatch`).
- **Dónde:** `Annotations.cpp` (`formatDimension`), `SketchSession.cpp` (`editDimension`), `ParametersDialog.cpp` (`followRename`), `Units.cpp` y `Units.hpp` (`localize`, `formatVolume`), `FeatureTools.cpp`, `GeneratorTool.cpp`, `ModelPanels.cpp`, `MainWindowView.cpp`, `MainWindowFiles.cpp`, `InterferenceDialog.cpp`, `ValueInput` y `MainWindow.cpp` (`applyToolValue`). Prueba en `test_annotations_overlap.cpp`; manual: `REF.25` a `REF.32`.
- **Volver atrás:** rama `feature/pendientes-p-parametros` sin fusionar: `git branch -D`; ya fusionada, `git revert` de la fusión. No cambia el formato de los archivos.

---


## Fase 15, pendientes menores — 20 nov. 2026

- **Qué:** secciones plegables en Lightbox, Caja con tapa y Letrero (`grouped` en `Generators.cpp`); el panel de comandos flotantes recuerda su posición y tamaño (`MainWindow.cpp`, ajuste `view/floatingCommandsGeometry`); el desfase del sketch admite una elipse, un arco de elipse o una spline sola (`offset` en `Edit.cpp`, con prueba en `test_sketch_edit.cpp`).
- **Volver atrás:** `git revert` de la fusión; no cambia el formato de los archivos.

---

## Patrón por trayectoria: las copias giran con la curva — 20 nov. 2026

- **Qué:** casilla «Girar las copias siguiendo la curva» en Patrón › «A lo largo de una trayectoria».
- **Dónde:** `Modeling.cpp` (`pathPoints` devuelve también las tangentes; `pattern` gira cada copia con `PatternSpec::tangents`), `FeaturesMore.cpp` (`patternSpec`), `Features.hpp` (`PatternFeature::followPath`), `DocumentFile.cpp` (campo `followPath`), `FeatureToolsMore.cpp` (casilla), `tests/test_edge_ops.cpp`.
- **Volver atrás:** `git revert` del commit; los archivos con la casilla marcada se abren igual, sin girar las copias.

---

## Fase 20, R2: paneles de herramienta con desplazamiento — 18 nov. 2026

- **Qué cambia:** `FeatureTool::start` (`FeatureTools.cpp`) pone el contenido del panel en un `QScrollArea` y deja Aceptar y Cancelar fijos abajo; `MainWindow::startTool` abre el panel del ancho que pide su contenido (hasta el 40 % de la ventana). El inventario deja de contar lo que está dentro de un área con desplazamiento como «fuera de la pantalla».
- **Efecto:** con una herramienta abierta, el mínimo de la ventana baja de hasta 927×927 a 872×544; a 125 % y 150 % de escala ya cabe todo.
- **Guía:** sección 1.8 (`RSP.1` a `RSP.7`).
- **Cómo volver atrás:** no fusionar `feature/interfaz-responsiva-r2`, o `git revert -m 1` de su fusión.

---
## Fase 20, R1: inventario de la interfaz a distintas pantallas — 18 nov. 2026

- **Qué cambia:** modo nuevo `--inventario <carpeta> [--tamano AnchoxAlto] [--escala N]` (`InterfaceCheck::captureInventory`, opciones en `main.cpp`): abre la ventana con ese tamaño y escala, recorre cinta, herramientas, generadores, diálogos y sketch, guarda capturas y escribe `inventario.txt`. No cambia el comportamiento normal del programa.
- **Documento:** `docs/interfaz-responsiva.md` (resultados de 9 pantallas y orden de trabajo de R2 a R6). La Fase 20 pasa a ir justo después de la 14.
- **Cómo volver atrás:** no fusionar `feature/interfaz-responsiva-r1`, o `git revert -m 1` de su fusión.

---


## Fase 20, R3 a R7: interfaz responsiva completa — 18 nov. 2026

- **R3 (cinta):** `Ribbon::adapt` — nombres fuera, luego grupos al botón «Más »»; `Ribbon.cpp/.hpp`.
- **R4 (paneles):** `MainWindow::adaptToSize` pliega el Navegador (< 1100 px de ancho) y la línea de tiempo (< 640 de alto) y compacta la cinta; al cerrar se guardan visibles; la línea de tiempo puede encoger.
- **R5 (escala):** `Viewport::paintGL` pone la resolución de OpenCASCADE a 72 × escala y reescala el cubo de vistas; la ventana inicial nunca excede la pantalla.
- **R2 (diálogos):** `DialogSize.hpp` (`fitDialogToScreen`) en Exportar, Parámetros y Cuerpos: máximo 90 % de la pantalla y tamaño recordado.
- **R6 (pruebas):** `--inventario` sale con 3 si algo no cabe; `--tamano` y `--escala` valen para todos los modos; paso «Prueba de tamaños de pantalla (Xvfb)» en el CI de Linux (con `continue-on-error`).
- **R7 (guía):** sección 1.8 con `RSP.1` a `RSP.14` y la matriz resolución × escala.
- **Resultado:** inventario con 0 problemas en 9 pantallas (960×540 a 3840×2160).
- **Cómo volver atrás:** `git revert -m 1` de la fusión de `feature/interfaz-responsiva-r2`; o solo la cinta (`Ribbon.*`), solo el plegado (`adaptToSize`) o solo la escala (bloque de `Resolution` en `paintGL`).

---
## Fase 16, E2 y E3: chaflán en la base y juego del diente — 17 nov. 2026

Dos campos nuevos del engranaje, ambos en 0 por defecto (los diseños anteriores no cambian).
- **Juego del diente** (`GearSpec::backlash`, `Modeling.cpp`): adelgaza el diente medio juego por lado sobre la primitiva; en la corona ensancha el hueco y en la cremallera adelgaza el diente. Rechaza juegos negativos o que dejan el diente sin cuerpo.
- **Chaflán de la base** (`GearSpec::baseChamfer`, función `chamferStart`): achaflana el contorno de la cara `inicio`, sin el agujero; con hélice se rechaza. El kernel falla de forma irregular con algunas medidas según los dientes (ver «Pendiente de E2» en la hoja de ruta); se reintenta con ±6 %.
- Se guardan en el archivo (`backlash`, `baseChamfer`), salen en `GearFeature::numericFields` (ligables a parámetros) y en el panel de Sólido › Engranaje.
- Pruebas: `tests/test_gear_tuning.cpp`. Guía: PAR.18 a PAR.20.
- **Generadores:** el Par, la Corona y la Cremallera traen «Adelgazar el diente» y «Chaflán de la base» (claves `adelgazar` y `chaflan_base`; los diseños anteriores, sin ellas, cuentan como 0).
- **Volver atrás:** no fusionar `feature/engranajes-e2-e3`, o `git revert -m 1` de su fusión.

---


## Fase 15: usabilidad e interfaz estilo Fusion 360 (U1 a U8) — 18 nov. 2026

- **U1:** selector de unidad en la barra de estado (`unitBox_`), atajos B, Mayús+C, G, Mayús+T y Alt+1… (`MainWindowMenus.cpp`).
- **U2:** pestaña HERRAMIENTAS oculta en el sketch (`MainWindowView.cpp`); `offerRecovery` pasa a una franja sobre el lienzo (`MainWindowFiles.cpp`).
- **U3:** `nuf/geometry/DisplayUnits.hpp` (unidad de visualización del núcleo) usada en `Measure.cpp`, `Printability.cpp` y los resúmenes de `Generators.cpp`; `ViewState::displayUnit` (unidad por documento, guardada en el archivo y fuera de `operator==`); prueba `tests/test_display_units.cpp`.
- **U4/U5:** paleta del sketch, barra de acceso rápido, raíz del Navegador (`ModelPanels.cpp`), controles de reproducción del historial y comandos flotantes (`MainWindow.cpp`, `MainWindowMenus.cpp`).
- **U6:** `RadialMenu` (nuevo, `RadialMenu.cpp/.hpp`), clic derecho en `MainWindow::eventFilter`, y `MainWindow::assignShortcuts` con las teclas de una letra.
- **U7:** `FeatureTool::primaryField` y `MainWindow::startToolTyping`/`applyToolValue`.
- **U8:** botón Cancelar en el recuadro «Calculando…», `GeneratorField::group` y secciones plegables en `GeneratorTool`, mover con Ctrl a la rejilla (`FeatureToolsMore.cpp`).
- **Pruebas:** un paso nuevo en la prueba de interfaz (menú radial y valor junto al cursor) y `test_display_units.cpp`; el inventario de pantallas sigue en 0 problemas en las 9 pantallas.
- **U9:** `trimToCurvedFace` admite conos (cuerpo auxiliar de la hoja del cono) y superficies libres (`extendedSurface` prolonga una B-spline con `GeomLib` y parte el prisma); `Entity::textOwner` y `TextInfo` para volver a editar el texto (`SketchSession::editSelectedText`, acción «Editar texto…»); `trimEllipse` en `Edit.cpp` (recorte de elipses y arcos de elipse contra cualquier curva). Pruebas: `[cone]`, `[freeface]`, `[ellipse]` y `test_sketch_text_info.cpp`.
- **U8 (resto):** vista previa translúcida con color según el tema (`Viewport::Impl::toolPreviewColor`) y `explainKernelError` (causa probable en español).
- **Cómo volver atrás:** no fusionar `feature/fase-15-usabilidad`, o `git revert -m 1` de su fusión; cada punto va en commits separados (U1–U3, U4–U5, U6–U7, U8).

---
## Fase 14, P3: partir el visor y prueba de interfaz en el CI — 17 nov. 2026

- **Rama:** `feature/partir-viewportimpl` (sale de `develop`). Sin cambios de comportamiento: lo único visible es la compilación.
- **Qué cambia:** (1) `src/render/src/ViewportImpl.hpp` pasa de 2375 a ~500 líneas; sus 86 métodos se mueven, sin tocar su cuerpo, a `ViewportBodies.cpp`, `ViewportHandles.cpp`, `ViewportSketch.cpp`, `ViewportSketchDraw.cpp` y `ViewportScene.cpp` (agregados en `src/render/CMakeLists.txt`); las funciones libres de `ViewportDrawing.hpp` pasan a `inline` para poder incluirlo en varios archivos. (2) `rebuildSketch` usa una tabla por id en vez de recorrer las restricciones por cada anotación. (3) `.github/workflows/ci.yml`: el job de Linux corre la prueba de interfaz con Xvfb (con `continue-on-error`) y sube el informe y las capturas. (4) El filtro `*.exe` del slicer solo en Windows.
- **Cómo volver atrás:** `git revert -m 1` de la fusión; o, solo el reparto, revertir el commit «Parte ViewportImpl.hpp…» (los demás cambios no dependen de él).
- **Riesgos:** una compilación existente con objetos viejos puede dar avisos de símbolos duplicados (LNK4006): borrar `build/<preset>/src/render` y recompilar (ya está en [`desarrollo.md`](desarrollo.md)).

---


## Fase 21: ensamblar y mover piezas — 19 nov. 2026

- **Piezas fijas** (`BodyInfo::fixed`, `ModelState::fixedBodies`): Alinear y Unión mueven siempre la pieza que no está fija; se guarda en el archivo (`cuerpos.<clave>.fixed`).
- **Alinear** (`AlignFeature`) y **Unión ampliada** (`JointFeature`): sobre caras planas, cilindros, conos, esferas y aristas circulares o rectas (`geometry::Frame`, `Shape::faceFrame` y `edgeFrame`); siete tipos de unión con límites; los componentes se mueven enteros. Una sola herramienta (`JointTool`) con el botón Alinear (`A`).
- **Enlace de movimiento** (`MotionLinkFeature`, `MotionLinkTool`) e **Interferencias** (`geometry::overlap`, `document::findInterferences` y `findInterferencesAlong`, diálogo con sombra roja).
- **Duplicar** (`commands::DuplicateBodies`, Mover con copia de varios cuerpos), clic derecho del Navegador (duplicar, fijar, crear componente, mover) con candado en los fijos, `Ctrl+D`, `Ctrl+C` y `Ctrl+V`.
- **Arrastrar piezas** (`Viewport::bodyDragged`, tecla `G`): libre sobre el plano de la pantalla (guarda un Mover) o según la unión (guarda el ángulo o el desplazamiento).
- **Tren planetario** (generador): sol, planetas, corona fija, portasatélites, ejes, uniones y enlace de movimiento; las recetas pueden ahora llevar uniones y enlaces (`@axis:#k`, `kRecipeFeatureBase`) y cuerpos que salen fijos (`Recipe::fixedBodies`).
- **Cómo volver atrás:** no fusionar `feature/fase-21-mover-piezas`.

---

## Pendientes de fases ya hechas — tanda 1 (20 nov. 2026)

- **O5:** el ángulo de voladizo de la revisión de impresión se elige en el diálogo (**Voladizo máximo**, `PrintSettings::overhangAngle`) y se acuerda.
- **O6:** color propio por cuerpo (`BodyInfo::color`, `Body::color`): columna Color en «Cuerpos y componentes», se dibuja en la vista y se guarda en el archivo (los archivos anteriores abren sin color).
- **Tanda 2 (20 nov. 2026):** O2 radio en el centro del redondeo variable (`filletVariable(…, middle)`); O3 agujero con un clic en una cara (`HoleFeature::onFace`, `Viewport::lastPickPoint`) y rosca sobre un agujero o cilindro existentes (`ThreadFeature::onCylinder`, `Shape::cylinderFace`, `threadOnCylinderTool`); O1 patrón y espejo de una operación (`sourceFeature`, `ModelState::operationTools`) y patrón a lo largo de una trayectoria (`PatternLayout::Path`, `pathPoints`); O4 dividir con una cara curva (`SplitFeature::byFace`, `splitBodyByFace`).
- **Cómo volver atrás:** no fusionar `feature/pendientes-fases`.

---

## Fase 19: distribución — 19 nov. 2026

- **Instalador y paquetes** (`cmake/Packaging.cmake`, reglas de instalación de `src/app/CMakeLists.txt`): Windows con NSIS y ZIP (DLL de Qt, OpenCASCADE y vcpkg, plugins con `windeployqt`, asociación de `.nuf`, avisos de licencias); Linux con `.tar.gz`, `.deb`, `.rpm` y AppImage (`packaging/linux/crear-appimage.sh`).
- **Firma:** `packaging/windows/firmar.ps1` y `cmake/FirmarPaquete.cmake`; sin certificado no firman y no fallan.
- **Flujo `publicar.yml`** (etiqueta `vX.Y.Z`): compila, empaqueta, firma si hay secretos, SHA-256 y versión en borrador. El CI de Linux ya genera el `.tar.gz`.
- **Avisos de terceros** (`packaging/AVISOS-DE-TERCEROS.txt`) y guía [`distribucion.md`](distribucion.md); plantillas de winget.
- La versión del programa sale de `project(NufioCAD VERSION …)` (`NUF_VERSION`).
- **Cómo volver atrás:** no fusionar `feature/fase-19-distribucion`.

---

## Fase 18 (parte): ampliaciones de modelado — 19 nov. 2026

- **Chaflán:** dos distancias o distancia y ángulo (`ChamferStyle`, `ChamferSpec`); un clic en una cara elige todas sus aristas (`Shape::faceEdges`).
- **Vaciado cerrado** (`shellClosed`): cavidad cerrada del espesor pedido, sin abrir caras.
- **Sección** por una cara plana o un plano de construcción; **Ctrl+C** copia la medida.
- **Espejo de varios cuerpos** a la vez (`MirrorFeature::alsoBodies`).
- **Segunda tanda (19 nov. 2026):** redondeo de radio variable (`filletVariable`), voladizos en la revisión de impresión (`analyzeOverhang`) y línea de la medida, **Dividir cuerpo** (`SplitFeature`, `splitBody`), escala al final del barrido, patrón de varios cuerpos, cámara guardada en el diseño, calidad de malla personalizada, actualizar una importación desde su archivo (`ImportFeature::sourcePath`) y aviso de las unidades del STEP.
- **Cómo volver atrás:** no fusionar `feature/fase-18-modelado`.

---

## Fase 17: generadores y salida — 19 nov. 2026

- **SVG como sketch** (`nuf/sketch/Svg.hpp`): lector sin dependencias (trazados, formas básicas, transformaciones, unidades) que da el mismo resultado que un DXF; la acción de Sketch lee DXF o SVG según la extensión.
- **3MF** (`writeThreeMf`): ZIP sin comprimir con un objeto por cuerpo, nombre y material de color por filamento; el diálogo de Exportar lo ofrece.
- **Letrero:** texto de varias líneas (`GeneratorField::multiline`, un `QPlainTextEdit`), alineación y espacio entre líneas.
- **Lightbox y Caja con tapa:** canal para tira LED; divisiones, patas, ranuras de ventilación y catálogo de tornillos M2 a M6.
- **Caja con tapa (ampliación del 19 nov. 2026):** forma redonda, bisagra de nudillos con pasador de filamento (tapa cerrada sobre la caja), ranuras de ventilación en las paredes y clips de cierre, todo opcional.
- **Inventario de pantallas:** con un tamaño pedido igual al de la pantalla, la ventana con su barra de título se salía por abajo (en una pantalla de 1280×720 con barra de tareas el hueco real es de 1280×641): ahora el inventario ajusta la ventana a ese hueco, y el resultado ya no dice «fuera de la pantalla» sin motivo.
- **Tarjeta de inicio** sobre el lienzo vacío y **revisión de la malla** (`analyzeMesh`) en el diálogo de Exportar.
- **Cómo volver atrás:** no fusionar `feature/fase-17-generadores`.

---

## Espina de pescado en corona y cremallera, y nombres de cuerpos y componentes — 19 nov. 2026

- **Corona y cremallera helicoidales y en espina de pescado:** la corona (tipo Interno) admite ángulo de hélice y espina de pescado (los lofts de las secciones giradas, con la tapa de aro y la pared exterior cosidas); la cremallera admite inclinación de los dientes y «V» (secciones corridas a lo largo de la barra). Con la corona y el piñón del mismo sentido, y con la cremallera con el mismo ángulo y signo que su rueda, engranan sin chocar (probado con la booleana). Los generadores Engranaje interno y Cremallera traen «Ángulo de hélice» y «Dientes helicoidales».
- **Nombres según lo que se hizo:** los cuerpos nuevos ya no son «Cuerpo1»: «Caja 1», «Cilindro 1», «Extrusión 2», «Engranaje 1», «Corona 1»… (`newBodyName`, con un contador por clase). Los generadores agrupan en componentes numerados («Par de engranajes 1», «Par de engranajes 2», «Lightbox 1»…; `numberedComponent`), con los cuerpos con su nombre propio («Engranaje 1» y «Engranaje 2», «Caja» y «Tapa»); al rehacer un generador conserva su componente.
- **Cómo volver atrás:** no fusionar `feature/espina-corona-nombres`.

---

## Mejoras de las pruebas de la Fase 16 — 18 nov. 2026

- **Cuadros del error marcados:** además del mensaje de abajo, el borde de los cuadros que el mensaje nombra se pone rojo (error) o naranja (aviso); se buscan por palabras clave de cada campo (`FieldMarks.hpp`), en las herramientas y en los generadores.
- **Avisos propios en naranja** (`FeatureTool::setNotice`): lo que la herramienta pone sola, con su cuadro marcado. La espina de pescado sin hélice pone 20° y lo avisa (herramienta Engranaje y Par de engranajes).
- **Valores por defecto por tipo** en el Engranaje, con el botón «Valores por defecto de este tipo»: al cambiar de tipo se parte de los valores de fábrica de ese tipo.
- **Clic derecho que bloqueaba la vista:** la pulsación sobre el menú radial subía a la vista (que empezaba a girar o desplazar) y la suelta se la quedaba el menú, así que la vista no veía nunca soltar el botón. Ahora el menú se queda con el clic entero, se cierra al pulsar fuera, no se abre si hay otro botón pulsado y la vista suelta los botones al perder el foco (`Viewport::resetNavigationInput`).

---

## Fase 16, E4 a E6: tornillo sin fin, cónicos y selector de tipo — 18 nov. 2026

- **Qué hace:** el **tornillo sin fin** (1 a 4 entradas) con su rueda helicoidal, los **engranajes cónicos** a 90° y el **surco central** de la espina de pescado; el panel del Engranaje elige el tipo y enseña solo sus campos. Dos generadores nuevos: «Tornillo sin fin y rueda» y «Engranajes cónicos».
- **Cómo:** `twistedRod` (la rosca generalizada: una sección que gira al avanzar, por tramos) sirve a la rosca y al tornillo; `GearType::Worm` y `GearType::Bevel` en `GearSpec` (campos `wormDiameter`, `leftHanded`, `mateTeeth`, `heightScale`, `herringboneGroove`, que viajan en el archivo y se ligan a parámetros); el cónico reutiliza el loft del engranaje helicoidal con una homotecia respecto al vértice del cono.
- **Pruebas:** `tests/test_worm.cpp` (tornillo, cónico y los dos generadores con la booleana: sin material compartido bien girados, choque mal girados) y el surco en `test_gear_tuning.cpp`.
- **Cómo volver atrás:** no fusionar `feature/fase-16-familias`.

---

## Fase 16, E1: engranaje de espina de pescado — 18 nov. 2026

- `GearSpec::herringbone` (`Modeling.cpp`, `gearSolid`): dos lofts (`Half`) con la hélice contraria que se cosen en el contorno de la mitad; volumen igual al del helicoidal; caras de la segunda mitad con «:m2». Se guarda como `herringbone` en el archivo.
- Panel del Engranaje (casilla) y pregunta «Dientes helicoidales» en el Par de engranajes (`espina`).
- Pruebas en `tests/test_gear_tuning.cpp` (`[herringbone]`). Guía: PAR.23 a PAR.25.
- **Volver atrás:** no fusionar `feature/engranajes-e1-espina`, o `git revert -m 1` de su fusión.

---
## Hoja de ruta ordenada por fases — 16 nov. 2026

- **Rama:** `feature/hoja-de-ruta-por-fases` (solo documentación y comentarios; no cambia el comportamiento).
- **Qué cambia:** la hoja de ruta deja de mezclar «fases» y «oleadas»: todo son **fases**. Las 0–13 están hechas (las antiguas Oleadas 1, 6 y el plan del sketch pasan a ser las Fases 11, 13 y 12) y las 14–19 son lo pendiente **en el orden en que se hará**: 14 cerrar lo hecho y publicar la v0.2.0, 15 usabilidad, 16 engranajes, 17 generadores y salida, 18 modelado, 19 distribución. Cada punto pendiente tiene un identificador (P1, U3, E2, G1, O4, D1…). Arriba van «Dónde estamos» (tabla de estado por fase y equivalencias con los nombres anteriores) y «Lo que sigue, en orden»; el historial y los fundamentos, al final.
- **Otros archivos:** las menciones a «Oleada N» en los demás documentos, en la guía de pruebas y en los comentarios de `InterfaceCheck.cpp` y de las pruebas pasan a su fase nueva; la sección 5.3 de la guía se llama «Pruebas transversales».
- **Riesgos al volver atrás:** ninguno (solo documentación y comentarios).

---

## Largo de la cremallera y herramientas por familia — 16 nov. 2026

- **Rama:** `feature/cremallera-largo` (sale de `develop`). Sin fusionar hasta la prueba manual (guía CRE.1–CRE.8).
- **Qué hace:** (1) **largo de la cremallera en milímetros**: una pregunta «Largo de la barra» con tres modos (por dientes, como antes; **largo exacto**, que corta el último diente; y **largo con dientes completos**) y el largo ligado al parámetro `largo`; los diseños anteriores se reabren por dientes; (2) **la pestaña y el menú Herramientas agrupan los generadores por familia**: Cajas (Lightbox, Caja con tapa), Letreros y Engranajes; (3) plan de las **familias de engranajes** (espina de pescado, chaflán de la base, holgura, tornillo sin fin, cónicos y selector de tipo en la herramienta) en la hoja de ruta (Fase 16).
- **Resultado (Release):** 269 casos de pruebas unitarias en verde (nuevas: cremallera cortada a varios largos, los tres modos del generador, guardar y reabrir con el largo, y las familias).

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Largo en la geometría | `GearSpec::length` (`Modeling.hpp`); `rackGear` (`Modeling.cpp`): segmentos de arriba recortados en `x = length` |
| Campo y archivo | `GearFeature::numericFields` (`FeaturesMore.cpp`); `"length"` en `DocumentFile.cpp` (los archivos anteriores no lo traen: 0 = barra entera) |
| Generador | `RackAndPinion` (`Generators.cpp`): `largo_modo`, `largo_exacto`, `largo_aprox`, `rackSize`, `summary`, `make` |
| Familias | `Generator::category` (`Generators.hpp`) y su override en cada generador; `MainWindowMenus.cpp` (menú con `addSection` y un grupo de la cinta por familia); `generatorGroups_` |
| Pruebas | casos «Una cremallera se puede cortar a un largo exacto», «El generador de cremallera da el largo…», «El largo de la cremallera se guarda…» y «Cada generador tiene su familia…» en `tests/test_edge_ops.cpp` |

- **Corregido de paso:** `tests/test_perf.cpp` estaba **roto en `develop`** (un literal con saltos de línea, de la prueba de memoria): se trae la versión corregida de `feature/fluidez-memoria`, idéntica, para que no haya conflicto al fusionarla.
- **Pendiente:** flecha de medida para el largo de la barra; el aviso del máximo de dientes solo sale al calcular; el resto de familias de engranajes (Fase 16).
- **Riesgos al volver atrás:** ninguno en archivos guardados (el campo `length` es nuevo y opcional).

---

## Fase 13, F6: exportar con menos memoria — 16 nov. 2026

- **Rama:** `feature/fluidez-memoria` (sale de `develop`, ya con F1 a F5 fusionadas). Sin fusionar hasta la prueba manual (guía FLU.29–FLU.30).
- **Qué hace:** contar triángulos, escribir STL y escribir OBJ ya no guardan todos los triángulos en un vector (72 bytes cada uno): cada forma se malla, se recorre y se suelta. El STL deja el número de triángulos para el final (lo corrige en la cabecera) y el OBJ escribe las caras al terminar. Una exportación que falla no deja un archivo a medias.
- **Resultado (Release, 2,16 millones de triángulos):** contar 245 → 194 MB; STL 297 → 209 MB; OBJ 257 → 205 MB de memoria de más. 265 casos de pruebas unitarias en verde.

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Recorrido en flujo | `forEachMeshedFace` y `forEachTriangle` en `src/geometry/src/Exchange.cpp` (antes `triangulate`); `countTriangles`, `meshVolume`, `writeStl` y `writeObj` |
| Medida de memoria | caso oculto «Memoria al exportar una malla grande» en `tests/test_perf.cpp` (`nuf_tests "[.memory]"`, Windows) |

- **Pendiente:** mallar por caras (arriesgado para que el STL salga hermético), Linux sin medir; B2 y B4 descartados con su motivo en la hoja de ruta.
- **Riesgos al volver atrás:** ninguno en archivos guardados; los STL, OBJ y STEP exportados son los mismos.

---

## Fase 13, F5: calcular menos, y primera medición en Release — 16 nov. 2026

- **Rama:** `feature/fluidez-hilos`. Sin fusionar hasta la prueba manual (guía FLU.24–FLU.28).
- **Qué hace:** (1) el patrón y «Unir» con varios cuerpos funden **en árbol** (`geometry::fuseBalanced`) en vez de uno a uno; (2) la forma guarda el índice de nombres de caras y aristas y su caja (`Shape::Impl`); (3) mientras el modelo se calcula, `refreshModel` solo actualiza el historial (los cuerpos y el navegador se rehacen una vez, al terminar); (4) al arrastrar en un sketch, el sombreado de regiones se rehace como mucho cada 100 ms y al soltar; (5) **fuentes de respaldo de Qt al abrir la ventana**: la primera vez que se dibuja un símbolo (⛔ ⚠ ℹ ✓) Qt tardaba de 0,5 a 1,5 s en buscar la fuente, y paraba la ventana al abrir el primer generador.
- **Resultado (Release, Windows, primera vez que se mide):** prueba de interfaz 44/44, **parada máxima 558 ms → 133 ms**; patrón lineal de 50 copias **2576 ms → 758 ms**; 265 casos de pruebas unitarias en verde en 16 s (en Debug, unos 130 s). Tabla completa en [`rendimiento/mediciones.md`](rendimiento/mediciones.md).

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Unión en árbol | `fuseBalanced` (`Modeling.hpp/.cpp`); usos en `PatternFeature::compute` (`FeaturesMore.cpp`) y la rama «Unir» (`Features.cpp`) |
| Índice de nombres y caja | `Shape::Impl::NameIndex`, `cacheMutex`, `boundsCache` (`Naming.hpp`); `sameName`, `refOf`, `find` y `Shape::bounds` (`Shape.cpp`) |
| Refresco | `MainWindow::refreshModel` (`MainWindowView.cpp`): salida temprana si `document_.computing()` |
| Arrastre del sketch | `ViewportImpl::showSketch`, `rebuildProfiles`, `profilesClock`, `profilesTimer` (`ViewportImpl.hpp`) |
| Fuentes de respaldo | final del constructor de `MainWindow` (`MainWindow.cpp`) |
| Pruebas | caso «Buscar caras y aristas por nombre…» en `tests/test_edge_ops.cpp` |

- **Pendiente:** M1 (aceptar sin recalcular la vista previa) y M6 (validez de la booleana una sola vez) sin hacer, con el motivo en la hoja de ruta; el navegador se rehace entero en cada refresco; el arrastre del sketch no se midió con un sketch grande; la cota de un clic en el sketch sigue en 133 ms.
- **Riesgos al volver atrás:** ninguno en archivos guardados (los resultados de las operaciones no cambian; las pruebas de nombres y de patrones lo comprueban).

---

## Fase 13, F4: banner ámbar con spinner, cancelación en el kernel y un solo grupo de hilos — 16 nov. 2026

- **Rama:** `feature/fluidez-hilos` (sale de `feature/fluidez-dibujo`). Sin fusionar hasta la prueba manual (guía FLU.18–FLU.23).
- **Qué hace:** (1) **a petición del usuario**, mientras algo carga la barra de estado se pone ámbar y gira un spinner (también dentro del distintivo «Calculando…»); no mide porcentaje; (2) el kernel abandona a media operación el loft, el redondeo, el chaflán, el vaciado, el barrido, la unión de partes, el engranaje helicoidal y la rosca cuando se pide cancelar, y al cerrar la ventana se oculta antes de esperar a los hilos; (3) un solo `geometry::TaskPool` sustituye a los tres mecanismos de hilos que había.
- **Resultado:** las pruebas unitarias en verde (nuevas: 6 del grupo de hilos y la de cancelación de construcciones largas; 263 casos con los ocultos de medida) y la prueba de interfaz completa (44 pasos, 0 fallidos, parada máxima 955 ms: las mismas cifras que tras F3); la de la rosca comprueba ahora que el banner se pone ámbar con spinner y vuelve a azul.

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Banner y spinner | `BusySpinner.cpp/.hpp` y `StatusBanner.cpp/.hpp` (nuevos: la barra de estado propia dibuja el mensaje a mano para dejar el spinner **lo más a la izquierda posible**, con el texto a su derecha; QStatusBar no permite correr el mensaje); `MainWindow::anythingBusy`, `paintBanner`, `setBannerBusy`, `updateBusyBadge` (`MainWindow.cpp`); `viewBusy_`, `statusSpinner_`, `badgeSpinner_`, `bannerBlink_` en `MainWindow.hpp`; llamadas en `updateMeasure` (`MainWindowView.cpp`) |
| Cancelación en el kernel | `ProgressCanceller`, `throwIfCancelled`, `buildCancellable` en `Modeling.cpp` (antes `BooleanCanceller`) y sus llamadas en `fuseAll`, `unify`, `edgeOperation`, el engranaje helicoidal, la rosca, el barrido, el loft y el vaciado |
| Grupo de hilos | `geometry/TaskPool.hpp` y `src/TaskPool.cpp` (nuevos); `currentCancelFlag()` en `Cancel.hpp`; `BackgroundRun.cpp` reescrito; `Document::Job` y `stopBackground`/`reapRetired`/`finishBackground` (`Document.cpp`); `MeshTask` y `cancelMeshTasks` (`ViewportImpl.hpp`) |
| Cierre | `MainWindow::closeEvent`: `hide()` antes de salir |
| Pruebas | `tests/test_task_pool.cpp` (nuevo), caso nuevo en `tests/test_edge_ops.cpp`, pasos de la rosca en `InterfaceCheck.cpp` |

- **Pendiente:** sin barra de progreso ni botón «Cancelar»; `UnifySameDomain`, el cosido y el ajuste de curvas no admiten progreso (solo se interrumpen entre pasos); el grupo no crece si todos sus hilos están ocupados por tareas canceladas que aún no notan la bandera; OCCT 7.6 (CI de Ubuntu) sin probar; solo Debug en Windows.
- **Riesgos al volver atrás:** ninguno en archivos guardados.

---

## Fase 13, F3: dibujar sin parar la ventana (mallas, vista previa y generadores) — 16 nov. 2026

- **Rama:** `feature/fluidez-dibujo` (sale de `feature/fluidez-llamadas`). Sin fusionar hasta la prueba manual (guía FLU.12–FLU.17).
- **Qué hace:** (1) todos los cuerpos nuevos se mallan en un hilo de trabajo antes de mostrarse (antes solo las roscas), con los mismos parámetros que usa el visor; (2) el sólido rojo de «lo que se quita» se construye y se malla aparte; (3) el generador arma su receta en el hilo de trabajo y al aceptar reutiliza la de la última vista previa; (4) `fitAll` espera a que estén los cuerpos (sin esto, la vista quedaba mal encuadrada: lo encontró la prueba de la vista previa translúcida).
- **Resultado (Debug):** generadores de engranajes de 1,3–1,4 s a 0,5–0,9 s de parada; la parada más larga de toda la prueba, de 1475 ms a 856–904 ms; 44/44 pasos y 251 pruebas unitarias en verde. Lo que queda es sobre todo el candado del montón de depuración de MSVC (ver [`rendimiento/mediciones.md`](rendimiento/mediciones.md)); falta medir en Release.

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Malla de todos los cuerpos | `ViewportImpl::showBodies`, `startMeshTask`, `meshingFor`, `needsMesh`, `setWaiting` y el bloque de atributos de `AIS_Shape` (`ViewportImpl.hpp`); `Viewport::preparingDrawing` |
| Encuadre aplazado | `Viewport::fitAll` y `ViewportImpl::fitWhenReady` (se aplica en `meshTaskFinished`) |
| Sólido que se quita | `FeatureTool::updatePreview` / `showPreview` (`FeatureTools.cpp`); `ViewportImpl::showToolPreview` y `showPendingTool` |
| Receta del generador | `GeneratorTool::updatePreview`, `recipe()`, `lastRecipe_`, `lastKey_` (`GeneratorTool.cpp/.hpp`); candado en `Viewport::textOutline` |
| Pruebas y herramientas | `InterfaceCheck.cpp`: espera con `preparingDrawing()`, comprobación de borde de la vista previa, variables `NUF_PRUEBA_*` |

- **Corregido después de la prueba manual (16 nov. 2026):** con la malla preparada aparte, los cuerpos se dibujaban **sin el borde entre caras** (las caras del mismo color se fundían). `applyMesh` pasaba la malla de las caras pero no los polígonos de las aristas sobre ella, que son los que el visor usa para dibujar ese borde; ahora los pasa (también las costuras de los cilindros) y `hasBoundaryPolygons` lo comprueba (prueba unitaria nueva y comprobación en el paso de la caja de la prueba de interfaz).
- **Pendiente:** selección de caras al mostrar cada cuerpo, precalentar las fuentes, medir en Release y en Linux. Un fallo intermitente de foco en la flecha «Mover cuerpo (giro en X)» apareció una vez en la prueba completa y no se repite (pasa sola y en grupo).
- **Riesgos al volver atrás:** ninguno en archivos guardados (solo cambia cómo se dibuja).

---

## Fase 13, F2: exportar, importar, medir y recuperar sin parar la ventana — 16 nov. 2026

- **Rama:** `feature/fluidez-llamadas` (sale de `feature/fluidez-medir`). Sin fusionar hasta la prueba manual (guía FLU.1–FLU.11).
- **Qué hace:** pasa a hilos de trabajo lo que hasta ahora corría en el hilo de la interfaz: escribir STL/OBJ/STEP y preparar el STL del slicer; el conteo de triángulos y la revisión para imprimir del diálogo de Exportar (con caché por cuerpo y calidad); leer y reparar un STEP; medir; escribir la copia de recuperación; leer las miniaturas de los recientes (sin abrir los archivos que solo están en la nube de OneDrive).
- **Resultado (Debug):** 44 pasos, 0 fallidos y 251 pruebas unitarias en verde. Exportar pasó de 797 ms de parada a 75 ms; el diálogo de Exportar, de 2200 ms (y 260–300 ms por clic) a menos de 160 ms; importar un STEP, de 2381 ms a 769 ms. Tabla en [`rendimiento/mediciones.md`](rendimiento/mediciones.md).

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Exportar e Imprimir | `MainWindow::startExport`, `exportBodies`, `printBodies` (`MainWindowView.cpp`); `exportRun_` y `ExportJob` en `MainWindow.hpp` |
| Diálogo de Exportar | `ExportDialog::refreshTriangleCount`, `showTriangleCount`, `runReview`, `showReview` y los miembros `reviewRun_`, `countRun_`, `triangles_` |
| Importar STEP | `MainWindow::importStepFile` (`MainWindowFiles.cpp`), `importRun_` y `documentGeneration_` (sube en `newDocument` y `openPath`) |
| Medir | `MainWindow::updateMeasure` (`MainWindowView.cpp`), `measureRun_` |
| Guardado en dos tiempos | `io::prepareSave`, `io::SavePlan` y `io::writeSave` (`DocumentFile.cpp/.hpp`); `saveDocument` ahora los llama seguidos; `Recovery::writeAsync` y `discard()` (`Recovery.cpp`) |
| Pantalla de inicio | `StartScreen::reload` y `isCloudOnly` (`StartScreen.cpp`), `thumbnailsRun_` |
| Pruebas | `tests/test_document_file.cpp` (caso «Guardar en dos tiempos»); pasos de exportar, diálogo, importar y recientes en `InterfaceCheck.cpp`; `waitIdle` espera también a esos trabajos |

- **Pendiente:** Guardar a mano (Ctrl+S) sigue síncrono; no se reutiliza la malla del conteo al exportar; exportar no se cancela a mitad; la prueba de interfaz no puede elegir caras para Medir (llama a `geometry::measure`); solo Debug en Windows. Lo que queda de parada en esos pasos es el mallado de los cuerpos nuevos en el visor (A1, rama F3).
- **Riesgos al volver atrás:** ninguno en archivos guardados (el formato `.nuf` no cambia: `saveDocument` escribe lo mismo, comprobado por la prueba nueva).

---

## Fase 13, F1: vigilante de paradas y línea base de fluidez — 16 nov. 2026

- **Rama:** `feature/fluidez-medir` (sale de `feature/engranajes-interno-cremallera`, que lleva el plan). Sin fusionar hasta la prueba manual (guía VIG.1–VIG.5).
- **Qué hace:** (1) `NUF_VIGILANTE=1` (o un número de ms) activa un hilo que vigila el latido del bucle de eventos y, si la interfaz se para más del umbral (200 ms por defecto), anota en `cierres/paradas.txt` la hora, la duración y la pila de llamadas (Windows). (2) Seis pasos nuevos en `--prueba-interfaz` reproducen lo que hoy ocupa el hilo de la interfaz: exportar, diálogo de Exportar con 5 cuerpos, importar STEP, medir una rosca, pantalla de inicio con 10 recientes y patrón de 50. (3) Primera línea base en [`rendimiento/mediciones.md`](rendimiento/mediciones.md).
- **Resultado:** 44 pasos, 0 fallidos; parada máxima 2381 ms (importar un STEP, Debug). La pila confirmó A1 (mallado de OCCT en el hilo de la interfaz), A3 (`countTriangles` en cada clic del diálogo de Exportar) y A4 (reparación `ShapeFix_Solid` al importar).

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Vigilante | `src/app/src/StallWatch.cpp/.hpp` (nuevo), arranque en `main.cpp` (bloque `NUF_VIGILANTE`), fuente en `src/app/CMakeLists.txt` |
| Captura de pila compartida | `sampleThreadStack`, `currentThreadHandle`, `releaseThreadHandle` en `StallWatch.cpp`; `InterfaceCheck::startWatchdog` y `stopWatchdog` ahora las usan (antes llevaban el código de Windows dentro) |
| Pasos nuevos | bloque «Pasos de la auditoría de fluidez (F1)» en `InterfaceCheck::run` (`src/app/src/InterfaceCheck.cpp`) |

- **Pendiente:** medir los diálogos modales reales de Exportar y Medir (la prueba llama a las mismas funciones de geometría); las pilas de Qt salen con nombres aproximados (sin símbolos), las de OpenCASCADE son legibles; en Linux el vigilante anota la duración pero no la pila; medir en Release.
- **Riesgos al volver atrás:** ninguno en archivos guardados; sin la variable `NUF_VIGILANTE` el vigilante no existe y el coste es cero.

---

## Documentación reorganizada — 16 nov. 2026

- **Rama:** `feature/engranajes-interno-cremallera` (solo documentación; no cambia código).
- **Qué cambia:** índice nuevo [`README.md`](README.md) en `docs/`; [`arquitectura.md`](arquitectura.md) reescrita según el código actual (9 diagramas Mermaid: contexto, módulos y dependencias, modelo del documento, generadores, estados de una herramienta, flujo de extruir, nombrado topológico, hilos y esquema del `.nuf`); nuevos [`decisiones.md`](decisiones.md) (qué se usó, por qué y qué se descartó) y [`desarrollo.md`](desarrollo.md) (compilar, pruebas, opciones de línea de comandos, variables `NUF_*`, ramas). README raíz al día. Tercera auditoría (fluidez) y Fase 13 en la hoja de ruta.
- **Archivos movidos:** `arquitectura-cad.md` → `arquitectura.md`, `hoja-de-ruta-cad.md` → `hoja-de-ruta.md`, `mediciones-rendimiento.md` → `rendimiento/mediciones.md`, `auditoria-2.md` → `auditorias/auditoria-2.md`. Las entradas antiguas de este registro que citan los nombres viejos se dejan como estaban.
- **Borrado:** `aqtinstall.log` (registro de instalación de Qt), capturas temporales de `build/capturas` y la entrada `graphify-out/` de `.gitignore`.
- **Corregido:** la arquitectura antigua decía que `sketch` dependía de `geometry` (es al revés) y que el recálculo en segundo plano estaba por decidir. Una entrada anterior decía que el build ya fuerza `VSLANG=1033`; no está en los presets: se documenta como paso manual en `desarrollo.md`.
- **Riesgos al volver atrás:** ninguno (solo documentación).

---

## Engranaje interno y cremallera — 12 nov. 2026

- **Rama:** `feature/engranajes-interno-cremallera` (desde `develop`). **Sin fusionar** hasta la prueba manual (guía PAR.7–PAR.17).
- **Qué hace:** el Engranaje gana un **Tipo**: Exterior (como siempre), **Interno (corona)** (aro con los dientes hacia dentro) y **Cremallera** (barra dentada de flancos rectos). Dos generadores nuevos: **Engranaje interno** (corona + piñón) y **Cremallera** (barra + rueda), con parámetros con nombre, cuerpos con nombre (Corona/Piñón, Rueda/Cremallera), componente, reapertura del formulario y deshacer de una vez, como el Par de engranajes. Los archivos anteriores abren igual (tipo exterior, aro 5).
- **Dónde:**

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Geometría | `GearType` y `GearSpec::type/rim` en `src/geometry/include/nuf/geometry/Modeling.hpp`; `rackGear` y los cambios de `gear` (cabeza/raíz del hueco, aro exterior) en `src/geometry/src/Modeling.cpp` |
| Operación | `GearFeature::numericFields` (campo `rim`) en `src/document/src/FeaturesMore.cpp` |
| Archivo | `gearType` y `rim` en la fila `gear` de `src/io/src/DocumentFile.cpp` (opcionales al leer) |
| Interfaz | `GearTool` (combo «Tipo» y campo «Aro o base») en `src/app/src/FeatureToolsConstruct.cpp` y `FeatureTools.hpp`; los generadores salen solos en Herramientas |
| Generadores | `InternalGear` y `RackAndPinion` en `src/document/src/Generators.cpp` |
| Pruebas | `tests/test_edge_ops.cpp` (5 casos: corona, piñón engranado, cremallera, rueda con cremallera, guardado); la prueba de interfaz suma un paso por generador nuevo (38 en vez de 36) |
| Docs | `generadores.md`, `guia-de-pruebas.md`, `hoja-de-ruta.md` |

---

## Tapa en un solo cuerpo (Lightbox y Letrero) — 12 nov. 2026

- **Rama:** `feature/tapa-un-solo-cuerpo` (desde `develop`). **Sin fusionar** hasta la prueba manual (guía LIG.12–14, CAJ.6, LET.7–10).
- **Qué hace:** la tapa del **Lightbox** pasa de tres cuerpos sueltos (Marco, Labio, Cara) a uno, **Tapa** (placa más labio unido): los cuerpos son ahora **Caja** y **Tapa**. En el **Letrero/Llavero**, el texto en relieve se une a la placa (y a la anilla) en un solo cuerpo; para no perder el texto en otro color (LET.7) hay una opción nueva en «Texto»: **En relieve (un solo cuerpo)**, que es la de fábrica, junto a «En relieve (otro cuerpo)» de siempre. La **Caja con tapa** ya tenía la tapa en un solo cuerpo (solo se añadió una comprobación en la guía).
- **Dónde:**

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Lightbox | `Lightbox::make` y `arrows` en `src/document/src/Generators.cpp`: el marco, su hueco y la cara central se sustituyen por «Lightbox: tapa»; el labio pasa de Cuerpo nuevo a Unir (empieza 0,01 mm dentro de la placa); las flechas de frente, labio y grosor del labio miran al cuerpo 1 |
| Letrero | `Sign::fields/make` en el mismo archivo: opción 3 «En relieve (un solo cuerpo)» (por defecto), extrusión «Unir» desde `grosor − 0,01` |
| Pruebas | `tests/test_edge_ops.cpp` (lightbox, lightbox redondo, cable, reabrir generador, letreros); `InterfaceCheck.cpp/.hpp`: el paso «Mover los dos cuerpos» elige «En relieve (otro cuerpo)» en el letrero |
| Docs | `generadores.md`, `guia-de-pruebas.md`, `hoja-de-ruta.md` |

- **Pruebas:** 250 unitarias y 36/36 pasos de la prueba de interfaz en verde (Windows, Debug). Al principio fallaba «Cota de un clic»: el paso «Mover los dos cuerpos» usaba un Lightbox y dejaba la vista muy alejada, y el sketch siguiente (con las tolerancias de captura en unidades de pantalla) no creaba los círculos. Se arregló volviendo a usar el letrero, eligiendo «En relieve (otro cuerpo)» (`openChangeAccept` gana un parámetro `choice`).
- **Riesgos:** los diseños de Lightbox guardados antes conservan sus cuatro cuerpos hasta que se reabra el generador (al reabrir se rehacen con la tapa unida); el Lightbox ya no permite otro filamento solo para la cara central.
- **Volver atrás:** no fusionar la rama o `git revert` de la fusión; ningún cambio de formato de archivo.

---

## Perpendicular y paralela al dibujar líneas (entrega 2, segunda parte) — 11 nov. 2026

- **Rama:** `feature/inferencias-sketch` (sobre la parte anterior). **Sin fusionar** hasta la prueba manual (guía I.12–I.16).
- **Qué hace:** en la herramienta **Línea**, si el tramo nuevo queda a menos de 3° de la **perpendicular** o de la **paralela** al tramo anterior de la cadena (o a la línea de cuyo extremo se parte), se endereza, se resalta la línea de referencia en naranja discontinuo y sale el símbolo **⊥** o **∥**; al clic se crea la restricción Perpendicular o Paralela (solo si `canAdd`). La horizontal/vertical, las alineaciones con puntos y los puntos existentes tienen prioridad; Mayús y Ctrl las suprimen (el endereza a H/V de siempre no cambia).

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Cálculo | `detail::relate` y `enum class Relation` en `src/sketch/src/ToolSupport.cpp/.hpp` |
| Herramienta Línea | `LineTool` en `src/sketch/src/Tools.cpp`: miembro `reference_`, parámetro `relation` de `commit`, `preview()` y `currentValues()` |
| Vista previa | `Preview` gana `guides`, `badge` y `badgeAt` (`Tools.hpp`); `Viewport::showSketchPreview` gana `badge` y `badgeAt` (`Viewport.hpp/.cpp`, `ViewportImpl.hpp`); `SketchSession::showPreview` |
| Pruebas | 3 casos nuevos en `tests/test_sketch_inference.cpp` |

- **Pruebas:** 224 unitarias y 34 pasos de la prueba de interfaz en verde en Windows (Debug).
- **Pendiente:** solo la herramienta Línea (no el rectángulo ni el arco); no usa una línea «despierta» lejana como referencia; el símbolo es un texto, no un icono dibujado; la prueba de interfaz no cuenta aún los píxeles.
- **Riesgos al volver atrás:** ninguno en archivos guardados: son las restricciones Perpendicular y Paralela de siempre.

---

## Alineaciones con línea naranja, estilo Onshape (entrega 2, primera parte) — 11 nov. 2026

- **Rama:** `feature/inferencias-sketch` (sale de `develop` en `7ae4c23`). **Sin fusionar** hasta la prueba manual (guía I.1–I.11).
- **Qué hace:** con una herramienta de dibujo, el cursor se **pega** (≈6 px) a la recta horizontal o vertical del origen o de los dos últimos puntos sobre los que pasó el cursor («despiertos»), y se dibuja esa recta **discontinua y naranja**. Con dos rectas, se pega al cruce. Al hacer clic se crea la restricción horizontal/vertical entre el punto nuevo y el de referencia. **Mayús** las suprime; **Ctrl** sigue dibujando libre; un punto existente cerca gana a la alineación.

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Motor | `Snap` gana `alignX`, `alignY` y `guides`; `SnapOptions` gana `alignPoints` y `alignTolerance`; bloque «Alineación» antes de la rejilla en `snap()` (`src/sketch/include/nuf/sketch/Snap.hpp`, `src/sketch/src/Snap.cpp`) |
| Restricción al clic | final de `detail::attach` y primer bloque de `detail::straighten` (`src/sketch/src/ToolSupport.cpp`): la restricción solo se añade si `canAdd`; no se duplica si la recta es la del propio inicio de la línea |
| Puntos despiertos y Mayús | `SketchSession::snapAt`, `cursorMoved`, `awake_` y `setTool` (`src/app/src/SketchSession.cpp/.hpp`) |
| Dibujo de la guía | `Viewport::showSketchPreview` gana el parámetro `guides` (`Viewport.hpp/.cpp`, `ViewportImpl.hpp`): usa el trazo discontinuo naranja que ya tenía la geometría de construcción |
| Pruebas | `tests/test_sketch_inference.cpp` (7 casos, añadido a `tests/CMakeLists.txt`) |

- **Pruebas:** 221 unitarias y 34 pasos de la prueba de interfaz, en verde en Windows (Debug). La prueba de interfaz **aún no cuenta los píxeles naranjas** de la guía (pendiente I8).
- **Riesgos al volver atrás:** ninguno en archivos guardados: las restricciones creadas son las horizontal/vertical de siempre.

---

## Pulido final: diálogos, sketch claro, avisos, referencia despierta y llamada de cotas — 12 nov. 2026

- **Rama:** `feature/pulido-final` (sale de `develop`). Sin fusionar hasta la prueba manual (guía TEM.7–TEM.9, SKI y SKC nuevas).
- **Colores de aviso por tema:** `toneColor(Tone::Error/Warning/Success/Muted)` y `isDarkTheme()` (`Theme.cpp`). Los rojos, ámbares y verdes fijos no llegaban a 4,5:1 sobre el gris claro (el ámbar, 1,8:1); ahora el claro usa `#B42318`, `#8A5300`, `#1E7B34` y `#55606C`, y el oscuro sus colores de siempre (algo aclarado el rojo: `#F2777A`). Cambiados en el diálogo de Exportar (revisión de impresión), los paneles de herramientas y generadores («Calculando…», errores y avisos), el diálogo de Parámetros, el navegador (sketches con aviso) y el texto de ayuda de los cuerpos. Los textos ya puestos conservan el color hasta que se refrescan; los diálogos se crean cada vez.
- **Sketch en tema claro:** (1) las medidas automáticas y los iconos usan un gris más oscuro (`#3E4854`, 7:1; en el oscuro `#B0B8C2`); (2) **corregido un fallo real:** al cambiar de tema con un sketch abierto, el dibujo (trazos, medidas, iconos) se quedaba con los colores del tema anterior; `applyTheme` ahora rehace el sketch mostrado.
- **Diálogos:** revisados con capturas en ambos temas (Exportar, Parámetros, Configuración, Cuerpos): coherentes con el tema; sin más cambios que los colores de aviso. Visto: los tres cuadros de la «Cama X × Y × Z» del diálogo de Exportar quedan estrechos y cortan el número («6.00mm»), pendiente.
- **Referencia «despierta» lejana:** quedarse 0,3 s sobre una **línea** (con una herramienta de dibujo) la deja como referencia (se recuerdan las dos últimas; anillo amarillo en su punto medio). Con **Línea** y **Rectángulo de 3 puntos**, si el tramo nuevo queda a ≤3° de su paralela o perpendicular se endereza, se resalta esa línea y sale ⊥/∥, y al clic se crea la restricción con ella (la línea de la que se parte o el tramo anterior mandan sobre la despierta). Dónde: `SketchTool::setAwakeLines` y `AwakeLine` (`Tools.hpp`), `LineTool::relateEnd` (`Tools.cpp`), `ThreePointRectangleTool::relateFirst` (`ShapeTools.cpp`), y la espera en `SketchSession::cursorMoved`. Los ejes no cuentan.
- **Línea de llamada de las cotas:** si ningún renglón queda libre, el texto de una cota alineada sale de su línea a un hueco libre (a uno u otro lado, algo desplazado) y una línea de llamada lo une con la cota (`placeAnnotation`, `Annotations.cpp`). Las radiales siguen girando.
- **Pruebas:** 250 unitarias (nuevas: referencia despierta para ⊥ y ∥, y llamada con veinte paralelas a 0,3 mm) y 36/36 de interfaz. `--captura-temas` ahora también guarda los diálogos y un sketch en ambos temas.
- **Pendiente:** cuadros estrechos de la cama en Exportar; ⊥/∥ para el arco y la referencia lejana con el Arco (la tangente lejana); prioridad de lo que está bajo el cursor al colocar cotas (descartado a propósito: haría saltar las cotas al pasar el ratón); fondo del icono sobre líneas.
- **Riesgos al volver atrás:** ninguno en archivos guardados.

---

## Temas claro y oscuro: más capas y más contraste — 12 nov. 2026

- **Rama:** `feature/temas-interfaz` (sale de `develop`). Sin fusionar hasta la prueba manual (guía TEM).
- **Qué cambia (solo color y dibujo de unos controles; sin coste de rendimiento):** (1) **Claro:** antes casi todo era blanco. Ahora hay capas: marco de la ventana `#E4E8EE` (gris azulado), cinta y botones `#F6F7F9`, contenido y campos blancos, bordes `#B6BEC9` y bordes de control `#8A94A1` (3:1 sobre blanco, WCAG para componentes), texto `#1B2027`, texto apagado `#555F6B` (≥4,5:1 sobre el marco). (2) **Oscuro:** bordes algo más claros (`#434952`) y borde de control `#6E7782`. (3) **Casillas y botones de opción** con estilo propio (`NufioStyle`, un `QProxyStyle` de Fusion): Fusion los dibujaba con un borde casi negro sobre casi negro en el oscuro y desaparecían; ahora llevan borde visible y, marcados, relleno azul con marca blanca (también estado intermedio y desactivado). (4) **Barras de título de los paneles** (Navegador, Propiedades, Timeline) en negrita, sobre un tono elevado y con filete inferior. (5) El rótulo de unidad («mm») de los cuadros numéricos seguía el color del texto apagado mediante una hoja de estilo que en el claro salía casi invisible; ahora usa el rol de la paleta y sigue al tema.
- **Descartado por rendimiento o riesgo:** sombras y degradados en los paneles y transparencias en el marco (repintan más); una hoja de estilo global para todos los controles (re-pulir cada widget). Solo se usa una regla para la barra de título de los paneles.
- **Herramienta nueva:** `NufioCAD --captura-temas <carpeta>` guarda capturas de la ventana y de los menús con ambos temas (`src/app/src/InterfaceCheck.cpp`), para revisar los cambios de color sin abrir la app a mano.
- **Pendiente:** ver a ojo los cuadros de diálogo (Exportar, Parámetros, Configuración), el sketch con restricciones y la vista previa translúcida en el tema claro; los colores de avisos (rojo, ámbar, verde) de los paneles son fijos y se leen bien sobre ambos fondos pero no se han ajustado por tema; el fondo de la vista 3D del tema claro es un degradado gris casi igual que el marco.
- **Riesgos al volver atrás:** ninguno en archivos guardados (el tema es un ajuste del usuario).

---

## Banner de la barra de estado siempre presente — 12 nov. 2026

- **Rama:** `feature/iconos-restricciones`. Pedido tras probar: el banner azul ya no se quita y se pone según haya mensaje; **está siempre** (con la barra vacía solo sin texto) y, al **cambiar el mensaje, parpadea** (se aclara a #4C9BEA, vuelve a #0B5CAD, se aclara y vuelve; 0,9 s) para llamar la atención sin saltos. Un mensaje repetido igual no parpadea. Dónde: conexión a `QStatusBar::messageChanged` en `MainWindow.cpp`. Paso de la prueba de interfaz actualizado (banner presente sin mensaje, vuelve al azul base). Prueba manual AYU.3.

---

## Iconos de restricciones dibujados con líneas — 11 nov. 2026

- **Rama:** `feature/iconos-restricciones` (sale de `develop`, ya con `feature/cotas-e-inferencias` fusionada). Sin fusionar hasta la prueba manual (guía R).
- **Qué hace:** las restricciones geométricas dejan de mostrarse como letras («H», «//», «L», «T»…) y se dibujan como **iconos de líneas**: horizontal (barra), vertical, paralelas, perpendicular (⊥), tangente (círculo sobre una recta), igual (=), colineal, concéntricos, punto medio, simetría, fija (candado) y punto sobre objeto. También la insignia ∥ ⊥ T junto al cursor al dibujar, en naranja y algo más grande. Así no dependen de la fuente (OCCT no busca en otras fuentes). La curvatura (G2) sigue con texto. El tamaño de la caja de colocación y el clic para seleccionar no cambian.
- **Dónde:** `glyphGeometry` y `Annotation::icon` en `src/sketch/{include/nuf/sketch,src}/Annotations.*`; el dibujo en `ViewportImpl.hpp` (bucle de anotaciones y `showSketchPreview`).
- **Pruebas:** 248 unitarias (nueva: cada icono cabe en su caja y la curvatura usa texto) y 36/36 pasos de interfaz. No se revisó a ojo cómo se ven.
- **Iconos que se quedan (a petición tras la prueba):** el icono de cada restricción que el usuario **aplica** (menú Restricciones o atajo) queda siempre a la vista, aunque no se mire su línea ni esté activado «mostrar todas», para saber cuáles puso y cuáles no; desaparece si se deshace o se borra. Dónde: `SketchHighlight::pinnedConstraints` (`Viewport.hpp`), `SketchSession::pinnedConstraints_` (se llena en `applyConstraint`) y el filtro `relevant` de `ViewportImpl.hpp`. Las restricciones que crean solas las herramientas (inferencias) no se fijan. Prueba manual SKR.1.
- **Guía de pruebas reorganizada:** `docs/guia-de-pruebas.md` pasa a ir por secciones del programa (1 General, 2 Sketch, 3 Sólido, 4 Herramientas), con un código por subsección y todos los IDs únicos (`SKC.12`, `ACA.6`…); las 311 pruebas anteriores siguen, y una tabla al final da la equivalencia con los IDs viejos (que siguen citados en la hoja de ruta y en este registro; por ejemplo «guía L» = `SKI` tangente, «M» = `SKF`, «O» = `AYU`, «P» = `SKP`, «Q» = `SKC`/`SKI`).
- **Pendiente:** fondo del icono para leerse sobre líneas; ver los iconos a ojo y retocar tamaños.
- **Riesgos al volver atrás:** ninguno en archivos guardados.

---

## Cotas que no saltan y la seleccionada gana el hueco — 11 nov. 2026

- **Rama:** `feature/cotas-e-inferencias` (sale de `develop`). Sin fusionar hasta la prueba manual (guía Q).
- **Qué hace:** (1) cada cota **recuerda su posición** (el nivel que la apartó de otras) entre repintados y al resolver el sketch: ya no salta al mover un punto; se olvida al hacer zoom. (2) La cota **seleccionada** se coloca primero y toma su sitio natural; las demás ceden. Lo que se dibuja y lo que se pica comparten la misma memoria (`Viewport::sketchAnnotations`).
- **Dónde:** `LayoutMemory` y `layoutAnnotations(…, memory)` en `src/sketch/{include/nuf/sketch,src}/Annotations.*`; la memoria vive en `ViewportImpl::layoutMemory`.
- **Pruebas:** 245 unitarias (nueva: repintar no mueve nada y la prioridad cambia el reparto) y 36 pasos de interfaz.
- **Rectángulo de 3 puntos con ⊥/∥:** si el primer lado parte del extremo de una línea y queda a ≤3° de su paralela o perpendicular, se endereza, se resalta la línea y sale «∥»/«⊥»; al clic se crea la restricción (si cabe). Dónde: `ThreePointRectangleTool` en `src/sketch/src/ShapeTools.cpp`. Prueba nueva en `tests/test_sketch_inference.cpp` (246 unitarias).
- **Arco de 3 puntos tangente:** si empieza en el extremo de una línea o un arco y el arco por los tres puntos sale a ≤3° de la tangente (hacia delante), se sustituye por el arco exactamente tangente, sale «T» y al clic se crea Tangente (si no cabe, coincidencia). Dónde: `ArcTool::inferTangent` en `src/sketch/src/Tools.cpp`. Prueba nueva (247 unitarias).
- **Prueba de interfaz:** 35 de 36 pasos con el juego Warframe abierto (falla por tiempo «Mover y girar arrastrando», que no usa el sketch); sin juego pasaba 36/36.
- **Pendiente:** línea de llamada cuando no queda sitio, referencia «despierta» lejana, arco tangente a una línea, y símbolos como iconos dibujados.
- **Riesgos al volver atrás:** ninguno en archivos guardados.

---

## Auditoría del sketch: eficiencia con sketches grandes — 11 nov. 2026

- **Rama:** `feature/auditoria-sketch` (sale de `develop`). **Sin fusionar**: los cambios son internos (mismos resultados, los 244 casos unitarios y los 36 pasos de interfaz siguen en verde), pero se prueban a mano con un sketch grande (guía P.1–P.3).
- **Cómo se midió:** banco `tests/bench_sketch.cpp` (oculto; se ejecuta con `nuf_tests "[.bench]"`) con una rejilla de 30 × 30 casillas (1 863 entidades), otra de 20 × 20 con 421 cotas y cadenas de líneas con restricciones. **Solo en Debug**: no hay compilación Release en esta máquina (pide recompilar todo vcpkg), así que las cifras absolutas son pesimistas; lo que vale es la comparación.
- **Qué se arregló:**
  1. `Sketch::entity(id)` buscaba recorriendo todas las entidades (y lo llaman `point`, `pick`, el snap y el solver por cada referencia): ahora las entidades se guardan **ordenadas por id** y se busca por **bisección** (`restore` las ordena y comprueba duplicados sin doble bucle).
  2. `findProfiles`: los vértices se buscaban uno a uno (**rejilla de celdas**), cada curva se comparaba con todas las demás (**se descartan por la caja**) y los tramos repetidos se comparaban de dos en dos (**mapa** por pareja de vértices).
  3. Colocación de cotas: la consulta de solapes llevaba la lista de cajas ya vistas con búsqueda lineal; ahora se marcan con el número de consulta.

| Operación (1 863 entidades, Debug) | Antes | Después |
|---|---|---|
| `pick` (resaltar al pasar el cursor sin herramienta) | 30,8 ms | 4,1 ms |
| Perfiles (`findProfiles`) | 4 598 ms | 120 ms |
| Colocar 421 cotas, zoom 0,05 | 52 ms | 31 ms |
| Colocar 421 cotas, zoom muy alejado (1) | 688 ms | 94 ms |
| `snap` por movimiento | 0,61 ms | 0,62 ms |
| Copiar el sketch (un paso de Deshacer) | 0,47 ms | 0,28 ms |

- **Solver medido en Release (11 nov. 2026):** compilando el sketch y PlaneGCS aparte con `/O2` (cadena de líneas unidas con coincidencias y longitud, un solo grupo): 25 líneas 1,6 ms, 50 → 6,2 ms, 100 → 31 ms, 150 → 107 ms, 300 → 1,67 s; un caso pequeño tarda 0,1 ms. Release es unas 30 veces más rápido que Debug; `pick` baja a 0,4 ms, perfiles de 1 863 entidades a 17 ms y colocar 421 cotas a 6 ms. **Conclusión:** el crecimiento sigue siendo cúbico, pero un grupo conectado de hasta ~100 entidades se resuelve en menos de un cuadro (≈30 ms); solo un grupo de 150 o más entidades notaría tirones al arrastrar. No se cambia el solver; se retoma si aparecen sketches reales con grupos así de grandes.
- **Riesgos al volver atrás:** ninguno en archivos guardados; las entidades siempre salen del archivo ordenadas por id.

---

## Ayuda en todas las herramientas y banner de la barra de estado — 11 nov. 2026

- **Rama:** `feature/ayudas-y-barra` (sobre `feature/pendientes-sketch`). Fusionada a `develop` a petición del usuario tras sus pruebas.
- **Qué hace:** (1) **todas** las herramientas de dibujo (líneas, rectángulos, círculos, arcos, polígonos, ranuras, elipses, splines, cónica, recortar/extender/partir, empalme/chaflán, desfase, simetría, mover/copiar/girar/escalar, patrones, proyectar, texto, imagen), las restricciones, la cota y las acciones de Archivo y Editar muestran al dejar el ratón encima el nombre, su tecla y **una línea de ayuda**; los menús también enseñan el tooltip (por defecto no lo hacen) y el botón «Restricciones» de la barra lleva el suyo. (2) La **barra de estado** pasa a un **banner azul** (#0B5CAD, texto blanco en negrita, filete claro arriba, 26 px de alto) **solo mientras hay un mensaje** (la indicación de la herramienta, avisos); sin mensaje vuelve a su aspecto neutro. El azul es el de la selección (como en Fusion 360), con contraste AA (6,6:1), y no usa rojo ni ámbar, que se reservan para errores.

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Textos de ayuda | tabla `help` en `MainWindow::createMenus` (`src/app/src/MainWindowMenus.cpp`) y `addHint` en `MainWindowCommon.hpp` |
| Menús con tooltip | último bucle de `createMenus` (`setToolTipsVisible`) |
| Banner | conexión a `QStatusBar::messageChanged` en el constructor de `MainWindow` (`src/app/src/MainWindow.cpp`) |
| Prueba | paso «Cada herramienta tiene su ayuda y la barra de estado destaca el mensaje» en `src/app/src/InterfaceCheck.cpp` |

- **Pruebas:** 244 unitarias y 36 pasos de la prueba de interfaz. Con otro programa pesado abierto (un juego) el paso «Mover y girar arrastrando» y el de la cota de un clic fallan por tiempo, sin relación con estos cambios; con la máquina libre pasan.
- **Pendiente:** las acciones de los diálogos, el árbol del modelo y las barras de vista no tienen tooltip nuevo; los avisos de error siguen con el mismo banner azul (se podría darles otro color si hace falta).
- **Riesgos al volver atrás:** ninguno en archivos guardados.

---

## Pendientes del sketch: cotas sobre el dibujo, puntos despiertos con espera y anillo, prueba de la guía — 11 nov. 2026

- **Rama:** `feature/pendientes-sketch` (junta `feature/figuras-abiertas` y `feature/inferencias-sketch-2`). **Sin fusionar** hasta la prueba manual (guía N.1–N.4).
- **Qué hace:** (1) los textos de las cotas y los iconos **se apartan de las líneas y puntos del dibujo** (pesa menos que chocar con otro texto: si no hay hueco, se queda donde menos tapa). (2) Un punto solo se **despierta** (referencia de las alineaciones) tras **0,3 s** de espera del cursor encima: pasar de largo ya no despierta nada. (3) Los puntos despiertos llevan un **anillo amarillo**. (4) La prueba de interfaz tiene un paso nuevo que **cuenta los píxeles naranjas** de la guía de alineación y comprueba que desaparece al alejar el cursor.

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Cotas sobre el dibujo | `addGeometryBoxes`, `kGeometryWeight` y el parámetro `geometry` de `placeAnnotation` en `src/sketch/src/Annotations.cpp` |
| Espera y anillo | `kAwakeDwellMs`, `dwellRef_` y `cursorMoved`/`showPreview` en `src/app/src/SketchSession.cpp/.hpp`; parámetro `awake` de `showSketchPreview` (`Viewport.hpp/.cpp`, `ViewportImpl.hpp`) |
| Prueba de la guía | paso «Guía naranja de alineación al dibujar» en `src/app/src/InterfaceCheck.cpp` |
| Pruebas | 1 caso nuevo en `tests/test_annotations_overlap.cpp` |

- **Pruebas:** 244 unitarias (2068 aserciones) y 35 pasos de la prueba de interfaz, en verde en Windows (Debug). Además, el build ya fuerza los mensajes del compilador en inglés (`VSLANG=1033`) para que ninja rastree las cabeceras.
- **Pendiente (decidido dejar):** recordar la posición de cada cota entre repintados (hace falta estado en el visor y que el picking use el mismo cálculo), prioridad a lo seleccionado o bajo el cursor, línea de llamada si nada queda libre, ⊥/∥ para rectángulo y arco, referencia «despierta» lejana para ⊥/∥, arco tangente a una línea desde la herramienta Arco, y dibujar el símbolo ⊥/∥/T como icono en vez de texto.
- **Riesgos al volver atrás:** ninguno en archivos guardados.

---

## Figuras abiertas — 11 nov. 2026

- **Rama:** `feature/figuras-abiertas` (sale de `develop`). **Sin fusionar** hasta la prueba manual (guía M.1–M.9).
- **Qué hace:** tras el **último clic** de un **polígono** (los tres modos), un **círculo** (centro y radio, por 2 y por 3 puntos), un **rectángulo** (por esquinas, por centro y por 3 puntos) y una **ranura**, la figura ya queda creada pero **abierta**: el recuadro junto al cursor sigue enseñando sus campos (lados y tamaño, diámetro, ancho y alto, longitud y alto, ancho de ranura) con su valor actual. Escribiendo y pulsando Enter se **rehace** con los nuevos valores (se fijan con cotas solo los que escribes; los demás se conservan). Se cierra con un **clic nuevo** (que ya empieza otra figura), con **Esc** (la figura se queda; otro Esc sale de la herramienta) o con **Enter sin escribir**.

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Estado común | `OpenFigure`, `entitiesSince` y `discardEntities` en `src/sketch/src/ToolSupport.hpp/.cpp` |
| Rectángulo y círculo | `RectangleTool` y `CircleTool` en `src/sketch/src/Tools.cpp` (`open_`, `reopen`) |
| Rectángulo por centro, por 3 puntos, polígono y ranura | `CenterRectangleTool`, `ThreePointRectangleTool`, `PolygonTool` y `SlotTool` en `src/sketch/src/ShapeTools.cpp` |
| Círculo por 2 y 3 puntos | `TwoPointCircleTool` y `ThreePointCircleTool` en `src/sketch/src/CircleTools.cpp` |
| Un solo paso en Deshacer | `SketchTool::amendedLast()` (`Tools.hpp`) y `SketchSession::applyTypedValues` |
| Pruebas | `tests/test_sketch_open_figures.cpp` (6 casos, añadido a `tests/CMakeLists.txt`) |

- **Pruebas:** 241 unitarias (2060 aserciones) y 34 pasos de la prueba de interfaz, en verde en Windows (Debug). Nota: el compilador sale en español y ninja no rastrea las cabeceras; tras cambiar un `.hpp` o de rama hay que limpiar `nuf_sketch` y `nuf_tests` (con objetos viejos salían «Stack around the variable corrupted» y SIGSEGV falsos).
- **Un solo paso en Deshacer:** corregir la figura recién creada no añade otro paso: Deshacer vuelve a antes de crearla.
- **Pendiente:** la elipse y el arco de ranura no tienen campos que editar (no cambia nada); al redimensionar se pierden las uniones del segundo clic con puntos existentes (las del primero se conservan).

---

## Tangente desde un arco e histéresis de la guía — 11 nov. 2026

- **Rama:** `feature/inferencias-sketch-2` (sale de `develop`). **Sin fusionar** hasta la prueba manual (guía L.1–L.3).
- **Qué hace:** (1) con **Línea**, si el primer tramo sale del extremo de un **arco** y queda a ≤3° de su tangente (hacia delante), se endereza, sale «T» y al clic se crea la restricción Tangente (que ya une los extremos, así que no se añade además la coincidencia). (2) La guía naranja de alineación se **mantiene hasta ~10 px** una vez pegada (se pega a 6 px), para que no tiemble al borde.

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Tangente | `arcExit_`, `relateEnd` y parámetro `tangent` de `commit` en `LineTool` (`src/sketch/src/Tools.cpp`) |
| Histéresis | `stickyX`, `stickyY`, `alignRelease` en `SnapOptions` (`Snap.hpp`), bucle de alineación de `snap` (`Snap.cpp`) y `SketchSession::snapAt` |
| Pruebas | 2 casos nuevos en `tests/test_sketch_inference.cpp` |

- **Pruebas:** 235 unitarias en verde en Windows (Debug).
- **Pendiente:** arco tangente a una línea desde la herramienta Arco; tangente con referencia lejana; la histéresis no cubre aún la alineación sobre curvas.
- **Riesgos al volver atrás:** ninguno en archivos guardados.

---

## Ajustes tras la primera prueba manual — 11 nov. 2026

- **Rama:** `feature/ajustes-sketch` (sale de la rama local de prueba que junta `feature/inferencias-sketch` y `feature/cotas-sin-solaparse`; esas dos deben fusionarse antes). **Sin fusionar** hasta la prueba manual (guía J.1–J.7).
- **Qué cambia:**
  1. **Cursor visible:** la cruz del sketch es ahora blanca con contorno oscuro y un hueco en el centro (la del sistema era negra y se perdía en el gris).
  2. **Guía naranja sobre líneas y ejes:** al llevar el cursor a una recta o circunferencia (ejes incluidos) el punto se desliza hasta donde esa curva corta la horizontal o la vertical de un punto de referencia, con su guía; al clic, restricción de punto sobre la curva y horizontal/vertical.
  3. **Punto medio:** además del punto amarillo, un **cuadrado naranja discontinuo** alrededor.
  4. **Título de la ventana:** muestra el nombre del archivo al abrir o guardar (antes el nombre interno del documento).
  5. **Cotas de radio/diámetro:** prueban hasta 12 posiciones (vuelta entera) y cuentan también sus líneas de cota, no solo el texto, para no pasar por encima de otros textos ni de otras cotas radiales.
  6. **Cotas de ángulo:** el arco se dibuja en la esquina de los segmentos dibujados (el vértice), y no en el cuadrante opuesto o complementario cuando las líneas se dibujaron «de cara» o «de espaldas».

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Cursor | `crossCursor()` y `Viewport::setSketchToolActive` en `src/render/src/Viewport.cpp` |
| Guía sobre curvas | `alignOnCurve` y rama «Sobre la curva más cercana» de `snap` en `src/sketch/src/Snap.cpp` |
| Cuadrado del punto medio | parámetro `markerSquare` de `showSketchPreview` (`Viewport.hpp/.cpp`, `ViewportImpl.hpp`) y `SketchSession::showPreview` |
| Título | `MainWindow::updateTitle` en `src/app/src/MainWindow.cpp` |
| Cotas radiales | `lineBoxes` y parámetro `radial` de `placeAnnotation` en `src/sketch/src/Annotations.cpp` |
| Cotas de ángulo | caso `ConstraintType::Angle` de `dimensionAnnotation` en el mismo archivo |
| Pruebas | 4 casos nuevos: 2 en `tests/test_sketch_inference.cpp`, 2 en `tests/test_annotations_overlap.cpp` |

- **Pruebas:** 233 unitarias (1969 aserciones) y 34 pasos de la prueba de interfaz, en verde en Windows (Debug).
- **Pendiente:** el cursor y el cuadrado solo se han comprobado por código, no a la vista; las cotas radiales aún no evitan las líneas del dibujo; el ángulo usa el valor de la restricción (no se «corrige» si el valor es el suplementario de la esquina visible).
- **Riesgos al volver atrás:** ninguno en archivos guardados.

---

## Cotas que no se pisan — 11 nov. 2026

- **Rama:** `feature/cotas-sin-solaparse` (sale de `develop`, independiente de las inferencias). **Sin fusionar** hasta la prueba manual (guía K.1–K.8).
- **Qué hace:** cada cota o icono de restricción se coloca después de calcular su sitio natural y, si su texto pisaría a otro ya colocado, se prueba otra posición (hasta 8): la cota lineal se aleja un renglón de la geometría, la de radio o diámetro gira 30°, la de ángulo usa un arco mayor, el icono pasa al hueco siguiente. Se colocan antes las cotas y luego los iconos.

| Parte | Dónde (para deshacerla a mano) |
|---|---|
| Colocación | `layoutAnnotations`, `placeAnnotation`, `Placed` y `textBox` en `src/sketch/src/Annotations.cpp` (el resultado conserva el orden de las restricciones) |
| Grado de libertad | parámetro `level` de `dimensionAnnotation` y de `alignedDimension` en el mismo archivo (con `level = 0` queda el dibujo de antes) |
| Pruebas | `tests/test_annotations_overlap.cpp` (5 casos, añadido a `tests/CMakeLists.txt`) |

- **Pruebas:** 219 unitarias (incluidas las nuevas) y 34 pasos de la prueba de interfaz, en verde en Windows (Debug). Colocar las anotaciones de un sketch de 1960 restricciones tarda unos 44 ms (Debug), antes unos 20 ms: el coste sube un poco por la comprobación.
- **Pendiente:** evitar también las líneas y puntos del sketch y las líneas de cota; dar prioridad a lo seleccionado o bajo el cursor; recordar la posición por cota; línea de llamada si nada queda libre.
- **Riesgos al volver atrás:** ninguno en archivos guardados (solo cambia dónde se dibujan los textos).

---

## Cotas sobre el lienzo, estilo Onshape (entrega 1) — 10 nov. 2026

- **Rama:** `feature/cotas-en-el-lienzo` (sale de `develop` en `d7e3ffa`). **Sin fusionar** hasta que pase la prueba manual (guía C.1–C.16).
- **Commit:** `0463e70` (más el de esta documentación).
- **Pruebas:** 213 unitarias y 34 pasos de la prueba de interfaz, todo en verde en Windows (Debug). Sin probar aún a mano ni en Fedora.

| Parte | Antes | Ahora | Dónde (para deshacerla a mano) |
|---|---|---|---|
| Valor de una cota | Diálogo modal «Cota» con el valor y botones Aceptar/Cancelar | Campo pequeño junto al cursor (ventana emergente), con el valor seleccionado; Enter acepta, Esc o un clic fuera cancelan; mismas expresiones con parámetros | `SketchSession::askDimensionValue` (`src/app/src/SketchSession.cpp`): el `QDialog` se cambió por un `QFrame` con `Qt::Popup` y un `QEventLoop`; clase `InlineEditorKeys` y función `dimensionCaption` en el espacio anónimo del mismo archivo |
| Herramienta Cota | D (o el botón) acotaba lo seleccionado; sin selección daba un aviso | Sin selección entra en el **modo Cota**: clic en círculo, arco, elipse o línea crea la cota; dos clics para distancias y ángulos; clic en una cota la edita; Esc quita lo elegido y luego sale. Con selección, D hace lo de antes | `SketchSession::Tool::Dimension` (`SketchSession.hpp`), `SketchSession::dimensionClicked`, y los cambios en `setTool`, `cancel`, `clicked` y `addDimension` (que ahora devuelve `bool`) |
| Cotas de círculos concéntricos | Todas a 45°: con radios parecidos los textos se apilaban | Cada círculo con el mismo centro que otro anterior pone su cota 30° más allá | Bloque `rank` en el caso `Radius`/`Diameter` de `src/sketch/src/Annotations.cpp` |
| Pruebas | — | Prueba unitaria «Las cotas de círculos con el mismo centro van a ángulos distintos…» y paso de la prueba de interfaz «Cota de un clic con el valor escrito sobre el lienzo» | `tests/test_sketch_selection.cpp`, `src/app/src/InterfaceCheck.cpp` |

**Cómo decide el modo Cota qué hacer con cada clic:**

```mermaid
flowchart TD
    A["Clic en modo Cota"] --> B{"¿Sobre una cota?"}
    B -- sí --> E["Reabrir el campo con su valor"]
    B -- no --> C{"¿Sobre una figura?"}
    C -- no --> D["Vaciar lo elegido"]
    C -- sí --> F{"¿Se puede acotar<br/>lo elegido?"}
    F -- "no, falta otro elemento" --> G["Esperar el siguiente clic"]
    F -- sí --> H["Campo de valor junto al cursor"]
    H -- Enter --> I["Crear la cota y resolver el sketch"]
    H -- "Esc o clic fuera" --> J["Cancelar: una línea queda elegida<br/>para emparejarla con otra"]
```

**Riesgos conocidos al volver atrás:** ninguno en archivos guardados: las cotas siguen siendo las mismas restricciones de siempre (no hay campos nuevos en el `.nuf`), así que un diseño hecho con esta entrega se abre igual en la versión anterior.

---

## Arreglo: rectas encimadas en el sketch — 11 nov. 2026

- **Rama:** `feature/cotas-en-el-lienzo`.
- **Qué pasaba:** en el sketch de `Prueba.nuf` había una recta larga con otras dos encima (que sumaban lo mismo) y un rectángulo colgando de la unión. Dos rectas sobre el mismo eje no «se cruzan», así que no se partían en la unión y el buscador de perfiles dejaba tramos duplicados y púas: salían 3 perfiles raros (25, 11 y 8 aristas, con un mismo tramo recorrido de ida y vuelta) en vez de las 9 regiones reales.
- **Qué cambió:** en `findProfiles` (`src/sketch/src/Profiles.cpp`) cada extremo de una recta que cae dentro de otra recta colineal la parte ahí, y los tramos de recta repetidos entre los mismos vértices se reducen a uno; el conteo de grados ignora los tramos descartados.
- **Prueba:** «Perfiles: rectas encimadas sobre el mismo eje no repiten tramos ni dejan púas» (`tests/test_sketch_profiles.cpp`). 214 pruebas unitarias en verde.
- **Volver atrás:** `git revert` del commit; no cambia el formato `.nuf`.

---

## Diagramas de la documentación a Mermaid — 10 nov. 2026

- **Rama:** `feature/cotas-en-el-lienzo` (solo documentación; no cambia código ni pruebas).
- **Qué cambió:** los dibujos hechos con caracteres de texto pasaron a [Mermaid](https://mermaid.js.org), que GitHub dibuja solo en cualquier archivo `.md`, y se añadieron los que ayudan a entender el flujo.

| Diagrama | Archivo | Antes | Ahora |
|---|---|---|---|
| Capas y dependencias de los módulos | `docs/arquitectura-cad.md` (sección 2) | Cuadro con caracteres de dibujo | `flowchart` con las capas (interfaz, núcleo, bibliotecas) y una flecha por cada dependencia de la tabla de debajo |
| Estados de una herramienta | `docs/arquitectura-cad.md` (sección 5) | Una línea con flechas de texto | `stateDiagram-v2` con Aceptar, Cancelar y Esc |
| Extruir un perfil | `docs/arquitectura-cad.md` (sección 8) | Solo la lista numerada | `sequenceDiagram` (usuario, herramienta, visor, comandos y documento); la lista se conserva debajo |
| Flujo de ramas | `docs/hoja-de-ruta-cad.md` (notas de planificación) | No existía | `gitGraph` con `main`, `develop` y las `feature/…` |
| Prioridad de las inferencias | `docs/hoja-de-ruta-cad.md` (plan I1) | No existía | `flowchart` con lo que gana cuando coinciden varias |
| Qué hace un clic en el modo Cota | `docs/registro-de-cambios.md` | No existía | `flowchart` de decisión |

- **Se dejó como está:** el árbol de carpetas del `README.md` (un árbol de archivos se lee mejor como texto que como diagrama) y los bloques de código y de comandos.
- **Comprobación:** los 6 diagramas se validaron con el propio analizador de Mermaid (versión 11), sin errores; el validador rechaza uno roto a propósito.
- **Volver atrás:** `git revert <commit>` de esta documentación, o `git checkout v0.1.0 -- docs/arquitectura-cad.md` para recuperar el dibujo de texto de ese archivo.

---

## Desde la v0.1.0 hasta esta entrega (ya en `develop`)

| Commit | Qué |
|---|---|
| `d7e3ffa` | Fusión de `feature/pruebas-flechas-robustas`: la prueba de las flechas cuenta el color exacto, reintenta el foco y el arco del ángulo de presión del engranaje es más grande |
| `896c86b` | Fusión de la extrusión hasta una cara curva (cilindro, esfera y toro) |
| `272404b` | Icono de la aplicación en el lanzador de Linux y en el `.exe` de Windows |
| `66ccf04`, `9d5f009`, `4dbe602` | Compatibilidad con Fedora y Ubuntu (OCCT 7.6 a 7.9, GCC) y el CI en `main`, `develop`, `feature/*` y pull requests |
| `b72757a` | Mediciones de rendimiento en Fedora ([`rendimiento/mediciones.md`](rendimiento/mediciones.md)) |
| `ab1fae7` | Marcadores `estable-windows` y `estable-fedora` en la hoja de ruta |
