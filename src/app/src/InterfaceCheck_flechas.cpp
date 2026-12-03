// Pasos de la prueba de interfaz del paquete PK1 (flechas): las medidas de Extruir, Revolución, Agujero y Unión se señalan en la
// vista con su flecha o su arco, y el redondeo de una arista curva (el borde de un cilindro) también tiene flecha.
// Ver InterfaceCheckExtras.hpp.

#include "FeatureTools.hpp"
#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"
#include "SketchSession.hpp"

#include <nuf/document/Features.hpp>
#include <nuf/render/Viewport.hpp>

#include <QAction>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace nuf::app {

namespace {

// Las dos regiones de un sketch de prueba (un rectángulo y un círculo) para que Extruir, Revolución y Agujero tengan qué usar.
void drawTestProfiles(render::Viewport& viewport, SketchSession& session)
{
    const auto click = [&](double x, double y) { emit viewport.sketchClicked(x, y, Qt::NoModifier); };
    session.setTool(SketchSession::Tool::Rectangle);
    click(-30.0, -15.0);
    click(10.0, 12.0);
    session.setTool(SketchSession::Tool::Circle);
    click(30.0, 0.0);
    click(38.0, 0.0);
    session.setTool(SketchSession::Tool::None);
}

// Medidas que hoy no tienen flecha ni arco y que este paquete no cambia (FeatureToolsMore.cpp queda fuera de su alcance): la
// inclinación de la unión esférica. Se listan aquí para que el paso no las dé por buenas sin querer.
const std::vector<std::string> kJointKnownGaps = {"tiltX", "tiltY"};

} // namespace

// Cada medida visible de Extruir, Revolución, Agujero y Unión tiene su flecha (o su arco, si es un ángulo) y la flecha tiene
// largo; ningún cuadro numérico visible queda sin registrar. Es el mismo criterio del paso «Cada medida de cada herramienta…»,
// que no abre estas cuatro porque necesitan un sketch o dos caras elegidas.
NUF_EXTRA_STEP(MeasureArrowsProfileTools, "Flechas de Extruir, Revolución, Agujero y Unión")
{
    MainWindow& window = check.window_;
    QStringList missing;

    // Revisa la herramienta abierta; devuelve las claves de las medidas visibles que revisó (para exigir que estén las esperadas).
    const auto review = [&](const QString& name, const std::vector<std::string>& exempt = {}) {
        QStringList keys;
        FeatureTool* tool = window.tool_.get();
        if (tool == nullptr) {
            missing << name + QStringLiteral(": no abrió");
            return keys;
        }
        for (const auto& [key, box] : tool->arrowBoxes_) {
            if (!box->isVisibleTo(tool->panel()) || std::ranges::find(exempt, key) != exempt.end()) {
                continue;
            }
            keys << QString::fromStdString(key);
            const auto arrow = tool->dimensionArrow(key);
            const auto arc = tool->dimensionArc(key);
            if (!arrow && !arc) {
                missing << name + QStringLiteral(" · ") + QString::fromStdString(key);
            } else if (arrow && std::abs(box->value()) > 1e-9) {
                const sketch::Vec3 d{arrow->second.x - arrow->first.x, arrow->second.y - arrow->first.y,
                                     arrow->second.z - arrow->first.z};
                if (std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z) < 1e-9) {
                    missing << name + QStringLiteral(" · ") + QString::fromStdString(key) + QStringLiteral(" (flecha sin largo)");
                }
            }
        }
        for (QDoubleSpinBox* box : tool->panel()->findChildren<QDoubleSpinBox*>()) {
            const bool tracked = std::ranges::any_of(tool->arrowBoxes_, [&](const auto& b) { return b.second == box; });
            if (!tracked && box->isVisibleTo(tool->panel())) {
                missing << name + QStringLiteral(" · un cuadro numérico sin registrar (%1)").arg(box->value());
            }
        }
        return keys;
    };
    // Exige que la revisión haya mirado estas medidas (si no, un cuadro oculto por error daría un paso vacío y verde).
    const auto expectKeys = [&](const QString& name, const QStringList& seen, const QStringList& wanted) {
        for (const QString& key : wanted) {
            if (!seen.contains(key)) {
                missing << name + QStringLiteral(" · la medida «%1» no está visible").arg(key);
            }
        }
    };
    // Pone el desplegable de la herramienta abierta que tiene esa opción.
    const auto choose = [&](const QString& text) {
        if (window.tool_ == nullptr || window.tool_->panel() == nullptr) {
            return;
        }
        for (QComboBox* combo : window.tool_->panel()->findChildren<QComboBox*>()) {
            if (const int at = combo->findText(text); at >= 0) {
                check.blocking(QStringLiteral("elegir ") + text, [&] { combo->setCurrentIndex(at); });
                check.waitIdle();
                return;
            }
        }
        missing << QStringLiteral("no hay un desplegable con la opción «%1»").arg(text);
    };
    const auto openTool = [&](const QString& name, QAction* action) {
        check.blocking(QStringLiteral("abrir ") + name, [&] { action->trigger(); });
        check.waitIdle();
    };
    const auto closeTool = [&](const QString& name) {
        check.blocking(QStringLiteral("cerrar ") + name, [&] { window.finishTool(false); });
        check.waitIdle();
    };
    // Elige en la herramienta abierta caras planas del primer cuerpo (las «count» primeras).
    const auto pickFaces = [&](int count) {
        render::ModelSelection selection;
        const auto& bodies = window.document_.result().bodies;
        if (!bodies.empty()) {
            for (int face = 0; face < bodies.front().shape.faceCount() && int(selection.faces.size()) < count; ++face) {
                if (bodies.front().shape.facePlane(face)) {
                    selection.faces.push_back({bodies.front().key, bodies.front().shape.faceRef(face)});
                }
            }
        }
        if (window.tool_ != nullptr) {
            check.blocking(QStringLiteral("elegir caras"), [&] { window.tool_->selectionChanged(selection); });
            check.waitIdle();
        }
    };

    // Un sketch con un rectángulo y un círculo.
    check.blocking(QStringLiteral("abrir un sketch"), [&] { window.startSketch(sketch::Plane::xy(), QStringLiteral("flechas"), {}); });
    check.expect(window.sketch_ != nullptr, QStringLiteral("no se abrió el sketch de prueba"));
    if (window.sketch_ == nullptr) {
        return;
    }
    drawTestProfiles(*window.viewport_, *window.sketch_);
    check.blocking(QStringLiteral("cerrar el sketch"), [&] { window.finishSketch(); });
    check.waitIdle();
    check.expect(!window.document_.result().sketches.empty(), QStringLiteral("el sketch de prueba no quedó en el documento"));
    if (window.document_.result().sketches.empty()) {
        check.undoAll();
        return;
    }
    render::ModelSelection onProfile;
    onProfile.profiles.push_back({window.document_.result().sketches.begin()->first, 0});

    // Extruir: distancia, ángulo y desfase; con «Dos lados», también la distancia y el ángulo del segundo.
    openTool(QStringLiteral("Extruir"), window.extrudeAction_);
    if (window.tool_ != nullptr) {
        check.blocking(QStringLiteral("elegir un perfil"), [&] { window.tool_->selectionChanged(onProfile); });
        check.waitIdle();
        QStringList seen = review(QStringLiteral("Extruir"));
        expectKeys(QStringLiteral("Extruir"), seen, {"distance", "taper", "startOffset"});
        choose(QStringLiteral("Dos lados"));
        seen = review(QStringLiteral("Extruir (dos lados)"));
        expectKeys(QStringLiteral("Extruir (dos lados)"), seen, {"distance", "distance2", "taper2"});
        closeTool(QStringLiteral("Extruir"));
    } else {
        missing << QStringLiteral("Extruir: no abrió");
    }

    // Revolución: el ángulo y, con «Dos lados», el segundo ángulo (con vuelta completa no hay medidas).
    openTool(QStringLiteral("Revolución"), window.revolveAction_);
    if (window.tool_ != nullptr) {
        check.blocking(QStringLiteral("elegir un perfil"), [&] { window.tool_->selectionChanged(onProfile); });
        check.waitIdle();
        choose(QStringLiteral("Ángulo"));
        QStringList seen = review(QStringLiteral("Revolución"));
        expectKeys(QStringLiteral("Revolución"), seen, {"angle"});
        choose(QStringLiteral("Dos lados"));
        seen = review(QStringLiteral("Revolución (dos lados)"));
        expectKeys(QStringLiteral("Revolución (dos lados)"), seen, {"angle", "angle2"});
        closeTool(QStringLiteral("Revolución"));
    } else {
        missing << QStringLiteral("Revolución: no abrió");
    }

    // Agujero sobre el círculo del sketch: diámetro y profundidad; abocardado suma la cabeza; avellanado, el cono. El botón solo
    // se enciende con algún cuerpo en el diseño (el agujero corta un sólido), así que antes se crea una caja.
    check.expect(check.openChangeAccept(window.boxAction_, 3) == 1, QStringLiteral("no se creó la caja para el agujero"));
    openTool(QStringLiteral("Agujero"), window.holeAction_);
    if (window.tool_ != nullptr) {
        QStringList seen = review(QStringLiteral("Agujero"));
        expectKeys(QStringLiteral("Agujero"), seen, {"diameter", "depth"});
        choose(QStringLiteral("Abocardado"));
        seen = review(QStringLiteral("Agujero abocardado"));
        expectKeys(QStringLiteral("Agujero abocardado"), seen, {"diameter", "depth", "headDiameter", "headDepth"});
        choose(QStringLiteral("Avellanado"));
        seen = review(QStringLiteral("Agujero avellanado"));
        expectKeys(QStringLiteral("Agujero avellanado"), seen, {"diameter", "depth", "headDiameter", "headAngle"});
        closeTool(QStringLiteral("Agujero"));
    } else {
        missing << QStringLiteral("Agujero: no abrió");
    }
    check.undoAll();

    // Una caja de apoyo para lo que necesita caras: el agujero en una cara y la unión entre dos caras.
    check.expect(check.openChangeAccept(window.boxAction_, 3) == 1, QStringLiteral("no se creó la caja de apoyo"));

    // Agujero con un clic en una cara: además de las medidas, la posición X e Y en la cara.
    openTool(QStringLiteral("Agujero en cara"), window.holeAction_);
    if (window.tool_ != nullptr) {
        choose(QStringLiteral("Clic en una cara…"));
        pickFaces(1);
        const QStringList seen = review(QStringLiteral("Agujero en cara"));
        expectKeys(QStringLiteral("Agujero en cara"), seen, {"diameter", "depth", "x", "y"});
        closeTool(QStringLiteral("Agujero en cara"));
    } else {
        missing << QStringLiteral("Agujero en cara: no abrió");
    }

    // Unión: con dos caras elegidas, cada tipo señala su distancia, su ángulo o su deslizamiento.
    openTool(QStringLiteral("Unión"), window.jointAction_);
    if (window.tool_ != nullptr) {
        pickFaces(2);
        const std::vector<std::pair<QString, QStringList>> types = {
            {QStringLiteral("Alinear (una sola vez)"), {"offset", "angle"}},
            {QStringLiteral("Giratoria"), {"offset", "angle"}},
            {QStringLiteral("Deslizante"), {"offset", "slide"}},
            {QStringLiteral("Plana"), {"offset", "angle", "slide", "slideY"}},
            {QStringLiteral("Esférica"), {"offset", "angle"}}};
        for (const auto& [type, wanted] : types) {
            choose(type);
            const QString name = QStringLiteral("Unión (%1)").arg(type);
            const QStringList seen = review(name, kJointKnownGaps);
            expectKeys(name, seen, wanted);
        }
        closeTool(QStringLiteral("Unión"));
    } else {
        missing << QStringLiteral("Unión: no abrió");
    }
    check.undoAll();

    check.expect(missing.isEmpty(), QStringLiteral("sin flecha: ") + missing.join(QStringLiteral(", ")));
}

// El redondeo del borde de un cilindro: la arista es una circunferencia y la flecha del radio sale de su punto medio, sobre
// la propia arista y hacia dentro de la pieza.
NUF_EXTRA_STEP(FilletArrowCurvedEdge, "Redondeo: flecha del radio en el borde curvo de un cilindro")
{
    MainWindow& window = check.window_;
    check.expect(check.openChangeAccept(window.cylinderAction_, 3) == 1, QStringLiteral("no se creó el cilindro"));
    const auto& bodies = window.document_.result().bodies;
    check.expect(!bodies.empty(), QStringLiteral("no hay cuerpo"));
    if (bodies.empty()) {
        check.undoAll();
        return;
    }
    const geometry::Shape& shape = bodies.front().shape;
    // La arista circular más alta sobre el eje del cilindro: el borde de la tapa superior.
    std::optional<int> top;
    std::optional<geometry::Frame> topFrame;
    double best = -1e300;
    for (int edge = 0; edge < shape.edgeCount(); ++edge) {
        const auto frame = shape.edgeFrame(edge);
        if (shape.edgeLine(edge) || !frame) {
            continue;
        }
        const double height = frame->origin.x * frame->direction.x + frame->origin.y * frame->direction.y +
                              frame->origin.z * frame->direction.z;
        const double signedHeight = frame->direction.z < 0.0 ? -height : height;  // el eje del cilindro mira hacia +Z
        if (signedHeight > best) {
            best = signedHeight;
            top = edge;
            topFrame = frame;
        }
    }
    check.expect(top.has_value(), QStringLiteral("el cilindro no tiene una arista circular"));
    if (!top) {
        check.undoAll();
        return;
    }
    check.blocking(QStringLiteral("abrir Redondeo"), [&] { window.filletAction_->trigger(); });
    check.waitIdle();
    FeatureTool* tool = window.tool_.get();
    check.expect(tool != nullptr, QStringLiteral("Redondeo no abrió"));
    if (tool != nullptr) {
        render::ModelSelection selection;
        selection.edges.push_back({bodies.front().key, shape.edgeRef(*top)});
        check.blocking(QStringLiteral("elegir la arista curva"), [&] { tool->selectionChanged(selection); });
        check.waitIdle();
        const auto arrow = tool->dimensionArrow("size");
        check.expect(arrow.has_value(), QStringLiteral("el redondeo de una arista curva no tiene flecha"));
        if (arrow) {
            const sketch::Vec3 c = topFrame->origin;
            const sketch::Vec3 a = topFrame->direction;
            const sketch::Vec3 p{arrow->first.x - c.x, arrow->first.y - c.y, arrow->first.z - c.z};
            const double alongAxis = p.x * a.x + p.y * a.y + p.z * a.z;
            const sketch::Vec3 radial{p.x - a.x * alongAxis, p.y - a.y * alongAxis, p.z - a.z * alongAxis};
            const double radius = std::sqrt(radial.x * radial.x + radial.y * radial.y + radial.z * radial.z);
            // El radio de la tapa: el diámetro del cilindro que se creó (la caja de OpenCASCADE se agranda con la tolerancia en
            // las superficies curvas, así que no sirve para medirlo).
            const geometry::Box box = shape.bounds();
            double expected = -1.0;
            for (std::size_t i = 0; i < window.document_.featureCount(); ++i) {
                if (const auto* cylinder = dynamic_cast<const document::CylinderFeature*>(&window.document_.feature(i))) {
                    expected = cylinder->diameter / 2.0;
                }
            }
            check.expect(std::abs(alongAxis) < 1e-6 && std::abs(radius - expected) < 1e-6 * std::max(1.0, expected),
                         QStringLiteral("la flecha no sale de la arista: a %1 del plano de la tapa y a %2 del eje (radio %3)")
                             .arg(alongAxis).arg(radius).arg(expected));
            const sketch::Vec3 d{arrow->second.x - arrow->first.x, arrow->second.y - arrow->first.y, arrow->second.z - arrow->first.z};
            check.expect(std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z) > 1e-9, QStringLiteral("la flecha no tiene largo"));
            // Hacia dentro de la pieza: la punta queda más cerca del centro de la caja que el arranque.
            const sketch::Vec3 mid{(box.min.x + box.max.x) / 2.0, (box.min.y + box.max.y) / 2.0, (box.min.z + box.max.z) / 2.0};
            const auto distance = [&](const sketch::Vec3& q) {
                return std::sqrt((q.x - mid.x) * (q.x - mid.x) + (q.y - mid.y) * (q.y - mid.y) + (q.z - mid.z) * (q.z - mid.z));
            };
            check.expect(distance(arrow->second) < distance(arrow->first), QStringLiteral("la flecha apunta hacia fuera de la pieza"));
        }
        check.blocking(QStringLiteral("cerrar Redondeo"), [&] { window.finishTool(false); });
        check.waitIdle();
    }
    check.undoAll();
}

} // namespace nuf::app
