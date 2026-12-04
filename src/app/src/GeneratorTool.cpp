#include "GeneratorTool.hpp"
#include "Units.hpp"
#include "Theme.hpp"

#include "ExpressionSpinBox.hpp"

#include <nuf/document/Document.hpp>
#include <nuf/render/Viewport.hpp>

#include <QComboBox>
#include <QFontComboBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QToolButton>
#include <QSettings>
#include <QVBoxLayout>
#include <QTimer>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>

namespace nuf::app {

GeneratorTool::GeneratorTool(document::Document& document, render::Viewport& viewport,
                             const document::Generator& generator)
    : FeatureTool(document, viewport, std::nullopt)
    , generator_(generator)
{
}

GeneratorTool::GeneratorTool(document::Document& document, render::Viewport& viewport, const document::Generator& generator,
                             document::FeatureId lead, document::GeneratorValues initial, std::string suffix)
    : FeatureTool(document, viewport, std::nullopt)
    , generator_(generator)
    , lead_(lead)
    , initial_(std::move(initial))
    , hasInitial_(true)
    , suffix_(std::move(suffix))
{
}

void GeneratorTool::createFields(QFormLayout* form)
{
    form_ = form;
    std::string currentGroup;
    for (document::GeneratorField f : generator_.fields()) {
        // Un formulario nuevo parte de las últimas respuestas que se aceptaron con este generador.
        if (!hasInitial_) {
            QSettings settings;
            const QString base = QStringLiteral("generator/%1/").arg(QString::fromStdString(generator_.id()));
            const QString key = base + QString::fromStdString(f.key);
            if (f.kind == document::GeneratorField::Kind::Text || f.kind == document::GeneratorField::Kind::Font) {
                if (settings.contains(key)) {
                    f.text = settings.value(key).toString().toStdString();
                }
            } else if (settings.contains(key)) {
                f.value = std::clamp(settings.value(key).toDouble(), f.kind == document::GeneratorField::Kind::Choice ? 0.0 : f.min,
                                     f.kind == document::GeneratorField::Kind::Choice ? double(f.choices.size()) - 1.0 : f.max);
            }
        }
        // Al reabrir, el formulario parte de las respuestas de antes.
        if (hasInitial_) {
            if (const auto it = initial_.find(f.key); it != initial_.end()) {
                f.value = it->second;
            }
            if (const auto it = initial_.texts.find(f.key); it != initial_.texts.end()) {
                f.text = it->second;
            }
        }
        QWidget* widget = nullptr;
        if (f.kind == document::GeneratorField::Kind::Text && f.multiline) {
            auto* edit = new QPlainTextEdit(QString::fromStdString(f.text));
            edit->setMaximumHeight(int(edit->fontMetrics().lineSpacing() * 4.5));
            edit->setTabChangesFocus(true);
            connect(edit, &QPlainTextEdit::textChanged, this, [this] { updatePreview(); });
            widget = edit;
        } else if (f.kind == document::GeneratorField::Kind::Text) {
            auto* edit = new QLineEdit(QString::fromStdString(f.text));
            connect(edit, &QLineEdit::textChanged, this, [this] { updatePreview(); });
            widget = edit;
        } else if (f.kind == document::GeneratorField::Kind::Font) {
            auto* box = new QFontComboBox();
            box->setFontFilters(QFontComboBox::ScalableFonts);
            if (!f.text.empty()) {
                box->setCurrentFont(QFont(QString::fromStdString(f.text)));
            }
            connect(box, &QFontComboBox::currentFontChanged, this, [this] { updatePreview(); });
            widget = box;
        } else if (f.kind == document::GeneratorField::Kind::Count || f.kind == document::GeneratorField::Kind::Angle) {
            auto* box = new ExpressionSpinBox();
            const bool count = f.kind == document::GeneratorField::Kind::Count;
            box->setRange(f.min, f.max);
            box->setDecimals(count ? 0 : 1);
            box->setValue(f.value);
            if (!count) {
                setUnit(box, QStringLiteral("°"));
            }
            box->setKeyboardTracking(false);
            connect(box, &QDoubleSpinBox::valueChanged, this, [this] { updatePreview(); });
            widget = box;
        } else if (f.kind == document::GeneratorField::Kind::Choice) {
            auto* box = new QComboBox();
            for (const std::string& choice : f.choices) {
                box->addItem(QString::fromStdString(choice));
            }
            box->setCurrentIndex(int(f.value));
            connect(box, &QComboBox::currentIndexChanged, this, [this] {
                updateVisibility();
                updatePreview();
            });
            widget = box;
        } else {
            auto* box = new ExpressionSpinBox();
            box->setRange(f.min, f.max);
            box->setDecimals(2);
            box->setValue(f.value);
            box->setLength(true);
            box->setKeyboardTracking(false);
            connect(box, &QDoubleSpinBox::valueChanged, this, [this] { updatePreview(); });
            widget = box;
        }
        // La ayuda se ve siempre, en pequeño y en gris bajo el campo (y también como tooltip).
        auto* container = new QWidget();
        auto* column = new QVBoxLayout(container);
        column->setContentsMargins(0, 0, 0, 0);
        column->setSpacing(1);
        column->addWidget(widget);
        // La ayuda sale como tooltip al dejar el ratón sobre el campo.
        if (!f.hint.empty()) {
            widget->setToolTip(Units::instance().localize(QString::fromStdString(f.hint)));
        }
        // Sección plegable (U8): un encabezado cuando cambia el grupo; plegarlo oculta sus preguntas.
        if (!f.group.empty() && f.group != currentGroup) {
            currentGroup = f.group;
            auto* header = new QToolButton();
            header->setObjectName(QStringLiteral("groupHeader"));
            header->setText(QString::fromStdString(f.group));
            header->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
            header->setArrowType(Qt::DownArrow);
            header->setAutoRaise(true);
            header->setCheckable(true);
            header->setChecked(true);
            header->setStyleSheet(QStringLiteral("QToolButton { font-weight: 600; text-align: left; padding: 2px 0; }"));
            header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            const std::string name = f.group;
            connect(header, &QToolButton::toggled, this, [this, header, name](bool open) {
                header->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
                if (open) {
                    collapsedGroups_.erase(name);
                } else {
                    collapsedGroups_.insert(name);
                }
                updateVisibility();
            });
            form->addRow(header);
        }
        form->addRow(QString::fromStdString(f.label), container);
        rows_.push_back({f, widget, container});
        // Las preguntas que son una medida sobre una pieza señalan esa medida en la vista mientras se editan.
        if ((generator_.arrows().count(f.key) != 0 || generator_.arcs().count(f.key) != 0) && f.kind != document::GeneratorField::Kind::Choice &&
            f.kind != document::GeneratorField::Kind::Text && f.kind != document::GeneratorField::Kind::Font) {
            track(f.key.c_str(), static_cast<QDoubleSpinBox*>(widget));
        }
    }
    // Espina de pescado sin ángulo de hélice (Par de engranajes): se pone el recomendado y se avisa en naranja.
    {
        QComboBox* spine = nullptr;
        QDoubleSpinBox* helix = nullptr;
        for (const Row& row : rows_) {
            if (row.field.key == "espina") {
                spine = qobject_cast<QComboBox*>(row.widget);
            } else if (row.field.key == "helice") {
                helix = qobject_cast<QDoubleSpinBox*>(row.widget);
            }
        }
        if (spine != nullptr && helix != nullptr) {
            connect(spine, &QComboBox::currentIndexChanged, this, [this, spine, helix] {
                if (spine->currentIndex() == 1 && helix->value() < 0.01) {
                    {
                        const QSignalBlocker blocker(helix);
                        helix->setValue(20.0);
                    }
                    setNotice(QStringLiteral("Se puso automáticamente un ángulo de hélice de 20° (el recomendado para la espina de "
                                             "pescado, entre 20° y 30°); cámbialo si quieres otro."),
                              helix);
                    updatePreview();
                } else if (spine->currentIndex() == 0) {
                    clearNotice();
                }
            });
        }
    }
    auto* reset = new QPushButton(QStringLiteral("Restablecer valores"));
    reset->setToolTip(QStringLiteral("Vuelve todas las respuestas a las que trae el generador y olvida las que se recordaban"));
    connect(reset, &QPushButton::clicked, this, [this] { resetValues(); });
    form->addRow(QString(), reset);
    updateVisibility();
}

// Todas las respuestas vuelven a las del generador, y se olvidan las recordadas de formularios anteriores.
void GeneratorTool::resetValues()
{
    clearNotice();
    QSettings settings;
    settings.remove(QStringLiteral("generator/%1").arg(QString::fromStdString(generator_.id())));
    updating_ = true;
    for (const document::GeneratorField& f : generator_.fields()) {
        const auto row = std::ranges::find_if(rows_, [&](const Row& r) { return r.field.key == f.key; });
        if (row == rows_.end()) {
            continue;
        }
        if (f.kind == document::GeneratorField::Kind::Text && f.multiline) {
            static_cast<QPlainTextEdit*>(row->widget)->setPlainText(QString::fromStdString(f.text));
        } else if (f.kind == document::GeneratorField::Kind::Text) {
            static_cast<QLineEdit*>(row->widget)->setText(QString::fromStdString(f.text));
        } else if (f.kind == document::GeneratorField::Kind::Font) {
            if (!f.text.empty()) {
                static_cast<QFontComboBox*>(row->widget)->setCurrentFont(QFont(QString::fromStdString(f.text)));
            }
        } else if (f.kind == document::GeneratorField::Kind::Choice) {
            static_cast<QComboBox*>(row->widget)->setCurrentIndex(int(f.value));
        } else {
            static_cast<QDoubleSpinBox*>(row->widget)->setValue(f.value);
        }
    }
    updating_ = false;
    updateVisibility();
    updatePreview();
}

void GeneratorTool::updateVisibility()
{
    // Una pregunta se ve si la elección de la que depende vale lo que toca y esa elección se ve también (las
    // preguntas pueden depender unas de otras: la forma, luego el cierre, luego las medidas del cierre).
    const std::function<bool(const Row&)> shown = [&](const Row& row) {
        if (row.field.showKey.empty()) {
            return true;
        }
        for (const Row& other : rows_) {
            if (other.field.key == row.field.showKey) {
                return static_cast<QComboBox*>(other.widget)->currentIndex() == row.field.showIndex && shown(other);
            }
        }
        return true;
    };
    for (const Row& row : rows_) {
        const bool visible = shown(row);
        form_->setRowVisible(row.container, visible && !collapsedGroups_.contains(row.field.group));
    }
}

QString GeneratorTool::inputsText() const
{
    QString text = QString::fromStdString(generator_.description());
    if (!rows_.empty()) {
        const std::string summary = generator_.summary(values());
        if (!summary.empty()) {
            text += QStringLiteral("\n") + QString::fromStdString(summary);
        }
        // Si la última vista previa se corrió para no pisar lo que ya hay, se dice dónde y por qué.
        if (lastRecipe_ && (lastRecipe_->placedX != 0.0 || lastRecipe_->placedY != 0.0)) {
            const bool alongX = lastRecipe_->placedX != 0.0;
            text += QStringLiteral("\nColocado en %1 = %2 mm para no pisar lo que ya hay.")
                        .arg(alongX ? QStringLiteral("X") : QStringLiteral("Y"))
                        .arg(QLocale().toString(alongX ? lastRecipe_->placedX : lastRecipe_->placedY, 'f', 1));
        }
    }
    return text;
}

document::GeneratorValues GeneratorTool::values() const
{
    document::GeneratorValues result;
    for (const Row& row : rows_) {
        if (row.field.kind == document::GeneratorField::Kind::Text && row.field.multiline) {
            result.texts[row.field.key] = static_cast<QPlainTextEdit*>(row.widget)->toPlainText().toStdString();
        } else if (row.field.kind == document::GeneratorField::Kind::Text) {
            result.texts[row.field.key] = static_cast<QLineEdit*>(row.widget)->text().toStdString();
        } else if (row.field.kind == document::GeneratorField::Kind::Font) {
            result.texts[row.field.key] = static_cast<QFontComboBox*>(row.widget)->currentFont().family().toStdString();
        } else if (row.field.kind == document::GeneratorField::Kind::Choice) {
            result[row.field.key] = double(static_cast<QComboBox*>(row.widget)->currentIndex());
        } else {
            result[row.field.key] = static_cast<QDoubleSpinBox*>(row.widget)->value();
        }
    }
    // Sitio libre (MD8): un generador nuevo anota lo que ya hay en el diseño para no crear sus piezas encima; uno reabierto
    // conserva lo que anotó al crearse (así su sitio no cambia aunque el diseño haya cambiado después).
    if (!occupiedKnown_) {
        // Una sola vez: medir los cuerpos cuesta, y el diseño no cambia mientras el formulario está abierto.
        if (lead_ == 0) {
            document::setOccupied(occupied_, before().bodies);
        } else {
            document::copyOccupied(occupied_, initial_);
        }
        occupiedKnown_ = true;
    }
    document::copyOccupied(result, occupied_);
    return result;
}

document::Recipe GeneratorTool::recipe() const
{
    const document::GeneratorValues v = values();
    if (lastRecipe_ && lastKey_ == document::encodeValues(v)) {
        // Las mismas respuestas que la vista previa: se copia su receta en vez de armarla otra vez.
        document::Recipe copy;
        copy.parameters = lastRecipe_->parameters;
        copy.bodyNames = lastRecipe_->bodyNames;
        copy.fixedBodies = lastRecipe_->fixedBodies;
        copy.component = lastRecipe_->component;
        copy.origin = lastRecipe_->origin;
        copy.placedX = lastRecipe_->placedX;
        copy.placedY = lastRecipe_->placedY;
        for (const auto& feature : lastRecipe_->features) {
            copy.features.push_back(feature->clone());
        }
        return copy;
    }
    const std::string suffix = lead_ != 0 ? suffix_ : document::freeSuffix(document_, generator_, v);
    document::Recipe made = generator_.make(v, suffix);
    made.origin = {generator_.id(), suffix, document::encodeValues(v), 0};
    return made;
}

void GeneratorTool::stopPreview()
{
    previewRun_.cancel();
    emit computingChanged(false);
    if (timer_ != nullptr) {
        timer_->stop();
    }
    updating_ = true;
}

void GeneratorTool::accept()
{
    // Se recuerdan las respuestas para el próximo formulario de este generador.
    if (lead_ == 0 && !hasInitial_) {
        const document::GeneratorValues v = values();
        QSettings settings;
        const QString base = QStringLiteral("generator/%1/").arg(QString::fromStdString(generator_.id()));
        for (const auto& [key, value] : v) {
            if (key.starts_with("colocar_")) {
                continue;  // el sitio libre se calcula para cada diseño: no es una respuesta que recordar
            }
            settings.setValue(base + QString::fromStdString(key), value);
        }
        for (const auto& [key, text] : v.texts) {
            settings.setValue(base + QString::fromStdString(key), QString::fromStdString(text));
        }
    }
    emit accepted();
}

// La vista previa: el diseño que saldría se calcula en un documento aparte (solo lo generado) y se muestra junto a
// lo que ya hay.
void GeneratorTool::updatePreview()
{
    if (updating_ || !panel_) {
        return;
    }
    inputsLabel_->setText(inputsText());
    if (previewed_) {
        if (timer_ == nullptr) {
            timer_ = new QTimer(this);
            timer_->setSingleShot(true);
            connect(timer_, &QTimer::timeout, this, [this] {
                previewed_ = false;  // calcular ya
                updatePreview();
            });
        }
        statusLabel_->setText(QStringLiteral("<span style='color:%1'>Calculando…</span>").arg(toneColor(Tone::Muted)));
        timer_->start(previewDelayMs());
        return;
    }
    const bool first = !firstDone_;
    firstDone_ = true;
    previewed_ = true;
    if (timer_ != nullptr) {
        timer_->stop();
    }
    // El diseño se calcula en un hilo aparte (una caja con tapa o un par de engranajes tardan segundos). Aquí, en el
    // hilo de la interfaz, solo se leen los cuadros y el nombre libre de los parámetros (lo único que toca el documento
    // o los widgets); armar la receta (en el Letrero incluye buscar la fuente y unir los contornos de las letras) y
    // aplicarla corren en el hilo de trabajo, sobre copias.
    auto calculation = std::make_shared<Calculation>();
    const document::GeneratorValues v = values();
    const document::Generator& generator = generator_;  // un generador es un objeto fijo, sin estado
    const std::string key = document::encodeValues(v);
    const auto present = [this, calculation, first, key] {
        emit computingChanged(false);
        if (panel_) {
            if (calculation->recipe && calculation->problem.empty()) {
                lastKey_ = key;
                lastRecipe_ = calculation->recipe;
            }
            showResult(*calculation, first);
        }
    };
    okButton_->setEnabled(false);
    QTimer::singleShot(300, this, [this] {
        if (previewRun_.running() && statusLabel_ != nullptr) {
            statusLabel_->setText(QStringLiteral("<span style='color:%1'>Calculando…</span>").arg(toneColor(Tone::Muted)));
        }
    });
    emit computingChanged(true);
    previewRun_.start(
        // El sufijo libre de los parámetros también se busca allí: arma la receta (con medidas imposibles lanza una excepción,
        // que aquí se explica y en el hilo de la interfaz cerraría el programa).
        [calculation, v, &generator, fixed = lead_ != 0, own = suffix_, used = document_.parameters()] {
            document::Document& scratch = calculation->scratch;
            std::string& problem = calculation->problem;
            const auto explain = [&problem](const char* what) {
                problem = what;
                if (problem.find_first_not_of(' ') == std::string::npos) {
                    problem = "No se pudo calcular con esos valores";
                }
            };
            try {
                const std::string suffix = fixed ? own : document::freeSuffix(used, generator, v);
                document::Recipe made = generator.make(v, suffix);
                made.origin = {generator.id(), suffix, document::encodeValues(v), 0};
                calculation->recipe = std::make_shared<const document::Recipe>(std::move(made));
                document::applyRecipe(scratch, *calculation->recipe);
                for (std::size_t i = 0; i < scratch.featureCount() && problem.empty(); ++i) {
                    const document::FeatureStatus status = scratch.status(scratch.feature(i).id());
                    if (status.health == document::Health::Error) {
                        problem = scratch.feature(i).name() + ": " + status.message;
                    }
                }
            } catch (const std::exception& e) {
                explain(e.what());
            } catch (...) {
                explain("");
            }
        },
        present);
}

// En el hilo de la interfaz, ya calculado el diseño: se dibuja junto a lo que hay.
void GeneratorTool::showResult(const Calculation& calculation, bool first)
{
    const document::Document& scratch = calculation.scratch;
    const std::string& problem = calculation.problem;
    if (inputsLabel_ != nullptr) inputsLabel_->setText(inputsText());  // «Colocado en X = …» depende de lo que esta vista previa midió
    bounds_.clear();
    for (const document::Body& body : scratch.result().bodies) {
        bounds_.push_back(body.shape.bounds());
    }
    std::vector<document::Body> shown;
    // Al reabrir, lo que ya había sacado el generador se oculta: lo sustituye la vista previa.
    std::vector<std::string> replaced;
    for (const document::FeatureId id : document::generatedGroup(document_, lead_)) {
        replaced.push_back(document_.findFeature(id)->tag());
    }
    for (const document::Body& body : before().bodies) {
        const bool old = std::ranges::any_of(replaced, [&](const std::string& tag) {
            return body.key.rfind(tag, 0) == 0 && (body.key.size() == tag.size() || !std::isdigit(static_cast<unsigned char>(body.key[tag.size()])));
        });
        if (!old) {
            shown.push_back(body);
        }
    }
    for (const document::Body& body : scratch.result().bodies) {
        shown.push_back({"gen:" + body.key, body.name, body.shape});
    }
    viewport_.showBodies(shown);
    if (first) {
        viewport_.fitAll();
    }
    refreshArrow();
    std::vector<std::pair<std::string, QWidget*>> widgets;
    for (const Row& row : rows_) {
        widgets.emplace_back(row.field.key, row.widget);
    }
    if (problem.empty()) {
        showStatus(QString(), Mark::None, widgets);
        okButton_->setEnabled(true);
    } else {
        showStatus(Units::instance().localize(QString::fromStdString(problem)), Mark::Error, widgets);
        okButton_->setEnabled(false);
    }
}

} // namespace nuf::app

namespace nuf::app {

std::optional<FeatureTool::Arrow> GeneratorTool::dimensionArrow(const std::string& key) const
{
    const auto specs = generator_.arrows();
    const auto spec = specs.find(key);
    const auto row = std::ranges::find_if(rows_, [&](const Row& r) { return r.field.key == key; });
    if (spec == specs.end() || row == rows_.end()) {
        return std::nullopt;
    }
    const document::GeneratorValues answers = values();
    const char axis = spec->second.axisOf ? spec->second.axisOf(answers) : spec->second.axis;
    if (spec->second.body == document::Generator::kWorld) {
        // Un punto del diseño: no hace falta la vista previa (la flecha sale aunque la pieza aún se esté calculando).
        const std::array<double, 3> start = spec->second.at(answers);
        const double length = spec->second.length ? spec->second.length(answers) : static_cast<QDoubleSpinBox*>(row->widget)->value();
        const sketch::Vec3 along = axis == 'x' ? sketch::Vec3{1.0, 0.0, 0.0} : axis == 'y' ? sketch::Vec3{0.0, 1.0, 0.0} : sketch::Vec3{0.0, 0.0, 1.0};
        sketch::Vec3 first{start[0] + placedX(), start[1] + placedY(), start[2]};
        if (spec->second.centered) {
            first = {first.x - along.x * length / 2.0, first.y - along.y * length / 2.0, first.z - along.z * length / 2.0};
        }
        return arrowAlong(first, along, length);
    }
    if (spec->second.body < 0 || std::size_t(spec->second.body) >= bounds_.size()) {
        return std::nullopt;
    }
    const geometry::Box& box = bounds_[std::size_t(spec->second.body)];
    if (box.empty) {
        return std::nullopt;
    }
    const double value = spec->second.length ? spec->second.length(answers) : static_cast<QDoubleSpinBox*>(row->widget)->value();
    const sketch::Vec3 center{(box.min.x + box.max.x) / 2.0, (box.min.y + box.max.y) / 2.0, (box.min.z + box.max.z) / 2.0};
    sketch::Vec3 from = center;
    sketch::Vec3 dir{};
    const bool centered = spec->second.centered;
    if (spec->second.at) {
        // Un punto concreto del cuerpo (un poste, un agujero): a partir de su esquina mínima; «kCenter» = su centro.
        const std::array<double, 3> offset = spec->second.at(answers);
        const auto place = [](double low, double middle, double shift) { return std::isnan(shift) ? middle : low + shift; };
        from = {place(box.min.x, center.x, offset[0]), place(box.min.y, center.y, offset[1]), place(box.min.z, center.z, offset[2])};
        dir = axis == 'x' ? sketch::Vec3{1.0, 0.0, 0.0} : axis == 'y' ? sketch::Vec3{0.0, 1.0, 0.0} : sketch::Vec3{0.0, 0.0, 1.0};
        if (centered) {
            return arrowAlong({from.x - dir.x * value / 2.0, from.y - dir.y * value / 2.0, from.z - dir.z * value / 2.0}, dir, value);
        }
        return arrowAlong(from, dir, value);
    }
    switch (axis) {
    case 'x':
        from.x = spec->second.fromMax ? box.max.x : box.min.x;
        dir = {1.0, 0.0, 0.0};
        break;
    case 'y':
        from.y = spec->second.fromMax ? box.max.y : box.min.y;
        dir = {0.0, 1.0, 0.0};
        break;
    default:
        from.z = spec->second.fromMax ? box.max.z : box.min.z;
        dir = {0.0, 0.0, 1.0};
        break;
    }
    if (centered) {
        return arrowAlong({from.x - dir.x * value / 2.0, from.y - dir.y * value / 2.0, from.z - dir.z * value / 2.0}, dir, value);
    }
    return arrowAlong(from, dir, spec->second.fromMax ? -value : value);
}

std::optional<FeatureTool::Arc> GeneratorTool::dimensionArc(const std::string& key) const
{
    // Una pregunta que es un ángulo (presión, hélice): el arco sale de lo que dice el generador, en coordenadas del diseño.
    const auto specs = generator_.arcs();
    const auto spec = specs.find(key);
    const auto row = std::ranges::find_if(rows_, [&](const Row& r) { return r.field.key == key; });
    if (spec == specs.end() || row == rows_.end()) {
        return std::nullopt;
    }
    const document::GeneratorValues answers = values();
    const auto direction = [](char axis) {
        return axis == 'x' ? sketch::Vec3{1.0, 0.0, 0.0} : axis == 'y' ? sketch::Vec3{0.0, 1.0, 0.0} : sketch::Vec3{0.0, 0.0, 1.0};
    };
    const std::array<double, 3> at = spec->second.center(answers);
    const sketch::Vec3 center{at[0] + placedX(), at[1] + placedY(), at[2]};
    const sketch::Vec3 start = direction(spec->second.startAxis);
    const double radius = spec->second.radius(answers) * spec->second.startSign;
    constexpr double kDegrees = 3.14159265358979323846 / 180.0;
    return Arc{center, direction(spec->second.axis), {center.x + start.x * radius, center.y + start.y * radius, center.z + start.z * radius},
               static_cast<QDoubleSpinBox*>(row->widget)->value() * kDegrees};
}

} // namespace nuf::app
