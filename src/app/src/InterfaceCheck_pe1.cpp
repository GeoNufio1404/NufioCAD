// Pasos extra de la prueba de interfaz de PE1 (pestañas, pieza 1; ver InterfaceCheckExtras.hpp): varias MainWindow a la vez en el
// mismo proceso sin pisarse, una MainWindow metida dentro de otro widget, el bloqueo de un archivo ya abierto en otra ventana, y
// que cerrar una no toque la distribución de paneles ni la recuperación de la otra. Más una medida de memoria con 1, 2 y 3 ventanas.

#include "ExpressionSpinBox.hpp"
#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"
#include "Recovery.hpp"
#include "StartScreen.hpp"

#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/commands/SetParameters.hpp>
#include <nuf/render/Viewport.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QDockWidget>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#endif

#include <algorithm>
#include <cmath>
#include <memory>

namespace nuf::app {

namespace {

void addBox(commands::CommandStack& stack, double width)
{
    auto box = std::make_unique<document::BoxFeature>();
    box->base.origin = document::OriginPlane::XY;
    box->width = width;
    box->depth = width;
    box->height = width;
    stack.push(std::make_unique<commands::AddFeature>(std::move(box)));
}

void addCylinder(commands::CommandStack& stack, double diameter)
{
    auto cylinder = std::make_unique<document::CylinderFeature>();
    cylinder->base.origin = document::OriginPlane::XY;
    cylinder->diameter = diameter;
    cylinder->height = diameter;
    stack.push(std::make_unique<commands::AddFeature>(std::move(cylinder)));
}

// Un diálogo modal que aparece mientras corre la prueba: se contesta con el botón de ese texto (y se anota que salió).
class ModalAnswer {
public:
    explicit ModalAnswer(QString button)
        : button_(std::move(button))
    {
        QObject::connect(&timer_, &QTimer::timeout, [this] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                for (QAbstractButton* candidate : box->buttons()) {
                    if (candidate->text() == button_) {
                        shown_ = true;
                        candidate->click();
                        return;
                    }
                }
            }
        });
        timer_.start(30);
    }
    ~ModalAnswer() { timer_.stop(); }
    bool shown() const { return shown_; }

private:
    QString button_;
    QTimer timer_;
    bool shown_ = false;
};

int recoveryCopies()
{
    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/recuperacion"));
    return int(dir.entryList({QStringLiteral("rec-*.nuf")}, QDir::Files).size());
}

} // namespace

// (1) Dos ventanas en el mismo proceso: cada una tiene solo lo suyo, deshacer en una no toca la otra y cada una publica su
// propio título y «sin guardar».
NUF_EXTRA_STEP(PesTwoWindows, "Pestañas 1.1 Dos ventanas a la vez: cada una con lo suyo, deshacer aparte y su propio título")
{
    MainWindow& a = check.window_;
    check.waitIdle();
    check.expect(a.document_.featureCount() == 0 && !a.hasUnsavedWork(), QStringLiteral("la ventana de partida no está vacía"));
    MainWindow b;
    b.resize(900, 600);
    b.show();
    QString nameA, nameB;
    bool dirtyA = false, dirtyB = false;
    const auto connA = QObject::connect(&a, &MainWindow::titleChanged, [&](const QString& name, bool dirty) { nameA = name; dirtyA = dirty; });
    const auto connB = QObject::connect(&b, &MainWindow::titleChanged, [&](const QString& name, bool dirty) { nameB = name; dirtyB = dirty; });

    addBox(a.commands_, 30.0);
    addCylinder(b.commands_, 20.0);
    check.expect(check.waitFor([&] { return !a.document_.computing() && !b.document_.computing(); }, 120000),
                 QStringLiteral("el modelo no terminó de calcularse"));
    check.settle(300);
    check.expect(a.document_.featureCount() == 1 && dynamic_cast<const document::BoxFeature*>(&a.document_.feature(0)) != nullptr,
                 QStringLiteral("la primera no tiene solo la caja"));
    check.expect(b.document_.featureCount() == 1 && dynamic_cast<const document::CylinderFeature*>(&b.document_.feature(0)) != nullptr,
                 QStringLiteral("la segunda no tiene solo el cilindro"));
    check.expect(a.document_.result().bodies.size() == 1 && b.document_.result().bodies.size() == 1,
                 QStringLiteral("cada ventana debe mostrar un solo cuerpo (a: %1, b: %2)")
                     .arg(a.document_.result().bodies.size()).arg(b.document_.result().bodies.size()));
    check.expect(dirtyA && dirtyB, QStringLiteral("cada ventana debe publicar «sin guardar» (a: %1, b: %2)").arg(dirtyA).arg(dirtyB));
    check.expect(!nameA.isEmpty() && !nameB.isEmpty(), QStringLiteral("cada ventana debe publicar su nombre"));

    // Deshacer en la primera no toca la segunda.
    check.blocking(QStringLiteral("deshacer en la primera"), [&] { a.commands_.undo(); });
    check.expect(check.waitFor([&] { return !a.document_.computing(); }, 120000), QStringLiteral("la primera no terminó de calcularse"));
    check.expect(a.document_.featureCount() == 0 && b.document_.featureCount() == 1,
                 QStringLiteral("deshacer en una ventana cambió la otra (a: %1, b: %2 operaciones)")
                     .arg(a.document_.featureCount()).arg(b.document_.featureCount()));
    check.expect(!dirtyA && dirtyB, QStringLiteral("tras deshacer en a, a debe quedar limpia y b seguir con cambios (a: %1, b: %2)").arg(dirtyA).arg(dirtyB));
    check.expect(!a.undoAction_->isEnabled() && b.undoAction_->isEnabled(), QStringLiteral("los botones de deshacer no son de cada ventana"));

    // Cada una se cierra por su cuenta: la segunda, ya sin nada, no pregunta.
    check.blocking(QStringLiteral("deshacer en la segunda"), [&] { b.commands_.undo(); });
    check.expect(check.waitFor([&] { return !b.document_.computing(); }, 120000), QStringLiteral("la segunda no terminó de calcularse"));
    check.expect(b.maybeClose(), QStringLiteral("la segunda, limpia, no se puede cerrar"));
    QObject::disconnect(connA);
    QObject::disconnect(connB);
}

// (2) Una MainWindow dentro de un QWidget contenedor (como en una pestaña): abrir una herramienta, aceptar y deshacer funcionan.
NUF_EXTRA_STEP(PesEmbedded, "Pestañas 1.2 Una ventana metida en otro widget: herramienta, aceptar y deshacer")
{
    check.waitIdle();
    QWidget container;
    auto* layout = new QVBoxLayout(&container);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* embedded = new MainWindow(&container, Qt::Widget);
    layout->addWidget(embedded);
    container.resize(1366, 800);
    container.show();
    check.settle(500);
    check.expect(!embedded->isWindow(), QStringLiteral("la MainWindow metida en un widget sigue siendo una ventana de nivel superior"));
    check.expect(embedded->parentWidget() == &container, QStringLiteral("la MainWindow no es hija del contenedor"));
    check.expect(embedded->viewport_ != nullptr && embedded->viewport_->isVisible(), QStringLiteral("el visor no se ve dentro del contenedor"));

    check.expect(embedded->boxAction_ != nullptr && embedded->boxAction_->isEnabled(), QStringLiteral("«Caja» no está disponible"));
    check.blocking(QStringLiteral("abrir Caja en la ventana empotrada"), [&] { embedded->boxAction_->trigger(); });
    check.expect(embedded->tool_ != nullptr, QStringLiteral("no se abrió la herramienta en la ventana empotrada"));
    if (embedded->tool_ == nullptr) {
        return;
    }
    const auto idle = [&] {
        return !embedded->document_.computing() && (embedded->tool_ == nullptr || !embedded->tool_->previewing());
    };
    check.expect(check.waitFor(idle, 120000), QStringLiteral("la vista previa no terminó"));
    check.settle(400);
    QWidget* panel = embedded->propertiesDock_->widget();
    check.expect(panel != nullptr, QStringLiteral("no hay panel de propiedades"));
    if (panel == nullptr) {
        return;
    }
    if (const auto boxes = panel->findChildren<QDoubleSpinBox*>(); !boxes.isEmpty()) {
        boxes.front()->setValue(std::min(boxes.front()->maximum(), boxes.front()->value() * 1.1 + 0.05));
        check.expect(check.waitFor(idle, 120000), QStringLiteral("la vista previa no terminó tras cambiar un valor"));
        check.settle(400);
    }
    QPushButton* ok = nullptr;
    for (QPushButton* candidate : panel->findChildren<QPushButton*>()) {
        if (candidate->text() == QStringLiteral("Aceptar")) {
            ok = candidate;
        }
    }
    check.expect(ok != nullptr && ok->isEnabled(), QStringLiteral("«Aceptar» no está disponible en la ventana empotrada"));
    if (ok == nullptr || !ok->isEnabled()) {
        return;
    }
    check.blocking(QStringLiteral("aceptar"), [&] { ok->click(); });
    check.expect(check.waitFor([&] { return embedded->tool_ == nullptr; }, 10000), QStringLiteral("la herramienta no se cerró al aceptar"));
    check.expect(check.waitFor([&] { return !embedded->document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    check.settle(300);
    check.expect(embedded->document_.featureCount() == 1, QStringLiteral("no se añadió la caja (hay %1 operaciones)").arg(embedded->document_.featureCount()));
    check.expect(embedded->hasUnsavedWork(), QStringLiteral("la ventana empotrada no figura con cambios"));
    check.expect(check.window_.document_.featureCount() == 0, QStringLiteral("la caja apareció en la ventana principal"));
    check.blocking(QStringLiteral("deshacer en la ventana empotrada"), [&] { embedded->commands_.undo(); });
    check.expect(check.waitFor([&] { return !embedded->document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse tras deshacer"));
    check.expect(embedded->document_.featureCount() == 0, QStringLiteral("deshacer no quitó la caja"));
    check.expect(embedded->maybeClose(), QStringLiteral("la ventana empotrada, limpia, no se puede cerrar"));
    delete embedded;  // lo que hará el anfitrión tras maybeClose(): destruirla, sin close()
    check.settle(100);
}

// (3) Abrir en la segunda ventana el archivo guardado que tiene la primera: se detecta (bloqueo). Cancelar no abre nada; «solo
// lectura» lo abre sin quitarle el bloqueo a la primera.
NUF_EXTRA_STEP(PesFileLocked, "Pestañas 1.3 Abrir en otra ventana el archivo que ya tiene una: se detecta (bloqueo)")
{
    MainWindow& a = check.window_;
    check.waitIdle();
    QTemporaryDir dir;
    check.expect(dir.isValid(), QStringLiteral("no hay carpeta temporal"));
    const QString text = dir.path() + QStringLiteral("/pes3-a.nuf");
    const std::filesystem::path path = std::filesystem::path(text.toStdU16String());
    addBox(a.commands_, 25.0);
    check.expect(check.waitFor([&] { return !a.document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    check.blocking(QStringLiteral("guardar"), [&] { check.expect(a.writeTo(path), QStringLiteral("no se guardó el archivo")); });
    check.expect(a.path_ == path && a.docLock_ && a.docLock_->isFor(path), QStringLiteral("la primera no tiene el bloqueo del archivo"));

    MainWindow b;
    b.show();
    QString nameA, nameB;
    const auto connA = QObject::connect(&a, &MainWindow::titleChanged, [&](const QString& name, bool) { nameA = name; });
    const auto connB = QObject::connect(&b, &MainWindow::titleChanged, [&](const QString& name, bool) { nameB = name; });
    nameA = a.displayName();  // la primera ya publicó su título al guardar, antes de escucharla
    {
        ModalAnswer cancel(QStringLiteral("Cancelar"));
        const bool opened = b.openPath(path);
        check.expect(!opened && cancel.shown(), QStringLiteral("abrir un archivo que ya tiene otra ventana no avisó o lo abrió igual"));
    }
    check.expect(b.path_.empty() && !b.docLock_ && b.document_.featureCount() == 0, QStringLiteral("al cancelar, la segunda cambió"));
    check.expect(a.docLock_ && a.docLock_->isFor(path), QStringLiteral("la primera perdió su bloqueo"));
    {
        ModalAnswer readOnly(QStringLiteral("Abrir en solo lectura"));
        const bool opened = b.openPath(path);
        check.expect(opened && readOnly.shown(), QStringLiteral("no se pudo abrir en solo lectura"));
    }
    check.expect(check.waitFor([&] { return !b.document_.computing(); }, 120000), QStringLiteral("la segunda no terminó de calcularse"));
    check.expect(b.readOnly_ && b.path_.empty() && !b.docLock_, QStringLiteral("la segunda no quedó en solo lectura y sin ruta"));
    check.expect(b.document_.featureCount() == 1, QStringLiteral("la segunda no tiene el contenido del archivo"));
    check.expect(a.path_ == path && a.docLock_ && a.docLock_->isFor(path), QStringLiteral("abrir en la segunda cambió la primera"));
    check.expect(nameB.contains(QStringLiteral("solo lectura")) && nameA == QStringLiteral("pes3-a"),
                 QStringLiteral("los títulos no son cada uno el suyo (a: «%1», b: «%2»)").arg(nameA, nameB));
    check.expect(b.maybeClose(), QStringLiteral("la segunda, sin cambios, no se puede cerrar"));
    QObject::disconnect(connA);
    QObject::disconnect(connB);
    // Se deja la primera como estaba: sin diseño, sin ruta y sin bloqueo.
    a.newDocument();
    check.expect(!a.docLock_ && a.path_.empty() && a.document_.featureCount() == 0, QStringLiteral("la primera no quedó limpia"));
    RecentFiles::remove(text);
}

// (4) Cerrar la segunda ventana no cambia la distribución de paneles que dejó la primera ni la copia de recuperación de la primera.
NUF_EXTRA_STEP(PesCloseSecond, "Pestañas 1.4 Cerrar la segunda no toca los paneles ni la recuperación de la primera")
{
    MainWindow& a = check.window_;
    check.waitIdle();
    MainWindow b;
    b.resize(900, 600);
    b.show();
    check.settle(300);
    const int baseCopies = recoveryCopies();
    addBox(a.commands_, 30.0);
    addCylinder(b.commands_, 20.0);
    check.expect(check.waitFor([&] { return !a.document_.computing() && !b.document_.computing(); }, 120000),
                 QStringLiteral("el modelo no terminó de calcularse"));
    check.blocking(QStringLiteral("copias de recuperación"), [&] {
        a.saveRecovery();
        b.saveRecovery();
        a.recovery_->finishWritingForTest();
        b.recovery_->finishWritingForTest();
    });
    check.expect(recoveryCopies() == baseCopies + 2, QStringLiteral("cada ventana debe tener su copia de recuperación (había %1, hay %2)")
                                                         .arg(baseCopies).arg(recoveryCopies()));

    // La primera cambia la distribución (esconde el navegador): se guarda al cambiarla, común a todas.
    // (Con la ventana angosta o baja, adaptToSize pliega paneles solo y la distribución no se guarda tal cual: esa parte se omite.)
    const bool layoutTestable = !a.navigatorAutoHidden_ && !a.timelineAutoHidden_;
    if (!layoutTestable && check.current_ != nullptr) {
        check.current_->detail = QStringLiteral("ventana angosta o baja: se omitió la parte de la distribución de paneles");
    }
    const bool navigatorWas = a.navigatorDock_->isVisible();
    QByteArray layout;
    if (layoutTestable) {
        a.navigatorDock_->toggleViewAction()->trigger();  // lo que hace Ver › Paneles › Navegador
        check.settle(1800);
        layout = QSettings().value(QStringLiteral("ui/layout")).toByteArray();
        check.expect(!layout.isEmpty(), QStringLiteral("la distribución de paneles no se guardó al cambiarla"));
    }

    {
        ModalAnswer discard(QStringLiteral("No guardar"));
        b.close();
        check.expect(discard.shown(), QStringLiteral("al cerrar la segunda con cambios no se preguntó si guardar"));
    }
    check.settle(300);
    check.expect(!b.isVisible(), QStringLiteral("la segunda no se cerró"));
    if (layoutTestable) {
        check.expect(QSettings().value(QStringLiteral("ui/layout")).toByteArray() == layout,
                     QStringLiteral("cerrar la segunda cambió la distribución de paneles que guardó la primera"));
        check.expect(a.navigatorDock_->isVisible() == !navigatorWas, QStringLiteral("la primera perdió su distribución de paneles"));
    }
    check.expect(recoveryCopies() == baseCopies + 1, QStringLiteral("cerrar la segunda debe borrar solo su copia (había %1, hay %2)")
                                                         .arg(baseCopies + 1).arg(recoveryCopies()));
    check.expect(a.hasUnsavedWork(), QStringLiteral("la primera perdió sus cambios"));

    // Se deja todo como estaba.
    if (layoutTestable && a.navigatorDock_->isVisible() != navigatorWas) {
        a.navigatorDock_->toggleViewAction()->trigger();
        check.settle(1800);
    }
    check.blocking(QStringLiteral("deshacer"), [&] { a.commands_.undo(); });
    check.expect(check.waitFor([&] { return !a.document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    a.saveRecovery();  // sin cambios: borra su copia
    check.expect(recoveryCopies() == baseCopies, QStringLiteral("quedaron copias de recuperación de la prueba (había %1, hay %2)")
                                                     .arg(baseCopies).arg(recoveryCopies()));
}

// (6) H1 de la revisión: una ventana cerrada con «No guardar» que sigue viva (la principal está en la pila de main) no vuelve a escribir su
// copia de recuperación en el siguiente tic, o en la sesión siguiente se ofrecería restaurar trabajo descartado.
NUF_EXTRA_STEP(PesClosedNoRecovery, "Pestañas 1.6 Cerrada con «No guardar»: el autoguardado no resucita la copia")
{
    check.waitIdle();
    MainWindow b;
    b.resize(900, 600);
    b.show();
    const int baseCopies = recoveryCopies();
    addCylinder(b.commands_, 20.0);
    check.expect(check.waitFor([&] { return !b.document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    b.saveRecovery();
    b.recovery_->finishWritingForTest();
    check.expect(recoveryCopies() == baseCopies + 1, QStringLiteral("no se escribió la copia de la segunda ventana"));
    {
        ModalAnswer discard(QStringLiteral("No guardar"));
        b.close();
        check.expect(discard.shown(), QStringLiteral("no se preguntó si guardar"));
    }
    check.expect(recoveryCopies() == baseCopies, QStringLiteral("cerrar con «No guardar» no borró la copia"));
    b.saveRecovery();  // lo que haría el temporizador de 60 s con la ventana viva y oculta
    b.recovery_->finishWritingForTest();
    check.expect(recoveryCopies() == baseCopies, QStringLiteral("la ventana cerrada volvió a escribir su copia de recuperación"));
}

// (7) Archivo › Nueva ventana (Ctrl+Mayús+N): abre una ventana vacía e independiente.
NUF_EXTRA_STEP(PesNewWindow, "Pestañas 1.7 Nueva ventana: vacía e independiente")
{
    MainWindow& a = check.window_;
    check.waitIdle();
    QAction* action = nullptr;
    for (QAction* candidate : a.findChildren<QAction*>()) {
        if (candidate->text() == QStringLiteral("Nueva &ventana")) {
            action = candidate;
        }
    }
    check.expect(action != nullptr, QStringLiteral("falta Archivo › Nueva ventana"));
    if (action == nullptr) {
        return;
    }
    check.expect(action->shortcut() == QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N), QStringLiteral("el atajo no es Ctrl+Mayús+N"));
    addBox(a.commands_, 30.0);
    check.expect(check.waitFor([&] { return !a.document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    check.blocking(QStringLiteral("Nueva ventana"), [&] { action->trigger(); });
    MainWindow* other = nullptr;
    for (QWidget* widget : QApplication::topLevelWidgets()) {
        if (auto* window = qobject_cast<MainWindow*>(widget); window != nullptr && window != &a && window->isVisible()) {
            other = window;
        }
    }
    check.expect(other != nullptr, QStringLiteral("no se abrió otra ventana"));
    if (other != nullptr) {
        check.expect(other->document_.featureCount() == 0 && other->path_.empty(), QStringLiteral("la ventana nueva no está vacía"));
        check.expect(a.document_.featureCount() == 1, QStringLiteral("la ventana de origen cambió"));
        check.expect(other->maybeClose(), QStringLiteral("la ventana nueva, vacía, no se puede cerrar"));
        other->close();  // WA_DeleteOnClose
        check.settle(100);
    }
    check.blocking(QStringLiteral("deshacer"), [&] { a.commands_.undo(); });
    check.expect(check.waitFor([&] { return !a.document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
}

// (8) Los cuadros con expresiones toman los parámetros del diseño de SU ventana: antes había un solo documento para todos (el de la
// última ventana creada), así que con otra ventana abierta se usaban los parámetros de la otra y, al cerrarla, el puntero quedaba
// colgando y reabrir una operación con expresiones cerraba el programa.
NUF_EXTRA_STEP(PesExpressionDocument, "Pestañas 1.8 Las expresiones usan los parámetros de su ventana, también tras cerrar otra")
{
    MainWindow& a = check.window_;
    check.waitIdle();
    a.commands_.push(std::make_unique<commands::SetParameters>(std::vector<document::Parameter>{{"pes_ancho", "40"}}));
    check.waitIdle();
    const auto evaluate = [&](const QString& expression) {
        ExpressionSpinBox box(&a);
        box.setRange(-1e6, 1e6);
        box.setExpression(expression);
        return box.value();
    };
    {
        MainWindow b;  // creada después: antes se quedaba con el documento de todos los cuadros
        b.resize(900, 600);
        b.show();
        check.settle(200);
        const double value = evaluate(QStringLiteral("pes_ancho / 2"));
        check.expect(std::abs(value - 20.0) < 1e-9,
                     QStringLiteral("con otra ventana abierta, «pes_ancho / 2» dio %1 en vez de 20 (usó los parámetros de la otra)").arg(value));
        check.expect(b.maybeClose(), QStringLiteral("la segunda, limpia, no se puede cerrar"));
    }
    check.settle(200);
    const double after = evaluate(QStringLiteral("pes_ancho + 1"));
    check.expect(std::abs(after - 41.0) < 1e-9, QStringLiteral("tras cerrar la otra ventana, «pes_ancho + 1» dio %1 en vez de 41").arg(after));
    check.blocking(QStringLiteral("deshacer"), [&] { a.commands_.undo(); });
    check.waitIdle();
}

// (5) Medida (no falla por el valor): la memoria del proceso con 1, 2 y 3 ventanas abiertas. Sirve para decidir si compartir el
// controlador gráfico de OpenCASCADE entre visores compensa; el valor sale en el informe.
NUF_EXTRA_STEP(PesMemory, "Pestañas 1.5 Memoria del proceso con 1, 2 y 3 ventanas (medida)")
{
#ifdef Q_OS_WIN
    const auto megabytes = [] {
        PROCESS_MEMORY_COUNTERS_EX counters{};
        counters.cb = sizeof(counters);
        GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters));
        return std::pair<double, double>(double(counters.WorkingSetSize) / 1048576.0, double(counters.PrivateUsage) / 1048576.0);
    };
    MainWindow& a = check.window_;
    check.waitIdle();
    QString table;
    const auto sample = [&](int windows) {
        const auto [working, priv] = megabytes();
        table += QStringLiteral("%1 ventana(s): %2 MB en uso, %3 MB privados; ").arg(windows).arg(working, 0, 'f', 0).arg(priv, 0, 'f', 0);
    };
    check.settle(500);
    sample(1);
    MainWindow b;
    b.resize(900, 600);
    b.show();
    addBox(b.commands_, 20.0);
    check.expect(check.waitFor([&] { return !b.document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    check.settle(1200);
    sample(2);
    MainWindow c;
    c.resize(900, 600);
    c.show();
    addCylinder(c.commands_, 20.0);
    check.expect(check.waitFor([&] { return !c.document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    check.settle(1200);
    sample(3);
    if (check.current_ != nullptr) {
        check.current_->detail = table;
    }
    b.commands_.undo();
    c.commands_.undo();
    check.expect(check.waitFor([&] { return !b.document_.computing() && !c.document_.computing(); }, 120000),
                 QStringLiteral("el modelo no terminó de calcularse tras deshacer"));
    check.expect(b.maybeClose() && c.maybeClose(), QStringLiteral("las ventanas de la medida, limpias, no se pueden cerrar"));
    (void)a;
#else
    (void)check;
#endif
}

} // namespace nuf::app
