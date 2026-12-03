// Paso extra de la prueba de interfaz del paquete PK7 (ver InterfaceCheckExtras.hpp): arrastrar piezas siempre activo (A6).
// Los eventos del ratón no se simulan: se llama a lo mismo que el visor (el filtro canDragBody y las señales
// bodyDragStarted / bodyDragged / bodyDragFinished / bodyDragRefused), en el orden en que el visor las manda.

#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/render/Viewport.hpp>

#include <QStatusBar>

#include <cmath>

namespace nuf::app {

NUF_EXTRA_STEP(AlwaysOnBodyDrag, "Arrastrar piezas siempre activo: libre, fija, unida y clic sin mover")
{
    MainWindow& w = check.window_;
    const auto addBoxAt = [&](double x) {
        auto box = std::make_unique<document::BoxFeature>();
        box->base.origin = document::OriginPlane::XY;
        box->x = x;
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(box)));
    };
    addBoxAt(0.0);
    addBoxAt(100.0);
    check.waitIdle();
    if (w.document_.result().bodies.size() != 2) {
        check.expect(false, QStringLiteral("no hay dos cuerpos para probar"));
        return;
    }
    const std::string keyA = w.document_.result().bodies[0].key;
    const std::string keyB = w.document_.result().bodies[1].key;
    const QString qa = QString::fromStdString(keyA);
    const QString qb = QString::fromStdString(keyB);
    const auto faceFacing = [&](std::size_t body, double z) {
        const geometry::Shape& shape = w.document_.result().bodies[body].shape;
        for (int i = 0; i < shape.faceCount(); ++i) {
            if (const auto plane = shape.facePlane(i); plane && plane->normal.z * z > 0.9) {
                return shape.faceRef(i);
            }
        }
        return geometry::ElementRef{};
    };
    auto joint = std::make_unique<document::JointFeature>();
    joint->fixedFace = faceFacing(0, 1.0);
    joint->movingFace = faceFacing(1, -1.0);
    joint->type = document::JointType::Revolute;
    const document::FeatureId jointId = w.document_.nextId();
    w.commands_.push(std::make_unique<commands::AddFeature>(std::move(joint)));
    check.waitIdle();
    w.setBodiesFixed({keyA}, true);
    check.waitIdle();
    check.expect(w.document_.isFixed(keyA), QStringLiteral("el cuerpo A no quedó fijo"));
    const std::size_t features = w.document_.featureCount();

    // Sobre el cuerpo fijo: el filtro lo rechaza (el visor orbita) y al mover avisa en la barra de estado.
    check.expect(!w.canDragBody(keyA), QStringLiteral("el cuerpo fijo se puede arrastrar"));
    const geometry::Box a0 = w.document_.result().bodies[0].shape.bounds();
    emit w.viewport_->bodyDragRefused(qa);
    check.expect(w.statusBar()->currentMessage().contains(QStringLiteral("fijo")), QStringLiteral("no avisó que está fijo"));
    check.waitIdle();
    const geometry::Box a1 = w.document_.result().bodies[0].shape.bounds();
    check.expect(std::abs(a1.min.x - a0.min.x) < 1e-9 && w.document_.featureCount() == features, QStringLiteral("el cuerpo fijo se movió"));

    // Un clic sin mover: el visor no emite nada de arrastre; no cambia el documento ni queda un arrastre a medias.
    check.expect(w.canDragBody(keyB), QStringLiteral("el cuerpo libre no se puede arrastrar"));
    check.expect(!w.bodyDrag_, QStringLiteral("quedó un arrastre abierto tras un clic"));
    check.expect(w.document_.featureCount() == features, QStringLiteral("un clic cambió el documento"));

    // Sobre el libre unido: pulsar, mover y soltar gira la unión (la respeta) y un deshacer lo devuelve.
    const geometry::Box top = w.document_.result().bodies[1].shape.bounds();
    emit w.viewport_->bodyDragStarted(qb, {top.max.x, top.min.y, top.max.z});
    emit w.viewport_->bodyDragged(qb, {0.0, 6.0, 0.0}, false);
    emit w.viewport_->bodyDragFinished(qb, true);
    check.waitIdle();
    const auto* edited = dynamic_cast<const document::JointFeature*>(w.document_.findFeature(jointId));
    check.expect(edited != nullptr && std::abs(edited->angle) > 0.01, QStringLiteral("el arrastre no giró la unión"));
    check.expect(w.document_.featureCount() == features, QStringLiteral("el arrastre añadió una operación en vez de editar la unión"));
    w.commands_.undo();
    check.waitIdle();
    edited = dynamic_cast<const document::JointFeature*>(w.document_.findFeature(jointId));
    check.expect(edited != nullptr && std::abs(edited->angle) < 1e-9, QStringLiteral("un deshacer no devolvió la unión"));
    const geometry::Box a2 = w.document_.result().bodies[0].shape.bounds();
    check.expect(std::abs(a2.min.x - a0.min.x) < 1e-9, QStringLiteral("el cuerpo fijo se movió con el arrastre de la unión"));

    check.undoAll();
}

} // namespace nuf::app
