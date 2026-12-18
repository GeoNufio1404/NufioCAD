// Paso extra de la prueba de interfaz del paquete PK12 (ver InterfaceCheckExtras.hpp): el menú radial (clic derecho en la
// vista) se abre centrado en el cursor, resalta el sector que está bajo el cursor y no desplaza la vista.

#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"
#include "RadialMenu.hpp"

#include <nuf/render/Viewport.hpp>

#include <QApplication>
#include <QImage>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nuf::app {

NUF_EXTRA_STEP(RadialMenuAlignment, "Menú radial: centrado en el cursor, sector resaltado bajo el cursor y vista quieta")
{
    MainWindow& w = check.window_;
    w.viewport_->fitAll();
    check.settle(300);
    const auto cameraDistance = [](const render::Viewport::CameraState& a, const render::Viewport::CameraState& b) {
        double d = std::abs(a.scale - b.scale);
        for (std::size_t i = 0; i < 3; ++i) {
            d += std::abs(a.eye[i] - b.eye[i]) + std::abs(a.center[i] - b.center[i]);
        }
        return d;
    };
    const auto sendRight = [&](QEvent::Type type, const QPointF& at) {
        QMouseEvent event(type, at, w.viewport_->mapToGlobal(at), Qt::RightButton,
                          type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::MouseButtons(Qt::RightButton), Qt::NoModifier);
        QApplication::sendEvent(w.viewport_, &event);
    };
    // Un punto bien dentro de la vista, que no sea justo el centro.
    const QPointF at(w.viewport_->width() * 0.4, w.viewport_->height() * 0.45);
    const render::Viewport::CameraState before = w.viewport_->cameraState();

    // (c) Un clic derecho con el temblor de una mano (3 px) no debe desplazar la vista.
    sendRight(QEvent::MouseButtonPress, at);
    {
        QMouseEvent move(QEvent::MouseMove, at + QPointF(3, 2), w.viewport_->mapToGlobal(at + QPointF(3, 2)), Qt::NoButton,
                         Qt::RightButton, Qt::NoModifier);
        QApplication::sendEvent(w.viewport_, &move);
    }
    sendRight(QEvent::MouseButtonRelease, at + QPointF(3, 2));
    check.settle(200);
    const render::Viewport::CameraState after = w.viewport_->cameraState();
    const double moved = cameraDistance(before, after);
    check.current_->detail += QStringLiteral("cámara antes/después del clic derecho: diferencia %1; ").arg(moved);
    check.expect(moved < 1e-6, QStringLiteral("la vista se desplazó al hacer clic derecho (diferencia %1)").arg(moved));

    const auto menus = w.viewport_->findChildren<RadialMenu*>();
    RadialMenu* menu = nullptr;
    for (RadialMenu* m : menus) {
        if (m->isVisible()) {
            menu = m;
        }
    }
    check.expect(menu != nullptr, QStringLiteral("el clic derecho no abrió el menú radial"));
    if (menu == nullptr) {
        return;
    }
    // (a) El centro del anillo coincide con el cursor (±1 px).
    const QPoint cursor = w.viewport_->mapToGlobal(at + QPointF(3, 2)).toPoint();
    const QPoint centre = menu->mapToGlobal(QPoint(menu->width() / 2, menu->height() / 2));
    check.current_->detail += QStringLiteral("centro del anillo %1,%2 / cursor %3,%4; ").arg(centre.x()).arg(centre.y()).arg(cursor.x()).arg(cursor.y());
    check.expect(std::abs(centre.x() - cursor.x()) <= 1 && std::abs(centre.y() - cursor.y()) <= 1,
                 QStringLiteral("el centro del anillo (%1,%2) no coincide con el cursor (%3,%4)")
                     .arg(centre.x()).arg(centre.y()).arg(cursor.x()).arg(cursor.y()));

    // (b) Sobre el centro de cada sector (mover el ratón allí) se resalta ESE sector, y el dibujo lo pinta resaltado ahí.
    const double step = 2.0 * std::numbers::pi / double(menu->count());
    const QColor highlight = menu->palette().color(QPalette::Highlight);
    for (int i = 0; i < menu->count(); ++i) {
        const double angle = double(i) * step;
        const QPointF local(menu->width() / 2.0 + 92.0 * std::sin(angle), menu->height() / 2.0 - 92.0 * std::cos(angle));
        QMouseEvent move(QEvent::MouseMove, local, menu->mapToGlobal(local), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(menu, &move);
        check.expect(menu->hoveredSector() == i, QStringLiteral("sobre el sector %1 se resaltó el %2").arg(i).arg(menu->hoveredSector()));
        check.expect(menu->sectorAt(local.toPoint()) == i, QStringLiteral("sectorAt del centro del sector %1 da %2").arg(i).arg(menu->sectorAt(local.toPoint())));
        if (menu->isSectorEnabled(i)) {
            // Un punto un poco desviado del centro (para no caer en el icono o el texto) debe verse con el color de resalte.
            const QPoint probe(int(menu->width() / 2.0 + 120.0 * std::sin(angle + 0.12)), int(menu->height() / 2.0 - 120.0 * std::cos(angle + 0.12)));
            QMouseEvent move2(QEvent::MouseMove, QPointF(probe), menu->mapToGlobal(QPointF(probe)), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
            QApplication::sendEvent(menu, &move2);
            const QColor shown = menu->grab().toImage().pixelColor(probe);
            const int diff = std::abs(shown.red() - highlight.red()) + std::abs(shown.green() - highlight.green()) +
                             std::abs(shown.blue() - highlight.blue());
            check.expect(diff < 40, QStringLiteral("el sector %1 no se dibuja resaltado donde está el cursor (color %2, esperado %3)")
                                        .arg(i).arg(shown.name(), highlight.name()));
        }
    }
    menu->hide();
    menu->deleteLater();
    check.settle(100);
}

} // namespace nuf::app
