// Paso extra de la prueba de interfaz (ver InterfaceCheckExtras.hpp): al editar un redondeo ya hecho, sus aristas se marcan en la vista
// desde que se abre la herramienta, sin tener que cambiar nada (casilla M2 de la hoja de ruta, «5a»).

#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/render/Viewport.hpp>

#include <QAction>

namespace nuf::app {

NUF_EXTRA_STEP(EditFilletShowsEdges, "Editar un redondeo: sus aristas se marcan al abrirlo, sin cambiar nada")
{
    MainWindow& window = check.window_;
    check.expect(check.openChangeAccept(window.boxAction_, 2) == 1, QStringLiteral("no se creó la caja"));
    const auto& bodies = window.document_.result().bodies;
    if (bodies.empty()) {
        check.expect(false, QStringLiteral("no hay cuerpo"));
        check.undoAll();
        return;
    }
    const geometry::Shape& shape = bodies.front().shape;
    check.blocking(QStringLiteral("abrir Redondeo"), [&] { window.filletAction_->trigger(); });
    check.waitIdle();
    if (window.tool_ == nullptr) {
        check.expect(false, QStringLiteral("Redondeo no abrió"));
        check.undoAll();
        return;
    }
    render::ModelSelection selection;
    selection.edges.push_back({bodies.front().key, shape.edgeRef(0)});
    check.blocking(QStringLiteral("elegir una arista"), [&] { window.tool_->selectionChanged(selection); });
    check.waitIdle();
    check.blocking(QStringLiteral("aceptar el redondeo"), [&] { window.finishTool(true); });
    check.waitIdle();
    const std::size_t count = window.document_.featureCount();
    check.expect(count >= 2, QStringLiteral("no se creó el redondeo"));
    if (count < 2) {
        check.undoAll();
        return;
    }
    const document::FeatureId fillet = window.document_.feature(count - 1).id();
    // Sin herramienta abierta no queda nada marcado: si no, la comprobación de abajo no probaría nada.
    check.expect(!window.viewport_->toolEdgesShown(), QStringLiteral("tras aceptar el redondeo siguen marcadas sus aristas"));
    check.blocking(QStringLiteral("editar el redondeo"), [&] { window.activateFeature(fillet); });
    check.waitIdle();
    check.expect(window.tool_ != nullptr, QStringLiteral("no se abrió el redondeo para editarlo"));
    check.expect(window.viewport_->toolEdgesShown(), QStringLiteral("al editar el redondeo, sus aristas no se marcan hasta cambiar algo"));
    if (window.tool_ != nullptr) {
        check.blocking(QStringLiteral("cerrar sin cambios"), [&] { window.finishTool(false); });
        check.waitIdle();
    }
    check.undoAll();
}

} // namespace nuf::app
