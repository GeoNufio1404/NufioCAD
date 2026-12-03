// Paso extra de la prueba de interfaz del paquete PK7 (ver InterfaceCheckExtras.hpp): arrastrar piezas siempre activo (A6).
// La primera parte manda eventos de ratón reales al visor (control positivo, Mayús, temblor menor que el umbral); el resto
// llama a lo mismo que el visor (el filtro canDragBody y las señales bodyDragStarted / bodyDragged / bodyDragFinished /
// bodyDragRefused), en el orden en que el visor las manda.

#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/render/Viewport.hpp>

#include <QApplication>
#include <QMouseEvent>
#include <QStatusBar>

#include <algorithm>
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
    // Ratón de verdad (QMouseEvent al visor) con un solo cuerpo en el centro de la vista.
    {
        addBoxAt(0.0);
        check.waitIdle();
        w.viewport_->fitAll();
        check.settle(300);
        int started = 0;
        const auto link = QObject::connect(w.viewport_, &render::Viewport::bodyDragStarted, w.viewport_,
                                           [&](const QString&, const sketch::Vec3&) { ++started; });
        QPointF centre(w.viewport_->width() / 2.0, w.viewport_->height() / 2.0);
        const auto send = [&](QEvent::Type type, const QPointF& at, Qt::MouseButtons buttons, Qt::KeyboardModifiers mods) {
            QMouseEvent event(type, at, w.viewport_->mapToGlobal(at), Qt::LeftButton,
                              type == QEvent::MouseButtonRelease ? Qt::NoButton : buttons, mods);
            QApplication::sendEvent(w.viewport_, &event);
        };
        const std::size_t features0 = w.document_.featureCount();
        const double far = QApplication::startDragDistance() * 4.0 + 10.0;
        // Control positivo: pulsar y mover bien lejos arrastra. El centro de la vista puede caer sobre los ejes o planos de
        // origen, así que se prueban unos puntos alrededor hasta que uno agarre el cuerpo; si ninguno lo agarra, el paso falla
        // (sin control positivo, lo de Mayús y el umbral no probaría nada).
        const QPointF middle = centre;
        const double step = std::min(w.viewport_->width(), w.viewport_->height()) / 12.0;
        bool hit = false;
        for (const QPointF offset : {QPointF(0, 0), QPointF(step, 0), QPointF(-step, 0), QPointF(0, step), QPointF(0, -step),
                                     QPointF(step, step), QPointF(-step, -step), QPointF(step, -step), QPointF(-step, step)}) {
            started = 0;
            const QPointF at = middle + offset;
            send(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::NoModifier);
            send(QEvent::MouseMove, at + QPointF(far, 0), Qt::LeftButton, Qt::NoModifier);
            hit = started == 1;
            send(QEvent::MouseButtonRelease, at + QPointF(far, 0), Qt::LeftButton, Qt::NoModifier);
            check.waitIdle();
            while (w.document_.featureCount() > features0) {
                w.commands_.undo();
            }
            check.waitIdle();
            if (hit) {
                centre = at;
                break;
            }
        }
        check.expect(hit, QStringLiteral("el ratón simulado no agarró el cuerpo en ningún punto cerca del centro de la vista"));
        if (hit) {
            started = 0;
            // Mayús al pulsar: no se arrastra (lo de OpenCASCADE, el rectángulo de selección).
            send(QEvent::MouseButtonPress, centre, Qt::LeftButton, Qt::ShiftModifier);
            send(QEvent::MouseMove, centre + QPointF(far, 0), Qt::LeftButton, Qt::ShiftModifier);
            send(QEvent::MouseButtonRelease, centre + QPointF(far, 0), Qt::LeftButton, Qt::ShiftModifier);
            check.expect(started == 0, QStringLiteral("con Mayús se agarró el cuerpo"));
            // Un movimiento menor que el umbral: no se arrastra y es un clic que selecciona.
            w.viewport_->clearModelSelection();
            send(QEvent::MouseButtonPress, centre, Qt::LeftButton, Qt::NoModifier);
            send(QEvent::MouseMove, centre + QPointF(1, 1), Qt::LeftButton, Qt::NoModifier);
            send(QEvent::MouseButtonRelease, centre + QPointF(1, 1), Qt::LeftButton, Qt::NoModifier);
            check.waitIdle();
            check.expect(started == 0, QStringLiteral("un temblor menor que el umbral arrastró el cuerpo"));
            check.expect(!w.viewport_->modelSelection().faces.empty(), QStringLiteral("el clic sin mover no seleccionó la cara"));
            check.expect(w.document_.featureCount() == features0 && !w.bodyDrag_,
                         QStringLiteral("el clic sin mover creó una operación o dejó un arrastre abierto"));
        }
        QObject::disconnect(link);
        w.viewport_->clearModelSelection();
        check.undoAll();
    }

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


    // Arrastre libre de un cuerpo suelto (sin unión): se crea un Mover y un deshacer lo quita.
    addBoxAt(300.0);
    check.waitIdle();
    const std::size_t beforeFree = w.document_.featureCount();
    const std::string keyC = w.document_.result().bodies.back().key;
    check.expect(w.canDragBody(keyC), QStringLiteral("el cuerpo suelto no se puede arrastrar"));
    emit w.viewport_->bodyDragStarted(QString::fromStdString(keyC), {300.0, 5.0, 5.0});
    emit w.viewport_->bodyDragged(QString::fromStdString(keyC), {20.0, 7.0, 0.0}, false);
    emit w.viewport_->bodyDragFinished(QString::fromStdString(keyC), true);
    check.waitIdle();
    check.expect(w.document_.featureCount() == beforeFree + 1, QStringLiteral("el arrastre libre no creó un Mover"));
    w.commands_.undo();
    check.waitIdle();
    check.expect(w.document_.featureCount() == beforeFree, QStringLiteral("un deshacer no quitó el Mover"));
    check.undoAll();
}

} // namespace nuf::app
