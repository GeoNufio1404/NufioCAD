#pragma once

#include <nuf/commands/CommandStack.hpp>
#include <nuf/document/Document.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/geometry/Exchange.hpp>
#include <nuf/io/DocumentFile.hpp>
#include <nuf/sketch/Plane.hpp>

#include "BackgroundRun.hpp"
#include "ExportDialog.hpp"
#include "SketchSession.hpp"

#include <QByteArray>
#include <QMainWindow>
#include <QPointer>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class QAction;
class QDragEnterEvent;
class QDropEvent;
class QEvent;
class QActionGroup;
class QColor;
class QVariantAnimation;
class QComboBox;
class QFrame;
class QDockWidget;
class QToolButton;
class QTimer;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QPushButton;
class QMenu;

namespace nuf::render {
class Viewport;
}

namespace nuf::document {
class Generator;
}

namespace nuf::app {

class BusySpinner;
class FeatureTool;
class StatusBanner;
class InterfaceCheck;
class DocumentLock;
class Recovery;
class Ribbon;
class StartScreen;
class RadialMenu;
class ValueInput;
class NavigatorWidget;
class TimelineWidget;

// Ventana principal: reproduce la distribución del mockup (navegador a la
// izquierda, propiedades a la derecha, timeline abajo). Cada panel se
// implementa en su fase.
class MainWindow final : public QMainWindow {
    Q_OBJECT
    friend class InterfaceCheck;  // la prueba automática de la interfaz (--prueba-interfaz)
    friend struct InterfaceCheckSteps;  // sus pasos extra, en archivos propios (InterfaceCheckExtras.hpp)

public:
    // `flags`: con `Qt::Widget` y un `parent`, la ventana vive DENTRO de otro widget (una pestaña del anfitrión) en vez de ser una
    // ventana de nivel superior. Varias MainWindow pueden existir a la vez en el mismo proceso: cada una tiene su documento, su
    // historial, su visor, su copia de recuperación y su bloqueo de archivo.
    explicit MainWindow(QWidget* parent = nullptr, Qt::WindowFlags flags = Qt::WindowFlags());
    ~MainWindow() override;

    // Para el anfitrión de pestañas (y para closeEvent): pregunta si guardar lo que haya sin guardar. Devuelve true si se puede
    // cerrar (se guardó, se descartó o no había nada) y entonces borra la copia de recuperación. Quien la llame y reciba true debe
    // destruir la ventana (delete / deleteLater), no llamar a close(): close() volvería a preguntar.
    bool maybeClose();
    // Lo mismo en dos tiempos, para salir de todo a la vez: confirmClose() pregunta (y guarda si el usuario lo pide) pero NO descarta
    // nada; markClosed() es lo que sigue de maybeClose() cuando todas las pestañas dijeron que sí (borra la copia de recuperación).
    // Así, si el usuario cancela en la segunda pestaña, la primera (que ya contestó «No guardar») no queda sin copia de recuperación.
    bool confirmClose();
    void markClosed();
    // ¿Preguntaría confirmClose()? (cambios sin guardar o algo a medio editar): el anfitrión pone delante las que sí.
    bool needsSaveQuestion() const { return hasUnsavedWork() || isEditing(); }
    // Guarda la distribución de paneles si el usuario la cambió y aún no se guardó (lo que hace closeEvent al cerrar una ventana).
    void flushLayout();
    // La ruta del archivo del diseño (vacía si no tiene) y si este diseño es el de ese archivo (lo tiene bloqueado).
    QString filePath() const;
    bool hasFile(const std::filesystem::path& path) const;
    // El anfitrión de pestañas lo pone: si el archivo ya está abierto en otra pestaña, la pone delante y devuelve true (abrir un
    // archivo desde Abrir, Recientes, la pantalla de inicio o arrastrándolo salta a ella en vez de avisar de «ya abierto»).
    void setOpenElsewhereFinder(std::function<bool(const std::filesystem::path&)> finder) { openElsewhere_ = std::move(finder); }
    // El nombre que se muestra (el del archivo o el del diseño, con «(solo lectura)») y si hay cambios sin guardar.
    QString displayName() const;
    bool isModified() const { return hasUnsavedWork(); }

    // Abre el archivo dado en la línea de comandos (y en una pestaña nueva del anfitrión). false si no se pudo (o se canceló).
    bool openFromCommandLine(const QString& file);
    // Si quedó una copia de una sesión que se cerró mal, ofrece restaurarla.
    void offerRecovery();
    // Pliega solo el navegador y la línea de tiempo, y compacta la cinta, según el tamaño de la ventana (Fase 20, R4).
    // Es pública para poder llamarla antes del primer show(): así la ventana no crece por lo que se va a plegar.
    void adaptToSize();

signals:
    // Cambió el nombre o el «sin guardar»: el anfitrión lo muestra en la pestaña (además del título de la ventana de nivel superior).
    void titleChanged(const QString& name, bool modified);
    // Archivo › Nueva ventana, abrir un archivo estando ocupada esta ventana y Salir: si alguien escucha la señal (el anfitrión de
    // pestañas), él decide qué hacer (una pestaña nueva, cerrar todo); si no, la ventana abre otra de nivel superior o cierra todas.
    void newWindowRequested();
    void openInNewWindowRequested(const QString& path);
    void quitRequested();
    // Archivo › Cerrar pestaña (Ctrl+W): el anfitrión la cierra (preguntando si guardar). Sin anfitrión, se cierra la ventana.
    void closeRequested();

protected:
    void closeEvent(QCloseEvent* event) override;
    // Dentro de una pestaña: al ocultarla (pasar a otra) sus paneles flotantes se ocultan con ella, y vuelven al mostrarla. Qt no
    // lo hace solo: un panel flotante es una ventana aparte y se quedaba encima de la otra pestaña.
    void hideEvent(QHideEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void createMenus();
    void createDocks();
    // Fase 20, R4: en ventanas angostas o bajas el navegador y la línea de tiempo se pliegan solos y la cinta se compacta;
    // al agrandar la ventana vuelven (solo los que se plegaron solos, no los que el usuario cerró).
    void updateUndoActions();
    void updateTitle();
    QString lastTitleName_;
    bool lastTitleModified_ = false;
    bool titlePublished_ = false;

    // Varias ventanas (pestañas, pieza 1): la distribución de paneles es común a todas y se guarda al cambiarla el usuario (no al
    // cerrar: la última ventana en cerrarse no debe borrar lo que dejó otra); la geometría solo la guarda una ventana de nivel superior.
    void watchLayout();
    void scheduleLayoutSave();
    void saveLayout();
    QTimer* layoutTimer_ = nullptr;
    // maybeClose() dijo que se puede cerrar: la ventana (que puede seguir viva y oculta, p. ej. la de main) ya no escribe copia de
    // recuperación (si no, el trabajo descartado con «No guardar» reaparecería). Se levanta si el documento vuelve a cambiar.
    bool closed_ = false;
    void watchTabBars();
    bool layoutWatching_ = false;  // ya se pueden contar los cambios (pasó la construcción)
    bool layoutDirty_ = false;     // el usuario cambió la distribución y aún no se guardó
    bool adaptingLayout_ = false;  // adaptToSize pliega y despliega paneles solo: no cuenta como un cambio del usuario

    // Nueva ventana y abrir archivos (provisional, hasta que el anfitrión de pestañas cambie esto por «nueva pestaña»).
    MainWindow* createSiblingWindow();
    void newWindow();
    void closeTab();
    void quit();
    std::function<bool(const std::filesystem::path&)> openElsewhere_;
    bool isBlank() const;  // diseño nuevo, sin nada, sin guardar y sin edición en curso
    // Abrir un archivo desde Abrir, Recientes o arrastrar: si esta ventana está en blanco (o ya tiene ese archivo) lo abre aquí
    // (pregunta antes si hay cambios); si tiene otro diseño, lo abre en otra ventana, sin tocar el que hay.
    void openFile(const std::filesystem::path& path);
    void openInOtherWindow(const std::filesystem::path& path);

    // Archivo (MainWindowFiles.cpp).
    bool hasUnsavedWork() const;
    void setViewDirty(bool dirty);
    bool isEditing() const;
    io::ViewState currentView() const;
    void applyView(const io::ViewState& view);
    void abandonEditing();
    bool maybeSave();
    void newDocument();
    void openDocument();
    // `recovered`: es una copia de recuperación; `original` es de dónde venía.
    bool openPath(const std::filesystem::path& path, bool recovered = false, const std::filesystem::path& original = {});
    void saveRecovery();
    bool saveDocument();
    bool saveDocumentAs();
    bool writeTo(const std::filesystem::path& path);
    // La huella del archivo del diseño la última vez que se abrió o guardó: si al guardar es otra, alguien (otra ventana, otro
    // equipo por OneDrive) lo cambió mientras tanto y guardar sin preguntar borraría sus cambios.
    struct FileStamp {
        qint64 size = 0;
        std::filesystem::file_time_type time;
        QByteArray hash;
    };
    static std::optional<FileStamp> stampOf(const std::filesystem::path& path);
    bool changedOnDisk() const;
    std::optional<FileStamp> stamp_;

    void createSketch();
    void startSketch(const sketch::Plane& plane, const QString& description,
                     const document::SketchAttachment& attachment);
    // Reabre un sketch del historial (doble clic en la vista 3D o el timeline).
    void editSketch(document::FeatureId id);
    void openSession(const sketch::Plane& plane, const QString& description, std::optional<sketch::Sketch> initial);
    void finishSketch();
    void cancel();
    void clearNavigation();
    void updateSketchActions();
    void updateExportAction();
    void exportBodies();
    void printBodies();
    // Un archivo por trabajo (ruta y cuerpos). Mallar y escribir va en un hilo aparte: la ventana sigue viva.
    struct ExportJob {
        QString path;
        std::vector<geometry::Shape> shapes;
        std::vector<std::string> names;  // el nombre de cada cuerpo (el 3MF los guarda)
        // El color de filamento elegido para cada cuerpo (3MF); vacío o sin valor = el de la paleta de fábrica.
        std::vector<std::optional<std::uint32_t>> colors;
    };
    void startExport(std::vector<ExportJob> jobs, ExportDialog::Format format, geometry::MeshQuality quality);
    void connectReviewHighlight(ExportDialog& dialog, const std::vector<document::Body>& bodies);
    void toggleMeasure(bool on);
    void startGenerator(const document::Generator& generator);
    // Vuelve a abrir el formulario de lo que sacó un generador (la operación «id» es una de ellas).
    void reopenGenerator(document::FeatureId id);
    void updateMeasure();
    void toggleSection(bool on);
    void updateSection();
    void loadSectionCut();
    // La sección en el archivo (MD6): se guarda con la vista (currentView) y se recupera al abrir (applyView y, con el modelo ya calculado,
    // resumeSection).
    void sectionToView(io::ViewState& view) const;
    void sectionFromView(const io::ViewState& view);
    void resumeSection();
    void importStep();
    void openRecent(const QString& path);
    std::string thumbnailPng();
    void rebuildRecentMenu();
    void updateStartScreen();
    void showRecents();
    bool importStepFile(const std::filesystem::path& path);
    void reimportStep();

    // Operaciones sólidas.
    void startTool(std::unique_ptr<FeatureTool> tool);
    // Piezas de un conjunto (Fase 21): duplicar, fijar, agrupar; MainWindowAssembly.cpp.
    void connectAssembly();
    std::vector<std::string> selectedBodyKeys() const;
    void duplicateBodies(const std::vector<std::string>& keys);
    // A7: Ctrl+C / Ctrl+V de cuerpos por el portapapeles del sistema (entre diseños y ventanas).
    void copyBodies();
    void pasteBodies();
    QString bodyClipboardOrigin() const;
    void setBodiesFixed(const std::vector<std::string>& keys, bool fix);
    void groupBodies(const std::vector<std::string>& keys);
    QAction* duplicateAction_ = nullptr;
    // Arrastrar piezas (A5, A7): lo que se agarró y cómo se mueve.
    struct BodyDragState {
        std::vector<std::string> group;           // los cuerpos que se mueven (el agarrado, primero)
        sketch::Vec3 grab;                        // el punto agarrado
        sketch::Vec3 translation;                 // lo arrastrado (sin unión)
        bool joint = false;                       // lo coloca una unión: solo se mueve como ella permite
        document::FeatureId jointId = 0;
        document::JointAxis axis;
        std::unique_ptr<document::Feature> original;  // la unión antes de arrastrar
        std::unique_ptr<document::Feature> edited;    // la unión con el valor de ahora
        double startValue = 0.0;                  // el ángulo o el deslizamiento de antes
        double dropZ = 0.0;                       // «Dejar caer»: lo que baja o sube para que la base quede en z = 0
    };
    bool dropToPlane_ = true;  // «Dejar caer al plano XY» (en Vista; se recuerda en QSettings)
    std::unique_ptr<BodyDragState> bodyDrag_;
    void connectBodyDrag();
    bool canDragBody(const std::string& key);
    void explainRefusedDrag(const std::string& key);
    std::string fixedMemberOf(const std::string& key) const;
    void beginBodyDrag(const std::string& key, const sketch::Vec3& grab);
    void moveBodyDrag(const sketch::Vec3& delta, bool snap);
    void endBodyDrag(bool moved);
    QAction* interferenceAction_ = nullptr;
    QAction* linkAction_ = nullptr;
    std::vector<std::string> bodyClipboard_;  // Ctrl+C / Ctrl+V de cuerpos
    // El modelo se recalcula en segundo plano: lo que necesita el resultado nuevo espera (avisa y devuelve true).
    bool modelBusy();
    // ¿Hay algo cargando? El modelo, la vista previa de una herramienta, una exportación, una importación, una
    // medición o la malla que prepara el visor.
    bool anythingBusy() const;
    // «Calculando…» con su spinner sobre la vista y la barra de estado en ámbar con otro spinner, mientras haya algo
    // cargando: así se ve a la vista que el programa sigue trabajando aunque no cambie nada en pantalla.
    void updateBusyBadge();
    void paintBanner(const QColor& background);
    void setBannerBusy(bool busy);
    // Ejecuta «what» ya, o en cuanto termine el cálculo en segundo plano.
    void whenComputed(std::function<void()> what);
    void finishTool(bool accepted);
    // Editar una operación (doble clic en el timeline).
    void activateFeature(document::FeatureId id);
    void showFeatureMenu(document::FeatureId id, const QPoint& globalPos);
    // Varias operaciones del timeline a la vez (elegidas seguidas): menú, borrar y mover como un solo paso del historial.
    void showSelectionMenu(const std::vector<document::FeatureId>& ids, const QPoint& globalPos);
    void deleteFeatures(const std::vector<document::FeatureId>& ids);
    void moveFeatures(const std::vector<document::FeatureId>& ids, std::size_t gap);

    // Muestra el modelo: cuerpos, sketches visibles, navegador y timeline.
    void refreshModel();
    // Hasta dónde se muestra el historial (al editar, lo anterior a esa operación).
    std::size_t shownUpTo() const;
    bool sketchVisible(document::FeatureId id, std::size_t upTo) const;

    document::Document document_;
    commands::CommandStack commands_{document_};
    std::vector<std::function<void()>> afterCompute_;  // pendientes de que termine el cálculo en segundo plano
    // Trabajos largos de archivo y medición, en hilos de trabajo (la interfaz no espera).
    BackgroundRun exportRun_;   // exportar o preparar el STL para el slicer
    BackgroundRun importRun_;   // leer y reparar un STEP
    BackgroundRun measureRun_;  // medir (la distancia entre superficies complejas tarda)
    std::uint64_t documentGeneration_ = 0;  // sube al crear o abrir otro diseño: lo que se calculó para el anterior se descarta

    render::Viewport* viewport_ = nullptr;
    bool navigatorAutoHidden_ = false;
    bool timelineAutoHidden_ = false;
    std::vector<QPointer<QDockWidget>> floatingHiddenWithTab_;  // los paneles flotantes que se ocultaron al ocultar la pestaña
    QDockWidget* navigatorDock_ = nullptr;
    QDockWidget* propertiesDock_ = nullptr;
    QDockWidget* timelineDock_ = nullptr;
    QByteArray defaultLayout_; // distribución original, para "Restablecer paneles"
    QAction* saveAction_ = nullptr;
    QLabel* docTitle_ = nullptr;
    QToolButton* timelinePlay_ = nullptr;
    QTimer* timelinePlayer_ = nullptr;
    // Dónde estaba el marcador al empezar a reproducir: al parar, todo el recorrido es un solo paso de Deshacer.
    std::optional<std::size_t> playStartMarker_;
    QAction* undoAction_ = nullptr;
    QAction* redoAction_ = nullptr;
    QAction* filletAction_ = nullptr;
    QAction* chamferAction_ = nullptr;
    QAction* shellAction_ = nullptr;
    QAction* holeAction_ = nullptr;
    QAction* mirrorAction_ = nullptr;
    QAction* splitAction_ = nullptr;
    QAction* patternAction_ = nullptr;
    QAction* planeAction_ = nullptr;
    QAction* axisAction_ = nullptr;
    QAction* parametersAction_ = nullptr;
    QAction* gearAction_ = nullptr;
    QAction* threadAction_ = nullptr;
    QAction* sweepAction_ = nullptr;
    QAction* loftAction_ = nullptr;
    QAction* moveAction_ = nullptr;
    QAction* combineAction_ = nullptr;
    QAction* organizeAction_ = nullptr;
    QAction* jointAction_ = nullptr;
    QAction* alignAction_ = nullptr;
    QAction* measureAction_ = nullptr;
    QAction* boxAction_ = nullptr;
    QAction* cylinderAction_ = nullptr;
    std::vector<QAction*> generatorActions_;
    std::vector<QString> generatorGroups_;  // la familia de cada uno (Cajas, Letreros, Engranajes), en el mismo orden
    int toolsTab_ = -1;
    QAction* sectionAction_ = nullptr;
    QFrame* sectionPanel_ = nullptr;
    QComboBox* sectionPlane_ = nullptr;
    QDoubleSpinBox* sectionOffset_ = nullptr;
    QCheckBox* sectionFlip_ = nullptr;
    QLabel* sectionTitle_ = nullptr;
    QComboBox* sectionList_ = nullptr;
    QPushButton* sectionAdd_ = nullptr;
    QPushButton* sectionRemove_ = nullptr;
    std::vector<io::SectionCut> sectionCuts_;  // los cortes (hasta 3), también con la sección apagada: se guardan en el archivo
    int sectionCurrent_ = 0;                   // el que muestra el panel
    bool sectionLoading_ = false;              // el panel se está rellenando: sus controles no disparan cambios
    bool sectionPending_ = false;              // el archivo abierto traía la sección activa: se pone al terminar de calcular
    // Sección por un plano de construcción o por una cara plana (O5): el plano elegido y la lista de planos de construcción.
    std::vector<double> savedCamera_;  // la cámara con que se guardó el diseño abierto (vacía: encuadrar)
    QString lastMeasureText_;  // el resultado de Medir en texto plano, para Ctrl+C (O5)
    std::vector<document::FeatureId> sectionPlaneIds_;
    QLabel* busyBadge_ = nullptr;     // «Calculando…», sobre la vista
    // Menú radial con clic derecho sobre la vista (U6) y atajos de una tecla para todo.
    void openRadialMenu(const QPoint& at);
    void assignShortcuts();
    QPoint radialPress_;
    bool radialPending_ = false;
    ValueInput* toolValueInput_ = nullptr;  // valor del campo principal de la herramienta, junto al cursor (U7)
    void startToolTyping(const QString& text);
    void applyToolValue();
    // Paleta flotante del sketch (U4): casillas para lo que se ve sobre el lienzo; refleja las acciones del menú Ver.
    void createSketchPalette();
    void updateSketchPalette();
    QAction* sketchMeasuresAction_ = nullptr;
    QAction* sketchPointsAction_ = nullptr;
    QAction* allMeasuresAction_ = nullptr;
    QAction* allConstraintsAction_ = nullptr;
    QFrame* sketchPalette_ = nullptr;
    QFrame* recoveryBar_ = nullptr;   // aviso de la copia de recuperación (U2), sobre la vista, arriba y al centro
    void placeRecoveryBar();
    // Tarjeta «Empieza un diseño» sobre el lienzo vacío (G4): los comandos para arrancar, a un clic. Sale con el diseño sin
    // operaciones y sin herramienta ni sketch abiertos; se cierra con «×» (esa sesión) o con «No mostrar más».
    QFrame* startCard_ = nullptr;
    bool startCardDismissed_ = false;
    void updateStartCard();
    bool placeStartCard();  // la coloca; false si no cabe en la vista
    BusySpinner* badgeSpinner_ = nullptr;   // el spinner del distintivo
    StatusBanner* statusBanner_ = nullptr;  // la barra de estado, con el spinner a la izquierda
    BusySpinner* statusSpinner_ = nullptr;  // el de la barra de estado (lo tiene el banner)
    QVariantAnimation* bannerBlink_ = nullptr;  // el parpadeo del banner al cambiar el mensaje
    bool bannerBusy_ = false;         // el banner está en ámbar (hay algo cargando)
    bool viewBusy_ = false;           // el visor prepara la malla de algún cuerpo
    bool toolComputing_ = false;      // la vista previa de la herramienta abierta se está calculando
    QLabel* measurePanel_ = nullptr;  // resultado de la medición, sobre la vista
    QAction* exportAction_ = nullptr;
    QAction* printAction_ = nullptr;
    QAction* importAction_ = nullptr;
    QAction* reimportAction_ = nullptr;
    QMenu* recentMenu_ = nullptr;
    std::unique_ptr<Recovery> recovery_;
    // PK4: bloqueo del documento abierto, para avisar si otra ventana lo abre (AU5).
    std::unique_ptr<DocumentLock> docLock_;
    bool readOnly_ = false;  // PK4: abierto en solo lectura (otra ventana lo tiene): sin ruta, Guardar pide otro nombre
    StartScreen* startScreen_ = nullptr;
    bool recentsOpen_ = false;  // el panel de recientes (Archivo › Recientes…) está a la vista

    // Sketch en edición (nuevo o una operación del historial).
    std::unique_ptr<SketchSession> sketch_;
    std::optional<document::FeatureId> editingSketch_;  // el que se está reeditando
    document::SketchAttachment newSketchAttachment_;   // dónde va el sketch nuevo
    // Herramienta de operación en curso (Extruir, Revolución).
    std::unique_ptr<FeatureTool> tool_;
    TimelineWidget* timeline_ = nullptr;
    NavigatorWidget* navigator_ = nullptr;
    QWidget* propertiesPlaceholder_ = nullptr;
    // Visibilidad (de la interfaz; el .nuf la guardará en la Fase 4).
    std::set<std::string> hiddenBodies_;
    std::set<document::FeatureId> hiddenPlanes_;
    std::map<document::FeatureId, bool> sketchVisibility_;  // elegida a mano
    bool originVisible_ = false;
    bool groundVisible_ = true;
    bool viewDirty_ = false;          // visibilidad cambiada desde el último guardado
    std::filesystem::path path_;      // vacío = diseño sin guardar
    // Sketches a la vista, para rehacer solo los que cambian.
    struct ShownSketch {
        const sketch::Sketch* sketch = nullptr;
        sketch::Plane plane;
        std::string name;
    };
    std::map<document::FeatureId, ShownSketch> shownSketches_;
    std::map<SketchSession::Tool, QAction*> toolActions_;
    // Familias de herramientas (rectángulo, círculo…) para la barra.
    struct ToolFamily {
        QMenu* menu = nullptr;  // nullptr si la familia tiene una sola herramienta
        std::vector<QAction*> actions;
    };
    std::vector<ToolFamily> toolFamilies_;
    QLabel* sketchStatusLabel_ = nullptr;
    Ribbon* ribbon_ = nullptr;
    QActionGroup* navGroup_ = nullptr;
    int solidTab_ = 0;
    int sketchTab_ = 0;
    bool ribbonSketching_ = false;
    QAction* createSketchAction_ = nullptr;
    QAction* extrudeAction_ = nullptr;
    QAction* revolveAction_ = nullptr;
    QAction* finishSketchAction_ = nullptr;
    QAction* lookAtSketchAction_ = nullptr;
    QAction* deleteAction_ = nullptr;
    QAction* constructionAction_ = nullptr;
    QAction* lockAction_ = nullptr;
    QAction* dimensionAction_ = nullptr;
    QAction* intersectAction_ = nullptr;
    QAction* importDxfAction_ = nullptr;
    QAction* editTextAction_ = nullptr;
    std::vector<QAction*> constraintActions_;
    QLabel* cursorLabel_ = nullptr;
    QComboBox* unitBox_ = nullptr;
    QLabel* modelStatusLabel_ = nullptr;  // primera operación con error o aviso
};

} // namespace nuf::app
