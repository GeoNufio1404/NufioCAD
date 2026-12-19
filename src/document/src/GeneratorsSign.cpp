// Generador de letreros.
#include "GeneratorsSupport.hpp"
#include <nuf/document/Generators.hpp>

#include <nuf/document/Features.hpp>
#include <nuf/geometry/DisplayUnits.hpp>
#include <nuf/geometry/Modeling.hpp>
#include <nuf/sketch/Dxf.hpp>
#include <nuf/sketch/Profiles.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <stdexcept>


namespace nuf::document {

using namespace detail;

namespace {

// La distancia de una línea base a la siguiente en un letrero (mm). Con «interlinea_pct»: ese porcentaje de una línea normal (1,2
// veces el tamaño del texto). Los diseños anteriores guardaron «interlinea», el espacio extra en mm sobre 1,1 veces el tamaño (y
// los anteriores a eso, nada: 2 mm); siguen dando exactamente lo mismo.
double lineSpacingMm(const GeneratorValues& v)
{
    const double height = v.at("altura_texto");
    if (const auto it = v.find("interlinea_pct"); it != v.end()) {
        return height * 1.2 * it->second / 100.0;
    }
    return height * 1.1 + answer(v, "interlinea", 2.0);
}

class Sign final : public Generator {
public:
    std::string category() const override { return "Letreros"; }
    std::string id() const override { return "letrero"; }
    std::string title() const override { return "Letrero o llavero"; }
    std::string icon() const override { return "sign-solid"; }
    std::string description() const override
    {
        return "Placa con tu texto en relieve (en otro cuerpo, para otro color) o grabado, con una anilla opcional "
               "para llavero.";
    }

    std::vector<GeneratorField> fields() const override
    {
        using K = GeneratorField::Kind;
        const auto length = [](std::string key, std::string label, double value, double min, double max,
                               std::string hint = {}, std::string showKey = {}, int showIndex = 0) {
            GeneratorField f;
            f.key = std::move(key);
            f.label = std::move(label);
            f.kind = K::Length;
            f.value = value;
            f.min = min;
            f.max = max;
            f.hint = std::move(hint);
            f.showKey = std::move(showKey);
            f.showIndex = showIndex;
            return f;
        };
        const auto choice = [](std::string key, std::string label, std::vector<std::string> choices) {
            GeneratorField f;
            f.key = std::move(key);
            f.label = std::move(label);
            f.kind = K::Choice;
            f.choices = std::move(choices);
            return f;
        };
        GeneratorField text;
        text.key = "texto";
        text.label = "Texto";
        text.kind = K::Text;
        text.text = "Nufio";
        text.multiline = true;
        text.hint = "Varias líneas: pulsa Intro para empezar otra";
        GeneratorField font;
        font.key = "fuente";
        font.label = "Fuente";
        font.kind = K::Font;
        // El orden de las opciones no cambia (los diseños guardados guardan el índice): la nueva va al final y es la
        // que sale por defecto.
        GeneratorField mode = choice("modo", "Texto", {"En relieve (otro cuerpo)", "Grabado (hundido)", "Solo letras",
                                                       "En relieve (un solo cuerpo)"});
        mode.value = 3.0;
        mode.hint = "«Otro cuerpo» deja el texto aparte para imprimirlo en otro color";
        // El interlineado es un porcentaje del tamaño del texto (una cantidad, sin «mm»): 100 % = una línea normal, 1,2 veces el
        // tamaño. Los diseños anteriores guardaron «interlinea» en mm (extra sobre 1,1 veces el tamaño): se leen en make().
        GeneratorField lineSpacing;
        lineSpacing.key = "interlinea_pct";
        lineSpacing.label = "Interlineado (%)";
        lineSpacing.kind = K::Count;
        lineSpacing.value = 100.0;
        lineSpacing.min = 50.0;
        lineSpacing.max = 300.0;
        lineSpacing.hint = "Distancia de una línea a la siguiente, en % del tamaño del texto: 100 % es una línea normal (solo con varias líneas)";
        return grouped({choice("tipo", "Tipo", {"Letrero", "Llavero"}),
                text,
                font,
                length("altura_texto", "Tamaño del texto", 20.0, 3.0, 300.0, "Tamaño de la fuente; las letras mayúsculas miden ~70 %"),
                choice("alineacion", "Alineación", {"Centrado", "A la izquierda", "A la derecha"}),
                lineSpacing,
                mode,
                length("margen", "Margen de la placa", 5.0, 1.0, 100.0, "Entre el texto y el borde"),
                length("grosor", "Grosor de la placa", 3.0, 0.8, 50.0),
                length("relieve", "Relieve o profundidad", 1.2, 0.2, 50.0, "Cuánto sobresale (o se hunde) el texto"),
                length("esquina", "Radio de esquinas", 3.0, 0.0, 50.0),
                length("anilla", "Diámetro de la anilla", 12.0, 5.0, 60.0, "El círculo que rodea el agujero", "tipo", 1),
                length("agujero", "Agujero de la anilla", 5.0, 2.0, 40.0, {}, "tipo", 1)}, {{"texto", "Texto"}, {"modo", "Placa"}, {"anilla", "Anilla de llavero"}});
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        // En un llavero la placa empieza a la derecha de la anilla, que sobresale (anilla − 2 mm) por la izquierda.
        ArrowSpec margin{0, 'x', false};
        margin.at = [](const GeneratorValues& v) {
            return std::array<double, 3>{v.at("tipo") >= 0.5 ? v.at("anilla") - 2.0 : 0.0, kCenter, v.at("grosor")};
        };
        ArrowSpec corner{0, 'x', false};
        corner.at = [](const GeneratorValues& v) {
            return std::array<double, 3>{v.at("tipo") >= 0.5 ? v.at("anilla") - 2.0 : 0.0, 0.0, v.at("grosor")};
        };
        ArrowSpec ring{0, 'x', false};
        ring.at = [](const GeneratorValues& v) { return std::array<double, 3>{0.0, kCenter, v.at("grosor")}; };
        ArrowSpec hole{0, 'x', false, true};
        hole.at = [](const GeneratorValues& v) { return std::array<double, 3>{v.at("anilla") / 2.0, kCenter, v.at("grosor")}; };
        // El relieve sale de la placa, entra en ella (grabado) o es la altura de las letras sueltas.
        ArrowSpec relief{0, 'z', false};
        relief.at = [](const GeneratorValues& v) {
            const int mode = int(v.at("modo"));
            return std::array<double, 3>{kCenter, kCenter, mode == 2 ? 0.0 : mode == 1 ? v.at("grosor") - v.at("relieve") : v.at("grosor")};
        };
        // El tamaño del texto, desde el borde de abajo de las letras (dentro del margen de la placa), y el espacio entre líneas
        // a continuación.
        const auto bottom = [](const GeneratorValues& v) { return int(v.at("modo")) == 2 ? 0.0 : v.at("margen"); };
        ArrowSpec textHeight{0, 'y', false};
        textHeight.at = [bottom](const GeneratorValues& v) { return std::array<double, 3>{kCenter, bottom(v), v.at("grosor")}; };
        // El interlineado se mide de una línea base a la siguiente: desde la de abajo hacia arriba (otra línea arriba).
        ArrowSpec spacing{0, 'y', false};
        spacing.at = [bottom](const GeneratorValues& v) { return std::array<double, 3>{kCenter, bottom(v), v.at("grosor")}; };
        spacing.length = [](const GeneratorValues& v) { return lineSpacingMm(v); };
        return {{"grosor", {0, 'z', false}}, {"relieve", relief}, {"margen", margin}, {"esquina", corner},
                {"anilla", ring}, {"agujero", hole}, {"altura_texto", textHeight}, {"interlinea_pct", spacing}};
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const auto v = [&](const char* key) { return values.at(key); };
        const bool keychain = v("tipo") >= 0.5;
        const int mode = int(v("modo"));  // 0 relieve, 1 grabado, 2 solo letras
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        const std::string textKey = values.texts.count("texto") ? values.texts.at("texto") : std::string();
        const std::string family = values.texts.count("fuente") ? values.texts.at("fuente") : std::string();

        // El contorno de las letras, línea por línea: la primera arriba y las demás debajo, a la distancia de una línea base a la
        // siguiente (altura del texto por 1,1 más el espacio extra), alineadas a la izquierda, al centro o a la derecha.
        // Los diseños anteriores no traen alineación ni interlineado: se leen como centrado y 2 mm de espacio extra.
        const int align = values.count("alineacion") != 0 ? int(values.at("alineacion")) : 0;
        const double pitch = lineSpacingMm(values);
        std::vector<std::string> lines;
        {
            std::string current;
            for (const char c : textKey) {
                if (c == '\n') {
                    lines.push_back(current);
                    current.clear();
                } else if (c != '\r') {
                    current.push_back(c);
                }
            }
            lines.push_back(current);
        }
        struct TextLine {
            std::vector<sketch::Geometry> outline;
            double minX = 1e300, maxX = -1e300, minY = 1e300, maxY = -1e300;
            double row = 0.0;
        };
        std::vector<TextLine> rows;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            if (lines[i].find_first_not_of(" \t") == std::string::npos) {
                continue;  // una línea en blanco solo deja su hueco
            }
            TextLine row;
            row.outline = textOutline(lines[i], v("altura_texto"), family);
            row.row = -double(i) * pitch;
            for (const sketch::Geometry& g : row.outline) {
                for (const sketch::Vec2& point : sketch::polyline(g)) {
                    row.minX = std::min(row.minX, point.x);
                    row.maxX = std::max(row.maxX, point.x);
                    row.minY = std::min(row.minY, point.y);
                    row.maxY = std::max(row.maxY, point.y);
                }
            }
            if (!row.outline.empty()) {
                rows.push_back(std::move(row));
            }
        }
        if (rows.empty()) {
            throw std::runtime_error("No se pudo crear el texto (¿está vacío o la fuente no existe?)");
        }
        double widest = 0.0;
        for (const TextLine& row : rows) {
            widest = std::max(widest, row.maxX - row.minX);
        }
        // Desplazamiento de cada línea (para alinearla) y caja de todo el texto.
        std::vector<sketch::Vec2> offsets;
        double minX = 1e300, minY = 1e300, maxX = -1e300, maxY = -1e300;
        for (const TextLine& row : rows) {
            const double width = row.maxX - row.minX;
            const double dx = align == 1 ? -row.minX : align == 2 ? widest - width - row.minX : (widest - width) / 2.0 - row.minX;
            offsets.push_back({dx, row.row});
            minX = std::min(minX, row.minX + dx);
            maxX = std::max(maxX, row.maxX + dx);
            minY = std::min(minY, row.minY + row.row);
            maxY = std::max(maxY, row.maxY + row.row);
        }
        const sketch::Vec2 center{-(minX + maxX) / 2.0, -(minY + maxY) / 2.0};
        sketch::Sketch lettering;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const sketch::Vec2 shift{offsets[i].x + center.x, offsets[i].y + center.y};
            for (const sketch::EntityId id : sketch::importDrawing(lettering, {rows[i].outline, {}}, shift)) {
                lettering.entity(id)->locked = true;
            }
        }
        // Las regiones que rellenan el hueco de una letra (el interior de una «O») no son letra: se descartan.
        const std::vector<sketch::Profile> found = sketch::findProfiles(lettering);
        const auto idsOf = [](const sketch::Loop& loop) {
            std::vector<sketch::EntityId> ids;
            for (const sketch::ProfileEdge& edge : loop.edges) {
                ids.push_back(edge.entity);
            }
            std::sort(ids.begin(), ids.end());
            return ids;
        };
        std::vector<std::vector<sketch::EntityId>> holeLoops;
        for (const sketch::Profile& profile : found) {
            for (const sketch::Loop& hole : profile.holes) {
                holeLoops.push_back(idsOf(hole));
            }
        }
        std::vector<sketch::Profile> profiles;
        for (const sketch::Profile& profile : found) {
            if (std::find(holeLoops.begin(), holeLoops.end(), idsOf(profile.outer)) == holeLoops.end()) {
                profiles.push_back(profile);
            }
        }
        if (profiles.empty()) {
            throw std::runtime_error("El texto no forma letras cerradas con esa fuente");
        }

        const std::string plateW = p("placa_ancho"), plateH = p("placa_alto"), thick = p("grosor"), relief = p("relieve"),
                          corner = p("esquina"), ring = p("anilla"), hole = p("agujero");
        if (keychain && mode != 2 && (v("anilla") - v("agujero")) / 2.0 < 1.2) {
            throw std::runtime_error("La anilla queda con menos de 1,2 mm de material alrededor del agujero y se rompería: usa una anilla más grande o un agujero más pequeño");
        }
        const double width = maxX - minX + 2.0 * v("margen");
        const double height = maxY - minY + 2.0 * v("margen");

        Recipe recipe;
        recipe.component = keychain ? "Llavero" : "Letrero";
        recipe.bodyNames = mode == 2   ? std::vector<std::string>{"Texto"}
                           : mode == 3 ? std::vector<std::string>{"Placa"}
                                       : std::vector<std::string>{"Placa", "Texto"};
        const auto param = [&](const std::string& name, double value) {
            recipe.parameters.push_back({name, number(value)});
        };
        if (mode != 2) {
            param(plateW, width);
            param(plateH, height);
            param(thick, v("grosor"));
            param(corner, v("esquina"));
        }
        param(relief, v("relieve"));
        if (keychain && mode != 2) {
            param(ring, v("anilla"));
            param(hole, v("agujero"));
        }

        // El sketch de las letras.
        auto sketchFeature = std::make_unique<SketchFeature>(lettering, SketchAttachment{});
        sketchFeature->setName(std::string(keychain ? "Llavero" : "Letrero") + ": letras");
        recipe.features.push_back(std::move(sketchFeature));

        if (mode != 2) {
            auto plate = std::make_unique<BoxFeature>();
            plate->setName(std::string(keychain ? "Llavero" : "Letrero") + ": placa");
            plate->base.origin = OriginPlane::XY;
            plate->centered = true;
            plate->expressions = {{"width", plateW}, {"depth", plateH}, {"height", thick}, {"radius", corner}};
            recipe.features.push_back(std::move(plate));
            if (keychain) {
                // La anilla: un disco que sale por la izquierda (metido 2 mm en la placa) con su agujero.
                const std::string cx = "-(" + plateW + "/2 + " + ring + "/2 - 2)";
                auto boss = std::make_unique<CylinderFeature>();
                boss->setName("Llavero: anilla");
                boss->base.origin = OriginPlane::XY;
                boss->operation = Operation::Join;
                boss->expressions = {{"diameter", ring}, {"x", cx}, {"height", thick}};
                recipe.features.push_back(std::move(boss));
                auto cut = std::make_unique<CylinderFeature>();
                cut->setName("Llavero: agujero");
                cut->base.origin = OriginPlane::XY;
                cut->operation = Operation::Cut;
                cut->expressions = {{"diameter", hole}, {"x", cx}, {"z", "-1"}, {"height", thick + " + 2"}};
                recipe.features.push_back(std::move(cut));
            }
        }

        // Las letras: en relieve sobre la placa, grabadas en ella o sueltas.
        auto letters = std::make_unique<ExtrudeFeature>();
        letters->setName(std::string(keychain ? "Llavero" : "Letrero") + ": texto");
        for (const sketch::Profile& profile : profiles) {
            letters->profiles.push_back(profileRef(kRecipeSketch, profile));
        }
        if (mode == 3) {
            // Un solo cuerpo: el texto se une a la placa (empieza 0,01 mm dentro de ella para que la unión sea firme).
            letters->operation = Operation::Join;
            letters->spec.startOffset = v("grosor") - 0.01;
            letters->spec.side1.distance = v("relieve") + 0.01;
            letters->expressions = {{"startOffset", thick + " - 0.01"}, {"distance", relief + " + 0.01"}};
        } else if (mode == 0) {
            letters->operation = Operation::NewBody;
            letters->spec.startOffset = v("grosor");
            letters->spec.side1.distance = v("relieve");
            letters->expressions = {{"startOffset", thick}, {"distance", relief}};
        } else if (mode == 1) {
            letters->operation = Operation::Cut;
            letters->spec.startOffset = v("grosor") - v("relieve");
            letters->spec.side1.distance = v("relieve") + 1.0;
            letters->expressions = {{"startOffset", thick + " - " + relief}, {"distance", relief + " + 1"}};
        } else {
            letters->operation = Operation::NewBody;
            letters->spec.side1.distance = v("relieve");
            letters->expressions = {{"distance", relief}};
        }
        recipe.features.push_back(std::move(letters));
        return recipe;
    }
};

// --- Ajustes de impresión comunes a los generadores de engranajes -------------------------------
// «Adelgazar el diente» (juego como grueso del diente, sin mover los ejes) y «chaflán de la base» (pata de elefante).
// Los diseños hechos antes de que existieran no traen estas claves: cuentan como 0.

} // namespace

namespace detail {

const Generator& signGenerator()
{
    static const Sign generator;
    return generator;
}

} // namespace detail

} // namespace nuf::document
