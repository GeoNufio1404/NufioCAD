// Fase 21: lo que se hace con los cuerpos y componentes como piezas de un conjunto: duplicar, fijar, agrupar y mover.

#include "MainWindowCommon.hpp"

#include <nuf/commands/Command.hpp>
#include <nuf/commands/DuplicateBodies.hpp>
#include <nuf/io/DocumentFile.hpp>

#include <QByteArray>
#include <QClipboard>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QMimeData>
#include <QShortcut>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nuf::app {

void MainWindow::connectAssembly()
{
    connect(navigator_, &NavigatorWidget::duplicateRequested, this,
            [this](const std::vector<std::string>& keys) { duplicateBodies(keys); });
    connect(navigator_, &NavigatorWidget::fixRequested, this,
            [this](const std::vector<std::string>& keys, bool fix) { setBodiesFixed(keys, fix); });
    connect(navigator_, &NavigatorWidget::componentRequested, this,
            [this](const std::vector<std::string>& keys) { groupBodies(keys); });
    connect(navigator_, &NavigatorWidget::ungroupRequested, this, [this](const std::vector<std::string>& keys) {
        std::map<std::string, document::BodyInfo> info = document_.bodyInfo();
        for (const std::string& key : keys) {
            info[key].component.clear();
        }
        commands_.push(std::make_unique<commands::SetBodyInfo>(info));
        statusBar()->showMessage(QStringLiteral("Sacado del componente"), 4000);
    });
    // Ctrl+C: con Medir activo copia el resultado al portapapeles; si no, copia los cuerpos elegidos (Ctrl+V los pega:
    // como un Duplicar en el mismo diseño y como cuerpos importados en otro). Ctrl+D duplica sin pasar por el portapapeles.
    auto* copy = new QShortcut(QKeySequence::Copy, viewport_);
    copy->setContext(Qt::WidgetShortcut);
    connect(copy, &QShortcut::activated, this, [this] {
        if (measureAction_ != nullptr && measureAction_->isChecked()) {
            if (!lastMeasureText_.isEmpty()) {
                QGuiApplication::clipboard()->setText(lastMeasureText_);
                statusBar()->showMessage(QStringLiteral("Medida copiada al portapapeles"), 4000);
            }
        } else if (!sketch_ && !tool_) {
            copyBodies();
        }
    });
    auto* paste = new QShortcut(QKeySequence::Paste, viewport_);
    paste->setContext(Qt::WidgetShortcut);
    connect(paste, &QShortcut::activated, this, [this] {
        if (!sketch_ && !tool_) {
            pasteBodies();
        }
    });
    connectBodyDrag();
    connect(navigator_, &NavigatorWidget::moveRequested, this, [this](const std::vector<std::string>& keys) {
        if (!sketch_ && !tool_) {
            startTool(std::make_unique<MoveTool>(document_, *viewport_, std::nullopt, keys));
        }
    });
}

std::vector<std::string> MainWindow::selectedBodyKeys() const
{
    // Lo elegido en el navegador y, si no hay nada, los cuerpos de las caras y aristas elegidas en la vista.
    std::vector<std::string> keys = navigator_ != nullptr ? navigator_->selectedBodies() : std::vector<std::string>{};
    if (keys.empty() && viewport_ != nullptr) {
        const render::ModelSelection selection = viewport_->modelSelection();
        const auto add = [&](const std::string& key) {
            if (std::ranges::find(keys, key) == keys.end()) {
                keys.push_back(key);
            }
        };
        for (const auto& face : selection.faces) {
            add(face.body);
        }
        for (const auto& edge : selection.edges) {
            add(edge.body);
        }
    }
    return keys;
}

void MainWindow::duplicateBodies(const std::vector<std::string>& keys)
{
    if (keys.empty() || sketch_ || tool_) {
        statusBar()->showMessage(QStringLiteral("Elige antes un cuerpo o un componente en el navegador (o una cara en la vista)"), 5000);
        return;
    }
    // La copia queda al lado: corrida en X lo que mide el conjunto más un poco de aire, para que se vea.
    std::optional<geometry::Box> all;
    for (const document::Body& body : document_.result().bodies) {
        if (std::ranges::find(keys, body.key) == keys.end() || body.shape.isNull()) {
            continue;
        }
        const geometry::Box box = body.shape.bounds();
        if (!all) {
            all = box;
        } else {
            all->min = {std::min(all->min.x, box.min.x), std::min(all->min.y, box.min.y), std::min(all->min.z, box.min.z)};
            all->max = {std::max(all->max.x, box.max.x), std::max(all->max.y, box.max.y), std::max(all->max.z, box.max.z)};
        }
    }
    const double width = all ? all->max.x - all->min.x : 0.0;
    commands_.push(std::make_unique<commands::DuplicateBodies>(keys, sketch::Vec3{width + 5.0, 0.0, 0.0}));
    statusBar()->showMessage(keys.size() == 1 ? QStringLiteral("Duplicado") : QStringLiteral("Duplicados %1 cuerpos").arg(keys.size()), 4000);
}

// --- Copiar y pegar cuerpos entre diseños (A7) ------------------------------------------------------------------
// Ctrl+C deja en el portapapeles del sistema la forma final de cada cuerpo (con su nombre y color) y, aparte, las claves
// para el duplicado paramétrico de siempre. Ctrl+V en el MISMO diseño (misma ventana y misma sesión del diseño) duplica
// como antes; en otro diseño u otra ventana pega los cuerpos como importados (sin la historia paramétrica).

namespace {

constexpr const char* kBodiesMime = "application/x-nufiocad-cuerpos";

// Pegar varios cuerpos importados como UNA operación del historial: una operación de importación por cuerpo y sus
// nombres y colores; un solo Deshacer los quita todos.
class PasteBodies final : public commands::Command {
public:
    explicit PasteBodies(std::vector<io::BodyClipboardEntry> bodies)
        : bodies_(std::move(bodies))
    {
    }

    void execute(document::Document& doc) override
    {
        oldInfo_ = doc.bodyInfo();
        std::set<std::string> used;
        for (const document::Body& body : doc.result().bodies) {
            used.insert(body.name);
        }
        if (adds_.empty()) {
            for (const io::BodyClipboardEntry& entry : bodies_) {
                auto feature = std::make_unique<document::ImportFeature>();
                feature->source = "portapapeles";
                feature->setName(entry.name);
                feature->brep = std::make_shared<const std::string>(entry.brep);
                adds_.push_back(std::make_unique<commands::AddFeature>(std::move(feature)));
            }
        }
        std::map<std::string, document::BodyInfo> info = doc.bodyInfo();
        for (std::size_t i = 0; i < adds_.size(); ++i) {
            adds_[i]->execute(doc);
            // Las claves no dependen del cálculo: «f<id>» con un sólido y «f<id>:c<n>» con varios.
            const std::string tag = "f" + std::to_string(adds_[i]->id());
            const io::BodyClipboardEntry& entry = bodies_[i];
            for (int n = 1; n <= std::max(1, entry.solids); ++n) {
                const std::string key = entry.solids <= 1 ? tag : tag + ":c" + std::to_string(n);
                document::BodyInfo item;
                const std::string base = entry.name.empty() ? std::string("Cuerpo") : entry.name;
                item.name = uniqueName(entry.solids <= 1 ? base : base + " " + std::to_string(n), used);
                used.insert(item.name);
                item.color = entry.color;
                info[key] = item;
            }
        }
        doc.setBodyInfo(info);
    }

    void undo(document::Document& doc) override
    {
        for (auto it = adds_.rbegin(); it != adds_.rend(); ++it) {
            (*it)->undo(doc);
        }
        if (oldInfo_) {
            doc.setBodyInfo(*oldInfo_);
        }
    }

    std::string label() const override { return "Pegar"; }

private:
    static std::string uniqueName(const std::string& base, const std::set<std::string>& used)
    {
        if (!used.contains(base)) {
            return base;
        }
        for (int n = 2; n < 100000; ++n) {
            const std::string name = base + " " + std::to_string(n);
            if (!used.contains(name)) {
                return name;
            }
        }
        return base + " (copia)";
    }

    std::vector<io::BodyClipboardEntry> bodies_;
    std::vector<std::unique_ptr<commands::AddFeature>> adds_;
    std::optional<std::map<std::string, document::BodyInfo>> oldInfo_;
};

} // namespace

// Quién copia: proceso, ventana y sesión del diseño (sube al crear o abrir otro): sirve para saber si un pegado vuelve al
// mismo diseño del que salió.
QString MainWindow::bodyClipboardOrigin() const
{
    return QStringLiteral("%1:%2:%3")
        .arg(QCoreApplication::applicationPid())
        .arg(reinterpret_cast<quintptr>(this))
        .arg(documentGeneration_);
}

void MainWindow::copyBodies()
{
    const std::vector<std::string> keys = selectedBodyKeys();
    if (keys.empty()) {
        statusBar()->showMessage(QStringLiteral("Elige antes un cuerpo en el navegador (o una cara en la vista) para copiarlo"), 5000);
        return;
    }
    if (importRun_.running()) {
        statusBar()->showMessage(QStringLiteral("Hay una importación o una copia en curso; espera a que termine para copiar"), 5000);
        return;
    }
    bodyClipboard_ = keys;
    struct Piece {
        geometry::Shape shape;
        std::string name;
        std::string color;
    };
    struct Outcome {
        std::vector<io::BodyClipboardEntry> entries;
        QString error;
    };
    std::vector<Piece> pieces;
    const std::map<std::string, document::BodyInfo> info = document_.bodyInfo();
    for (const document::Body& body : document_.result().bodies) {
        if (std::ranges::find(keys, body.key) == keys.end() || body.shape.isNull()) {
            continue;
        }
        const auto found = info.find(body.key);
        pieces.push_back({body.shape, body.name, found != info.end() ? found->second.color : std::string()});
    }
    if (pieces.empty()) {
        statusBar()->showMessage(QStringLiteral("Lo elegido no tiene geometría que copiar"), 5000);
        return;
    }
    auto outcome = std::make_shared<Outcome>();
    const std::string origin = bodyClipboardOrigin().toStdString();
    statusBar()->showMessage(QStringLiteral("Copiando… puedes seguir mirando el diseño"));
    importRun_.start(
        [outcome, pieces = std::move(pieces)] {
            try {
                for (const Piece& piece : pieces) {
                    outcome->entries.push_back(io::makeClipboardEntry(piece.shape, piece.name, piece.color));
                }
            } catch (const std::exception& e) {
                outcome->error = QString::fromUtf8(e.what());
            } catch (...) {
                outcome->error = QStringLiteral("error desconocido al preparar la copia");
            }
        },
        [this, outcome, origin] {
            updateBusyBadge();
            statusBar()->clearMessage();
            if (!outcome->error.isEmpty()) {
                statusBar()->showMessage(QStringLiteral("No se pudo copiar al portapapeles: %1").arg(outcome->error), 10000);
                return;
            }
            const std::string bytes = io::encodeBodyClipboard(origin, outcome->entries);
            auto* copied = new QMimeData;
            copied->setData(QString::fromLatin1(kBodiesMime), QByteArray(bytes.data(), static_cast<qsizetype>(bytes.size())));
            QGuiApplication::clipboard()->setMimeData(copied);
            const std::size_t n = outcome->entries.size();
            statusBar()->showMessage(n == 1 ? QStringLiteral("Copiado: Ctrl+V lo pega, aquí o en otro diseño")
                                            : QStringLiteral("Copiados %1 cuerpos: Ctrl+V los pega, aquí o en otro diseño").arg(n),
                                     4000);
        });
    updateBusyBadge();
}

void MainWindow::pasteBodies()
{
    const QMimeData* mime = QGuiApplication::clipboard()->mimeData();
    if (mime == nullptr || !mime->hasFormat(QString::fromLatin1(kBodiesMime))) {
        statusBar()->showMessage(QStringLiteral("El portapapeles no trae cuerpos de NufioCAD: elige un cuerpo y pulsa Ctrl+C"), 5000);
        return;
    }
    const QByteArray raw = mime->data(QString::fromLatin1(kBodiesMime));
    const std::string bytes(raw.constData(), static_cast<std::size_t>(raw.size()));
    std::string origin;
    try {
        origin = io::bodyClipboardOrigin(bytes);
    } catch (const std::exception& e) {
        statusBar()->showMessage(QString::fromUtf8(e.what()), 6000);
        return;
    }
    if (QString::fromStdString(origin) == bodyClipboardOrigin() && !bodyClipboard_.empty()) {
        duplicateBodies(bodyClipboard_);  // el mismo diseño: duplicado paramétrico, como siempre
        return;
    }
    if (importRun_.running()) {
        statusBar()->showMessage(QStringLiteral("Hay una importación o una copia en curso; espera a que termine para pegar"), 5000);
        return;
    }
    struct Outcome {
        std::vector<io::BodyClipboardEntry> bodies;
        QString error;
    };
    auto outcome = std::make_shared<Outcome>();
    const std::uint64_t generation = documentGeneration_;
    statusBar()->showMessage(QStringLiteral("Pegando… puedes seguir mirando el diseño"));
    importRun_.start(
        [outcome, bytes] {
            try {
                outcome->bodies = io::decodeBodyClipboard(bytes).bodies;
            } catch (const std::exception& e) {
                outcome->error = QString::fromUtf8(e.what());
            } catch (...) {
                outcome->error = QStringLiteral("error desconocido al leer los cuerpos copiados");
            }
        },
        [this, outcome, generation] {
            updateBusyBadge();
            statusBar()->clearMessage();
            if (!outcome->error.isEmpty()) {
                statusBar()->showMessage(QStringLiteral("No se pudo pegar: %1").arg(outcome->error), 8000);
                return;
            }
            if (generation != documentGeneration_) {
                statusBar()->showMessage(QStringLiteral("Se descartó el pegado: mientras tanto se abrió otro diseño"), 8000);
                return;
            }
            if (isEditing()) {
                statusBar()->showMessage(QStringLiteral("Hay un sketch o una herramienta abiertos: ciérralo y vuelve a pegar"), 8000);
                return;
            }
            const bool wasEmpty = document_.result().bodies.empty();
            const std::size_t n = outcome->bodies.size();
            commands_.push(std::make_unique<PasteBodies>(std::move(outcome->bodies)));
            whenComputed([this, wasEmpty] {
                if (wasEmpty) {
                    viewport_->fitAll();
                }
            });
            statusBar()->showMessage(n == 1 ? QStringLiteral("Pegado como cuerpo importado (sin historia paramétrica)")
                                            : QStringLiteral("Pegados %1 cuerpos como importados (sin historia paramétrica)").arg(n),
                                     6000);
        });
    updateBusyBadge();
}

void MainWindow::setBodiesFixed(const std::vector<std::string>& keys, bool fix)
{
    std::map<std::string, document::BodyInfo> info = document_.bodyInfo();
    for (const std::string& key : keys) {
        info[key].fixed = fix;
    }
    commands_.push(std::make_unique<commands::SetBodyInfo>(info));
    statusBar()->showMessage(fix ? QStringLiteral("Fijado: las uniones y alineaciones ya no lo mueven")
                                 : QStringLiteral("Soltado"),
                             4000);
}

void MainWindow::groupBodies(const std::vector<std::string>& keys)
{
    std::map<std::string, document::BodyInfo> info = document_.bodyInfo();
    const std::string suggestion = document::numberedComponent(info, "Componente");
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("Crear componente"),
                                               QStringLiteral("Nombre del componente con %1 cuerpo(s):").arg(keys.size()),
                                               QLineEdit::Normal, QString::fromStdString(suggestion), &ok)
                             .trimmed();
    if (!ok || name.isEmpty()) {
        return;
    }
    for (const std::string& key : keys) {
        info[key].component = name.toStdString();
    }
    commands_.push(std::make_unique<commands::SetBodyInfo>(info));
    statusBar()->showMessage(QStringLiteral("Componente «%1» creado").arg(name), 4000);
}


// --- Arrastrar piezas (A5 y A7) ------------------------------------------------------------------
// Siempre activo, como en Fusion (A6): pulsar un cuerpo y mover más de unos píxeles lo arrastra solo en X e Y (con
// «Dejar caer» su base queda en z = 0; sin él conserva la altura; Alt o Mayús mantenidos lo mueven solo en Z, y con «Dejar caer» solo Alt); con Ctrl, pegado a la rejilla; un clic sin mover selecciona; con un sketch o una herramienta abiertos no
// se arrastra; al soltar queda guardado como una operación Mover. Si el cuerpo está colocado por una
// unión, el arrastre solo deja moverse como la unión permite: una giratoria gira, una deslizante desliza (y los
// límites de la unión mandan); al soltar queda guardado el nuevo ángulo o desplazamiento en la propia unión.

namespace {

sketch::Vec3 minus(const sketch::Vec3& a, const sketch::Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
double dotOf(const sketch::Vec3& a, const sketch::Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
sketch::Vec3 crossOf(const sketch::Vec3& u, const sketch::Vec3& v)
{
    return {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
}

} // namespace

bool MainWindow::canDragBody(const std::string& key)
{
    // Sin avisos: se pregunta en cada pulsación, también en un simple clic de selección (el aviso sale en explainRefusedDrag
    // solo cuando de verdad se intenta arrastrar).
    return fixedMemberOf(key).empty() && !sketch_ && !tool_;
}

// El nombre del primer cuerpo fijo del componente de «key» (o de él mismo); vacío si ninguno lo está.
std::string MainWindow::fixedMemberOf(const std::string& key) const
{
    // Un componente se arrastra entero, y si alguno de sus cuerpos está fijo, no se mueve.
    const std::string component = document_.componentOf(key);
    for (const document::Body& body : document_.result().bodies) {
        const bool member = body.key == key || (!component.empty() && document_.componentOf(body.key) == component);
        if (member && document_.isFixed(body.key)) {
            return body.name.empty() ? body.key : body.name;
        }
    }
    return {};
}

void MainWindow::explainRefusedDrag(const std::string& key)
{
    if (sketch_ || tool_) {
        return;  // con una herramienta abierta no se arrastra, y no hace falta decirlo en cada clic
    }
    if (const std::string fixed = fixedMemberOf(key); !fixed.empty()) {
        statusBar()->showMessage(QStringLiteral("«%1» está fijo: no se arrastra (clic derecho › Soltar en el navegador)")
                                     .arg(QString::fromStdString(fixed)),
                                 5000);
    }
}

void MainWindow::beginBodyDrag(const std::string& key, const sketch::Vec3& grab)
{
    auto drag = std::make_unique<BodyDragState>();
    drag->grab = grab;
    const document::ModelState& state = document_.result();
    // ¿La coloca una unión? (la última que la mueve)
    for (auto it = state.joints.rbegin(); it != state.joints.rend(); ++it) {
        if (std::ranges::find(it->second.moved, key) == it->second.moved.end()) {
            continue;
        }
        const auto* joint = dynamic_cast<const document::JointFeature*>(document_.findFeature(it->first));
        if (joint == nullptr || joint->suppressed()) {
            continue;
        }
        drag->joint = true;
        drag->jointId = it->first;
        drag->axis = it->second;
        drag->original = joint->clone();
        drag->startValue = it->second.dof == 1 ? joint->slide : joint->angle;
        drag->group = it->second.moved;
        break;
    }
    if (!drag->joint) {
        const std::string component = document_.componentOf(key);
        for (const document::Body& body : state.bodies) {
            if (body.key == key || (!component.empty() && document_.componentOf(body.key) == component)) {
                drag->group.push_back(body.key);
            }
        }
        // El que se agarró va primero (es el principal de la operación Mover).
        std::ranges::stable_partition(drag->group, [&](const std::string& k) { return k == key; });
        std::vector<geometry::Shape> shapes;
        for (const std::string& k : drag->group) {
            for (const document::Body& body : state.bodies) {
                if (body.key == k) {
                    shapes.push_back(body.shape);
                }
            }
        }
        // «Dejar caer»: la base del grupo (su z mínima) queda en z = 0, también la altura de partida si estaba en el aire.
        // Con la caja ajustada: la de bounds() lleva holgura y en piezas curvas o giradas dejaba la base un poco en el aire.
        if (dropToPlane_ && !shapes.empty()) {
            double lowest = shapes.front().tightBounds().min.z;
            for (const geometry::Shape& shape : shapes) {
                lowest = std::min(lowest, shape.tightBounds().min.z);
            }
            drag->dropZ = -lowest;
        }
        drag->translation = {0.0, 0.0, drag->dropZ};
        // Alt (al pulsar o durante el arrastre) sube y baja en los dos casos; con «Dejar caer» encendido no se vuelve a
        // dejar caer: la pieza queda a la altura elegida, medida desde su posición ya caída.
        viewport_->setBodyDragMotion(dropToPlane_ ? render::Viewport::BodyDragMotion::GroundOrAltVertical
                                                  : render::Viewport::BodyDragMotion::GroundOrShiftVertical,
                                     drag->dropZ);
        viewport_->showGhost(shapes);
        viewport_->setGhostMotion({}, {}, drag->translation);
    } else {
        viewport_->setBodyDragMotion(render::Viewport::BodyDragMotion::Screen);
    }
    const bool landing = !drag->joint && std::abs(drag->dropZ) > 1e-6;
    const bool dropping = !drag->joint && dropToPlane_;
    bodyDrag_ = std::move(drag);
    QString message = QStringLiteral("Arrastrando: Ctrl pega a la rejilla; los fijos no se mueven; con una unión solo se mueve como ella permite");
    if (dropping) {
        message = landing ? QStringLiteral("La pieza baja al plano XY al arrastrarla (Dejar caer, en el menú Vista); mantén Alt: solo altura; Ctrl pega a la rejilla")
                          : QStringLiteral("Arrastrando sobre el plano XY (Dejar caer); mantén Alt: solo altura; Ctrl pega a la rejilla");
    } else if (!bodyDrag_->joint) {
        message = QStringLiteral("Arrastrando en X e Y conservando la altura: mantén Alt (o Mayús): solo altura; Ctrl pega a la rejilla");
    }
    statusBar()->showMessage(message, 6000);
}

void MainWindow::moveBodyDrag(const sketch::Vec3& delta, bool snap)
{
    if (!bodyDrag_) {
        return;
    }
    BodyDragState& drag = *bodyDrag_;
    if (!drag.joint) {
        sketch::Vec3 t = delta;
        if (snap) {
            const double step = std::max(viewport_->sketchGridStep(), 0.1);
            t = {std::round(t.x / step) * step, std::round(t.y / step) * step, std::round(t.z / step) * step};
        }
        t.z += drag.dropZ;  // la bajada al plano va en el mismo Mover (no se redondea: la base debe quedar en z = 0)
        drag.translation = t;
        viewport_->setGhostMotion({}, {}, t);
        return;
    }
    // Con una unión: el arrastre se convierte en el giro o el deslizamiento que ella permite.
    auto edited = drag.original->clone();
    auto& joint = static_cast<document::JointFeature&>(*edited);
    if (drag.axis.dof == 0) {
        const sketch::Vec3 dir = drag.axis.direction;
        const sketch::Vec3 v = minus(drag.grab, drag.axis.origin);
        const double along = dotOf(v, dir);
        sketch::Vec3 radial{v.x - dir.x * along, v.y - dir.y * along, v.z - dir.z * along};
        double radius = std::sqrt(dotOf(radial, radial));
        if (radius < 1e-6) {
            radius = 10.0;  // agarrado justo sobre el eje: se gira con un brazo de 10 mm
            radial = drag.axis.xAxis;
        }
        sketch::Vec3 tangent = crossOf(dir, radial);
        const double len = std::sqrt(dotOf(tangent, tangent));
        tangent = {tangent.x / len, tangent.y / len, tangent.z / len};
        double angle = dotOf(delta, tangent) / radius;
        if (snap) {
            const double step = 15.0 * std::numbers::pi / 180.0;
            angle = std::round((drag.startValue + angle) / step) * step - drag.startValue;
        }
        joint.angle = drag.startValue + angle;
    } else {
        double slide = dotOf(delta, drag.axis.xAxis);
        if (snap) {
            const double step = std::max(viewport_->sketchGridStep(), 0.1);
            slide = std::round((drag.startValue + slide) / step) * step - drag.startValue;
        }
        joint.slide = drag.startValue + slide;
    }
    drag.edited = std::move(edited);
    // En vivo: la unión se rehace con el valor de ahora (sin deshacer; al soltar se guarda una sola edición).
    document_.replaceFeature(drag.jointId, drag.edited->clone());
}

void MainWindow::endBodyDrag(bool moved)
{
    if (!bodyDrag_) {
        return;
    }
    std::unique_ptr<BodyDragState> drag = std::move(bodyDrag_);
    viewport_->hideGhost();
    viewport_->clearModelSelection();
    if (drag->joint) {
        // Se vuelve a lo de antes para que el comando guarde el cambio como una edición que se puede deshacer.
        document_.replaceFeature(drag->jointId, drag->original->clone());
        if (moved && drag->edited) {
            commands_.push(std::make_unique<commands::EditFeature>(drag->jointId, std::move(drag->edited), "Mover una unión"));
            statusBar()->showMessage(QStringLiteral("Posición de la unión guardada"), 4000);
        }
        return;
    }
    if (!moved || (std::abs(drag->translation.x) + std::abs(drag->translation.y) + std::abs(drag->translation.z)) < 1e-9) {
        return;
    }
    auto move = std::make_unique<document::MoveFeature>();
    move->body = drag->group.front();
    move->alsoMove.assign(drag->group.begin() + 1, drag->group.end());
    move->translation = drag->translation;
    commands_.push(std::make_unique<commands::AddFeature>(std::move(move)));
    statusBar()->showMessage(QStringLiteral("Posición guardada como una operación Mover"), 4000);
}

void MainWindow::connectBodyDrag()
{
    viewport_->setBodyDragFilter([this](const std::string& key) { return canDragBody(key); });
    connect(viewport_, &render::Viewport::bodyDragRefused, this,
            [this](const QString& key) { explainRefusedDrag(key.toStdString()); });
    connect(viewport_, &render::Viewport::bodyDragStarted, this,
            [this](const QString& key, const sketch::Vec3& grab) { beginBodyDrag(key.toStdString(), grab); });
    connect(viewport_, &render::Viewport::bodyDragged, this,
            [this](const QString&, const sketch::Vec3& delta, bool snap) { moveBodyDrag(delta, snap); });
    connect(viewport_, &render::Viewport::bodyDragFinished, this,
            [this](const QString&, bool moved) { endBodyDrag(moved); });
}

} // namespace nuf::app
