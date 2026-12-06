// Pasos extra de la prueba de interfaz de GZ1 (ver InterfaceCheckExtras.hpp), el gizmo de Mover y Girar avanzado (parte 1):
//  - el cuadrado del plano XY mueve X e Y a la vez, lo que vale el arrastre, y deja Z igual;
//  - el giro libre en pantalla gira alrededor de la dirección de la vista (con la vista de frente) y aceptar deja una sola operación;
//  - mientras se arrastra hay un texto con el valor cerca del cursor, y desaparece al soltar.
// Los tres agarran el gizmo con el ratón de verdad (eventos sobre el visor), como los pasos de MD2.

#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/commands/FeatureCommands.hpp>

#include <nuf/render/Viewport.hpp>

#include <QApplication>
#include <QDoubleSpinBox>
#include <QMouseEvent>
#include <QPushButton>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>

namespace nuf::app {

namespace {

// Dónde caen en pantalla (px lógicos) un punto local del gizmo en el plano XY, con el centro del gizmo en «center». El gizmo se
// dibuja en píxeles de pantalla («ZoomPers»: 1 unidad = 1 px físico) pero orientado como el mundo: la proyección de un vector
// unitario del mundo es lo que desplaza el punto. Con la proyección ortogonal, los tres vectores unitarios proyectados cumplen
// |X|² + |Y|² + |Z|² = 2, y eso da la escala sin medir nada en la imagen.
struct GizmoProjection {
    QPointF origin;
    std::array<QPointF, 3> unit;  // lo que se mueve en pantalla (px lógicos) una unidad local en X, en Y y en Z
    // Pixels por mm del mundo (lo que valen 100 mm a lo largo de cada eje, en pantalla).
    std::array<QPointF, 3> hundred;
    bool ok = false;

    QPointF at(double a, double b, double c) const { return origin + unit[0] * a + unit[1] * b + unit[2] * c; }
};

GizmoProjection projectGizmo(render::Viewport& viewport, const sketch::Vec3& center)
{
    GizmoProjection projection;
    const auto p0 = viewport.worldToPixel(center);
    const auto px = viewport.worldToPixel({center.x + 100.0, center.y, center.z});
    const auto py = viewport.worldToPixel({center.x, center.y + 100.0, center.z});
    const auto pz = viewport.worldToPixel({center.x, center.y, center.z + 100.0});
    if (!p0 || !px || !py || !pz) {
        return projection;
    }
    projection.origin = *p0;
    projection.hundred = {*px - *p0, *py - *p0, *pz - *p0};
    double sum = 0.0;
    for (const QPointF& v : projection.hundred) {
        sum += v.x() * v.x() + v.y() * v.y();
    }
    if (sum < 1e-9) {
        return projection;
    }
    const double scale = std::sqrt(2.0 / sum) / viewport.devicePixelRatioF();  // px físicos → lógicos
    for (int i = 0; i < 3; ++i) {
        projection.unit[std::size_t(i)] = projection.hundred[std::size_t(i)] * scale;
    }
    projection.ok = true;
    return projection;
}

constexpr double kGizmoSize = 90.0;  // Viewport::Impl::kGizmoPixels

} // namespace

// Lo común a los tres pasos: una caja de 40 mm, Mover abierto, vista estándar encuadrada y funciones para mandar el ratón.
#define GZ1_SETUP                                                                                                  \
    MainWindow& w = check.window_;                                                                                 \
    render::Viewport* viewport = w.viewport_;                                                                      \
    [[maybe_unused]] const auto fieldOf = [](FeatureTool* tool, const char* key) -> QDoubleSpinBox* {                            \
        for (const auto& [name, field] : tool->fields_) {                                                          \
            if (name == key) {                                                                                     \
                return field;                                                                                      \
            }                                                                                                      \
        }                                                                                                          \
        return nullptr;                                                                                            \
    };                                                                                                             \
    const auto send = [&](QEvent::Type type, const QPointF& at) {                                                  \
        QMouseEvent event(type, at, viewport->mapToGlobal(at), Qt::LeftButton,                                     \
                          type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::MouseButtons(Qt::LeftButton),    \
                          Qt::NoModifier);                                                                         \
        QApplication::sendEvent(viewport, &event);                                                                 \
    };                                                                                                             \
    const auto addBox = [&] {                                                                                      \
        auto box = std::make_unique<document::BoxFeature>();                                                       \
        box->base.origin = document::OriginPlane::XY;                                                              \
        box->x = 0.0;                                                                                              \
        box->width = 40.0;                                                                                         \
        box->depth = 40.0;                                                                                         \
        box->height = 40.0;                                                                                        \
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(box)));                                  \
    };                                                                                                             \
    const sketch::Vec3 home{20.0, 20.0, 20.0};                                                                     \
    MoveTool* tool = nullptr;                                                                                      \
    const auto openMove = [&] {                                                                                    \
        addBox();                                                                                                  \
        check.waitIdle();                                                                                          \
        check.blocking(QStringLiteral("abrir Mover"), [&] { w.moveAction_->trigger(); });                          \
        check.waitIdle();                                                                                          \
        tool = dynamic_cast<MoveTool*>(w.tool_.get());                                                             \
        check.expect(tool != nullptr, QStringLiteral("no se abrió Mover"));                                        \
        return tool != nullptr;                                                                                    \
    };

NUF_EXTRA_STEP(Gz1PlaneSquare, "Gizmo: arrastrar el cuadrado del plano XY mueve X e Y a la vez y deja Z igual")
{
    GZ1_SETUP
    if (!openMove()) {
        check.undoAll();
        return;
    }
    QDoubleSpinBox* xBox = fieldOf(tool, "x");
    QDoubleSpinBox* yBox = fieldOf(tool, "y");
    QDoubleSpinBox* zBox = fieldOf(tool, "z");
    check.expect(xBox != nullptr && yBox != nullptr && zBox != nullptr, QStringLiteral("Mover no tiene los cuadros X, Y y Z"));
    if (xBox == nullptr || yBox == nullptr || zBox == nullptr) {
        check.blocking(QStringLiteral("cancelar Mover"), [&] { w.finishTool(false); });
        check.undoAll();
        return;
    }
    check.blocking(QStringLiteral("vista estándar"), [&] { viewport->resetView(); });
    viewport->fitAll();
    check.settle(900);
    const GizmoProjection projection = projectGizmo(*viewport, home);
    check.expect(projection.ok, QStringLiteral("no se pudo proyectar el gizmo"));
    if (!projection.ok) {
        check.blocking(QStringLiteral("cancelar Mover"), [&] { w.finishTool(false); });
        check.undoAll();
        return;
    }
    // El centro del cuadrado XY: de 0,28 a 0,50 del tamaño en X y en Y (0,39 de media).
    const double mid = 0.39 * kGizmoSize;
    const QPointF grab = projection.at(mid, mid, 0.0);
    bool pressed = false;
    int pressedCode = -1;
    const auto link = QObject::connect(viewport, &render::Viewport::gizmoPressed, viewport, [&](int code) {
        pressed = true;
        pressedCode = code;
    });
    const double x0 = xBox->value(), y0 = yBox->value(), z0 = zBox->value();
    check.blocking(QStringLiteral("agarrar el cuadrado XY"), [&] { send(QEvent::MouseButtonPress, grab); });
    QObject::disconnect(link);
    check.expect(pressed && pressedCode == 3,
                 QStringLiteral("el clic sobre el cuadrado XY no lo agarró (agarró %1)").arg(pressed ? pressedCode : -1));
    if (pressed) {
        // Arrastrar 40 px a la derecha y 25 px hacia arriba en la pantalla; lo esperado sale de resolver cuánto del mundo en X e
        // Y da ese desplazamiento (la proyección de 100 mm en X y en Y).
        const QPointF delta(40.0, -25.0);
        for (int i = 1; i <= 8; ++i) {
            check.blocking(QStringLiteral("arrastrar"), [&] { send(QEvent::MouseMove, grab + delta * (double(i) / 8.0)); });
            check.settle(30);
        }
        check.blocking(QStringLiteral("soltar"), [&] { send(QEvent::MouseButtonRelease, grab + delta); });
        check.waitIdle();
        const QPointF hx = projection.hundred[0] / 100.0;  // px por mm en X
        const QPointF hy = projection.hundred[1] / 100.0;
        const double det = hx.x() * hy.y() - hx.y() * hy.x();
        check.expect(std::abs(det) > 1e-6, QStringLiteral("el plano XY se ve de canto en esta vista"));
        if (std::abs(det) > 1e-6) {
            const double wantX = (delta.x() * hy.y() - delta.y() * hy.x()) / det;
            const double wantY = (hx.x() * delta.y() - hx.y() * delta.x()) / det;
            const double movedX = xBox->value() - x0, movedY = yBox->value() - y0;
            check.expect(std::abs(movedX - wantX) <= 0.01 * std::abs(wantX) + 0.05,
                         QStringLiteral("el cuadrado XY movió X %1 mm y se esperaban %2").arg(movedX, 0, 'f', 2).arg(wantX, 0, 'f', 2));
            check.expect(std::abs(movedY - wantY) <= 0.01 * std::abs(wantY) + 0.05,
                         QStringLiteral("el cuadrado XY movió Y %1 mm y se esperaban %2").arg(movedY, 0, 'f', 2).arg(wantY, 0, 'f', 2));
            if (check.current_ != nullptr) {
                check.current_->detail += QStringLiteral(" X %1/%2 mm, Y %3/%4 mm")
                                              .arg(movedX, 0, 'f', 2).arg(wantX, 0, 'f', 2).arg(movedY, 0, 'f', 2).arg(wantY, 0, 'f', 2);
            }
        }
        check.expect(std::abs(zBox->value() - z0) < 1e-9, QStringLiteral("el cuadrado XY cambió Z (%1)").arg(zBox->value()));
    }
    // Aceptar deja una sola operación con X e Y, y Z en cero (los cuadros se leen antes: al aceptar se cierra la herramienta).
    const double draggedX = xBox->value() - x0, draggedY = yBox->value() - y0;
    const std::size_t features0 = w.document_.featureCount();
    check.blocking(QStringLiteral("aceptar Mover"), [&] { w.finishTool(true); });
    check.waitIdle();
    check.expect(w.document_.featureCount() == features0 + 1, QStringLiteral("el Mover no fue una sola operación"));
    const auto* move = features0 < w.document_.featureCount()
                           ? dynamic_cast<const document::MoveFeature*>(&w.document_.feature(features0)) : nullptr;
    // Lo guardado es lo que dejó el arrastre (en esta vista X cambia poco: lo que cuenta es que coincida y que Z no cambie).
    check.expect(move != nullptr && std::abs(move->translation.z) < 1e-9 && std::abs(move->translation.x - draggedX) < 1e-6 &&
                     std::abs(move->translation.y - draggedY) < 1e-6 &&
                     std::abs(move->translation.x) + std::abs(move->translation.y) > 1.0,
                 QStringLiteral("la operación guardada no es la del arrastre (X e Y movidos, Z en cero)"));
    check.undoAll();
}

NUF_EXTRA_STEP(Gz1ScreenRing, "Gizmo: el giro libre en pantalla gira alrededor de la dirección de la vista, en una sola operación")
{
    GZ1_SETUP
    if (!openMove()) {
        check.undoAll();
        return;
    }
    QDoubleSpinBox* rx = fieldOf(tool, "rx");
    QDoubleSpinBox* ry = fieldOf(tool, "ry");
    QDoubleSpinBox* rz = fieldOf(tool, "rz");
    check.expect(rx != nullptr && ry != nullptr && rz != nullptr, QStringLiteral("Mover no tiene los cuadros de giro"));
    QPushButton* turn = check.button(QStringLiteral("Girar"));
    check.expect(turn != nullptr, QStringLiteral("Mover no tiene el botón Girar"));
    if (rx == nullptr || ry == nullptr || rz == nullptr || turn == nullptr) {
        check.blocking(QStringLiteral("cancelar Mover"), [&] { w.finishTool(false); });
        check.undoAll();
        return;
    }
    turn->click();
    check.waitIdle();
    // La vista de frente: se mira a lo largo de +Y, con Z hacia arriba; hacia quien mira es -Y.
    check.blocking(QStringLiteral("vista de frente"), [&] {
        render::Viewport::CameraState state = viewport->cameraState();
        state.eye = {home.x, home.y - 1000.0, home.z};
        state.center = {home.x, home.y, home.z};
        state.up = {0.0, 0.0, 1.0};
        viewport->setCameraState(state);
        viewport->fitAll();
    });
    check.settle(900);
    const auto center = viewport->worldToPixel(home);
    check.expect(center.has_value(), QStringLiteral("no se pudo proyectar el centro del gizmo"));
    if (!center) {
        check.blocking(QStringLiteral("cancelar Mover"), [&] { w.finishTool(false); });
        check.undoAll();
        return;
    }
    const double radius = 1.1 * kGizmoSize / viewport->devicePixelRatioF();  // el anillo exterior, en px lógicos
    const auto onRing = [&](double degrees) {
        const double a = degrees * std::numbers::pi / 180.0;  // contra el reloj en la pantalla (y crece hacia abajo)
        return *center + QPointF(std::cos(a), -std::sin(a)) * radius;
    };
    bool pressed = false;
    int pressedCode = -1;
    const auto link = QObject::connect(viewport, &render::Viewport::gizmoPressed, viewport, [&](int code) {
        pressed = true;
        pressedCode = code;
    });
    check.blocking(QStringLiteral("agarrar el anillo de pantalla"), [&] { send(QEvent::MouseButtonPress, onRing(0.0)); });
    QObject::disconnect(link);
    check.expect(pressed && pressedCode == 6,
                 QStringLiteral("el clic sobre el anillo exterior no lo agarró (agarró %1)").arg(pressed ? pressedCode : -1));
    const std::size_t features0 = w.document_.featureCount();
    constexpr double kTurn = 40.0;
    if (pressed) {
        const sketch::Vec3 axis = viewport->gizmoScreenAxis();
        // La vista de frente: el eje del giro es la dirección hacia quien mira, -Y.
        check.expect(std::abs(axis.x) < 1e-6 && std::abs(axis.y + 1.0) < 1e-6 && std::abs(axis.z) < 1e-6,
                     QStringLiteral("el eje del giro en pantalla es (%1, %2, %3) y se esperaba (0, -1, 0)")
                         .arg(axis.x, 0, 'f', 3).arg(axis.y, 0, 'f', 3).arg(axis.z, 0, 'f', 3));
        for (int i = 1; i <= 8; ++i) {
            check.blocking(QStringLiteral("girar"), [&] { send(QEvent::MouseMove, onRing(kTurn * i / 8.0)); });
            check.settle(30);
        }
        // Mientras se arrastra, el valor en grados está junto al cursor.
        check.expect(viewport->gizmoValueVisible() && viewport->gizmoValueText().contains(QStringLiteral("°")),
                     QStringLiteral("durante el giro no hay un valor en grados junto al cursor («%1»)").arg(viewport->gizmoValueText()));
        check.blocking(QStringLiteral("soltar"), [&] { send(QEvent::MouseButtonRelease, onRing(kTurn)); });
        check.waitIdle();
        check.expect(!viewport->gizmoValueVisible(), QStringLiteral("el valor del giro siguió visible tras soltar"));
        // Girar kTurn° contra el reloj mirando de frente es +kTurn° alrededor de -Y, o sea -kTurn° en el cuadro Y.
        check.expect(std::abs(rx->value()) < 0.15 && std::abs(rz->value()) < 0.15 && std::abs(ry->value() + kTurn) < 1.0,  // ~1 px de redondeo del centro en pantalla a ~60 px de radio
                     QStringLiteral("el giro dejó X %1°, Y %2°, Z %3° y se esperaban 0°, %4°, 0°")
                         .arg(rx->value(), 0, 'f', 2).arg(ry->value(), 0, 'f', 2).arg(rz->value(), 0, 'f', 2).arg(-kTurn));
        if (check.current_ != nullptr) {
            check.current_->detail += QStringLiteral(" giro Y %1° (esperado %2°)").arg(ry->value(), 0, 'f', 2).arg(-kTurn);
        }
    }
    // Aceptar deja una sola operación con el giro.
    check.blocking(QStringLiteral("aceptar Mover"), [&] { w.finishTool(true); });
    check.waitIdle();
    check.expect(w.document_.featureCount() == features0 + 1, QStringLiteral("el giro no fue una sola operación"));
    const auto* move = features0 < w.document_.featureCount()
                           ? dynamic_cast<const document::MoveFeature*>(&w.document_.feature(features0)) : nullptr;
    check.expect(move != nullptr && std::abs(move->rotation.y + kTurn * std::numbers::pi / 180.0) < 0.01 &&
                     std::abs(move->rotation.x) < 0.01 && std::abs(move->rotation.z) < 0.01 &&
                     std::abs(move->translation.x) + std::abs(move->translation.y) + std::abs(move->translation.z) < 1e-9,
                 QStringLiteral("la operación guardada no tiene solo el giro de la vista"));
    check.undoAll();
}

NUF_EXTRA_STEP(Gz1ValueNearCursor, "Gizmo: mientras se arrastra, el valor sale junto al cursor y desaparece al soltar")
{
    GZ1_SETUP
    if (!openMove()) {
        check.undoAll();
        return;
    }
    check.blocking(QStringLiteral("vista estándar"), [&] { viewport->resetView(); });
    viewport->fitAll();
    check.settle(900);
    const GizmoProjection projection = projectGizmo(*viewport, home);
    check.expect(projection.ok, QStringLiteral("no se pudo proyectar el gizmo"));
    check.expect(!viewport->gizmoValueVisible(), QStringLiteral("antes de arrastrar ya hay un valor junto al cursor"));
    if (!projection.ok) {
        check.blocking(QStringLiteral("cancelar Mover"), [&] { w.finishTool(false); });
        check.undoAll();
        return;
    }
    const double mid = 0.39 * kGizmoSize;
    const QPointF grab = projection.at(mid, mid, 0.0);
    bool pressed = false;
    const auto link = QObject::connect(viewport, &render::Viewport::gizmoPressed, viewport, [&](int) { pressed = true; });
    check.blocking(QStringLiteral("agarrar el cuadrado XY"), [&] { send(QEvent::MouseButtonPress, grab); });
    QObject::disconnect(link);
    check.expect(pressed, QStringLiteral("el clic sobre el cuadrado XY no lo agarró"));
    if (pressed) {
        QPointF at = grab;
        for (int i = 1; i <= 6; ++i) {
            at = grab + QPointF(9.0 * i, -6.0 * i);
            check.blocking(QStringLiteral("arrastrar"), [&] { send(QEvent::MouseMove, at); });
            check.settle(40);
        }
        const QString text = viewport->gizmoValueText();
        check.expect(viewport->gizmoValueVisible() && text.contains(QStringLiteral("X")) && text.contains(QStringLiteral("Y")),
                     QStringLiteral("durante el arrastre no hay un valor con X e Y junto al cursor («%1»)").arg(text));
        // Cerca del cursor: el cursor cae a menos de 40 px del rectángulo del texto, pero no debajo (no lo tapa).
        const QRect box = viewport->gizmoValueGeometry();
        const QPoint cursor = at.toPoint();
        check.expect(box.adjusted(-40, -40, 40, 40).contains(cursor) && !box.contains(cursor),
                     QStringLiteral("el valor no está junto al cursor (texto %1,%2 %3×%4; cursor %5,%6)")
                         .arg(box.x()).arg(box.y()).arg(box.width()).arg(box.height()).arg(cursor.x()).arg(cursor.y()));
        // Sigue al cursor: un movimiento más lejos lo lleva consigo.
        const QPoint before = box.topLeft();
        check.blocking(QStringLiteral("arrastrar más"), [&] { send(QEvent::MouseMove, at + QPointF(30.0, -20.0)); });
        check.settle(60);
        check.expect(viewport->gizmoValueGeometry().topLeft() != before, QStringLiteral("el valor no siguió al cursor"));
        if (check.current_ != nullptr) {
            check.current_->detail += QStringLiteral(" texto «%1»").arg(text);
        }
        check.blocking(QStringLiteral("soltar"), [&] { send(QEvent::MouseButtonRelease, at + QPointF(30.0, -20.0)); });
        check.waitIdle();
        check.expect(!viewport->gizmoValueVisible(), QStringLiteral("el valor siguió visible tras soltar"));
    }
    check.blocking(QStringLiteral("cancelar Mover"), [&] { w.finishTool(false); });
    check.undoAll();
}

} // namespace nuf::app
