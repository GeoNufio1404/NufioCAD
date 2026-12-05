// Pasos extra de la prueba de interfaz de MD4 (ver InterfaceCheckExtras.hpp):
//  - MD4 navegador: al cambiar el documento, el árbol no se rehace: lo desplegado, lo elegido y los elementos que no cambiaron
//    (mismo objeto) se conservan;
//  - MD4 cuerpo pesado: mostrar un engranaje de 80 dientes no para la interfaz;
//  - MD4 recálculo: mientras se recalcula una pieza, ningún cuadro sale sin ella (el dibujo antiguo se ve hasta que está el nuevo).

#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"
#include "ModelPanels.hpp"

#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/render/Viewport.hpp>

#include <QApplication>
#include <QElapsedTimer>
#include <QImage>
#include <QTreeWidgetItemIterator>

#include <algorithm>
#include <cstdlib>
#include <set>

namespace nuf::app {

namespace {

// Todos los elementos del árbol del navegador.
std::set<QTreeWidgetItem*> allItems(QTreeWidget& tree)
{
    std::set<QTreeWidgetItem*> items;
    for (QTreeWidgetItemIterator it(&tree); *it; ++it) {
        items.insert(*it);
    }
    return items;
}

QTreeWidgetItem* folderNamed(QTreeWidget& tree, const QString& name)
{
    const auto found = tree.findItems(name, Qt::MatchExactly | Qt::MatchRecursive);
    return found.isEmpty() ? nullptr : found.front();
}

// Cuántos píxeles de «image» difieren del fondo «base» (la escena vacía vista con la misma cámara).
long differingPixels(const QImage& image, const QImage& base)
{
    long count = 0;
    if (image.size() != base.size()) {
        return count;
    }
    for (int y = 0; y < image.height(); y += 2) {
        for (int x = 0; x < image.width(); x += 2) {
            const QColor a = image.pixelColor(x, y);
            const QColor b = base.pixelColor(x, y);
            if (std::abs(a.red() - b.red()) + std::abs(a.green() - b.green()) + std::abs(a.blue() - b.blue()) > 40) {
                ++count;
            }
        }
    }
    return count;
}

} // namespace

NUF_EXTRA_STEP(NavigatorIncremental, "MD4 navegador: añadir una operación conserva lo desplegado, lo elegido y los elementos")
{
    MainWindow& w = check.window_;
    const auto addBox = [&](double x) {
        auto box = std::make_unique<document::BoxFeature>();
        box->base.origin = document::OriginPlane::XY;
        box->x = x;
        box->width = 10.0;
        box->depth = 10.0;
        box->height = 10.0;
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(box)));
    };
    NavigatorWidget& tree = *w.navigator_;
    check.undoAll();
    addBox(0.0);
    check.waitIdle();
    QTreeWidgetItem* sketches = folderNamed(tree, QStringLiteral("Sketches"));
    QTreeWidgetItem* bodies = folderNamed(tree, QStringLiteral("Cuerpos"));
    check.expect(sketches != nullptr && bodies != nullptr && bodies->childCount() == 1,
                 QStringLiteral("el navegador no tiene las carpetas Sketches y Cuerpos con un cuerpo"));
    if (sketches == nullptr || bodies == nullptr || bodies->childCount() != 1) {
        return;
    }
    QTreeWidgetItem* firstBody = bodies->child(0);
    check.blocking(QStringLiteral("plegar Sketches y elegir el cuerpo"), [&] {
        sketches->setExpanded(false);
        tree.clearSelection();
        firstBody->setSelected(true);
    });
    const std::set<QTreeWidgetItem*> before = allItems(tree);

    check.blocking(QStringLiteral("añadir un cuerpo"), [&] { addBox(30.0); });
    check.waitIdle();

    const std::set<QTreeWidgetItem*> after = allItems(tree);
    check.expect(after.size() == before.size() + 1,
                 QStringLiteral("el árbol debía crecer en un elemento y pasó de %1 a %2").arg(before.size()).arg(after.size()));
    check.expect(std::ranges::all_of(before, [&](QTreeWidgetItem* item) { return after.contains(item); }),
                 QStringLiteral("algún elemento que no cambió es ahora otro objeto: el árbol se rehízo entero"));
    check.expect(folderNamed(tree, QStringLiteral("Sketches")) == sketches && !sketches->isExpanded(),
                 QStringLiteral("la carpeta Sketches, que estaba plegada, se volvió a desplegar"));
    check.expect(firstBody->isSelected() && tree.selectedItems().size() == 1,
                 QStringLiteral("el cuerpo elegido dejó de estarlo al añadir otra operación"));
    check.expect(folderNamed(tree, QStringLiteral("Cuerpos")) == bodies && bodies->childCount() == 2 && bodies->child(0) == firstBody,
                 QStringLiteral("el cuerpo nuevo no está después del que ya había"));
    check.undoAll();
}

NUF_EXTRA_STEP(HeavyBodyShown, "MD4 cuerpo pesado: mostrar un engranaje de 80 dientes no para la interfaz")
{
    MainWindow& w = check.window_;
    constexpr qint64 kMaxBlockMs = 300;
    check.undoAll();
    auto gear = std::make_unique<document::GearFeature>();
    gear->base.origin = document::OriginPlane::XY;
    gear->spec.teeth = 80;
    gear->spec.module = 1.5;
    gear->spec.thickness = 20.0;
    gear->spec.helixAngle = 0.35;
    check.blocking(QStringLiteral("añadir el engranaje de 80 dientes"),
                   [&] { w.commands_.push(std::make_unique<commands::AddFeature>(std::move(gear))); });
    check.waitIdle();  // el recálculo, el mallado y el aviso de que el cuerpo está listo corren con la interfaz atendiendo eventos
    check.expect(w.document_.result().bodies.size() == 1, QStringLiteral("el engranaje no salió"));
    if (check.current_ != nullptr) {
        check.current_->detail += QStringLiteral(" la interfaz se paró como mucho %1 ms (%2)")
                                      .arg(check.current_->blockedMs)
                                      .arg(check.current_->blockedBy);
        check.expect(check.current_->blockedMs < kMaxBlockMs,
                     QStringLiteral("mostrar el engranaje paró la interfaz %1 ms (%2); el límite es %3 ms")
                         .arg(check.current_->blockedMs)
                         .arg(check.current_->blockedBy)
                         .arg(kMaxBlockMs));
    }
    check.undoAll();
}

NUF_EXTRA_STEP(RecalcNoFlash, "MD4 recálculo: mientras se recalcula, ningún cuadro sale sin la pieza")
{
    MainWindow& w = check.window_;
    render::Viewport* viewport = w.viewport_;
    check.undoAll();
    viewport->resetView();
    check.settle(100);
    const QImage empty = viewport->grabFramebuffer();  // la escena vacía con esta cámara

    auto cylinder = std::make_unique<document::CylinderFeature>();
    cylinder->base.origin = document::OriginPlane::XY;
    cylinder->diameter = 10.0;
    cylinder->height = 10.0;
    auto thread = std::make_unique<document::ThreadFeature>();
    thread->base.origin = document::OriginPlane::XY;
    thread->spec.diameter = 8.0;
    thread->spec.pitch = 1.25;
    thread->spec.length = 10.0;
    thread->operation = document::Operation::Cut;
    check.blocking(QStringLiteral("agregar el cilindro y la rosca"), [&] {
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(cylinder)));
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(thread)));
    });
    check.waitIdle();
    viewport->fitAll();
    check.settle(200);
    const long reference = differingPixels(viewport->grabFramebuffer(), empty);
    check.expect(reference > 200, QStringLiteral("la pieza no se ve de partida (%1 píxeles distintos del fondo)").arg(reference));
    if (reference <= 200) {
        check.undoAll();
        return;
    }
    const document::FeatureId cylinderId = w.document_.feature(0).id();
    long worst = reference;
    int frames = 0;
    for (const double diameter : {20.0, 10.0}) {
        auto edited = std::make_unique<document::CylinderFeature>(static_cast<const document::CylinderFeature&>(w.document_.feature(0)));
        edited->diameter = diameter;
        check.blocking(QStringLiteral("cambiar el diámetro a %1").arg(diameter),
                       [&] { w.commands_.push(std::make_unique<commands::EditFeature>(cylinderId, std::move(edited))); });
        // Un cuadro tras otro mientras dura el recálculo (y un poco más): siempre debe verse la pieza, la antigua o la nueva.
        QElapsedTimer timer;
        timer.start();
        while (w.document_.computing() || timer.elapsed() < 400) {
            check.settle(25);
            worst = std::min(worst, differingPixels(viewport->grabFramebuffer(), empty));
            ++frames;
            if (timer.elapsed() > 30000) {
                break;
            }
        }
        check.waitIdle();
    }
    if (check.current_ != nullptr) {
        check.current_->detail += QStringLiteral(" %1 cuadros; el más vacío tenía %2 de %3 píxeles de la pieza")
                                      .arg(frames).arg(worst).arg(reference);
    }
    check.expect(frames > 5, QStringLiteral("se capturaron solo %1 cuadros durante el recálculo").arg(frames));
    check.expect(worst > reference / 2,
                 QStringLiteral("hubo un cuadro casi sin la pieza durante el recálculo (%1 píxeles contra %2 de partida)")
                     .arg(worst).arg(reference));
    check.undoAll();
}

} // namespace nuf::app
