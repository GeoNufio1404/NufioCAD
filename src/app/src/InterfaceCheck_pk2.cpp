// Pasos de la prueba de interfaz del paquete PK2 (generadores): las flechas del Par de engranajes (ver InterfaceCheckExtras.hpp).

#include "FeatureTools.hpp"
#include "GeneratorTool.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <QAction>

namespace nuf::app {

// El Par de engranajes señala con una flecha el juego y con un arco los ángulos de presión y de hélice, mientras se edita cada uno.
NUF_EXTRA_STEP(GearPairArrows, "Par de engranajes: flechas del juego y arcos de presión y de hélice")
{
    QAction* pair = nullptr;
    for (QAction* action : check.window_.generatorActions_) {
        if (action->text().contains(QStringLiteral("Par de engranajes"))) {
            pair = action;
        }
    }
    check.expect(pair != nullptr, QStringLiteral("no está la herramienta Par de engranajes"));
    if (pair == nullptr) {
        return;
    }
    check.blocking(QStringLiteral("abrir Par de engranajes"), [&] { pair->trigger(); });
    check.waitIdle();
    auto* tool = dynamic_cast<GeneratorTool*>(check.window_.tool_.get());
    check.expect(tool != nullptr, QStringLiteral("Par de engranajes no abrió"));
    if (tool != nullptr) {
        check.expect(static_cast<bool>(tool->dimensionArrow("juego")), QStringLiteral("el juego no tiene flecha"));
        check.expect(static_cast<bool>(tool->dimensionArc("presion")), QStringLiteral("el ángulo de presión no tiene arco"));
        check.expect(static_cast<bool>(tool->dimensionArc("helice")), QStringLiteral("el ángulo de hélice no tiene arco"));
    }
    check.blocking(QStringLiteral("cerrar Par de engranajes"), [&] { check.window_.finishTool(false); });
    check.waitIdle();
}

} // namespace nuf::app
