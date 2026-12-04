// Pasos extra de la prueba de interfaz de MD2 (ver InterfaceCheckExtras.hpp):
//  - el gizmo de Mover y Girar conserva su tamaño en pantalla al hacer zoom, no desaparece y su arrastre mide lo mismo a
//    cualquier zoom;
//  - al arrastrar una flecha de Mover, el cuerpo se pega a las caras y a la caja de otros cuerpos (con «softblock», y Alt lo
//    desactiva).

#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/render/Viewport.hpp>

#include <QApplication>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QImage>
#include <QMouseEvent>
#include <QPushButton>
#include <QStatusBar>

#include <algorithm>
#include <cmath>
#include <optional>

namespace nuf::app {

namespace {

// Lo que se ve de la flecha X del gizmo: cuántos píxeles rojos hay cerca de su eje y hasta dónde llega a lo largo de él desde su centro (px lógicos).
struct ArrowSeen {
    long red = 0;
    double length = 0.0;
};

ArrowSeen seeArrowX(render::Viewport& viewport, const sketch::Vec3& center)
{
    ArrowSeen seen;
    const auto p0 = viewport.worldToPixel(center);
    const auto p1 = viewport.worldToPixel({center.x + 100.0, center.y, center.z});
    if (!p0 || !p1) {
        return seen;
    }
    const QImage image = viewport.grabFramebuffer();
    const double ratio = double(image.width()) / std::max(1, viewport.width());
    const QPointF axis = *p1 - *p0;
    const double norm = std::hypot(axis.x(), axis.y());
    if (norm < 1e-6) {
        return seen;
    }
    const QPointF u = axis / norm;
    double high = -1e30;
    for (int py = 0; py < image.height(); ++py) {
        for (int px = 0; px < image.width(); ++px) {
            const QColor c = image.pixelColor(px, py);
            if (!(c.red() > 190 && c.green() < 110 && c.blue() < 120)) {
                continue;
            }
            const QPointF d = QPointF(px / ratio, py / ratio) - *p0;
            const double along = d.x() * u.x() + d.y() * u.y();
            const double across = std::abs(d.x() * -u.y() + d.y() * u.x());
            if (across > 10.0 || along < -6.0 || along > 160.0) {
                continue;  // solo lo que está junto al eje de la flecha (las líneas de los ejes del origen quedan fuera)
            }
            ++seen.red;
            high = std::max(high, along);
        }
    }
    // Hasta dónde llega la punta desde el centro (el arranque del eje puede quedar tapado por la flecha de medida del cuadro X).
    seen.length = seen.red > 0 ? high + 1.0 : 0.0;
    return seen;
}

} // namespace

NUF_EXTRA_STEP(GizmoConstantSize, "Gizmo de Mover: tamaño constante al hacer zoom, sin desaparecer, y arrastre correcto a cada zoom")
{
    MainWindow& w = check.window_;
    render::Viewport* viewport = w.viewport_;
    const auto addBox = [&](double x, double size) {
        auto box = std::make_unique<document::BoxFeature>();
        box->base.origin = document::OriginPlane::XY;
        box->x = x;
        box->width = size;
        box->depth = size;
        box->height = size;
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(box)));
    };
    const auto fieldOf = [](FeatureTool* tool, const char* key) -> QDoubleSpinBox* {
        for (const auto& [name, field] : tool->fields_) {
            if (name == key) {
                return field;
            }
        }
        return nullptr;
    };
    addBox(0.0, 40.0);
    check.waitIdle();
    check.blocking(QStringLiteral("abrir Mover"), [&] { w.moveAction_->trigger(); });
    check.waitIdle();
    auto* tool = dynamic_cast<MoveTool*>(w.tool_.get());
    check.expect(tool != nullptr, QStringLiteral("no se abrió Mover"));
    if (tool == nullptr) {
        return;
    }
    QDoubleSpinBox* xBox = fieldOf(tool, "x");
    check.expect(xBox != nullptr, QStringLiteral("Mover no tiene el cuadro X"));
    if (xBox == nullptr) {
        return;
    }
    // Vista estándar: un paso anterior puede dejar la cámara desde arriba (los anillos X e Y se ven de canto y no se cuentan).
    check.blocking(QStringLiteral("vista estándar"), [&] { viewport->resetView(); });
    viewport->fitAll();
    check.settle(1300);  // con el gizmo rehecho por zoom, vuelve tras 900 ms; con el de tamaño constante ya estaba
    const sketch::Vec3 home{20.0, 20.0, 20.0};  // el centro de la caja: de ahí salen las flechas
    const auto center = [&] { return sketch::Vec3{home.x + xBox->value(), home.y, home.z}; };
    const render::Viewport::CameraState base = viewport->cameraState();
    const ArrowSeen first = seeArrowX(*viewport, center());
    check.expect(first.red > 80 && first.length > 30.0,
                 QStringLiteral("la flecha X no se ve de partida (%1 px rojos, mide %2 px)").arg(first.red).arg(first.length));
    QString detail = QStringLiteral(" flecha de partida %1 px").arg(first.length, 0, 'f', 1);

    const auto send = [&](QEvent::Type type, const QPointF& at) {
        QMouseEvent event(type, at, viewport->mapToGlobal(at), Qt::LeftButton,
                          type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::MouseButtons(Qt::LeftButton), Qt::NoModifier);
        QApplication::sendEvent(viewport, &event);
    };
    // Zoom ×2 (la escala de la cámara a la mitad), ×1 y ×0,5.
    for (const double factor : {0.5, 1.0, 2.0}) {
        render::Viewport::CameraState state = base;
        state.scale = base.scale * factor;
        check.blocking(QStringLiteral("zoom"), [&] { viewport->setCameraState(state); });
        // «Justo después»: dos cuadros, nada de esperar los 900 ms con los que el gizmo antiguo volvía a aparecer.
        viewport->grabFramebuffer();
        const ArrowSeen now = seeArrowX(*viewport, center());
        check.expect(now.red > 80, QStringLiteral("zoom ×%1: el gizmo no se ve justo después del zoom (%2 px rojos)").arg(1.0 / factor).arg(now.red));
        const double ratio = first.length > 0.0 ? now.length / first.length : 0.0;
        check.expect(std::abs(ratio - 1.0) < 0.05,
                     QStringLiteral("zoom ×%1: la flecha cambió de tamaño en pantalla (%2 px contra %3 px)")
                         .arg(1.0 / factor).arg(now.length, 0, 'f', 1).arg(first.length, 0, 'f', 1));
        detail += QStringLiteral(" ×%1: %2 px").arg(1.0 / factor).arg(now.length, 0, 'f', 1);
        if (now.red <= 80) {
            continue;
        }
        // Agarrar la flecha con el ratón y arrastrarla 60 px a lo largo de su eje: debe mover lo que esos píxeles valen.
        const sketch::Vec3 c = center();
        const auto p0 = viewport->worldToPixel(c);
        const auto p1 = viewport->worldToPixel({c.x + 100.0, c.y, c.z});
        if (!p0 || !p1) {
            check.expect(false, QStringLiteral("no se pudo proyectar el eje X"));
            continue;
        }
        const QPointF axis = *p1 - *p0;
        const double pixelsPerMm = std::hypot(axis.x(), axis.y()) / 100.0;
        const QPointF u = axis / std::hypot(axis.x(), axis.y());
        const QPointF grab = *p0 + u * (0.4 * now.length);
        bool pressed = false;
        const auto link = QObject::connect(viewport, &render::Viewport::gizmoPressed, viewport, [&](int) { pressed = true; });
        const double x0 = xBox->value();
        check.blocking(QStringLiteral("agarrar la flecha"), [&] { send(QEvent::MouseButtonPress, grab); });
        QObject::disconnect(link);
        check.expect(pressed, QStringLiteral("zoom ×%1: el clic sobre la flecha no la agarró").arg(1.0 / factor));
        if (pressed) {
            for (int i = 1; i <= 6; ++i) {
                check.blocking(QStringLiteral("arrastrar"), [&] { send(QEvent::MouseMove, grab + u * (10.0 * i)); });
                check.settle(30);
            }
            check.blocking(QStringLiteral("soltar"), [&] { send(QEvent::MouseButtonRelease, grab + u * 60.0); });
            check.waitIdle();
            const double moved = xBox->value() - x0;
            const double expected = 60.0 / pixelsPerMm;
            check.expect(std::abs(moved - expected) <= 0.01 * std::abs(expected) + 0.02,
                         QStringLiteral("zoom ×%1: el arrastre movió %2 mm y se esperaban %3 mm").arg(1.0 / factor).arg(moved).arg(expected));
            detail += QStringLiteral(" (arrastre %1/%2 mm)").arg(moved, 0, 'f', 2).arg(expected, 0, 'f', 2);
        }
        check.settle(200);
    }
    // Los anillos de Girar también se quedan al hacer zoom: se ven los tres justo después de acercar.
    // Los tres arrastres dejan la caja ~400 px a la derecha al acercar ×2: con una vista estrecha los anillos saldrían de la pantalla.
    check.blocking(QStringLiteral("volver X a 0"), [&] { xBox->setValue(0.0); });
    check.waitIdle();
    if (QPushButton* turn = check.button(QStringLiteral("Girar"))) {
        turn->click();
        check.waitIdle();
        render::Viewport::CameraState state = base;
        state.scale = base.scale * 0.5;
        check.blocking(QStringLiteral("zoom"), [&] { viewport->setCameraState(state); });
        viewport->grabFramebuffer();
        const QImage image = viewport->grabFramebuffer();
        long red = 0, green = 0, blue = 0;
        for (int py = 0; py < image.height(); ++py) {
            for (int px = 0; px < image.width(); ++px) {
                const QColor c = image.pixelColor(px, py);
                red += c.red() > 190 && c.green() < 110 && c.blue() < 120;
                green += c.green() > 160 && c.red() < 110 && c.blue() < 150 && c.green() - c.blue() > 50;
                blue += c.blue() > 200 && c.red() < 120 && c.green() > 100 && c.green() < 180;
            }
        }
        check.expect(red > 80 && green > 80 && blue > 80,
                     QStringLiteral("los anillos no se ven justo después del zoom (rojo %1, verde %2, azul %3)").arg(red).arg(green).arg(blue));
        detail += QStringLiteral(" anillos %1/%2/%3").arg(red).arg(green).arg(blue);
    }
    if (check.current_ != nullptr) {
        check.current_->detail += detail;
    }
    check.blocking(QStringLiteral("cancelar Mover"), [&] { w.finishTool(false); });
    check.undoAll();
}

NUF_EXTRA_STEP(MoveSnapsToBodies, "Mover: la flecha se pega a la cara de otro cuerpo (softblock, Alt lo desactiva) y dice a qué")
{
    MainWindow& w = check.window_;
    render::Viewport* viewport = w.viewport_;
    const auto addBox = [&](double x, double size) {
        auto box = std::make_unique<document::BoxFeature>();
        box->base.origin = document::OriginPlane::XY;
        box->x = x;
        box->width = size;
        box->depth = size;
        box->height = size;
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(box)));
    };
    const auto fieldOf = [](FeatureTool* tool, const char* key) -> QDoubleSpinBox* {
        for (const auto& [name, field] : tool->fields_) {
            if (name == key) {
                return field;
            }
        }
        return nullptr;
    };
    addBox(0.0, 40.0);   // Cuerpo 1: x de 0 a 40
    addBox(100.0, 40.0); // Cuerpo 2: x de 100 a 140
    check.waitIdle();
    check.expect(w.document_.result().bodies.size() == 2, QStringLiteral("no hay dos cuerpos"));
    if (w.document_.result().bodies.size() != 2) {
        check.undoAll();
        return;
    }
    viewport->fitAll();
    check.settle(300);
    const auto firstBody = [&] { return w.document_.result().bodies.front().shape.tightBounds(); };
    MoveTool* tool = nullptr;
    QDoubleSpinBox* xBox = nullptr;
    const auto openMove = [&] {
        check.blocking(QStringLiteral("abrir Mover"), [&] { w.moveAction_->trigger(); });
        check.waitIdle();
        tool = dynamic_cast<MoveTool*>(w.tool_.get());
        check.expect(tool != nullptr, QStringLiteral("no se abrió Mover"));
        xBox = tool != nullptr ? fieldOf(tool, "x") : nullptr;
        return xBox != nullptr;
    };
    if (!openMove()) {
        check.undoAll();
        return;
    }
    const double pixel = viewport->sketchPixelSize();  // mm por píxel
    const double gap = 60.0;                           // lo que separa las cajas en X (de 40 a 100)
    const auto message = [&] { return w.statusBar()->currentMessage(); };
    const auto begin = [&](std::optional<Qt::KeyboardModifiers> modifiers) {
        tool->modifiersForTest_ = modifiers;
        xBox->setValue(0.0);
        check.waitIdle();
        emit viewport->gizmoPressed(0);
    };
    const auto end = [&] {
        emit viewport->gizmoReleased(0);
        check.waitIdle();
        tool->modifiersForTest_.reset();
    };

    // 1) A 3 px de tocar la otra caja: salta a coincidir y lo dice.
    begin(std::nullopt);
    emit viewport->gizmoDragged(0, gap - 3.0 * pixel);
    const QString said = message();
    check.expect(std::abs(xBox->value() - gap) < 1e-6,
                 QStringLiteral("a 3 px de la otra caja no se pegó (X = %1, debía ser %2)").arg(xBox->value(), 0, 'f', 6).arg(gap));
    check.expect(said.contains(QStringLiteral("pegado")) && said.contains(QStringLiteral("Caja 2")),
                 QStringLiteral("la barra de estado no dice a qué se pegó: «%1»").arg(said));
    end();
    // Al aceptar, el cuerpo queda con su cara exactamente sobre la de la otra caja.
    check.blocking(QStringLiteral("aceptar Mover"), [&] { w.finishTool(true); });
    check.waitIdle();
    const double face = firstBody().max.x;
    check.expect(std::abs(face - 100.0) < 1e-6, QStringLiteral("al soltar, la cara no coincide con la de la otra caja (x = %1)").arg(face, 0, 'f', 6));
    w.commands_.undo();
    check.waitIdle();
    if (!openMove()) {
        check.undoAll();
        return;
    }

    // 2) «Softblock»: ya pegada, se queda aunque el cursor se aleje un poco, y se suelta cuando se aleja mucho.
    begin(std::nullopt);
    emit viewport->gizmoDragged(0, gap - 3.0 * pixel);
    emit viewport->gizmoDragged(0, gap - 12.0 * pixel);
    check.expect(std::abs(xBox->value() - gap) < 1e-6, QStringLiteral("el softblock no la sostuvo a 12 px (X = %1)").arg(xBox->value()));
    emit viewport->gizmoDragged(0, gap - 40.0 * pixel);
    check.expect(std::abs(xBox->value() - (gap - 40.0 * pixel)) < 0.01 + 1e-9,
                 QStringLiteral("a 40 px no se soltó (X = %1)").arg(xBox->value()));
    end();

    // 3) Lejos (20 px, sin haber estado pegada): el movimiento es libre.
    begin(std::nullopt);
    emit viewport->gizmoDragged(0, gap - 20.0 * pixel);
    check.expect(std::abs(xBox->value() - (gap - 20.0 * pixel)) < 0.01 + 1e-9, QStringLiteral("a 20 px se pegó (X = %1)").arg(xBox->value()));
    end();

    // 4) Con Alt no se pega: queda donde se soltó.
    begin(Qt::AltModifier);
    emit viewport->gizmoDragged(0, gap - 3.0 * pixel);
    check.expect(std::abs(xBox->value() - (gap - 3.0 * pixel)) < 0.01 + 1e-9,
                 QStringLiteral("con Alt se pegó de todos modos (X = %1)").arg(xBox->value()));
    check.expect(!message().contains(QStringLiteral("pegado")), QStringLiteral("con Alt la barra dice que se pegó: «%1»").arg(message()));
    const double dropped = xBox->value();
    end();
    check.blocking(QStringLiteral("aceptar Mover"), [&] { w.finishTool(true); });
    check.waitIdle();
    const double freeFace = firstBody().max.x;
    check.expect(std::abs(freeFace - (40.0 + dropped)) < 1e-6 && std::abs(freeFace - 100.0) > 0.01,
                 QStringLiteral("con Alt la cara no quedó donde se soltó (x = %1)").arg(freeFace));
    w.commands_.undo();
    check.waitIdle();
    if (!openMove()) {
        check.undoAll();
        return;
    }

    // 5) Lo que cuesta un paso del arrastre con el ajuste puesto.
    begin(std::nullopt);
    QElapsedTimer timer;
    timer.start();
    constexpr int kSteps = 100;
    for (int i = 0; i < kSteps; ++i) {
        emit viewport->gizmoDragged(0, gap * (0.5 + 0.5 * double(i) / kSteps));
    }
    const double perStep = double(timer.nsecsElapsed()) / 1e6 / kSteps;
    end();
    check.expect(perStep < 16.0, QStringLiteral("un paso del arrastre tardó %1 ms de media").arg(perStep, 0, 'f', 2));
    if (check.current_ != nullptr) {
        check.current_->detail += QStringLiteral(" paso de arrastre %1 ms").arg(perStep, 0, 'f', 2);
    }
    check.blocking(QStringLiteral("cancelar Mover"), [&] { w.finishTool(false); });
    check.undoAll();
}

NUF_EXTRA_STEP(MoveSnapExactValue, "Mover: el ajuste guarda el valor exacto (4 decimales), también al reabrir la operación")
{
    MainWindow& w = check.window_;
    render::Viewport* viewport = w.viewport_;
    const auto addBox = [&](double x, double size) {
        auto box = std::make_unique<document::BoxFeature>();
        box->base.origin = document::OriginPlane::XY;
        box->x = x;
        box->width = size;
        box->depth = size;
        box->height = size;
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(box)));
    };
    addBox(0.0, 40.0);
    addBox(100.1234, 40.0);  // su cara está en una coordenada con 4 decimales
    check.waitIdle();
    if (w.document_.result().bodies.size() != 2) {
        check.expect(false, QStringLiteral("no hay dos cuerpos"));
        check.undoAll();
        return;
    }
    viewport->fitAll();
    check.settle(300);
    const std::size_t features0 = w.document_.featureCount();
    check.blocking(QStringLiteral("abrir Mover"), [&] { w.moveAction_->trigger(); });
    check.waitIdle();
    auto* tool = dynamic_cast<MoveTool*>(w.tool_.get());
    check.expect(tool != nullptr, QStringLiteral("no se abrió Mover"));
    if (tool == nullptr) {
        check.undoAll();
        return;
    }
    const double gap = 60.1234;
    emit viewport->gizmoPressed(0);
    emit viewport->gizmoDragged(0, gap - 3.0 * viewport->sketchPixelSize());
    emit viewport->gizmoReleased(0);
    check.waitIdle();
    check.blocking(QStringLiteral("aceptar Mover"), [&] { w.finishTool(true); });
    check.waitIdle();
    check.expect(w.document_.featureCount() == features0 + 1, QStringLiteral("el Mover no fue una sola operación"));
    const auto face = [&] { return w.document_.result().bodies.front().shape.tightBounds().max.x; };
    check.expect(std::abs(face() - 100.1234) < 1e-6, QStringLiteral("la cara quedó en %1, no en 100,1234").arg(face(), 0, 'f', 6));
    const document::Feature* saved = features0 < w.document_.featureCount() ? &w.document_.feature(features0) : nullptr;
    const auto* move = dynamic_cast<const document::MoveFeature*>(saved);
    check.expect(move != nullptr && std::abs(move->translation.x - gap) < 1e-6,
                 QStringLiteral("la operación guardó X = %1").arg(move != nullptr ? move->translation.x : 0.0, 0, 'f', 6));
    // Reabrir la operación y aceptar sin tocar nada: el valor exacto se conserva.
    if (saved != nullptr) {
        const document::FeatureId id = saved->id();
        check.blocking(QStringLiteral("reabrir Mover"), [&] { w.activateFeature(id); });
        check.waitIdle();
        check.blocking(QStringLiteral("aceptar"), [&] { w.finishTool(true); });
        check.waitIdle();
        check.expect(std::abs(face() - 100.1234) < 1e-6, QStringLiteral("al reabrir y aceptar la cara quedó en %1").arg(face(), 0, 'f', 6));
    }
    // Un deshacer devuelve el cuerpo (una sola operación).
    while (w.document_.featureCount() > features0) {
        w.commands_.undo();
        check.waitIdle();
    }
    check.undoAll();
}

} // namespace nuf::app
