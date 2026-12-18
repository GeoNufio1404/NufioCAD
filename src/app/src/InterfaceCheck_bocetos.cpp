// Paso extra de la prueba de interfaz (ver InterfaceCheckExtras.hpp): con Redondeo o Chaflán abiertos no se muestran los bocetos
// que ya usó una operación (taparían las aristas de la base y se elegirían por error); con Extruir, sí (para elegir perfiles).

#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/commands/AddRecipe.hpp>
#include <nuf/document/Generators.hpp>

namespace nuf::app {

NUF_EXTRA_STEP(EdgeToolHidesUsedSketches, "Chaflán y Redondeo no muestran los bocetos ya usados; Extruir sí")
{
    MainWindow& w = check.window_;
    const document::Generator* generator = document::findGenerator("letrero");  // un boceto (las letras) que ya usó una extrusión
    check.expect(generator != nullptr, QStringLiteral("no está el generador Letrero"));
    if (generator == nullptr) {
        return;
    }
    const document::GeneratorValues values = generator->defaults();
    w.commands_.push(std::make_unique<commands::AddRecipe>(generator->make(values, ""), generator->title()));
    check.waitIdle();
    check.expect(w.shownSketches_.empty(), QStringLiteral("sin herramienta ya se ven %1 bocetos usados").arg(w.shownSketches_.size()));

    for (const auto style : {EdgeTool::Style::Fillet, EdgeTool::Style::Chamfer}) {
        const QString name = style == EdgeTool::Style::Fillet ? QStringLiteral("Redondeo") : QStringLiteral("Chaflán");
        check.blocking(QStringLiteral("abrir ") + name,
                       [&] { w.startTool(std::make_unique<EdgeTool>(w.document_, *w.viewport_, std::nullopt, style)); });
        check.waitIdle();
        check.expect(w.tool_ != nullptr, QStringLiteral("no se abrió %1").arg(name));
        check.expect(w.shownSketches_.empty(),
                     QStringLiteral("con %1 abierto se ven %2 bocetos ya usados").arg(name).arg(w.shownSketches_.size()));
        check.blocking(QStringLiteral("cerrar ") + name, [&] { w.finishTool(false); });
        check.waitIdle();
    }

    check.blocking(QStringLiteral("abrir Extruir"),
                   [&] { w.startTool(std::make_unique<ExtrudeTool>(w.document_, *w.viewport_, std::nullopt)); });
    check.waitIdle();
    check.expect(!w.shownSketches_.empty(), QStringLiteral("con Extruir abierto no se ven los bocetos para elegir perfiles"));
    check.blocking(QStringLiteral("cerrar Extruir"), [&] { w.finishTool(false); });
    check.waitIdle();
    check.undoAll();
}

} // namespace nuf::app
