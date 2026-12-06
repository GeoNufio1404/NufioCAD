// Archivo: Nuevo, Abrir, Guardar y Guardar como, y el aviso de cambios sin guardar.

#include "MainWindow.hpp"
#include "ModelPanels.hpp"
#include "Recovery.hpp"
#include "Units.hpp"
#include "StartScreen.hpp"

#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/geometry/Exchange.hpp>
#include <nuf/io/DocumentFile.hpp>
#include <nuf/render/Viewport.hpp>

#include <QApplication>
#include <QBuffer>
#include <QImage>
#include <QLocale>
#include <QMenu>
#include <QCloseEvent>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QCryptographicHash>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QMetaMethod>
#include <QMimeData>
#include <QPushButton>
#include <QSettings>
#include <QInputDialog>
#include <QToolButton>
#include <QCheckBox>
#include <functional>
#include <QStatusBar>
#include <QUrl>

#include <filesystem>

namespace nuf::app {

namespace {

constexpr const char* kExtension = "nuf";

std::filesystem::path toPath(const QString& text)
{
    return std::filesystem::path(text.toStdU16String());
}

QString fromPath(const std::filesystem::path& path)
{
    return QString::fromStdU16String(path.u16string());
}

QString fileFilter()
{
    return QStringLiteral("Diseños NufioCAD (*.nuf)");
}

QString lastDirectory()
{
    return QSettings().value(QStringLiteral("files/lastDirectory"), QDir::homePath()).toString();
}

void rememberDirectory(const QString& file)
{
    QSettings().setValue(QStringLiteral("files/lastDirectory"), QFileInfo(file).absolutePath());
}

bool isDesign(const QString& file)
{
    return file.endsWith(QLatin1String(".nuf"), Qt::CaseInsensitive);
}

// Lo que se puede importar: STEP (sólidos exactos) y mallas STL u OBJ (se convierten a sólido si son herméticas).
bool isStep(const QString& file)
{
    return file.endsWith(QLatin1String(".step"), Qt::CaseInsensitive)
        || file.endsWith(QLatin1String(".stp"), Qt::CaseInsensitive)
        || file.endsWith(QLatin1String(".stl"), Qt::CaseInsensitive)
        || file.endsWith(QLatin1String(".obj"), Qt::CaseInsensitive);
}

bool isMeshFile(const std::filesystem::path& path)
{
    const QString name = QString::fromStdWString(path.wstring());
    return name.endsWith(QLatin1String(".stl"), Qt::CaseInsensitive) || name.endsWith(QLatin1String(".obj"), Qt::CaseInsensitive);
}

} // namespace

bool MainWindow::hasUnsavedWork() const
{
    return viewDirty_ || !commands_.isClean();
}

void MainWindow::setViewDirty(bool dirty)
{
    if (viewDirty_ != dirty) {
        viewDirty_ = dirty;
        updateTitle();
    }
}

bool MainWindow::isEditing() const
{
    return sketch_ != nullptr || tool_ != nullptr;
}

io::ViewState MainWindow::currentView() const
{
    io::ViewState view;
    view.hiddenBodies = hiddenBodies_;
    view.sketchVisibility = sketchVisibility_;
    view.originVisible = originVisible_;
    view.groundVisible = groundVisible_;
    view.displayUnit = Units::label(Units::instance().length()).toStdString();
    if (const auto camera = viewport_->cameraState(); camera.valid) {
        view.camera = {camera.eye[0], camera.eye[1], camera.eye[2], camera.center[0], camera.center[1], camera.center[2],
                       camera.up[0], camera.up[1], camera.up[2], camera.scale, camera.orthographic ? 1.0 : 0.0};
    }
    sectionToView(view);  // MD6: la sección (cortes y si estaba activa)
    return view;
}

void MainWindow::applyView(const io::ViewState& view)
{
    // La unidad con que se guardó el diseño (U3); los anteriores no la traen y se queda la que hay.
    for (const LengthUnit unit : {LengthUnit::Mm, LengthUnit::Cm, LengthUnit::M, LengthUnit::In}) {
        if (!view.displayUnit.empty() && Units::label(unit).toStdString() == view.displayUnit) {
            Units::instance().setLength(unit);
        }
    }
    hiddenBodies_ = view.hiddenBodies;
    sketchVisibility_ = view.sketchVisibility;
    originVisible_ = view.originVisible;
    groundVisible_ = view.groundVisible;
    viewport_->setOriginVisible(originVisible_);
    viewport_->setGroundVisible(groundVisible_);
    savedCamera_ = view.camera;
    sectionFromView(view);  // MD6: los cortes del archivo (se activan al terminar de calcular: resumeSection)
}

// Deja la ventana sin sketch ni herramienta en curso (lo que no se terminó se
// descarta: el documento solo tiene lo ya confirmado).
void MainWindow::abandonEditing()
{
    clearNavigation();
    if (tool_) {
        finishTool(false);
    }
    if (sketch_) {
        sketch_.reset();
        editingSketch_.reset();
        timeline_->setEditing(std::nullopt);
        sketchStatusLabel_->clear();
        statusBar()->clearMessage();
    }
    if (viewport_->isPickingSketchPlane()) {
        viewport_->cancelPickSketchPlane();
        statusBar()->clearMessage();
    }
    refreshModel();
    updateSketchActions();
    updateUndoActions();
}

// true si se puede seguir (se guardó, se descartó o no había nada).
bool MainWindow::maybeSave()
{
    if (!hasUnsavedWork() && !isEditing()) {
        return true;
    }
    const QString name = QString::fromStdString(document_.name());
    QMessageBox box(QMessageBox::Warning, QStringLiteral("NufioCAD"),
                    QStringLiteral("¿Guardar los cambios de «%1»?").arg(name), QMessageBox::NoButton, this);
    if (isEditing()) {
        box.setInformativeText(QStringLiteral("Lo que estás editando sin terminar (sketch o herramienta) no se guardará."));
    } else {
        box.setInformativeText(QStringLiteral("Si no los guardas, se perderán."));
    }
    QPushButton* save = box.addButton(QStringLiteral("Guardar"), QMessageBox::AcceptRole);
    QPushButton* discard = box.addButton(QStringLiteral("No guardar"), QMessageBox::DestructiveRole);
    box.addButton(QStringLiteral("Cancelar"), QMessageBox::RejectRole);
    box.setDefaultButton(save);
    box.exec();
    if (box.clickedButton() == static_cast<QAbstractButton*>(save)) {
        return saveDocument();
    }
    return box.clickedButton() == static_cast<QAbstractButton*>(discard);
}

void MainWindow::newDocument()
{
    if (!maybeSave()) {
        return;
    }
    ++documentGeneration_;
    abandonEditing();
    recovery_->discard();
    document_.restore("Sin título", {}, 0, 1);
    applyView(io::ViewState{});
    commands_.clear();
    commands_.markSaved();
    path_.clear();
    readOnly_ = false;
    docLock_.reset();  // PK4: el diseño nuevo no tiene archivo: se suelta el bloqueo del anterior
    stamp_.reset();
    viewDirty_ = false;
    updateTitle();
    refreshModel();
    viewport_->resetView();
}

void MainWindow::openDocument()
{
    const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("Abrir"), lastDirectory(), fileFilter());
    if (!file.isEmpty()) {
        openFile(toPath(file));
    }
}

QString MainWindow::displayName() const
{
    return lastTitleName_;
}

bool MainWindow::isBlank() const
{
    return document_.featureCount() == 0 && !hasUnsavedWork() && path_.empty() && !isEditing();
}

// Abrir un archivo desde Abrir, Recientes o arrastrando: una ventana en blanco (o que ya tiene ese mismo archivo) lo abre aquí, tras
// preguntar si hay cambios; una que tiene otro diseño NO lo sustituye (como antes, que se perdía de vista el trabajo): el archivo se
// abre en otra ventana. Abrir no destruye nada, así que no hace falta preguntar.
void MainWindow::openFile(const std::filesystem::path& path)
{
    const bool sameFile = docLock_ && docLock_->isFor(path);
    // Otra pestaña ya lo tiene abierto: el anfitrión salta a ella (en vez del aviso de «ya abierto en otra ventana»).
    if (!sameFile && openElsewhere_ && openElsewhere_(path)) {
        return;
    }
    if (isBlank() || sameFile) {
        if (maybeSave()) {
            openPath(path);
        }
        return;
    }
    openInOtherWindow(path);
}

void MainWindow::openInOtherWindow(const std::filesystem::path& path)
{
    if (isSignalConnected(QMetaMethod::fromSignal(&MainWindow::openInNewWindowRequested))) {
        emit openInNewWindowRequested(fromPath(path));  // el anfitrión de pestañas lo abre en una pestaña nueva
        return;
    }
    MainWindow* other = createSiblingWindow();
    other->show();
    if (!other->openPath(path)) {
        other->close();  // no se pudo abrir (o se canceló): la ventana en blanco no se queda sobrando
    }
}

MainWindow* MainWindow::createSiblingWindow()
{
    auto* other = new MainWindow();
    other->setAttribute(Qt::WA_DeleteOnClose);
    if (isWindow() && !isMaximized() && !isFullScreen()) {
        other->move(frameGeometry().topLeft() + QPoint(32, 32));  // en cascada: no tapa justo a la ventana de origen
    }
    return other;
}

void MainWindow::newWindow()
{
    if (isSignalConnected(QMetaMethod::fromSignal(&MainWindow::newWindowRequested))) {
        emit newWindowRequested();
        return;
    }
    createSiblingWindow()->show();
}

void MainWindow::closeTab()
{
    if (isSignalConnected(QMetaMethod::fromSignal(&MainWindow::closeRequested))) {
        emit closeRequested();  // el anfitrión de pestañas la cierra (y pregunta si guardar)
        return;
    }
    close();
}

bool MainWindow::hasFile(const std::filesystem::path& path) const
{
    return docLock_ != nullptr && docLock_->isFor(path);
}

QString MainWindow::filePath() const
{
    return path_.empty() ? QString() : fromPath(path_);
}

void MainWindow::quit()
{
    if (isSignalConnected(QMetaMethod::fromSignal(&MainWindow::quitRequested))) {
        emit quitRequested();
        return;
    }
    // Solo las MainWindow (no los paneles flotantes, que también son ventanas de nivel superior: cerrarlos antes de guardar la
    // distribución la dejaría sin ellos). Cada una pregunta si hay cambios; si una cancela, se detiene.
    for (QWidget* widget : QApplication::topLevelWidgets()) {
        if (auto* window = qobject_cast<MainWindow*>(widget); window != nullptr && window->isVisible() && !window->close()) {
            break;
        }
    }
}

bool MainWindow::openPath(const std::filesystem::path& path, bool recovered, const std::filesystem::path& original)
{
    // PK4 (AU5): si otra ventana o instancia de NufioCAD tiene este archivo abierto, se avisa antes de tocar nada.
    std::unique_ptr<DocumentLock> newLock;
    bool readOnly = false;
    const std::filesystem::path& target = recovered ? original : path;
    const bool keepLock = !target.empty() && docLock_ && docLock_->isFor(target);  // ya lo tiene esta ventana
    if (recovered && !original.empty()) {
        // Una copia restaurada con ruta de origen: se toma el bloqueo de esa ruta; si otra ventana la tiene, se trata
        // como solo lectura (sin ruta) para no pisarla al guardar.
        if (!keepLock) {
            DocumentLock::Result taken = DocumentLock::acquire(original);
            readOnly = taken.busy;
            newLock = std::move(taken.lock);
        }
    } else if (!recovered && !keepLock) {
        DocumentLock::Result taken = DocumentLock::acquire(path);
        if (taken.busy) {
            QMessageBox box(QMessageBox::Question, QStringLiteral("Abrir"),
                            QStringLiteral("«%1» ya está abierto en otra ventana de NufioCAD.").arg(fromPath(path.filename())),
                            QMessageBox::NoButton, this);
            box.setInformativeText(QStringLiteral("Ábrelo en solo lectura (al guardar se pedirá otro nombre, así no se pisan los "
                                                  "cambios) o cancela."));
            QPushButton* readOnlyButton = box.addButton(QStringLiteral("Abrir en solo lectura"), QMessageBox::AcceptRole);
            box.addButton(QStringLiteral("Cancelar"), QMessageBox::RejectRole);
            box.setDefaultButton(readOnlyButton);
            box.exec();
            if (box.clickedButton() != static_cast<QAbstractButton*>(readOnlyButton)) {
                return false;
            }
            readOnly = true;
        } else {
            newLock = std::move(taken.lock);
        }
    }
    ++documentGeneration_;
    abandonEditing();
    io::ViewState view;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QString error;
    try {
        io::loadDocument(path, document_, view);
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
    }
    QApplication::restoreOverrideCursor();
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Abrir"),
                             QStringLiteral("No se pudo abrir «%1».\n\n%2").arg(fromPath(path.filename()), error));
        return false;
    }

    applyView(view);
    commands_.clear();
    commands_.markSaved();
    // Solo lectura: el diseño queda sin ruta, así «Guardar» pide un nombre nuevo y no pisa el original.
    path_ = readOnly ? std::filesystem::path{} : (recovered ? original : path);
    readOnly_ = readOnly;
    stamp_ = (recovered || readOnly) ? std::nullopt : stampOf(path);
    if (!keepLock) {
        docLock_ = std::move(newLock);  // suelta el bloqueo del documento anterior; nulo en solo lectura o sin ruta
    }
    viewDirty_ = recovered;  // lo recuperado sigue sin guardarse
    if (!recovered) {
        recovery_->discard();
        rememberDirectory(fromPath(path));
        RecentFiles::add(fromPath(path));
    }
    updateTitle();
    refreshModel();
    if (!view.warning.empty()) {
        QMessageBox::warning(this, QStringLiteral("Abrir"), QString::fromStdString(view.warning) + QLatin1Char('.'));
    }
    // El modelo se calcula en segundo plano: encuadre y resumen cuando esté listo.
    whenComputed([this, path, readOnly, recovered] {
        resumeSection();  // MD6: si el archivo traía la sección activa, se pone ahora que hay cuerpos
        if (savedCamera_.size() == 11) {
            // El diseño guardó cómo se miraba: se vuelve a esa vista en vez de encuadrar todo.
            const std::vector<double>& c = savedCamera_;
            viewport_->setCameraState({true, {c[0], c[1], c[2]}, {c[3], c[4], c[5]}, {c[6], c[7], c[8]}, c[9], c[10] > 0.5});
        } else {
            viewport_->fitAll();
        }
        int failed = 0;
        for (std::size_t i = 0; i < document_.featureCount(); ++i) {
            failed += document_.status(document_.feature(i).id()).health == document::Health::Error ? 1 : 0;
        }
        if (readOnly && !recovered) {
            statusBar()->showMessage(QStringLiteral("Abierto en solo lectura: %1 está en uso en otra ventana. Al guardar se pedirá otro nombre")
                                         .arg(QDir::toNativeSeparators(fromPath(path))),
                                     15000);
            return;
        }
        statusBar()->showMessage(failed == 0 ? QStringLiteral("Abierto %1").arg(QDir::toNativeSeparators(fromPath(path)))
                                             : QStringLiteral("Abierto con %1 operación(es) con errores: míralas en el timeline").arg(failed),
                                 failed == 0 ? 6000 : 15000);
    });
    return true;
}

std::optional<MainWindow::FileStamp> MainWindow::stampOf(const std::filesystem::path& path)
{
    QFile file(fromPath(path));
    std::error_code error;
    const auto time = std::filesystem::last_write_time(path, error);
    if (error || !file.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }
    QCryptographicHash hash(QCryptographicHash::Sha1);
    if (!hash.addData(&file)) {
        return std::nullopt;
    }
    return FileStamp{file.size(), time, hash.result()};
}

bool MainWindow::changedOnDisk() const
{
    if (!stamp_ || path_.empty()) {
        return false;
    }
    std::error_code error;
    const auto time = std::filesystem::last_write_time(path_, error);
    if (error) {
        return false;  // ya no está: guardar lo vuelve a crear
    }
    const auto size = qint64(std::filesystem::file_size(path_, error));
    if (!error && time == stamp_->time && size == stamp_->size) {
        return false;  // lo normal: ni se lee
    }
    // Otra fecha con el mismo contenido (OneDrive, una copia) no es un cambio.
    const auto now = stampOf(path_);
    return now && now->hash != stamp_->hash;
}

bool MainWindow::saveDocument()
{
    if (path_.empty()) {
        return saveDocumentAs();
    }
    if (changedOnDisk()) {
        QMessageBox box(QMessageBox::Warning, QStringLiteral("Guardar"),
                        QStringLiteral("«%1» cambió en el disco desde que lo abriste.").arg(fromPath(path_.filename())), QMessageBox::NoButton, this);
        box.setInformativeText(QStringLiteral("Otra ventana u otro equipo lo guardó mientras tanto. Si lo sobrescribes, esos cambios se pierden."));
        QPushButton* other = box.addButton(QStringLiteral("Guardar con otro nombre…"), QMessageBox::AcceptRole);
        QPushButton* overwrite = box.addButton(QStringLiteral("Sobrescribir"), QMessageBox::DestructiveRole);
        box.addButton(QStringLiteral("Cancelar"), QMessageBox::RejectRole);
        box.setDefaultButton(other);
        box.exec();
        if (box.clickedButton() == static_cast<QAbstractButton*>(other)) {
            return saveDocumentAs();
        }
        if (box.clickedButton() != static_cast<QAbstractButton*>(overwrite)) {
            return false;
        }
    }
    return writeTo(path_);
}

bool MainWindow::saveDocumentAs()
{
    const QString suggested = path_.empty()
                                  ? QDir(lastDirectory()).filePath(QString::fromStdString(document_.name()) + QLatin1Char('.')
                                                                   + QLatin1String(kExtension))
                                  : fromPath(path_);
    QString file = QFileDialog::getSaveFileName(this, QStringLiteral("Guardar como"), suggested, fileFilter());
    if (file.isEmpty()) {
        return false;
    }
    if (QFileInfo(file).suffix().isEmpty()) {
        file += QLatin1Char('.') + QLatin1String(kExtension);
    }
    // El nombre del diseño sigue al del archivo mientras no se haya puesto uno propio (vacío, o el del archivo de antes): así
    // «Guardar como» con otro nombre cambia también el título y lo que muestra la lista de recientes.
    const std::string previous = document_.name();
    const std::string newStem = QFileInfo(file).completeBaseName().toStdString();
    const std::string oldStem = path_.empty() ? std::string() : QFileInfo(fromPath(path_)).completeBaseName().toStdString();
    const bool followsFile = previous.empty() || previous == oldStem;
    if (followsFile && !newStem.empty() && newStem != previous) {
        document_.setName(newStem);
    }
    if (!writeTo(toPath(file))) {
        document_.setName(previous);
        return false;
    }
    return true;
}

// Imagen del visor para la lista de recientes (PNG); vacía si no se pudo.
std::string MainWindow::thumbnailPng()
{
    if (document_.result().bodies.empty()) {
        return {};
    }
    QImage image = viewport_->grabFramebuffer();
    if (image.isNull()) {
        return {};
    }
    image = image.scaled(QSize(400, 250), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG")) {
        return {};
    }
    return bytes.toStdString();
}

void MainWindow::rebuildRecentMenu()
{
    recentMenu_->clear();
    const QStringList paths = RecentFiles::list();
    for (const QString& path : paths) {
        QAction* action = recentMenu_->addAction(QFileInfo(path).fileName());
        action->setStatusTip(QDir::toNativeSeparators(path));
        connect(action, &QAction::triggered, this, [this, path] { openRecent(path); });
    }
    if (paths.isEmpty()) {
        recentMenu_->addAction(QStringLiteral("(vacío)"))->setEnabled(false);
    } else {
        recentMenu_->addSeparator();
        recentMenu_->addAction(QStringLiteral("Borrar la lista"), this, [] { RecentFiles::clear(); });
    }
}

void MainWindow::openRecent(const QString& path)
{
    if (!QFileInfo::exists(path)) {
        QMessageBox::warning(this, QStringLiteral("Abrir"),
                             QStringLiteral("«%1» ya no existe en esa ubicación. Se quita de la lista.")
                                 .arg(QDir::toNativeSeparators(path)));
        RecentFiles::remove(path);
        if (startScreen_ != nullptr && startScreen_->isVisible()) {
            startScreen_->reload();
        }
        return;
    }
    openFile(toPath(path));
}

bool MainWindow::writeTo(const std::filesystem::path& path)
{
    // PK4 (AU5): el bloqueo del destino se comprueba ANTES de escribir; si otra ventana lo tiene abierto, no se escribe.
    std::unique_ptr<DocumentLock> newLock;
    const bool sameLock = docLock_ && docLock_->isFor(path);
    if (!sameLock) {
        DocumentLock::Result taken = DocumentLock::acquire(path);
        if (taken.busy) {
            QMessageBox::warning(this, QStringLiteral("Guardar"),
                                 QStringLiteral("«%1» está abierto en otra ventana de NufioCAD: guarda con otro nombre o ciérralo allí.")
                                     .arg(fromPath(path.filename())));
            return false;
        }
        newLock = std::move(taken.lock);
    }
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QString error;
    try {
        if (document_.hasPendingActions()) {
            document_.waitForCompute();  // los nombres de los cuerpos recién generados llegan con el resultado: también se guardan
        }
        io::saveDocument(path, document_, currentView(), thumbnailPng());
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
    }
    QApplication::restoreOverrideCursor();
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Guardar"),
                             QStringLiteral("No se pudo guardar. El archivo anterior, si había, sigue intacto.\n\n%1")
                                 .arg(error));
        return false;
    }
    path_ = path;
    if (!sameLock) {
        docLock_ = std::move(newLock);  // PK4: el bloqueo sigue al archivo (el anterior se suelta)
    }
    readOnly_ = false;
    stamp_ = stampOf(path);
    commands_.markSaved();
    viewDirty_ = false;
    recovery_->discard();
    rememberDirectory(fromPath(path));
    RecentFiles::add(fromPath(path));
    updateTitle();
    statusBar()->showMessage(isEditing() ? QStringLiteral("Guardado; lo que estás editando sin terminar no se incluyó")
                                         : QStringLiteral("Guardado en %1").arg(QDir::toNativeSeparators(fromPath(path))),
                             6000);
    return true;
}

void MainWindow::importStep()
{
    if (isEditing()) {
        return;
    }
    const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("Importar STEP, STL u OBJ"), lastDirectory(),
                                                      QStringLiteral("Sólidos y mallas (*.step *.stp *.stl *.obj);;Archivos STEP (*.step *.stp);;"
                                                                     "Mallas (*.stl *.obj);;Todos los archivos (*)"));
    if (!file.isEmpty()) {
        importStepFile(toPath(file));
    }
}

// Vuelve a leer del disco un STEP ya importado (que cambió desde entonces) y sustituye el sólido de esa importación; lo que se
// hizo después sobre él se rehace solo. Se puede deshacer (O6).
void MainWindow::reimportStep()
{
    if (isEditing()) {
        return;
    }
    if (importRun_.running()) {
        statusBar()->showMessage(QStringLiteral("Ya se está importando un STEP; espera a que termine"), 4000);
        return;
    }
    std::vector<const document::ImportFeature*> imports;
    for (std::size_t i = 0; i < document_.featureCount(); ++i) {
        if (const auto* feature = dynamic_cast<const document::ImportFeature*>(&document_.feature(i)); feature != nullptr) {
            imports.push_back(feature);
        }
    }
    if (imports.empty()) {
        statusBar()->showMessage(QStringLiteral("Este diseño no tiene ninguna importación de STEP"), 6000);
        return;
    }
    const document::ImportFeature* chosen = imports.front();
    if (imports.size() > 1) {
        QStringList names;
        for (const auto* feature : imports) {
            names << QString::fromStdString(feature->name());
        }
        bool ok = false;
        const QString picked = QInputDialog::getItem(this, QStringLiteral("Actualizar importación"), QStringLiteral("¿Cuál?"), names, 0, false, &ok);
        if (!ok) {
            return;
        }
        chosen = imports[std::size_t(names.indexOf(picked))];
    }
    std::filesystem::path path = chosen->sourcePath.empty() ? std::filesystem::path{} : toPath(QString::fromStdString(chosen->sourcePath));
    std::error_code ignored;
    if (path.empty() || !std::filesystem::exists(path, ignored)) {
        const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("¿Dónde está ahora «%1»?").arg(QString::fromStdString(chosen->source)),
                                                          lastDirectory(),
                                                          QStringLiteral("Sólidos y mallas (*.step *.stp *.stl *.obj);;Todos los archivos (*)"));
        if (file.isEmpty()) {
            return;
        }
        path = toPath(file);
    }
    struct Outcome {
        geometry::StepImport imported;
        QString error;
    };
    auto outcome = std::make_shared<Outcome>();
    const std::uint64_t generation = documentGeneration_;
    const document::FeatureId id = chosen->id();
    const QString name = QString::fromStdString(chosen->name());
    statusBar()->showMessage(QStringLiteral("Actualizando %1 desde su archivo… puedes seguir mirando el diseño").arg(name));
    importRun_.start(
        [outcome, path] {
            try {
                outcome->imported = isMeshFile(path) ? geometry::readMesh(path) : geometry::readStep(path);
            } catch (const std::exception& e) {
                outcome->error = QString::fromUtf8(e.what());
            } catch (...) {
                outcome->error = QStringLiteral("error desconocido al leer el archivo");
            }
        },
        [this, outcome, path, id, name, generation] {
            updateBusyBadge();
            statusBar()->clearMessage();
            if (!outcome->error.isEmpty()) {
                QMessageBox::warning(this, QStringLiteral("Actualizar importación"), QStringLiteral("No se pudo leer «%1».\n\n%2").arg(name, outcome->error));
                return;
            }
            const auto* current = dynamic_cast<const document::ImportFeature*>(document_.findFeature(id));
            if (generation != documentGeneration_ || current == nullptr || isEditing()) {
                statusBar()->showMessage(QStringLiteral("Se descartó la actualización de %1: el diseño cambió mientras se leía").arg(name), 10000);
                return;
            }
            auto updated = std::make_unique<document::ImportFeature>(*current);
            updated->brep = std::make_shared<const std::string>(std::move(outcome->imported.brep));
            updated->notes = std::move(outcome->imported.warnings);
            updated->sourcePath = QString(fromPath(std::filesystem::absolute(path))).toStdString();
            commands_.push(std::make_unique<commands::EditFeature>(id, std::move(updated), "Actualizar importación"));
            statusBar()->showMessage(QStringLiteral("«%1» actualizado desde su archivo").arg(name), 8000);
        });
    updateBusyBadge();
}

// Agrega el sólido del STEP como una operación más del historial (se puede
// deshacer). El diseño guarda el sólido ya reparado, no la ruta del archivo.
// Leer y reparar el STEP (lo que tarda) va en un hilo aparte; la ventana sigue viva y el historial se toca
// al terminar. Devuelve true si la importación empezó.
bool MainWindow::importStepFile(const std::filesystem::path& path)
{
    if (isEditing()) {
        return false;
    }
    if (importRun_.running()) {
        statusBar()->showMessage(QStringLiteral("Ya se está importando un STEP; espera a que termine"), 4000);
        return false;
    }
    struct Outcome {
        geometry::StepImport imported;
        QString error;
    };
    auto outcome = std::make_shared<Outcome>();
    const std::uint64_t generation = documentGeneration_;
    const QString name = fromPath(path.filename());
    statusBar()->showMessage(QStringLiteral("Importando %1… puedes seguir mirando el diseño").arg(name));
    importRun_.start(
        [outcome, path] {
            try {
                outcome->imported = isMeshFile(path) ? geometry::readMesh(path) : geometry::readStep(path);
            } catch (const std::exception& e) {
                outcome->error = QString::fromUtf8(e.what());
            } catch (...) {
                outcome->error = QStringLiteral("error desconocido al leer el archivo");
            }
        },
        [this, outcome, path, name, generation] {
            updateBusyBadge();
            statusBar()->clearMessage();
            if (!outcome->error.isEmpty()) {
                QMessageBox::warning(this, QStringLiteral("Importar STEP"),
                                     QStringLiteral("No se pudo importar «%1».\n\n%2").arg(name, outcome->error));
                return;
            }
            if (generation != documentGeneration_) {
                statusBar()->showMessage(QStringLiteral("Se descartó la importación de %1: mientras tanto se abrió otro diseño").arg(name), 10000);
                return;
            }
            if (isEditing()) {
                statusBar()->showMessage(QStringLiteral("«%1» ya se leyó, pero hay un sketch o una herramienta abiertos: ciérralo y vuelve a importarlo").arg(name), 15000);
                return;
            }
            auto feature = std::make_unique<document::ImportFeature>();
            feature->source = name.toStdString();
            feature->sourcePath = QString(fromPath(std::filesystem::absolute(path))).toStdString();
            feature->setName(QString(fromPath(path.stem())).toStdString());
            feature->brep = std::make_shared<const std::string>(std::move(outcome->imported.brep));
            feature->notes = std::move(outcome->imported.warnings);
            const bool wasEmpty = document_.result().bodies.empty();
            auto command = std::make_unique<commands::AddFeature>(std::move(feature));
            const commands::AddFeature* raw = command.get();
            commands_.push(std::move(command));
            rememberDirectory(fromPath(path));

            whenComputed([this, id = raw->id(), name, wasEmpty] {
                const document::FeatureStatus status = document_.status(id);
                if (status.health == document::Health::Error) {
                    statusBar()->showMessage(QStringLiteral("La importación falló: %1").arg(Units::instance().localize(QString::fromStdString(status.message))), 15000);
                    return;
                }
                if (wasEmpty) {
                    viewport_->fitAll();
                }
                statusBar()->showMessage(QStringLiteral("Importado %1 (%2 cuerpo(s))").arg(name).arg(document_.result().bodies.size()), 8000);
            });
        });
    updateBusyBadge();
    return true;
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls()) {
        for (const QUrl& url : event->mimeData()->urls()) {
            if (url.isLocalFile() && (isDesign(url.toLocalFile()) || isStep(url.toLocalFile()))) {
                event->acceptProposedAction();
                return;
            }
        }
    }
}

void MainWindow::dropEvent(QDropEvent* event)
{
    for (const QUrl& url : event->mimeData()->urls()) {
        if (url.isLocalFile() && (isDesign(url.toLocalFile()) || isStep(url.toLocalFile()))) {
            event->acceptProposedAction();
            // Fuera del evento: los diálogos no deben abrirse dentro de un drop.
            const QString file = url.toLocalFile();
            QMetaObject::invokeMethod(this, [this, file] {
                if (isStep(file)) {
                    importStepFile(toPath(file));
                } else {
                    openFile(toPath(file));
                }
            }, Qt::QueuedConnection);
            return;
        }
    }
}

void MainWindow::saveRecovery()
{
    if (closed_) {
        return;  // cerrada (puede seguir viva y oculta): lo descartado con «No guardar» no se vuelve a guardar
    }
    if (hasUnsavedWork()) {
        recovery_->writeAsync(document_, currentView(), QString::fromStdU16String(path_.u16string()));
    } else {
        recovery_->discard();
    }
}

void MainWindow::offerRecovery()
{
    const std::vector<Recovery::Orphan> orphans = Recovery::orphans();
    if (orphans.empty() || hasUnsavedWork() || !path_.empty()) {
        return;
    }
    // Un aviso discreto sobre el lienzo (U2): no tapa la ventana ni exige contestar para seguir trabajando.
    // F4 (PK4): una copia tras otra, la más reciente primero. «Descartar» borra solo esa y ofrece la siguiente.
    const Recovery::Orphan newest = orphans.front();
    const std::size_t others = orphans.size() - 1;
    const QString name = newest.name.isEmpty() ? QStringLiteral("Sin título") : newest.name;
    delete recoveryBar_;
    recoveryBar_ = new QFrame(viewport_);
    recoveryBar_->setObjectName(QStringLiteral("recoveryBar"));
    recoveryBar_->setStyleSheet(QStringLiteral(
        "#recoveryBar { background: rgba(32, 38, 48, 235); border: 1px solid #F2A34B; border-radius: 6px; }"
        "#recoveryBar QLabel { color: #E6EAF0; }"
        "#recoveryBar QPushButton { padding: 3px 12px; }"));
    auto* row = new QHBoxLayout(recoveryBar_);
    row->setContentsMargins(12, 6, 8, 6);
    QString message = QStringLiteral("La sesión anterior se cerró sin guardar «%1» (copia del %2).")
                          .arg(name, QLocale().toString(newest.when, QLocale::ShortFormat));
    if (others > 0) {
        message += others == 1 ? QStringLiteral(" Hay 1 copia más antigua.")
                               : QStringLiteral(" Hay %1 copias más antiguas.").arg(others);
    }
    row->addWidget(new QLabel(message));
    auto* restore = new QPushButton(QStringLiteral("Restaurar"));
    auto* discard = new QPushButton(QStringLiteral("Descartar"));
    auto* later = new QPushButton(QStringLiteral("×"));
    later->setToolTip(QStringLiteral("Decidir después: las copias se conservan y se avisará la próxima vez"));
    discard->setToolTip(others > 0 ? QStringLiteral("Borra solo esta copia y ofrece la siguiente")
                                   : QStringLiteral("Borra esta copia"));
    later->setFixedWidth(28);
    row->addWidget(restore);
    row->addWidget(discard);
    row->addWidget(later);
    const auto close = [this] {
        recoveryBar_->deleteLater();
        recoveryBar_ = nullptr;
    };
    connect(restore, &QPushButton::clicked, this, [this, newest, close] {
        close();
        if (openPath(newest.file, true, newest.original.isEmpty() ? std::filesystem::path{} : toPath(newest.original))) {
            Recovery::remove(newest);
            statusBar()->showMessage(QStringLiteral("Diseño restaurado: guárdalo para no perderlo otra vez"), 15000);
        }
    });
    connect(discard, &QPushButton::clicked, this, [this, newest, close] {
        Recovery::remove(newest);
        recoveryBar_->hide();
        close();
        offerRecovery();  // si queda otra copia huérfana, se ofrece ahora
    });
    connect(later, &QPushButton::clicked, this, close);
    recoveryBar_->adjustSize();
    placeRecoveryBar();
    recoveryBar_->show();
    recoveryBar_->raise();
}

void MainWindow::updateStartCard()
{
    if (viewport_ == nullptr) {
        return;
    }
    const bool wanted = !startCardDismissed_ && document_.featureCount() == 0 && !tool_ && !sketch_ &&
                        QSettings().value(QStringLiteral("ui/startCard"), true).toBool();
    if (!wanted) {
        if (startCard_ != nullptr) {
            startCard_->hide();
        }
        return;
    }
    if (startCard_ == nullptr) {
        startCard_ = new QFrame(viewport_);
        startCard_->setObjectName(QStringLiteral("startCard"));
        startCard_->setStyleSheet(QStringLiteral(
            "#startCard { background: palette(window); border: 1px solid palette(mid); border-radius: 8px; }"
            "#startCard QToolButton { padding: 4px 8px; text-align: left; }"));
        auto* column = new QVBoxLayout(startCard_);
        column->setContentsMargins(14, 10, 14, 10);
        column->setSpacing(4);
        auto* header = new QHBoxLayout();
        auto* title = new QLabel(QStringLiteral("Empieza un diseño"));
        QFont bold = title->font();
        bold.setBold(true);
        bold.setPointSizeF(bold.pointSizeF() * 1.15);
        title->setFont(bold);
        auto* close = new QToolButton();
        close->setText(QStringLiteral("×"));
        close->setAutoRaise(true);
        close->setToolTip(QStringLiteral("Cerrar esta tarjeta (vuelve a salir al abrir un diseño nuevo)"));
        connect(close, &QToolButton::clicked, this, [this] {
            startCardDismissed_ = true;
            updateStartCard();
        });
        header->addWidget(title);
        header->addStretch();
        header->addWidget(close);
        column->addLayout(header);
        // Dos columnas: lo que se dibuja y se abre a la izquierda, las piezas de los formularios a la derecha.
        auto* columns = new QHBoxLayout();
        auto* left = new QVBoxLayout();
        auto* right = new QVBoxLayout();
        left->setSpacing(2);
        right->setSpacing(2);
        columns->addLayout(left, 1);
        columns->addLayout(right, 1);
        column->addLayout(columns);
        const auto section = [&](QVBoxLayout* into, const QString& text) {
            auto* label = new QLabel(text);
            label->setForegroundRole(QPalette::PlaceholderText);
            into->addSpacing(4);
            into->addWidget(label);
        };
        const auto addButton = [&](QVBoxLayout* into, const QIcon& icon, const QString& text, const QString& tip,
                                   std::function<void()> run) {
            auto* b = new QToolButton();
            b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
            b->setIcon(icon);
            b->setText(text);
            b->setToolTip(tip);
            b->setAutoRaise(true);
            b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            connect(b, &QToolButton::clicked, this, [run = std::move(run)] { run(); });
            into->addWidget(b);
        };
        const auto button = [&](QVBoxLayout* into, QAction* action, const QString& text = QString()) {
            if (action != nullptr) {
                addButton(into, action->icon(), text.isEmpty() ? action->text().remove(QLatin1Char('&')) : text, action->toolTip(),
                          [action] { action->trigger(); });
            }
        };
        section(left, QStringLiteral("Dibujar y modelar"));
        button(left, createSketchAction_, QStringLiteral("Crear un sketch (S)"));
        button(left, boxAction_, QStringLiteral("Una caja (B)"));
        button(left, cylinderAction_, QStringLiteral("Un cilindro (Mayús+C)"));
        button(left, gearAction_, QStringLiteral("Un engranaje (G)"));
        button(left, threadAction_, QStringLiteral("Una rosca (Mayús+T)"));
        section(left, QStringLiteral("Archivos"));
        addButton(left, QIcon(), QStringLiteral("Abrir un diseño…"), QString(), [this] { openDocument(); });
        button(left, importAction_, QStringLiteral("Importar un STEP…"));
        left->addStretch();
        section(right, QStringLiteral("Piezas hechas con un formulario"));
        for (QAction* generator : generatorActions_) {
            button(right, generator);
        }
        right->addStretch();
        auto* never = new QCheckBox(QStringLiteral("No mostrar más esta tarjeta"));
        connect(never, &QCheckBox::toggled, this, [this](bool on) {
            QSettings().setValue(QStringLiteral("ui/startCard"), !on);
            if (on) {
                startCardDismissed_ = true;
                updateStartCard();
            }
        });
        column->addSpacing(6);
        column->addWidget(never);
    }
    startCard_->setVisible(placeStartCard());
    startCard_->raise();
}

bool MainWindow::placeStartCard()
{
    if (startCard_ == nullptr) {
        return false;
    }
    startCard_->setMinimumWidth(0);
    startCard_->setMaximumWidth(QWIDGETSIZE_MAX);
    startCard_->adjustSize();
    const int width = std::min(std::max(460, startCard_->sizeHint().width()), std::max(220, viewport_->width() - 24));
    startCard_->setFixedWidth(width);
    startCard_->adjustSize();
    // Si la vista es pequeña no cabe entera: se oculta (el lienzo importa más que la tarjeta).
    const bool fits = width <= viewport_->width() - 24 && startCard_->height() + 24 <= viewport_->height();
    startCard_->move(std::max(12, (viewport_->width() - width) / 2), std::max(12, (viewport_->height() - startCard_->height()) / 2));
    return fits;
}

void MainWindow::placeRecoveryBar()
{
    if (recoveryBar_ == nullptr) {
        return;
    }
    recoveryBar_->adjustSize();
    const int width = std::min(recoveryBar_->sizeHint().width(), std::max(200, viewport_->width() - 24));
    recoveryBar_->setFixedWidth(width);
    recoveryBar_->move((viewport_->width() - width) / 2, 12);
}

bool MainWindow::openFromCommandLine(const QString& file)
{
    return openPath(toPath(file));
}

} // namespace nuf::app
