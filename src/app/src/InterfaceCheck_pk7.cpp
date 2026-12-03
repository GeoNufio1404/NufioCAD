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
#include <optional>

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
            // Como con un ratón de verdad, el puntero pasa antes por encima (OpenCASCADE elige lo que selecciona al pasar por
            // encima; sin este movimiento, el clic dependía de dónde había quedado el puntero en los pasos anteriores).
            {
                QMouseEvent hover(QEvent::MouseMove, centre + QPointF(3, 3), w.viewport_->mapToGlobal(centre + QPointF(3, 3)),
                                  Qt::NoButton, Qt::NoButton, Qt::NoModifier);
                QApplication::sendEvent(w.viewport_, &hover);
                QMouseEvent over(QEvent::MouseMove, centre, w.viewport_->mapToGlobal(centre), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
                QApplication::sendEvent(w.viewport_, &over);
                check.settle(100);
            }
            send(QEvent::MouseButtonPress, centre, Qt::LeftButton, Qt::NoModifier);
            send(QEvent::MouseMove, centre + QPointF(1, 1), Qt::LeftButton, Qt::NoModifier);
            send(QEvent::MouseButtonRelease, centre + QPointF(1, 1), Qt::LeftButton, Qt::NoModifier);
            check.waitIdle();
            check.settle(200);  // OpenCASCADE aplica la selección del clic al redibujar
            check.expect(started == 0, QStringLiteral("un temblor menor que el umbral arrastró el cuerpo"));
            // Cara o arista: según dónde caiga el punto, un clic selecciona una u otra (las dos son «seleccionar»).
            check.expect(!w.viewport_->modelSelection().empty(), QStringLiteral("el clic sin mover no seleccionó nada"));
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

// «Dejar caer al plano XY» y altura con Mayús (PK7c), con QMouseEvent reales al visor: una caja elevada.
NUF_EXTRA_STEP(DropToPlaneDrag, "Arrastrar: Dejar caer al plano XY, altura conservada y Mayús durante el arrastre")
{
    MainWindow& w = check.window_;
    const bool before = w.dropToPlane_;
    const auto box = [&] { return w.document_.result().bodies.front().shape.bounds(); };
    {
        auto b = std::make_unique<document::BoxFeature>();
        b->base.origin = document::OriginPlane::XY;
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(b)));
        check.waitIdle();
        auto up = std::make_unique<document::MoveFeature>();
        up->body = w.document_.result().bodies.front().key;
        up->translation = {0.0, 0.0, 30.0};
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(up)));
        check.waitIdle();
    }
    const geometry::Box start = box();
    check.expect(std::abs(start.min.z - 30.0) < 1e-3, QStringLiteral("la caja de partida no quedó elevada a 30 mm"));
    w.viewport_->fitAll();
    check.settle(300);
    const std::size_t features0 = w.document_.featureCount();
    const auto send = [&](QEvent::Type type, const QPointF& at, Qt::KeyboardModifiers mods) {
        QMouseEvent event(type, at, w.viewport_->mapToGlobal(at), Qt::LeftButton,
                          type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::MouseButtons(Qt::LeftButton), mods);
        QApplication::sendEvent(w.viewport_, &event);
    };
    const QPointF middle(w.viewport_->width() / 2.0, w.viewport_->height() / 2.0);
    const double far = QApplication::startDragDistance() * 4.0 + 10.0;
    const double step = std::min(w.viewport_->width(), w.viewport_->height()) / 12.0;
    // El punto donde el ratón agarra la caja: se prueba alrededor del centro (puede caer sobre ejes o planos de origen).
    std::optional<QPointF> grabAt;
    for (const QPointF offset : {QPointF(0, 0), QPointF(step, 0), QPointF(-step, 0), QPointF(0, step), QPointF(0, -step),
                                 QPointF(step, step), QPointF(-step, -step), QPointF(step, -step), QPointF(-step, step)}) {
        bool started = false;
        const auto link = QObject::connect(w.viewport_, &render::Viewport::bodyDragStarted, w.viewport_,
                                           [&](const QString&, const sketch::Vec3&) { started = true; });
        send(QEvent::MouseButtonPress, middle + offset, Qt::NoModifier);
        send(QEvent::MouseMove, middle + offset + QPointF(far, 0), Qt::NoModifier);
        send(QEvent::MouseButtonRelease, middle + offset + QPointF(far, 0), Qt::NoModifier);
        QObject::disconnect(link);
        check.waitIdle();
        while (w.document_.featureCount() > features0) {
            w.commands_.undo();
        }
        check.waitIdle();
        if (started) {
            grabAt = middle + offset;
            break;
        }
    }
    check.expect(grabAt.has_value(), QStringLiteral("el ratón simulado no agarró la caja elevada"));
    if (grabAt) {
        const QPointF at = *grabAt;
        // 1) Dejar caer encendido: x/y cambian y la base queda en z = 0, todo en un solo paso de deshacer.
        w.dropToPlane_ = true;
        send(QEvent::MouseButtonPress, at, Qt::NoModifier);
        send(QEvent::MouseMove, at + QPointF(far, 0), Qt::NoModifier);
        send(QEvent::MouseMove, at + QPointF(far, far / 2), Qt::NoModifier);
        send(QEvent::MouseButtonRelease, at + QPointF(far, far / 2), Qt::NoModifier);
        check.waitIdle();
        const geometry::Box dropped = box();
        check.expect(std::abs(dropped.min.z) < 1e-3, QStringLiteral("con Dejar caer la base no quedó en z = 0 (z = %1)").arg(dropped.min.z));
        check.expect(std::abs(dropped.min.x - start.min.x) + std::abs(dropped.min.y - start.min.y) > 1e-3,
                     QStringLiteral("con Dejar caer la caja no se movió en X/Y"));
        check.expect(w.document_.featureCount() == features0 + 1, QStringLiteral("el arrastre no fue una sola operación"));
        w.commands_.undo();
        check.waitIdle();
        check.expect(std::abs(box().min.z - 30.0) < 1e-3, QStringLiteral("un deshacer no devolvió la caja a su altura"));

        // 2) Apagado: x/y cambian y la altura se conserva.
        w.dropToPlane_ = false;
        send(QEvent::MouseButtonPress, at, Qt::NoModifier);
        send(QEvent::MouseMove, at + QPointF(far, 0), Qt::NoModifier);
        send(QEvent::MouseMove, at + QPointF(far, far / 2), Qt::NoModifier);
        send(QEvent::MouseButtonRelease, at + QPointF(far, far / 2), Qt::NoModifier);
        check.waitIdle();
        const geometry::Box kept = box();
        check.expect(std::abs(kept.min.z - 30.0) < 1e-3, QStringLiteral("apagado Dejar caer la altura cambió (z = %1)").arg(kept.min.z));
        check.expect(std::abs(kept.min.x - start.min.x) + std::abs(kept.min.y - start.min.y) > 1e-3,
                     QStringLiteral("apagado Dejar caer la caja no se movió en X/Y"));
        w.commands_.undo();
        check.waitIdle();

        // 3) Apagado y Mayús durante el arrastre: de ahí en adelante solo cambia z (x/y quedan donde estaban).
        send(QEvent::MouseButtonPress, at, Qt::NoModifier);
        send(QEvent::MouseMove, at + QPointF(far, 0), Qt::NoModifier);
        const sketch::Vec3 flat = w.bodyDrag_ ? w.bodyDrag_->translation : sketch::Vec3{};
        check.expect(w.bodyDrag_ != nullptr, QStringLiteral("no empezó el arrastre con Dejar caer apagado"));
        send(QEvent::MouseMove, at + QPointF(far, far), Qt::ShiftModifier);
        send(QEvent::MouseMove, at + QPointF(far, 2 * far), Qt::ShiftModifier);
        const sketch::Vec3 lifted = w.bodyDrag_ ? w.bodyDrag_->translation : sketch::Vec3{};
        send(QEvent::MouseButtonRelease, at + QPointF(far, 2 * far), Qt::ShiftModifier);
        check.waitIdle();
        check.expect(std::abs(lifted.x - flat.x) < 1e-6 && std::abs(lifted.y - flat.y) < 1e-6,
                     QStringLiteral("con Mayús cambió X/Y (de %1,%2 a %3,%4)").arg(flat.x).arg(flat.y).arg(lifted.x).arg(lifted.y));
        check.expect(std::abs(lifted.z) > 1e-3, QStringLiteral("con Mayús no cambió la altura"));
        check.expect(std::abs(box().min.z - 30.0 - lifted.z) < 1e-3, QStringLiteral("la altura final no es la del arrastre"));
        w.commands_.undo();
        check.waitIdle();

        // 3b) Lo mismo mirando desde arriba (el eje Z apunta a la pantalla): subir el ratón con Mayús sube la pieza.
        const render::Viewport::CameraState iso = w.viewport_->cameraState();
        {
            render::Viewport::CameraState top = iso;
            const double dx = iso.eye[0] - iso.center[0], dy = iso.eye[1] - iso.center[1], dz = iso.eye[2] - iso.center[2];
            const double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
            top.eye = {iso.center[0], iso.center[1], iso.center[2] + distance};
            top.up = {0.0, 1.0, 0.0};
            w.viewport_->setCameraState(top);
        }
        check.settle(200);
        {
            std::optional<QPointF> topGrab;
            for (const QPointF offset : {QPointF(0, 0), QPointF(step, 0), QPointF(-step, 0), QPointF(0, step), QPointF(0, -step)}) {
                send(QEvent::MouseButtonPress, middle + offset, Qt::NoModifier);
                send(QEvent::MouseMove, middle + offset + QPointF(far, 0), Qt::NoModifier);
                if (w.bodyDrag_) {
                    topGrab = middle + offset;
                    const sketch::Vec3 flatTop = w.bodyDrag_->translation;
                    send(QEvent::MouseMove, middle + offset + QPointF(far, -far), Qt::ShiftModifier);
                    send(QEvent::MouseMove, middle + offset + QPointF(far, -2 * far), Qt::ShiftModifier);
                    const sketch::Vec3 liftedTop = w.bodyDrag_ ? w.bodyDrag_->translation : sketch::Vec3{};
                    check.expect(liftedTop.z - flatTop.z > 1e-3,
                                 QStringLiteral("desde arriba, Mayús y subir el ratón no subió la pieza (z %1 → %2)").arg(flatTop.z).arg(liftedTop.z));
                }
                send(QEvent::MouseButtonRelease, middle + offset + QPointF(far, -2 * far), Qt::ShiftModifier);
                check.waitIdle();
                while (w.document_.featureCount() > features0) {
                    w.commands_.undo();
                }
                check.waitIdle();
                if (topGrab) {
                    break;
                }
            }
            check.expect(topGrab.has_value(), QStringLiteral("desde arriba, el ratón simulado no agarró la caja"));
        }
        w.viewport_->setCameraState(iso);
        check.settle(200);

        // 4) Encendido, Mayús no cambia la altura: la base sigue en z = 0.
        w.dropToPlane_ = true;
        send(QEvent::MouseButtonPress, at, Qt::NoModifier);
        send(QEvent::MouseMove, at + QPointF(far, 0), Qt::NoModifier);
        send(QEvent::MouseMove, at + QPointF(far, far), Qt::ShiftModifier);
        send(QEvent::MouseButtonRelease, at + QPointF(far, far), Qt::ShiftModifier);
        check.waitIdle();
        check.expect(std::abs(box().min.z) < 1e-3, QStringLiteral("con Dejar caer, Mayús cambió la altura"));
        w.commands_.undo();
        check.waitIdle();

        // 5) Alt al pulsar (PK12): desde el primer movimiento solo cambia z (x/y quietos), con Dejar caer apagado y encendido;
        //    un deshacer devuelve la caja.
        for (const bool drop : {false, true}) {
            w.dropToPlane_ = drop;
            const double baseZ = drop ? -30.0 : 0.0;  // con Dejar caer la traslación parte de la caída al plano
            send(QEvent::MouseButtonPress, at, Qt::AltModifier);
            send(QEvent::MouseMove, at + QPointF(far, 0), Qt::AltModifier);
            check.expect(w.bodyDrag_ != nullptr, QStringLiteral("con Alt no empezó el arrastre (Dejar caer %1)").arg(drop));
            send(QEvent::MouseMove, at + QPointF(far, -far), Qt::AltModifier);
            send(QEvent::MouseMove, at + QPointF(far, -2 * far), Qt::AltModifier);
            const sketch::Vec3 t = w.bodyDrag_ ? w.bodyDrag_->translation : sketch::Vec3{};
            send(QEvent::MouseButtonRelease, at + QPointF(far, -2 * far), Qt::AltModifier);
            check.waitIdle();
            check.expect(std::abs(t.x) < 1e-6 && std::abs(t.y) < 1e-6,
                         QStringLiteral("con Alt (Dejar caer %1) cambió X/Y (%2, %3)").arg(drop).arg(t.x).arg(t.y));
            check.expect(std::abs(t.z - baseZ) > 1e-3, QStringLiteral("con Alt (Dejar caer %1) no cambió la altura (z %2)").arg(drop).arg(t.z));
            check.expect(w.document_.featureCount() == features0 + 1, QStringLiteral("el arrastre con Alt no fue una sola operación"));
            w.commands_.undo();
            check.waitIdle();
            check.expect(std::abs(box().min.z - 30.0) < 1e-3 && w.document_.featureCount() == features0,
                         QStringLiteral("un deshacer no devolvió la caja tras el arrastre con Alt (Dejar caer %1)").arg(drop));
        }
    }
    w.dropToPlane_ = before;
    w.viewport_->clearModelSelection();
    check.undoAll();
}

} // namespace nuf::app
