// Paso extra de la prueba de interfaz de G1 (ver InterfaceCheckExtras.hpp): editar a mano, con su propio panel, una operación que
// salió de un generador la deja en su grupo, y «Reabrir» la detecta como editada a mano (lo que decide si sale el aviso).

#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/commands/AddRecipe.hpp>
#include <nuf/commands/ReplaceRecipe.hpp>
#include <nuf/document/Generators.hpp>

#include <QDoubleSpinBox>

namespace nuf::app {

NUF_EXTRA_STEP(GeneratorHandEditDetected, "Reabrir un generador: lo editado con su panel sigue en el grupo y se detecta")
{
    MainWindow& w = check.window_;
    const document::Generator* generator = document::findGenerator("caja-con-tapa");
    check.expect(generator != nullptr, QStringLiteral("no está el generador Caja con tapa"));
    if (generator == nullptr) {
        return;
    }
    const document::GeneratorValues values = generator->defaults();
    document::Recipe recipe = generator->make(values, "");
    recipe.origin = {generator->id(), "", document::encodeValues(values), 0};
    w.commands_.push(std::make_unique<commands::AddRecipe>(std::move(recipe), generator->title()));
    check.waitIdle();
    const document::FeatureId lead = w.document_.featureCount() > 0 ? w.document_.feature(0).origin.lead : 0;
    check.expect(lead != 0, QStringLiteral("la receta no dejó un grupo de generador"));
    check.expect(commands::ReplaceRecipe::handEdited(w.document_, lead).empty(),
                 QStringLiteral("sin tocar nada ya se detecta algo editado a mano"));

    // Editar con su panel la primera operación (no sketch) que tenga un número sin expresión: +1 y Aceptar.
    std::string touched;
    document::FeatureId touchedId = 0;
    for (const document::FeatureId id : document::generatedGroup(w.document_, lead)) {
        const document::Feature* feature = w.document_.findFeature(id);
        if (feature == nullptr || feature->kind() == document::FeatureKind::Sketch) {
            continue;
        }
        check.blocking(QStringLiteral("editar ") + QString::fromStdString(feature->name()), [&] { w.activateFeature(id); });
        check.waitIdle();
        FeatureTool* tool = w.tool_.get();
        QDoubleSpinBox* box = nullptr;
        if (tool != nullptr) {
            for (const auto& [key, field] : tool->fields_) {
                if (field != nullptr && field->isEnabled() && !feature->expressions.contains(key) && field->value() + 1.0 <= field->maximum()) {
                    box = field;
                    break;
                }
            }
        }
        if (box == nullptr) {
            if (tool != nullptr) {
                check.blocking(QStringLiteral("cerrar sin cambios"), [&] { w.finishTool(false); });
                check.waitIdle();
            }
            continue;
        }
        touched = feature->name();
        touchedId = id;
        box->setValue(box->value() + 1.0);
        check.waitIdle();
        check.blocking(QStringLiteral("aceptar la edición"), [&] { w.finishTool(true); });
        check.waitIdle();
        break;
    }
    check.expect(!touched.empty(), QStringLiteral("ninguna operación de la Caja con tapa tiene un número que editar"));
    if (!touched.empty()) {
        const document::Feature* edited = w.document_.findFeature(touchedId);
        check.expect(edited != nullptr && edited->origin.lead == lead,
                     QStringLiteral("al editar «%1» con su panel salió del grupo del generador").arg(QString::fromStdString(touched)));
        const std::vector<std::string> found = commands::ReplaceRecipe::handEdited(w.document_, lead);
        check.expect(found == std::vector<std::string>{touched},
                     QStringLiteral("Reabrir no detecta «%1» como editada a mano (detecta %2)")
                         .arg(QString::fromStdString(touched))
                         .arg(found.size()));
    }
    check.undoAll();
}

} // namespace nuf::app
