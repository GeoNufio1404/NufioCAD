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

namespace detail {

std::string number(double value)
{
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%.6f", value);
    std::string text(buffer);
    while (text.back() == '0') {
        text.pop_back();
    }
    if (text.back() == '.') {
        text.pop_back();
    }
    return text;
}

// Pone sección plegable a las preguntas: desde la que tiene la clave de cada par hasta la siguiente (las anteriores quedan sin sección).
std::vector<GeneratorField> grouped(std::vector<GeneratorField> fields, std::initializer_list<std::pair<const char*, const char*>> starts)
{
    std::string current;
    for (GeneratorField& f : fields) {
        for (const auto& [key, name] : starts) {
            if (f.key == key) {
                current = name;
            }
        }
        f.group = current;
    }
    return fields;
}

// --- Lightbox ------------------------------------------------------------------------------
// Como la «Light Box» de MakerLab: una caja abierta por delante (fondo cerrado y paredes), y una tapa delantera
// hecha de un marco, un labio que entra en la caja y la cara central (donde va la imagen). La caja y la tapa son
// dos cuerpos; la tapa es un solo cuerpo (placa más labio), sin piezas sueltas que manejar.

// Una respuesta, o «missing» si el diseño es anterior a esa pregunta.
double answer(const GeneratorValues& v, const char* key, double missing)
{
    const auto it = v.find(key);
    return it != v.end() ? it->second : missing;
}

// Una flecha que empieza en un punto del diseño (ver Generator::kWorld): mide el valor de la pregunta, o «length».
Generator::ArrowSpec worldArrow(char axis, std::function<std::array<double, 3>(const GeneratorValues&)> at,
                                std::function<double(const GeneratorValues&)> length, bool centered)
{
    Generator::ArrowSpec spec{Generator::kWorld, axis, false, centered};
    spec.at = std::move(at);
    spec.length = std::move(length);
    return spec;
}

// La misma medida hacia el lado negativo del eje.
std::function<double(const GeneratorValues&)> backwards(const char* key)
{
    return [key](const GeneratorValues& v) { return -answer(v, key); };
}

} // namespace detail

using namespace detail;

GeneratorValues Generator::defaults() const
{
    GeneratorValues values;
    for (const GeneratorField& f : fields()) {
        if (f.kind == GeneratorField::Kind::Text || f.kind == GeneratorField::Kind::Font) {
            values.texts[f.key] = f.text;
        } else {
            values[f.key] = f.value;
        }
    }
    return values;
}

namespace {
TextOutliner gOutliner;
}

void setTextOutliner(TextOutliner outliner)
{
    gOutliner = std::move(outliner);
}

std::vector<sketch::Geometry> textOutline(const std::string& text, double height, const std::string& family)
{
    return gOutliner && !text.empty() ? gOutliner(text, height, family) : std::vector<sketch::Geometry>{};
}

std::unique_ptr<Feature> instantiate(const Feature& feature, FeatureId recipeSketch, const std::vector<FeatureId>& ids)
{
    std::unique_ptr<Feature> copy = feature.clone();
    // «@axis:#k» → «@axis:f<id de la operación k>» (el eje del cuerpo que crea).
    const auto resolveAxis = [&](geometry::ElementRef& ref) {
        constexpr std::string_view prefix = "@axis:#";
        if (ref.name.rfind(prefix, 0) == 0) {
            const std::size_t k = std::stoul(ref.name.substr(prefix.size()));
            if (k < ids.size()) {
                ref.name = "@axis:f" + std::to_string(ids[k]);
            }
        }
    };
    if (auto* joint = dynamic_cast<JointFeature*>(copy.get())) {
        resolveAxis(joint->fixedFace);
        resolveAxis(joint->movingFace);
        // «#k» en los cuerpos que van con la pieza móvil → la clave del cuerpo que crea la operación k.
        for (std::string& key : joint->alsoMove) {
            if (!key.empty() && key.front() == '#') {
                const std::size_t k = std::stoul(key.substr(1));
                if (k < ids.size()) {
                    key = "f" + std::to_string(ids[k]);
                }
            }
        }
    }
    if (auto* link = dynamic_cast<MotionLinkFeature*>(copy.get())) {
        for (MotionLinkFeature::Member& member : link->members) {
            if (member.joint >= kRecipeFeatureBase && member.joint - kRecipeFeatureBase < ids.size()) {
                member.joint = ids[std::size_t(member.joint - kRecipeFeatureBase)];
            }
        }
    }
    if (auto* extrude = dynamic_cast<ExtrudeFeature*>(copy.get())) {
        for (ProfileRef& profile : extrude->profiles) {
            if (profile.sketch == kRecipeSketch) {
                profile.sketch = recipeSketch;
            }
        }
    }
    return copy;
}


const std::vector<const Generator*>& generators()
{
    static const std::vector<const Generator*> all = {
        &lightboxGenerator(), &boxWithLidGenerator(), &jarWithLidGenerator(), &signGenerator(), &gearPairGenerator(),
        &internalGearGenerator(), &rackAndPinionGenerator(), &wormAndWheelGenerator(), &bevelPairGenerator(),
        &planetaryGearGenerator()};
    return all;
}

const Generator* findGenerator(const std::string& id)
{
    for (const Generator* g : generators()) {
        if (g->id() == id) {
            return g;
        }
    }
    return nullptr;
}

std::string freeSuffix(const Document& doc, const Generator& generator, const GeneratorValues& values)
{
    return freeSuffix(doc.parameters(), generator, values);
}

std::string freeSuffix(const std::vector<Parameter>& used, const Generator& generator, const GeneratorValues& values)
{
    for (int n = 1; n < 1000; ++n) {
        const std::string suffix = n == 1 ? std::string() : "_" + std::to_string(n);
        const Recipe recipe = generator.make(values, suffix);
        const bool clash = std::ranges::any_of(recipe.parameters, [&](const Parameter& p) {
            return std::ranges::any_of(used, [&](const Parameter& old) { return old.name == p.name; });
        });
        if (!clash) {
            return suffix;
        }
    }
    return "_x";
}

std::string encodeValues(const GeneratorValues& values)
{
    // Una línea por respuesta: «n<TAB>clave<TAB>número» o «t<TAB>clave<TAB>texto» (con barra, tabulador y salto
    // de línea escapados).
    const auto escape = [](const std::string& text) {
        std::string out;
        for (const char c : text) {
            if (c == '\\') {
                out += "\\\\";
            } else if (c == '\t') {
                out += "\\t";
            } else if (c == '\n') {
                out += "\\n";
            } else {
                out += c;
            }
        }
        return out;
    };
    std::string out;
    for (const auto& [key, value] : values) {
        char buffer[40];
        std::snprintf(buffer, sizeof buffer, "%.17g", value);
        out += "n\t" + escape(key) + "\t" + buffer + "\n";
    }
    for (const auto& [key, text] : values.texts) {
        out += "t\t" + escape(key) + "\t" + escape(text) + "\n";
    }
    return out;
}

GeneratorValues decodeValues(const std::string& text)
{
    const auto unescape = [](const std::string& in) {
        std::string out;
        for (std::size_t i = 0; i < in.size(); ++i) {
            if (in[i] == '\\' && i + 1 < in.size()) {
                ++i;
                out += in[i] == 't' ? '\t' : in[i] == 'n' ? '\n' : in[i];
            } else {
                out += in[i];
            }
        }
        return out;
    };
    GeneratorValues values;
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) {
            end = text.size();
        }
        const std::string line = text.substr(start, end - start);
        start = end + 1;
        const std::size_t a = line.find('\t');
        const std::size_t b = a == std::string::npos ? a : line.find('\t', a + 1);
        if (b == std::string::npos) {
            continue;
        }
        const std::string key = unescape(line.substr(a + 1, b - a - 1));
        if (line[0] == 'n') {
            values[key] = std::strtod(line.c_str() + b + 1, nullptr);
        } else if (line[0] == 't') {
            values.texts[key] = unescape(line.substr(b + 1));
        }
    }
    return values;
}

std::vector<FeatureId> generatedGroup(const Document& doc, FeatureId lead)
{
    std::vector<FeatureId> ids;
    if (lead == 0) {
        return ids;
    }
    for (std::size_t i = 0; i < doc.featureCount(); ++i) {
        if (doc.feature(i).origin.lead == lead) {
            ids.push_back(doc.feature(i).id());
        }
    }
    return ids;
}

std::string numberedComponent(const std::map<std::string, BodyInfo>& info, const std::string& base)
{
    if (base.empty()) {
        return {};
    }
    for (int n = 1; n < 10000; ++n) {
        const std::string name = base + " " + std::to_string(n);
        const bool used = std::ranges::any_of(info, [&](const auto& entry) { return entry.second.component == name; });
        if (!used) {
            return name;
        }
    }
    return base;
}

void applyRecipe(Document& doc, const Recipe& recipe)
{
    std::vector<Parameter> parameters = doc.parameters();
    for (const Parameter& p : recipe.parameters) {
        parameters.push_back(p);
    }
    doc.setParameters(parameters);
    std::vector<std::string> before;
    for (const Body& body : doc.result().bodies) {
        before.push_back(body.key);
    }
    FeatureId recipeSketch = 0;
    std::vector<FeatureId> recipeIds;
    for (const auto& feature : recipe.features) {
        const FeatureId id = doc.insertFeature(instantiate(*feature, recipeSketch, recipeIds), doc.marker());
        recipeIds.push_back(id);
        if (feature->kind() == FeatureKind::Sketch) {
            recipeSketch = id;
        }
    }
    std::map<std::string, BodyInfo> info = doc.bodyInfo();
    const std::string component = numberedComponent(info, recipe.component);
    std::size_t next = 0;
    for (const Body& body : doc.result().bodies) {
        if (std::ranges::find(before, body.key) != before.end()) {
            continue;
        }
        info[body.key] = {next < recipe.bodyNames.size() ? recipe.bodyNames[next] : std::string(), component, std::string(),
                          std::ranges::find(recipe.fixedBodies, int(next)) != recipe.fixedBodies.end()};
        ++next;
    }
    doc.setBodyInfo(info);
}

} // namespace nuf::document
