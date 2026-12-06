# Arquitectura de NufioCAD

Cómo está hecho el programa **hoy** (noviembre de 2026, versión 0.1.x): qué piezas tiene, qué hace cada una, dónde
está en el código y cómo se hablan entre sí. El **porqué** de cada elección está en [`decisiones.md`](decisiones.md);
cómo compilar y probar, en [`desarrollo.md`](desarrollo.md).

Los diagramas están en [Mermaid](https://mermaid.js.org): GitHub y la mayoría de los editores los dibujan solos.

---

## 1. Visión general

NufioCAD es un CAD paramétrico de escritorio: el usuario dibuja sketches 2D, los convierte en sólidos con operaciones
(extruir, revolución, redondeo…) y el programa **guarda la lista de operaciones con sus parámetros**, no la pieza. La
pieza se recalcula cada vez que algo cambia. Todo es local: no hay servidor ni cuenta.

```mermaid
flowchart LR
    user(["Usuario"])
    app["NufioCAD<br/>(aplicación de escritorio)"]
    nuf[("Diseño .nuf<br/>SQLite local")]
    step[/"STEP<br/>(otros CAD)"/]
    mesh[/"STL · OBJ · STEP"/]
    slicer(["Slicer<br/>(Bambu, Orca…)"])
    rec[("Copia de recuperación<br/>y registro de cierres")]

    user -- "ratón y teclado" --> app
    app <-- "Guardar / Abrir" --> nuf
    step -- "Importar" --> app
    app -- "Exportar" --> mesh
    app -- "Imprimir (abre el STL)" --> slicer
    app -- "cada minuto / al fallar" --> rec
```

### Principios que lo ordenan todo

1. **El documento guarda parámetros, no geometría.** La forma 3D es un resultado que se puede tirar y recalcular.
2. **Núcleo sin Qt.** Sketch, geometría, documento, comandos y archivos son C++20 puro: se prueban sin abrir ventanas.
3. **OpenCASCADE (OCCT) encerrado.** Solo `geometry/` y `render/` incluyen cabeceras de OCCT; el resto usa tipos propios.
4. **Todo cambio pasa por un comando**, así deshacer y rehacer funcionan siempre igual.
5. **Las caras y aristas se citan por nombre**, nunca por número («nombrado topológico», sección 6).
6. **La interfaz nunca espera a la geometría**: lo pesado va en hilos de trabajo sobre copias (sección 7).

---

## 2. Módulos y dependencias

El código está en `src/`, un módulo por carpeta. Cada uno publica sus cabeceras en `src/<módulo>/include/nuf/<módulo>/`
y se enlaza en CMake como `nuf::<módulo>`. Las flechas van de quien usa a lo usado; **no hay ciclos**.

```mermaid
flowchart TB
    subgraph UI["Interfaz (Qt 6)"]
        app["<b>app</b><br/>ventana, cinta, herramientas,<br/>paneles, diálogos · ejecutable"]
        render["<b>render</b><br/>Viewport: visor 3D,<br/>selección, vistas previas"]
    end
    subgraph CORE["Núcleo (C++ puro, sin Qt)"]
        commands["<b>commands</b><br/>deshacer / rehacer"]
        io["<b>io</b><br/>archivo .nuf"]
        document["<b>document</b><br/>historial, parámetros,<br/>recálculo, generadores"]
        geometry["<b>geometry</b><br/>operaciones sólidas sobre OCCT,<br/>nombres de caras, mallas"]
        sketch["<b>sketch</b><br/>sketch 2D, restricciones,<br/>herramientas de dibujo"]
    end
    subgraph EXT["Bibliotecas externas"]
        qt(["Qt 6 Widgets · OpenGL · SVG"])
        occt(["OpenCASCADE"])
        sqlite(["SQLite"])
        json(["nlohmann/json"])
        gcs(["PlaneGCS + Eigen<br/>(third_party/planegcs)"])
    end

    app --> render & commands & io & document
    render --> document
    commands --> document
    io --> document
    document --> geometry
    document --> sketch
    geometry --> sketch
    sketch --> gcs
    geometry --> occt
    render --> occt
    io --> sqlite & json
    app -.-> qt
    render -.-> qt
```

> `geometry` depende de `sketch` y no al revés: `sketch` define los tipos 2D (`Vec2`, `Plane`, curvas) y `geometry` los
> convierte en caras de OCCT. Así el sketch se prueba sin OpenCASCADE.

| Módulo | Qué hace | Archivos principales |
|---|---|---|
| `sketch` | Modelo del sketch (entidades, restricciones, cotas), solver detrás de `ISolver`, perfiles cerrados, ajuste (*snap*) e inferencias, herramientas de dibujo y edición como máquinas de estados, colocación de cotas, DXF | `Sketch.hpp`, `Solver.hpp` + `PlaneGcsSolver.cpp`, `Profiles.hpp`, `Snap.hpp`, `Tools.hpp` (+ `ShapeTools`, `CircleTools`, `CurveTools`, `EditTools`), `Annotations.hpp`, `Dxf.hpp` |
| `geometry` | Único traductor a OCCT para el núcleo: `Shape` (forma + nombres de caras y aristas), extruir, revolución, booleanas, redondeo, vaciado, patrón, espejo, engranaje, rosca, barrido, loft; medir; revisión para imprimir; mallas para la vista; STL/OBJ/STEP; cancelación y el grupo de hilos de trabajo (`TaskPool`) | `Shape.hpp`, `Modeling.hpp` (`Modeling.cpp`), `Naming.hpp`, `SketchFaces.cpp`, `Exchange.hpp`, `Measure.hpp`, `Printability.hpp`, `DisplayMesh.hpp`, `Cancel.hpp` |
| `document` | `Document` (historial, marcador, parámetros, estados calculados, cálculo en segundo plano), las 21 operaciones (`Feature`), expresiones, generadores (recetas), `Signal<>` propio | `Document.hpp`, `Feature.hpp`, `Features.hpp` (`Features.cpp`, `FeaturesMore.cpp`), `Expression.hpp`, `Generators.hpp`, `Signal.hpp` |
| `commands` | Cambios reversibles: agregar, editar, borrar, suprimir, mover, marcador, parámetros, nombres de cuerpos, recetas de generadores | `Command.hpp`, `CommandStack.hpp`, `FeatureCommands.hpp`, `AddRecipe.hpp`, `ReplaceRecipe.hpp`, `SetParameters.hpp` |
| `io` | El `.nuf`: esquema SQLite, serialización JSON de cada operación, guardado atómico, miniatura, `--dump` | `NufFile.hpp`, `DocumentFile.hpp` |
| `render` | `Viewport` (un `QOpenGLWidget` con el visor V3d/AIS de OCCT): cuerpos, sketch, selección, gizmos, flechas de medida, sección, ViewCube, mallas en segundo plano | `Viewport.hpp`, `ViewportImpl.hpp` (privado: estado y declaraciones), `ViewportDrawing.hpp`; los métodos de `Impl` por responsabilidad: `ViewportBodies.cpp`, `ViewportHandles.cpp`, `ViewportSketch.cpp`, `ViewportSketchDraw.cpp`, `ViewportScene.cpp` |
| `app` | El ejecutable: ventana, cinta, navegador y timeline, herramientas de modelado y generadores, sesión de sketch, diálogos, temas, unidades, recuperación, informe de cierres, prueba automática de la interfaz | ver la tabla de abajo |

### Dentro de `app/`

| Archivo | Responsabilidad |
|---|---|
| `main.cpp` | Arranque y opciones de línea de comandos (`--dump`, `--self-check`, `--prueba-interfaz`…) |
| `MainWindow.*` (`Menus`, `View`, `Files`) | Ventana principal: acciones y cinta, refresco del modelo, abrir/guardar/importar/exportar |
| `Ribbon`, `NavBar`, `ModelPanels` (navegador y timeline), `StartScreen`, `Icons`, `Theme` | Piezas de la interfaz estilo Fusion 360 |
| `SketchSession` | Edición de un sketch: traduce el ratón a las herramientas de `sketch/`, resuelve y dibuja |
| `FeatureTools*` | Una herramienta por operación (Extruir, Redondeo, Patrón, Mover…) con panel y vista previa |
| `GeneratorTool` | Formulario de un generador con vista previa en vivo |
| `BackgroundRun` | Ejecuta un cálculo en un hilo y avisa al terminar (vistas previas) |
| `ExpressionSpinBox`, `ValueInput`, `Units` | Cuadros numéricos con expresiones y unidades; valores junto al cursor |
| `ExportDialog`, `ParametersDialog`, `BodiesDialog`, `SettingsDialog` | Diálogos |
| `Recovery`, `CrashHandler` | Copia de recuperación cada minuto (una por ventana, con su archivo de bloqueo), bloqueo de un archivo abierto (`DocumentLock`); informe y volcado si el programa se cierra por un fallo (Windows) |
| `InterfaceCheck`, `SelfCheck` | Prueba automática de la interfaz (`--prueba-interfaz`) y autoprueba del stack (`--self-check`) |

**Varias ventanas (pestañas, pieza 1).** `MainWindow` no guarda estado global: documento, historial, visor, recuperación y bloqueo son de cada instancia, así que puede haber varias a la vez en el proceso y una puede construirse como hija de otro widget (`MainWindow(parent, Qt::Widget)`). Lo que sí es de todo el proceso, a propósito: `Units` (la unidad elegida y su escala en `sketch`/`geometry::display`), los `QSettings` de preferencias, `TaskPool` y el portapapeles. La distribución de paneles (`ui/layout`) es común: se guarda al cambiarla el usuario, no al cerrar; la geometría (`ui/geometry`) solo la maneja una ventana de nivel superior. Para el anfitrión: `titleChanged(nombre, sinGuardar)`, `maybeClose()` (pregunta si guardar y borra la copia de recuperación; después se destruye la ventana, sin `close()`), y las señales `newWindowRequested`, `openInNewWindowRequested(ruta)` y `quitRequested`: con alguien conectado, él decide; sin nadie, la ventana abre otra de nivel superior o cierra todas. Cada `Viewport` crea su propio controlador gráfico de OpenCASCADE (no se comparte; ver informe PE1).

**El anfitrión de pestañas (pieza 2).** La ventana de nivel superior es `TabHost` (`app/src/TabHost.*`): un `QTabWidget` en modo documento (✕ en cada pestaña, reordenable, «+» en la esquina) cuyas pestañas son `MainWindow(host, Qt::Widget)`. El anfitrión solo sabe de pestañas: escucha `titleChanged` (texto de pestaña con «●», título de la ventana), `newWindowRequested` (pestaña nueva), `openInNewWindowRequested` (abre en pestaña nueva), `closeRequested` (Ctrl+W) y `quitRequested`; y guarda y restaura `ui/geometry`. Abrir un archivo ya abierto en otra pestaña salta a ella: `MainWindow::openFile` consulta primero al anfitrión por `setOpenElsewhereFinder`. Cerrar usa `maybeClose()` y destruye con `deleteLater` (nunca `close()`; la acción puede venir de la propia pestaña). Salir va en dos tiempos (`confirmClose()` a todas, y solo si todas aceptan `markClosed()` y se cierra), para que cancelar en una no descarte lo ya contestado en otra. Siempre hay al menos una pestaña. Los atajos de las pestañas ocultas no se disparan porque sus menús y barras no están visibles (un atajo de ventana solo vale si su widget se ve); lo comprueba el paso «Pestañas 2.4».

---

## 3. Modelo del documento

```mermaid
classDiagram
    direction LR
    class Document {
        features: lista ordenada
        marker: índice
        parameters: Parameter[]
        states: ModelState por operación
        statuses: FeatureStatus por operación
        insert() edit() remove() move()
        setMarker() setParameters()
        changed: Signal
        computingChanged: Signal
    }
    class Feature {
        <<abstracta>>
        id: FeatureId
        name
        suppressed
        expressions: campo → expresión
        origin: GeneratorOrigin
        compute(ModelState&)
        dependencies()
        clone()
    }
    class ModelState {
        bodies: Body[]
        sketches: id → sketch colocado
        planes: id → plano
        axes: id → eje
    }
    class Body {
        key: «f12»
        name: «Cuerpo1»
        shape: geometry::Shape
    }
    class Shape {
        forma OCCT (inmutable, compartida)
        faceNames[] edgeNames[]
        findFace(ref) findEdge(ref)
    }
    class Parameter {
        name
        expression
    }
    Document "1" o-- "*" Feature
    Document "1" *-- "*" ModelState : uno tras cada operación
    Document "1" *-- "*" Parameter
    ModelState "1" *-- "*" Body
    Body --> Shape
    Feature <|-- SketchFeature
    Feature <|-- ExtrudeFeature
    Feature <|-- RevolveFeature
    Feature <|-- EdgeFeature
    EdgeFeature <|-- FilletFeature
    EdgeFeature <|-- ChamferFeature
    Feature <|-- OtrasOperaciones
    note for OtrasOperaciones "Shell, Hole, Mirror, Pattern,\nConstructionPlane, ConstructionAxis,\nGear, Thread, Sweep, Loft, Move,\nCombine, Joint, Box, Cylinder, Import"
```

- **Historial:** `Document` guarda las operaciones en orden y un **marcador**; lo que queda después del marcador no se
  calcula (como arrastrar el marcador del timeline de Fusion 360).
- **Estados en caché:** tras cada operación se guarda el `ModelState` resultante. Al editar la operación *k* se parte del
  estado de *k − 1* y solo se recalcula de *k* en adelante. Los cuerpos que no cambian comparten la misma forma (las
  formas son inmutables y se comparten con `shared_ptr`), así que guardar un estado por operación es barato.
- **Errores sin perder nada:** si una operación falla queda en error con el motivo (`FeatureStatus`), las siguientes se
  calculan sobre el último estado bueno, y el archivo se guarda igual.
- **Parámetros y expresiones:** cada campo numérico de una operación puede ser una expresión (`alto*2`, `10 mm`); se
  evalúan con `Expression.hpp` justo antes de calcular, sobre una copia.
- **Señales sin Qt:** `Signal<>` (`Signal.hpp`) es una plantilla mínima propia; la interfaz se suscribe a `changed` y
  `computingChanged`.

### Generadores

Un generador (Lightbox, Caja con tapa, Letrero, Par de engranajes, Engranaje interno, Cremallera) **no es un tipo de
operación**: hace unas preguntas y produce una **receta** (`Recipe`): parámetros con nombre más operaciones normales
ligadas a ellos. Después todo se edita como cualquier otra operación. Las operaciones recuerdan de qué generador
salieron (`GeneratorOrigin`), por eso se puede «Reabrir» el formulario. Medidas de cada uno en
[`generadores.md`](generadores.md).

```mermaid
flowchart LR
    form["GeneratorTool<br/>(formulario)"] -- respuestas --> gen["Generator::make()<br/>(document/Generators.cpp)"]
    gen --> recipe["Recipe<br/>parámetros + operaciones"]
    recipe -- vista previa --> scratch["Documento de trabajo<br/>(en un hilo)"]
    recipe -- Aceptar --> cmd["AddRecipe / ReplaceRecipe"] --> doc["Document"]
```

---

## 4. Comandos y deshacer

Cada cambio del usuario es un `Command` con `execute` y `undo` que se apila en el `CommandStack`. Los comandos usan el
patrón **memento**: guardan una copia de la operación (sus parámetros, nunca geometría) antes y después; deshacer es
volver a poner la copia y recalcular. `CommandStack` recuerda el punto guardado, así que deshacer hasta ahí quita el
«*» del título.

| Comando | Qué hace |
|---|---|
| `AddFeature`, `EditFeature`, `DeleteFeature`, `SuppressFeature`, `MoveFeature`, `SetMarker` | Historial |
| `SetParameters` | Tabla de parámetros (y renombrar en todas las expresiones) |
| `SetBodyInfo`, `RenameDocument` | Nombres de cuerpos, componentes y del diseño |
| `AddRecipe`, `ReplaceRecipe` | Aplicar o reabrir un generador como un solo paso |

---

## 5. Flujo de una operación: extruir

```mermaid
sequenceDiagram
    actor U as Usuario
    participant T as app · ExtrudeTool
    participant B as BackgroundRun (hilo)
    participant V as render · Viewport
    participant CS as CommandStack
    participant D as Document
    participant J as Hilo de cálculo
    U->>T: clic en un perfil y E
    loop cada cambio de valor (espera 250 ms)
        T->>B: calcular vista previa sobre copias
        B-->>T: resultado
        T->>V: dibujar vista previa
    end
    U->>T: Aceptar
    T->>CS: push(AddFeature)
    CS->>D: insertar tras el marcador
    D->>J: recalcular desde esa operación (copias)
    D-->>V: changed: se sigue viendo lo anterior
    J-->>D: estados nuevos
    D-->>V: changed: dibujar el resultado
    U->>CS: Ctrl+Z
    CS->>D: quitar la operación y recalcular
```

Cada herramienta de modelado (`app/src/FeatureTools*.cpp`) es una pequeña máquina de estados; Cancelar no deja rastro
en el historial:

```mermaid
stateDiagram-v2
    direction LR
    state "Eligiendo entrada<br/>(perfil, cara, arista)" as Eligiendo
    state "Ajustando valores<br/>(vista previa en un hilo)" as Ajustando
    [*] --> Eligiendo: botón o atajo (E, F, H…)
    Eligiendo --> Ajustando: ya hay entradas
    Ajustando --> Ajustando: cambia un valor<br/>(cancela el cálculo anterior)
    Ajustando --> [*]: Aceptar → comando al CommandStack
    Ajustando --> [*]: Cancelar / Esc
    Eligiendo --> [*]: Esc
```

Las herramientas de **dibujo del sketch** son la excepción: su lógica (estados, vista previa, restricciones
automáticas) vive en `sketch/Tools.hpp` sin Qt, para probarla sin ventana; `app/SketchSession` solo les pasa el cursor
y dibuja lo que devuelven. Al terminar el sketch, todo lo editado entra como **un solo** `EditFeature`.

---

## 6. Nombrado topológico (caras y aristas estables)

Una operación que necesita una cara (un sketch sobre ella, «hasta una cara», un redondeo en una arista) **no guarda
«cara 7»**: guarda un nombre que describe su origen (`ElementRef`). Cada operación nombra lo que crea y las booleanas
pasan los nombres al resultado con el historial de OCCT (`Modified()` / `Generated()`).

```mermaid
flowchart LR
    sk["Sketch1<br/>línea e3"] --> ex["Extrusión f5"]
    ex --> n1["f5:lado:e3"]
    ex --> n2["f5:inicio:…"]
    ex --> n3["f5:fin:…"]
    n1 & n2 & n3 --> bool["Cortar con f8<br/>(booleana)"]
    bool -- "Modified(): la cara<br/>conserva su nombre" --> r1["f5:lado:e3"]
    bool -- "cara partida en dos:<br/>mismo nombre, se desempata<br/>por posición" --> r2["f5:fin:… (ocurrencias 0 y 1)"]
    bool -- "caras nuevas del corte" --> r3["f8:lado:…"]
```

- Formato: `f<id de la operación>:<papel>[:<origen>]`, por ejemplo `f5:lado:e3`, `f5:fin:<perfil>`, `f9:redondeo:<arista>`,
  `f12:patron2:<nombre original>`. Las aristas se nombran por las dos caras que separan.
- Si un nombre aparece en varias caras (una cara partida por un corte), se ordenan por su centro y la referencia guarda
  cuál es (`occurrence`).
- Implementación: `geometry/src/Naming.hpp` (`Namer`) y `Shape::findFace` / `findEdge`.

---

## 7. Hilos: cómo se evita que la ventana se congele

Todo lo de Qt y de la vista 3D ocurre en el **hilo de la interfaz**. Los cálculos pesados se hacen en **hilos de
trabajo sobre copias** (las formas son inmutables, así que copiarlas es copiar un puntero) y el resultado vuelve al
hilo de la interfaz con una llamada en cola (`QMetaObject::invokeMethod`). Los hilos de trabajo viven en **un solo
grupo** (`geometry::TaskPool`, sin Qt): se crean cuando hacen falta, se reutilizan y se recogen al cerrar. Un cambio
nuevo **cancela** el cálculo en curso: una tarea que aún esperaba en la cola se descarta sin ejecutarse, y una que ya
corre ve la petición con `geometry::cancelRequested()`, que miran las booleanas, el mallado y las construcciones largas
(loft, redondeo, vaciado, barrido, rosca y engranaje helicoidal).

```mermaid
flowchart LR
    subgraph UI["Hilo de la interfaz (Qt)"]
        ev["Ratón, teclado,<br/>pintar la vista"]
        inst["Instalar el resultado<br/>y refrescar"]
        spin["Banner ámbar y spinner<br/>mientras haya trabajo"]
    end
    subgraph POOL["geometry::TaskPool (hilos de trabajo)"]
        q["Cola de tareas<br/>(cancelar = descartar)"]
        w["Hilos: se crean al hacer falta,<br/>hasta los núcleos del equipo"]
        q --> w
    end
    ev -- "recálculo del historial<br/>(Document::Job)" --> q
    ev -- "vistas previas, exportar, importar,<br/>medir (BackgroundRun)" --> q
    ev -- "mallas de los cuerpos<br/>(MeshTask del visor)" --> q
    w -- "aviso en cola<br/>(si no se canceló)" --> inst
    inst --> spin
```

| Quién encarga | Qué se calcula aparte |
|---|---|
| `Document::startBackground` (`document/src/Document.cpp`) | El historial desde la primera operación que cambió |
| `BackgroundRun` (`app/src/BackgroundRun.cpp`) | Vista previa de cada herramienta y generador, exportar, importar STEP, medir, miniaturas de recientes |
| `Viewport::Impl::startMeshTask` (`render/src/ViewportBodies.cpp`) | La malla de cada cuerpo nuevo y del sólido de la vista previa |
| `Recovery::writeAsync` (`app/src/Recovery.cpp`) | La copia de recuperación (su propio hilo, para poder esperarla al descartarla) |

Mientras haya algo cargando, la barra de estado pasa a **ámbar** y gira un **spinner** (en la barra y sobre la vista):
no mide porcentaje, solo dice que hay trabajo en marcha (`MainWindow::anythingBusy`).

Lo que **todavía** se hace en el hilo de la interfaz y puede tardar está en
[`auditorias/auditoria-3-fluidez.md`](auditorias/auditoria-3-fluidez.md) y en la Fase 13 de la
[hoja de ruta](hoja-de-ruta.md).

---

## 8. El archivo `.nuf`

Un `.nuf` es una base de datos **SQLite** de un solo archivo; los parámetros de cada operación van en JSON. La
geometría no se guarda (se recalcula al abrir), salvo los sólidos importados, que no tienen historial.

```mermaid
erDiagram
    meta {
        TEXT key PK "nombre, marcador, nextId, vista, versión"
        TEXT value
    }
    features {
        INTEGER id PK "FeatureId estable"
        INTEGER position "orden en el historial"
        TEXT type "«extrude», «fillet»… (texto, no número)"
        TEXT name
        INTEGER suppressed
        TEXT params "JSON con los parámetros y expresiones"
    }
    parameters {
        TEXT name PK
        TEXT expression
    }
    blobs {
        TEXT key PK
        TEXT kind "import | cache | thumbnail"
        BLOB data "BREP binario o PNG"
    }
    features ||--o| blobs : "una importación guarda su sólido"
```

- `PRAGMA application_id` identifica el archivo como `.nuf` y `PRAGMA user_version` es la versión del esquema (para
  migraciones). `tests/data/v1.nuf` es un archivo de referencia: si un cambio rompe el formato, una prueba falla.
- **Guardado (ACID):** se escribe en un temporal propio (`<archivo>.<proceso>-<n>.guardando`) dentro de una transacción, se
  comprueba que está entero (`PRAGMA quick_check` y las filas escritas) y solo entonces reemplaza al original, de una vez y
  esperando al disco (con reintentos si OneDrive o un antivirus lo bloquean un instante). El original nunca se borra antes.
  Abrir es de solo lectura.
- **Huella:** `meta.huella` resume las operaciones, los parámetros y la vista. Si al abrir no coincide, el diseño se abre y se
  avisa. La `user_version` es 2 solo si el diseño usa algo que una aplicación anterior se saltaría (tubos, chaflán de arriba).
- **Órdenes todo o nada:** `Batch` y `AddRecipe` deshacen lo hecho si fallan a medias; una orden que falla al deshacerse sigue
  en la pila. Una excepción en una acción de la interfaz se avisa y no cierra el programa (`SafeApplication`).
- **Dos ventanas con el mismo archivo:** al guardar, si el contenido del disco no es el que se abrió, se pregunta.
- Código: `io/src/NufFile.cpp` (esquema y SQLite) y `io/src/DocumentFile.cpp` (JSON de cada tipo de operación).
- `NufioCAD --dump archivo.nuf` imprime el contenido como JSON legible.

---

## 9. Dónde buscar

| Si quieres… | Mira en |
|---|---|
| Añadir una operación nueva | `document/Features.hpp` (clase), `geometry/Modeling.hpp` (la geometría con nombres), `io/DocumentFile.cpp` (guardarla), `app/FeatureTools*.cpp` (herramienta), `tests/` |
| Añadir un generador | `document/src/Generators.cpp` (clase `Generator` y su receta) y [`generadores.md`](generadores.md) |
| Cambiar cómo se dibuja algo | `render/src/Viewport*.cpp` (cuerpos, gizmo y flechas, sketch, escena; el estado en `ViewportImpl.hpp`) |
| Una herramienta de dibujo del sketch | `sketch/include/nuf/sketch/Tools.hpp` y `sketch/src/*Tools.cpp` |
| El solver de restricciones | `sketch/src/PlaneGcsSolver.cpp` y `third_party/planegcs/` |
| El formato del archivo | `io/src/DocumentFile.cpp` y `io/src/NufFile.cpp` |
| La cinta, los menús y los atajos | `app/src/MainWindowMenus.cpp` |
| Por qué se eligió algo | [`decisiones.md`](decisiones.md) |
