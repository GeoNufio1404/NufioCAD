// Pasos extra de la prueba de interfaz de PE2 (pestañas, pieza 2: el anfitrión de pestañas; ver InterfaceCheckExtras.hpp).
//
// La ventana de la prueba (check.window_) es la PRIMERA pestaña de un TabHost: ningún paso la cierra ni la destruye, y cada paso
// termina con el anfitrión con una sola pestaña, la de check.window_, limpia y delante. Las teclas se envían de verdad
// (QTest::keyClick pasa por el mapa de atajos), así que la ventana del anfitrión tiene que estar activa.

#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"
#include "StartScreen.hpp"
#include "TabHost.hpp"

#include <nuf/commands/FeatureCommands.hpp>

#include <QAbstractButton>
#include <QApplication>
#include <QDockWidget>
#include <QMessageBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QtTest/QTest>

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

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

// Contesta los diálogos modales que van saliendo, uno por uno y en orden, con el botón que toca a cada uno (el último de la lista se
// repite si salen más). Anota cuántos salieron y qué pestaña estaba delante en cada uno.
class ModalSequence {
public:
    ModalSequence(std::vector<QString> buttons, const TabHost* host)
        : buttons_(std::move(buttons))
        , host_(host)
    {
        QObject::connect(&timer_, &QTimer::timeout, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (box == nullptr) {
                return;
            }
            const QString wanted = buttons_[std::min(shown_, buttons_.size() - 1)];
            for (QAbstractButton* candidate : box->buttons()) {
                if (candidate->text() == wanted) {
                    ++shown_;
                    frontTabs_.push_back(host_->currentIndex());
                    candidate->click();
                    return;
                }
            }
        });
        timer_.start(30);
    }
    ~ModalSequence() { timer_.stop(); }
    std::size_t shown() const { return shown_; }
    const std::vector<int>& frontTabs() const { return frontTabs_; }

private:
    std::vector<QString> buttons_;
    const TabHost* host_;
    QTimer timer_;
    std::size_t shown_ = 0;
    std::vector<int> frontTabs_;
};

// El anfitrión de la ventana de la prueba (nulo si la ventana no está en un anfitrión).
TabHost* hostOf(MainWindow& window)
{
    return qobject_cast<TabHost*>(window.window());
}

// Una tecla de verdad, a la pestaña que está delante.
void press(TabHost* host, Qt::Key key, Qt::KeyboardModifiers modifiers)
{
    QTest::keyClick(host->currentTab(), key, modifiers);
}

// Ayudas de cada paso (lambdas, porque «check.waitFor» y «check.settle» solo se ven dentro de los pasos; el anfitrión es «host»):
//  - activate(): pone el anfitrión en primer plano y espera a que esté activo (sin eso un atajo enviado no llega);
//  - closeExtras(first): cierra las pestañas que sobran (todas menos «first»), sin preguntar, y deja «first» delante.
#define PES2_TOOLS \
    [[maybe_unused]] const auto activate = [&] { \
        host->raise(); \
        host->activateWindow(); \
        return check.waitFor([&] { return host->isActiveWindow(); }, 5000); \
    }; \
    [[maybe_unused]] const auto closeExtras = [&](MainWindow& first) { \
        for (int i = host->tabCount() - 1; i >= 0; --i) { \
            if (MainWindow* extra = host->tabAt(i); extra != &first) { \
                host->closeTab(extra); \
            } \
        } \
        host->selectTab(&first); \
        check.settle(100); \
    }

} // namespace

// (1) «+» y Ctrl+T añaden una pestaña vacía y la ponen delante; el «●» y el título siguen a cada pestaña.
NUF_EXTRA_STEP(PesTabAdd, "Pestañas 2.1 «+» y Ctrl+T: pestaña vacía delante, «●» solo en la que cambió y título de la actual")
{
    MainWindow& a = check.window_;
    TabHost* host = hostOf(a);
    check.expect(host != nullptr, QStringLiteral("la ventana de la prueba no está dentro de un TabHost"));
    if (host == nullptr) {
        return;
    }
    PES2_TOOLS;
    check.waitIdle();
    check.expect(activate(), QStringLiteral("la ventana del anfitrión no se activó"));
    check.expect(host->tabCount() == 1 && host->tabAt(0) == &a && host->currentTab() == &a,
                 QStringLiteral("el anfitrión debe partir con una sola pestaña, la de la ventana de la prueba (hay %1)").arg(host->tabCount()));

    QToolButton* plus = host->newTabButton();
    check.expect(plus != nullptr && plus->isVisible(), QStringLiteral("no se ve el botón «+»"));
    if (plus != nullptr) {
        check.blocking(QStringLiteral("clic en «+»"), [&] { plus->click(); });
    }
    check.expect(host->tabCount() == 2 && host->currentIndex() == 1 && host->currentTab() != &a,
                 QStringLiteral("«+» no añadió una pestaña vacía y la puso delante (hay %1, delante la %2)")
                     .arg(host->tabCount()).arg(host->currentIndex()));
    if (host->tabCount() < 2) {
        return;
    }
    MainWindow* b = host->tabAt(1);
    check.settle(300);
    check.expect(b->document_.featureCount() == 0 && !b->isModified(), QStringLiteral("la pestaña nueva no está vacía"));
    check.expect(activate(), QStringLiteral("la ventana del anfitrión no se activó"));
    press(host, Qt::Key_T, Qt::ControlModifier);
    check.expect(host->tabCount() == 3 && host->currentIndex() == 2,
                 QStringLiteral("Ctrl+T no añadió una pestaña y la puso delante (hay %1, delante la %2)")
                     .arg(host->tabCount()).arg(host->currentIndex()));
    host->closeTab(host->tabAt(host->tabCount() - 1));
    check.settle(100);

    // Un cambio en la segunda pone «●» en su pestaña y no en la primera; el título y «modificado» de la ventana siguen a la de delante.
    host->selectTab(b);
    addBox(b->commands_, 30.0);
    check.expect(check.waitFor([&] { return !b->document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    check.settle(200);
    const QString dot = QStringLiteral("●");
    check.expect(host->tabLabel(1).contains(dot) && !host->tabLabel(0).contains(dot),
                 QStringLiteral("el «●» debe estar solo en la pestaña con cambios (0: «%1», 1: «%2»)").arg(host->tabLabel(0), host->tabLabel(1)));
    check.expect(host->windowTitle().contains(QStringLiteral("NufioCAD")) && host->windowTitle().startsWith(b->displayName()) && host->isWindowModified(),
                 QStringLiteral("el título de la ventana no sigue a la pestaña con cambios («%1»)").arg(host->windowTitle()));
    host->selectTab(&a);
    check.expect(host->windowTitle().startsWith(a.displayName()) && !host->isWindowModified(),
                 QStringLiteral("al cambiar a la primera, el título no la sigue («%1»)").arg(host->windowTitle()));

    check.blocking(QStringLiteral("deshacer en la segunda"), [&] { b->commands_.undo(); });
    check.expect(check.waitFor([&] { return !b->document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    closeExtras(a);
    check.expect(host->tabCount() == 1 && host->currentTab() == &a && !a.isModified(),
                 QStringLiteral("el paso no dejó el anfitrión con la primera pestaña limpia y sola"));
}

// (2) Ctrl+W pregunta si hay cambios: «Cancelar» la deja; «No guardar» la quita y vuelve a quedar delante la que toque.
NUF_EXTRA_STEP(PesTabClose, "Pestañas 2.2 Ctrl+W con cambios: Cancelar la deja, No guardar la quita")
{
    MainWindow& a = check.window_;
    TabHost* host = hostOf(a);
    check.expect(host != nullptr, QStringLiteral("la ventana de la prueba no está dentro de un TabHost"));
    if (host == nullptr) {
        return;
    }
    PES2_TOOLS;
    check.waitIdle();
    check.expect(activate(), QStringLiteral("la ventana del anfitrión no se activó"));
    MainWindow* b = host->addTab();
    check.expect(host->tabCount() == 2 && host->currentTab() == b, QStringLiteral("no se añadió la pestaña de la prueba"));
    addBox(b->commands_, 30.0);
    check.expect(check.waitFor([&] { return !b->document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    check.expect(b->isModified(), QStringLiteral("la pestaña no figura con cambios"));
    {
        ModalSequence cancel({QStringLiteral("Cancelar")}, host);
        press(host, Qt::Key_W, Qt::ControlModifier);
        check.expect(cancel.shown() == 1, QStringLiteral("Ctrl+W con cambios no preguntó si guardar (preguntó %1 veces)").arg(cancel.shown()));
    }
    check.settle(100);
    check.expect(host->tabCount() == 2 && host->currentTab() == b && b->isModified(),
                 QStringLiteral("«Cancelar» debe dejar la pestaña como estaba (hay %1)").arg(host->tabCount()));
    {
        ModalSequence discard({QStringLiteral("No guardar")}, host);
        press(host, Qt::Key_W, Qt::ControlModifier);
        check.expect(discard.shown() == 1, QStringLiteral("Ctrl+W no volvió a preguntar si guardar"));
    }
    check.settle(200);
    check.expect(host->tabCount() == 1 && host->currentTab() == &a,
                 QStringLiteral("«No guardar» debe quitar la pestaña y dejar delante la primera (hay %1)").arg(host->tabCount()));
    closeExtras(a);
}

// (3) Abrir un archivo que ya tiene otra pestaña salta a ella (sin pestaña nueva ni aviso); otro archivo, desde una pestaña con
// contenido, va a una pestaña nueva.
NUF_EXTRA_STEP(PesTabOpen, "Pestañas 2.3 Abrir un archivo ya abierto salta a su pestaña; otro archivo, pestaña nueva")
{
    MainWindow& a = check.window_;
    TabHost* host = hostOf(a);
    check.expect(host != nullptr, QStringLiteral("la ventana de la prueba no está dentro de un TabHost"));
    if (host == nullptr) {
        return;
    }
    PES2_TOOLS;
    check.waitIdle();
    QTemporaryDir dir;
    check.expect(dir.isValid(), QStringLiteral("no hay carpeta temporal"));
    const QString textA = dir.path() + QStringLiteral("/pes23-a.nuf");
    const QString textB = dir.path() + QStringLiteral("/pes23-b.nuf");
    const std::filesystem::path pathA = std::filesystem::path(textA.toStdU16String());
    const std::filesystem::path pathB = std::filesystem::path(textB.toStdU16String());

    addBox(a.commands_, 25.0);
    check.expect(check.waitFor([&] { return !a.document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    check.blocking(QStringLiteral("guardar"), [&] { check.expect(a.writeTo(pathA), QStringLiteral("no se guardó el archivo")); });
    check.expect(a.hasFile(pathA), QStringLiteral("la primera pestaña no dice que tiene el archivo"));

    // Otra pestaña (vacía) abre el archivo de la primera: salta a ella.
    MainWindow* b = host->addTab();
    check.expect(host->currentTab() == b && host->tabCount() == 2, QStringLiteral("no se añadió la segunda pestaña"));
    {
        ModalSequence warning({QStringLiteral("Abrir en solo lectura")}, host);
        check.blocking(QStringLiteral("abrir el archivo de la primera desde la segunda"), [&] { b->openFile(pathA); });
        check.expect(warning.shown() == 0, QStringLiteral("abrir un archivo ya abierto en otra pestaña avisó en vez de saltar a ella"));
    }
    check.settle(100);
    check.expect(host->tabCount() == 2 && host->currentTab() == &a,
                 QStringLiteral("abrir el archivo de la primera debe saltar a ella, sin pestaña nueva (hay %1 pestañas, delante la %2)")
                     .arg(host->tabCount()).arg(host->currentIndex()));
    check.expect(b->document_.featureCount() == 0 && b->filePath().isEmpty(), QStringLiteral("la segunda pestaña cambió al saltar"));

    // Un segundo archivo guardado y suelto (nadie lo tiene abierto), abierto desde la primera, que tiene contenido: pestaña nueva.
    addBox(b->commands_, 18.0);
    check.expect(check.waitFor([&] { return !b->document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    check.blocking(QStringLiteral("guardar el segundo"), [&] { check.expect(b->writeTo(pathB), QStringLiteral("no se guardó el segundo")); });
    b->newDocument();  // suelta el bloqueo del archivo: queda vacía y sin ruta
    check.expect(!b->hasFile(pathB) && b->document_.featureCount() == 0, QStringLiteral("la segunda no quedó vacía"));
    host->selectTab(&a);
    check.blocking(QStringLiteral("abrir otro archivo desde una pestaña con contenido"), [&] { a.openFile(pathB); });
    check.settle(100);
    check.expect(host->tabCount() == 3 && host->currentIndex() == 2 && host->currentTab() != &a && host->currentTab() != b,
                 QStringLiteral("abrir otro archivo desde una pestaña con contenido debe dar una pestaña nueva (hay %1, delante la %2)")
                     .arg(host->tabCount()).arg(host->currentIndex()));
    if (host->tabCount() == 3) {
        MainWindow* c = host->tabAt(2);
        check.expect(c->hasFile(pathB) && c->document_.featureCount() == 1, QStringLiteral("la pestaña nueva no tiene el archivo abierto"));
        check.expect(host->tabLabel(2).contains(QStringLiteral("pes23-b")) && !host->tabToolTip(2).isEmpty(),
                     QStringLiteral("la pestaña no muestra el nombre del archivo y su ruta (texto «%1», ayuda «%2»)")
                         .arg(host->tabLabel(2), host->tabToolTip(2)));
        check.expect(a.hasFile(pathA), QStringLiteral("la primera perdió su archivo"));
    }

    closeExtras(a);
    a.newDocument();  // se deja la primera como estaba: sin diseño, sin ruta y sin bloqueo
    check.expect(!a.hasFile(pathA) && a.filePath().isEmpty() && a.document_.featureCount() == 0, QStringLiteral("la primera no quedó limpia"));
    RecentFiles::remove(textA);
    RecentFiles::remove(textB);
}

// (4) Con la pestaña 2 delante, un Ctrl+Z enviado de verdad deshace solo en la 2 (los atajos de la pestaña oculta no se disparan).
NUF_EXTRA_STEP(PesTabHiddenShortcuts, "Pestañas 2.4 Ctrl+Z con la pestaña 2 delante deshace solo la 2")
{
    MainWindow& a = check.window_;
    TabHost* host = hostOf(a);
    check.expect(host != nullptr, QStringLiteral("la ventana de la prueba no está dentro de un TabHost"));
    if (host == nullptr) {
        return;
    }
    PES2_TOOLS;
    check.waitIdle();
    check.expect(activate(), QStringLiteral("la ventana del anfitrión no se activó"));
    MainWindow* b = host->addTab();
    addBox(a.commands_, 30.0);
    addBox(b->commands_, 20.0);
    check.expect(check.waitFor([&] { return !a.document_.computing() && !b->document_.computing(); }, 120000),
                 QStringLiteral("el modelo no terminó de calcularse"));
    check.expect(host->currentTab() == b && a.document_.featureCount() == 1 && b->document_.featureCount() == 1,
                 QStringLiteral("no está preparado: cada pestaña debe tener una caja y la 2 estar delante"));

    press(host, Qt::Key_Z, Qt::ControlModifier);
    check.expect(check.waitFor([&] { return !a.document_.computing() && !b->document_.computing(); }, 120000),
                 QStringLiteral("el modelo no terminó de calcularse tras deshacer"));
    check.settle(200);
    check.expect(b->document_.featureCount() == 0 && a.document_.featureCount() == 1,
                 QStringLiteral("Ctrl+Z con la 2 delante debe deshacer solo en la 2 (1: %1 operaciones, 2: %2)")
                     .arg(a.document_.featureCount()).arg(b->document_.featureCount()));

    // Y al revés: con la primera delante, deshace solo en la primera.
    host->selectTab(&a);
    check.expect(activate(), QStringLiteral("la ventana del anfitrión no se activó"));
    addBox(b->commands_, 20.0);
    check.expect(check.waitFor([&] { return !b->document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    press(host, Qt::Key_Z, Qt::ControlModifier);
    check.expect(check.waitFor([&] { return !a.document_.computing() && !b->document_.computing(); }, 120000),
                 QStringLiteral("el modelo no terminó de calcularse tras deshacer"));
    check.settle(200);
    check.expect(a.document_.featureCount() == 0 && b->document_.featureCount() == 1,
                 QStringLiteral("Ctrl+Z con la 1 delante debe deshacer solo en la 1 (1: %1 operaciones, 2: %2)")
                     .arg(a.document_.featureCount()).arg(b->document_.featureCount()));

    // Se deja limpio.
    check.blocking(QStringLiteral("deshacer en la segunda"), [&] { b->commands_.undo(); });
    check.expect(check.waitFor([&] { return !b->document_.computing(); }, 120000), QStringLiteral("el modelo no terminó de calcularse"));
    closeExtras(a);
    check.expect(host->tabCount() == 1 && !a.isModified(), QStringLiteral("el paso no dejó la primera pestaña limpia y sola"));
}

// (5) Salir con dos pestañas con cambios: pregunta por cada una, poniéndola delante; «Cancelar» en la segunda deja el programa con las dos
// abiertas y sin haber descartado nada (lo contestado antes con «No guardar» no cuenta hasta que todas estén de acuerdo).
NUF_EXTRA_STEP(PesTabQuit, "Pestañas 2.5 Salir con dos pestañas con cambios: pregunta por cada una y Cancelar las deja abiertas")
{
    MainWindow& a = check.window_;
    TabHost* host = hostOf(a);
    check.expect(host != nullptr, QStringLiteral("la ventana de la prueba no está dentro de un TabHost"));
    if (host == nullptr) {
        return;
    }
    PES2_TOOLS;
    check.waitIdle();
    MainWindow* b = host->addTab();
    addBox(a.commands_, 30.0);
    addBox(b->commands_, 20.0);
    check.expect(check.waitFor([&] { return !a.document_.computing() && !b->document_.computing(); }, 120000),
                 QStringLiteral("el modelo no terminó de calcularse"));
    host->selectTab(b);  // la pregunta por la primera debe ponerla delante aunque se parta de la segunda
    check.expect(a.isModified() && b->isModified(), QStringLiteral("las dos pestañas deben tener cambios"));
    bool quit = true;
    std::size_t asked = 0;
    std::vector<int> fronts;
    {
        ModalSequence answers({QStringLiteral("No guardar"), QStringLiteral("Cancelar")}, host);
        check.blocking(QStringLiteral("Salir"), [&] { quit = host->requestQuit(); });
        asked = answers.shown();
        fronts = answers.frontTabs();
    }
    check.expect(!quit, QStringLiteral("Salir debía cancelarse y siguió adelante"));
    check.expect(asked == 2, QStringLiteral("Salir debía preguntar por cada pestaña con cambios (preguntó %1 veces)").arg(asked));
    check.expect(fronts.size() == 2 && fronts[0] == 0 && fronts[1] == 1,
                 QStringLiteral("cada pregunta debe poner delante su pestaña, en orden"));
    check.expect(host->isVisible() && host->tabCount() == 2 && host->currentTab() == b,
                 QStringLiteral("tras cancelar, el programa debe seguir con las dos pestañas y la cancelada delante"));
    check.expect(a.isModified() && b->isModified() && !a.closed_ && !b->closed_,
                 QStringLiteral("cancelar la salida no debe descartar nada de lo contestado antes"));

    check.blocking(QStringLiteral("deshacer en las dos"), [&] {
        a.commands_.undo();
        b->commands_.undo();
    });
    check.expect(check.waitFor([&] { return !a.document_.computing() && !b->document_.computing(); }, 120000),
                 QStringLiteral("el modelo no terminó de calcularse"));
    closeExtras(a);
    check.expect(host->tabCount() == 1 && !a.isModified(), QStringLiteral("el paso no dejó la primera pestaña limpia y sola"));
}

// (6) Ctrl+Tab y Ctrl+Mayús+Tab recorren las pestañas en orden (y dan la vuelta); Ctrl+AvPág y Ctrl+RePág también.
NUF_EXTRA_STEP(PesTabCycle, "Pestañas 2.6 Ctrl+Tab y Ctrl+Mayús+Tab recorren las pestañas en orden")
{
    MainWindow& a = check.window_;
    TabHost* host = hostOf(a);
    check.expect(host != nullptr, QStringLiteral("la ventana de la prueba no está dentro de un TabHost"));
    if (host == nullptr) {
        return;
    }
    PES2_TOOLS;
    check.waitIdle();
    check.expect(activate(), QStringLiteral("la ventana del anfitrión no se activó"));
    host->addTab();
    host->addTab();
    check.expect(host->tabCount() == 3, QStringLiteral("no se añadieron las dos pestañas"));
    host->selectTab(&a);
    const auto expectFront = [&](int index, const QString& after) {
        check.expect(host->currentIndex() == index,
                     QStringLiteral("%1: debía quedar delante la pestaña %2 y está la %3").arg(after).arg(index).arg(host->currentIndex()));
    };
    const Qt::KeyboardModifiers ctrl = Qt::ControlModifier;
    const Qt::KeyboardModifiers ctrlShift = Qt::ControlModifier | Qt::ShiftModifier;
    press(host, Qt::Key_Tab, ctrl);
    expectFront(1, QStringLiteral("Ctrl+Tab desde la 0"));
    press(host, Qt::Key_Tab, ctrl);
    expectFront(2, QStringLiteral("Ctrl+Tab desde la 1"));
    press(host, Qt::Key_Tab, ctrl);
    expectFront(0, QStringLiteral("Ctrl+Tab desde la última (da la vuelta)"));
    press(host, Qt::Key_Tab, ctrlShift);
    expectFront(2, QStringLiteral("Ctrl+Mayús+Tab desde la primera (da la vuelta)"));
    press(host, Qt::Key_Tab, ctrlShift);
    expectFront(1, QStringLiteral("Ctrl+Mayús+Tab desde la 2"));
    press(host, Qt::Key_PageDown, ctrl);
    expectFront(2, QStringLiteral("Ctrl+AvPág desde la 1"));
    press(host, Qt::Key_PageUp, ctrl);
    expectFront(1, QStringLiteral("Ctrl+RePág desde la 2"));
    press(host, Qt::Key_PageUp, ctrl);
    expectFront(0, QStringLiteral("Ctrl+RePág desde la 1"));

    closeExtras(a);
    check.expect(host->tabCount() == 1 && host->currentTab() == &a, QStringLiteral("el paso no dejó la primera pestaña sola y delante"));
}

// (7) R-PE2: un panel flotante de una pestaña no se queda encima de otra pestaña (es una ventana aparte: Qt no lo oculta solo).
NUF_EXTRA_STEP(PesTabFloatingDock, "Pestañas 2.7 Los paneles flotantes de una pestaña se ocultan al pasar a otra y vuelven")
{
    MainWindow& a = check.window_;
    TabHost* host = hostOf(a);
    check.expect(host != nullptr, QStringLiteral("la ventana de la prueba no está dentro de un TabHost"));
    if (host == nullptr) {
        return;
    }
    PES2_TOOLS;
    check.waitIdle();
    host->addTab();
    check.settle(300);
    MainWindow* b = host->currentTab();
    check.expect(b != nullptr && b != &a, QStringLiteral("no se abrió la segunda pestaña"));
    if (b == nullptr || b == &a) {
        closeExtras(a);
        return;
    }
    QDockWidget* dock = b->navigatorDock_;
    dock->show();
    dock->setFloating(true);
    check.settle(300);
    check.expect(dock->isFloating() && dock->isVisible(), QStringLiteral("no se pudo sacar flotando el navegador de la segunda"));
    host->selectTab(&a);
    check.settle(300);
    check.expect(!dock->isVisible(), QStringLiteral("con la primera delante, el navegador flotante de la segunda sigue a la vista"));
    host->selectTab(b);
    check.settle(300);
    check.expect(dock->isVisible() && dock->isFloating(), QStringLiteral("al volver a la segunda, su navegador flotante no reapareció"));
    dock->setFloating(false);  // la distribución de paneles es común: se deja como estaba
    check.settle(300);
    closeExtras(a);
    check.expect(host->tabCount() == 1 && host->currentTab() == &a, QStringLiteral("el paso no dejó el anfitrión con la primera pestaña sola"));
}

} // namespace nuf::app
