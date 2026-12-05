// Pasos extra de la prueba de interfaz de MD7 (ver InterfaceCheckExtras.hpp):
//  - Rosca y Engranaje tienen en la vista la misma flecha arrastrable del largo que Extruir: está al abrir la herramienta,
//    arrastrarla cambia el cuadro del largo (con el ajuste de Extruir), cruzar el plano cambia el signo, la vista previa no se
//    recalcula mientras se arrastra (sí al soltar) y aceptar deja una sola operación con el largo nuevo.

#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/document/Features.hpp>
#include <nuf/render/Viewport.hpp>

#include <QAction>
#include <QDoubleSpinBox>
#include <QImage>

#include <cmath>

namespace nuf::app {

namespace {

// Píxeles del color de la flecha de distancia (naranja, 0xF2A34B) que ve la vista ahora mismo.
long arrowPixels(render::Viewport& viewport)
{
    const QImage image = viewport.grabFramebuffer();
    long count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            if (std::abs(c.red() - 0xF2) < 14 && std::abs(c.green() - 0xA3) < 14 && std::abs(c.blue() - 0x4B) < 14) {
                ++count;
            }
        }
    }
    return count;
}

} // namespace

NUF_EXTRA_STEP(LengthArrow, "MD7 flecha del largo: Rosca y Engranaje se arrastran en la vista como Extruir")
{
    MainWindow& w = check.window_;
    render::Viewport* viewport = w.viewport_;
    struct Case {
        QString name;
        QAction* action;
        const char* key;  // el cuadro del largo: «length» en la rosca, «thickness» en el engranaje
    };
    for (const Case& c : {Case{QStringLiteral("Rosca"), w.threadAction_, "length"},
                          Case{QStringLiteral("Engranaje"), w.gearAction_, "thickness"}}) {
        check.undoAll();
        const std::size_t features0 = w.document_.featureCount();
        check.blocking(QStringLiteral("abrir ") + c.name, [&] { c.action->trigger(); });
        check.waitIdle();
        FeatureTool* tool = w.tool_.get();
        check.expect(tool != nullptr, c.name + QStringLiteral(": no se abrió la herramienta"));
        if (tool == nullptr) {
            continue;
        }
        QDoubleSpinBox* box = nullptr;
        for (const auto& [key, spin] : tool->arrowBoxes_) {
            if (key == c.key) {
                box = spin;
            }
        }
        check.expect(box != nullptr, c.name + QStringLiteral(": no hay cuadro «%1»").arg(QLatin1String(c.key)));
        if (box == nullptr) {
            check.blocking(QStringLiteral("cerrar"), [&] { w.finishTool(false); });
            continue;
        }
        // Cámara en un estado conocido, y el visor sin dibujo pendiente antes de cada captura.
        check.blocking(QStringLiteral("vista estándar"), [&] {
            viewport->resetView();
            viewport->fitAll();
        });
        const auto settled = [&] {
            check.settle(150);
            check.expect(check.waitFor([&] { return !viewport->preparingDrawing(); }, 20000),
                         c.name + QStringLiteral(": el visor no terminó de preparar el dibujo"));
        };
        settled();
        // 1. Al abrir hay una flecha de distancia en la vista, con la punta en el largo actual.
        check.expect(tool->arrowShown_, c.name + QStringLiteral(": al abrir no hay flecha del largo en la vista"));
        const auto axis = tool->arrowDistanceAxis_ ? tool->arrowDistanceAxis_() : std::nullopt;
        check.expect(axis.has_value(), c.name + QStringLiteral(": la flecha del largo no tiene eje"));
        // La flecha se ve: más píxeles de su color con ella que sin ella, en la misma cámara (comparación relativa, no un umbral fijo).
        const long withArrow = arrowPixels(*viewport);
        check.blocking(QStringLiteral("ocultar la flecha"), [&] { viewport->hideDistanceHandle(); });
        settled();
        const long withoutArrow = arrowPixels(*viewport);
        check.expect(withArrow > withoutArrow,
                     c.name + QStringLiteral(": el visor no dibuja la flecha (%1 píxeles naranja con ella, %2 sin ella)")
                         .arg(withArrow)
                         .arg(withoutArrow));
        check.blocking(QStringLiteral("mostrar la flecha"), [&] { tool->syncDistanceArrow(); });
        settled();

        // 2. Arrastrarla cambia el cuadro (a décimas, como Extruir) y no recalcula la vista previa a cada paso.
        const std::uint64_t serial0 = tool->previewSerial_;
        emit viewport->distanceHandleDragged(25.04);
        check.settle(60);  // el cuadro se aplica en el siguiente cuadro (un valor por cuadro, no por evento)
        check.expect(std::abs(box->value() - 25.0) < 1e-9,
                     c.name + QStringLiteral(": arrastrar a 25,04 dejó el cuadro en %1, no en 25,0").arg(box->value()));
        emit viewport->distanceHandleDragged(40.0);
        check.settle(60);
        check.expect(tool->previewSerial_ == serial0, c.name + QStringLiteral(": la vista previa se recalculó a mitad del arrastre"));

        // 3. Cruzar el plano cambia el signo (el sentido).
        emit viewport->distanceHandleDragged(-18.0);
        check.settle(60);
        check.expect(std::abs(box->value() + 18.0) < 1e-9,
                     c.name + QStringLiteral(": al cruzar el plano el cuadro quedó en %1, no en −18").arg(box->value()));
        emit viewport->distanceHandleReleased();
        check.waitIdle();
        check.expect(tool->previewSerial_ > serial0, c.name + QStringLiteral(": al soltar no se recalculó la vista previa"));
        check.expect(tool->arrowShown_, c.name + QStringLiteral(": tras soltar la flecha ya no está en la vista"));

        // 4. Aceptar deja una sola operación con el largo nuevo.
        check.blocking(QStringLiteral("aceptar ") + c.name, [&] { w.finishTool(true); });
        check.waitIdle();
        check.expect(w.document_.featureCount() == features0 + 1,
                     c.name + QStringLiteral(": no quedó una sola operación (%1)").arg(w.document_.featureCount() - features0));
        if (w.document_.featureCount() > features0) {
            const document::Feature& saved = w.document_.feature(features0);
            double length = 0.0;
            if (const auto* thread = dynamic_cast<const document::ThreadFeature*>(&saved)) {
                length = thread->spec.length;
            } else if (const auto* gear = dynamic_cast<const document::GearFeature*>(&saved)) {
                length = gear->spec.thickness;
            }
            check.expect(std::abs(length + 18.0) < 1e-9, c.name + QStringLiteral(": la operación guardó %1, no −18").arg(length));
        }
        // Un deshacer lo quita todo (una sola operación).
        check.undoAll();
        check.expect(w.document_.featureCount() == features0, c.name + QStringLiteral(": deshacer no devolvió el documento"));
        // Al cerrar, la flecha se quita del visor.
        settled();
        check.expect(arrowPixels(*viewport) <= withoutArrow, c.name + QStringLiteral(": la flecha sigue en la vista tras cerrar"));
    }
}

} // namespace nuf::app
