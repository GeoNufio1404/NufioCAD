// Pasos extra de la prueba de interfaz de MD4 (ver InterfaceCheckExtras.hpp):
//  - MD4 navegador: al cambiar el documento, el árbol no se rehace: lo desplegado, lo elegido y los elementos que no cambiaron
//    (mismo objeto) se conservan;
//  - MD4 cuerpo pesado: mostrar un engranaje de 80 dientes no para la interfaz;
//  - MD4 vista previa: al cambiar la vista previa de una herramienta, la anterior se ve hasta que la nueva tiene su malla.

#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"
#include "ModelPanels.hpp"

#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/geometry/Shape.hpp>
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

NUF_EXTRA_STEP(RecalcNoFlash, "MD4 vista previa: al cambiar, la anterior se sigue viendo hasta que la nueva tiene su malla")
{
    MainWindow& w = check.window_;
    render::Viewport* viewport = w.viewport_;
    check.undoAll();
    // Sólidos calculados en documentos aparte: nunca se han dibujado, así que no tienen malla (la nueva vista previa tiene que
    // esperar a la suya en segundo plano, que es cuando antes se veía la vista vacía).
    const auto solidOf = [](bool threaded) {
        document::Document scratch;
        auto cylinder = std::make_unique<document::CylinderFeature>();
        cylinder->base.origin = document::OriginPlane::XY;
        cylinder->diameter = 10.0;
        cylinder->height = 10.0;
        scratch.addFeature(std::move(cylinder));
        if (threaded) {
            auto thread = std::make_unique<document::ThreadFeature>();
            thread->base.origin = document::OriginPlane::XY;
            thread->spec.diameter = 8.0;
            thread->spec.pitch = 1.25;
            thread->spec.length = 10.0;
            thread->operation = document::Operation::Cut;
            scratch.addFeature(std::move(thread));
        }
        return scratch.result().bodies.empty() ? geometry::Shape() : scratch.result().bodies.front().shape;
    };
    const geometry::Shape light = solidOf(false);
    const geometry::Shape heavy = solidOf(true);
    check.expect(!light.isNull() && !heavy.isNull(), QStringLiteral("no se pudieron calcular los sólidos de prueba"));
    if (light.isNull() || heavy.isNull()) {
        return;
    }
    viewport->fitAll();
    check.blocking(QStringLiteral("primera vista previa"), [&] { viewport->showToolPreview(light, false); });
    QElapsedTimer timer;
    timer.start();
    while (!viewport->toolPreviewShown() && timer.elapsed() < 10000) {
        check.settle(25);
    }
    check.expect(viewport->toolPreviewShown(), QStringLiteral("la primera vista previa no llegó a verse"));
    check.blocking(QStringLiteral("cambiar la vista previa por una pesada"), [&] { viewport->showToolPreview(heavy, false); });
    // Justo después, con la malla de la nueva aún en camino: la anterior tiene que seguir en pantalla.
    const bool kept = viewport->toolPreviewShown();
    check.expect(kept, QStringLiteral("la vista previa anterior desapareció mientras se preparaba la nueva (destello vacío)"));
    timer.restart();
    check.settle(50);
    while (timer.elapsed() < 10000 && !viewport->toolPreviewShown()) {
        check.settle(25);
    }
    check.expect(viewport->toolPreviewShown(), QStringLiteral("la vista previa nueva no llegó a verse"));
    if (check.current_ != nullptr) {
        check.current_->detail += kept ? QStringLiteral(" la anterior siguió a la vista") : QStringLiteral(" hueco sin vista previa");
    }
    check.blocking(QStringLiteral("quitar la vista previa"), [&] { viewport->clearToolPreview(); });
    check.undoAll();
}

} // namespace nuf::app
