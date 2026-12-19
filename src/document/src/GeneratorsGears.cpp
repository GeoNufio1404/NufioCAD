// Generadores de engranajes: Par, Interno, Cremallera, Sin fin, Cónico y Tren planetario.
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

double tuningValue(const GeneratorValues& values, const char* key)
{
    return values.count(key) != 0 ? values.at(key) : 0.0;
}

GeneratorField herringboneField(const char* single = "Una hélice (la rueda 2 en sentido contrario)")
{
    GeneratorField f;
    f.kind = GeneratorField::Kind::Choice;
    f.key = "espina";
    f.label = "Dientes helicoidales";
    f.value = 0.0;
    f.choices = {single, "Espina de pescado (doble hélice)"};
    f.hint = "La espina de pescado lleva dos mitades con la hélice contraria: cancela el empuje lateral. Necesita un ángulo de hélice";
    return f;
}

std::vector<GeneratorField> tuningFields()
{
    GeneratorField thin;
    thin.kind = GeneratorField::Kind::Length;
    thin.key = "adelgazar";
    thin.label = "Adelgazar el diente";
    thin.value = 0.0;
    thin.min = 0.0;
    thin.max = 1.0;
    thin.hint = "Quita este grueso a cada diente (mm sobre la circunferencia primitiva) sin mover los ejes: otra forma de dar juego";
    GeneratorField chamfer;
    chamfer.kind = GeneratorField::Kind::Length;
    chamfer.key = "chaflan_base";
    chamfer.label = "Chaflán de la base";
    chamfer.value = 0.0;
    chamfer.min = 0.0;
    chamfer.max = 1.0;
    chamfer.hint = "Chaflán en el borde de la cara de abajo contra la cama (pata de elefante); solo con dientes rectos; con algunas medidas y dientes falla: prueba otra cercana";
    GeneratorField groove;
    groove.kind = GeneratorField::Kind::Length;
    groove.key = "surco";
    groove.label = "Surco central";
    groove.value = 0.0;
    groove.min = 0.0;
    groove.max = 20.0;
    groove.hint = "Con espina de pescado: un surco de este ancho en el medio, donde se juntan las dos mitades (0 = sin surco)";
    return {thin, chamfer, groove};
}

// Cómo se colocan las dos ruedas del par: engranadas (a la distancia entre ejes) o separadas, una al lado de la otra,
// para imprimirlas sin que se toquen.
// Las flechas de los ajustes que son una medida sobre la rueda que está en el origen: el surco de la espina de pescado (a
// media altura) y el chaflán de la base. «radius» es el radio primitivo de esa rueda.
void addTuningArrows(std::map<std::string, Generator::ArrowSpec>& arrows, std::function<double(const GeneratorValues&)> radius)
{
    arrows["surco"] = worldArrow('z', [radius](const GeneratorValues& v) {
        return std::array<double, 3>{radius(v), 0.0, v.at("ancho_rueda") / 2.0};
    }, {}, true);
    arrows["chaflan_base"] = worldArrow('z', [radius](const GeneratorValues& v) { return std::array<double, 3>{radius(v), 0.0, 0.0}; });
}

GeneratorField placementField()
{
    GeneratorField f;
    f.kind = GeneratorField::Kind::Choice;
    f.key = "colocacion";
    f.label = "Colocación de las ruedas";
    f.value = 0.0;
    f.choices = {"Engranadas (a la distancia entre ejes)", "Separadas, para imprimir"};
    f.hint = "Separadas: la rueda 2 queda al lado de la 1, a 5 mm de sus puntas, para imprimirlas sin que se toquen";
    return f;
}

// Reparte las preguntas de un engranaje en dos secciones plegables (Fase 15, U8): las medidas y los ajustes de impresión.
std::vector<GeneratorField> withGroups(std::vector<GeneratorField> fields)
{
    for (GeneratorField& f : fields) {
        const bool printing = f.key == "juego" || f.key == "adelgazar" || f.key == "chaflan_base" || f.key == "surco" || f.key == "colocacion";
        f.group = printing ? "Ajustes de impresión" : "Medidas del engranaje";
    }
    return fields;
}

// «groove»: el generador lleva la pregunta «Surco central» (solo cuenta con espina de pescado; los diseños anteriores no la traen).
void addTuningParameters(Recipe& recipe, const GeneratorValues& values, const std::string& suffix, bool groove = true)
{
    recipe.parameters.push_back({"adelgazar" + suffix, number(tuningValue(values, "adelgazar"))});
    recipe.parameters.push_back({"chaflan_base" + suffix, number(tuningValue(values, "chaflan_base"))});
    if (groove) {
        const bool herringbone = tuningValue(values, "espina") > 0.5;
        recipe.parameters.push_back({"surco" + suffix, number(herringbone ? tuningValue(values, "surco") : 0.0)});
    }
}

void applyTuning(GearFeature& gear, const std::string& suffix)
{
    gear.expressions["backlash"] = "adelgazar" + suffix;
    gear.expressions["baseChamfer"] = "chaflan_base" + suffix;
    gear.expressions["herringboneGroove"] = "surco" + suffix;
}

// --- Par de engranajes ---------------------------------------------------------------------
// Dos ruedas que engranan: mismo módulo y ángulo de presión; hélice de sentido contrario; a la distancia entre
// ejes módulo·(z1 + z2)/2 (más el juego) y con la segunda girada para que un diente caiga en el hueco de la primera.

class GearPair final : public Generator {
public:
    std::string category() const override { return "Engranajes"; }
    std::string id() const override { return "par-engranajes"; }
    std::string title() const override { return "Par de engranajes"; }
    std::string icon() const override { return "gear-solid"; }
    std::string description() const override
    {
        return "Dos engranajes que engranan: mismo módulo y ángulo de presión, a la distancia entre ejes correcta y "
               "con la segunda rueda girada para que los dientes encajen.";
    }

    std::vector<GeneratorField> fields() const override
    {
        using K = GeneratorField::Kind;
        const auto make = [](K kind, std::string key, std::string label, double value, double min, double max,
                             std::string hint = {}) {
            GeneratorField f;
            f.kind = kind;
            f.key = std::move(key);
            f.label = std::move(label);
            f.value = value;
            f.min = min;
            f.max = max;
            f.hint = std::move(hint);
            return f;
        };
        return withGroups({make(K::Length, "modulo", "Módulo", 2.0, 0.3, 20.0, "El tamaño del diente: igual en las dos ruedas"),
                make(K::Count, "dientes_1", "Dientes de la rueda 1", 12.0, 6.0, 300.0),
                make(K::Count, "dientes_2", "Dientes de la rueda 2", 24.0, 6.0, 300.0),
                make(K::Angle, "presion", "Ángulo de presión", 20.0, 5.0, 35.0, "Igual en las dos ruedas (20° es lo normal)"),
                make(K::Length, "ancho_rueda", "Ancho de las ruedas", 8.0, 1.0, 200.0, "A lo largo del eje"),
                make(K::Angle, "helice", "Ángulo de hélice", 0.0, 0.0, 45.0,
                     "0 = dientes rectos; si no, la rueda 2 lleva el sentido contrario"),
                herringboneField(),
                make(K::Length, "agujero_1", "Agujero de la rueda 1", 5.0, 0.0, 100.0, "0 = macizo"),
                make(K::Length, "agujero_2", "Agujero de la rueda 2", 5.0, 0.0, 100.0, "0 = macizo"),
                make(K::Length, "juego", "Juego entre dientes", 0.15, 0.0, 2.0,
                     "Aire para que giren sin atascarse al imprimir (se suma a la distancia entre ejes)"),
                placementField(),
                tuningFields()[0], tuningFields()[1], tuningFields()[2]});
    }

    std::string summary(const GeneratorValues& values) const override
    {
        const double m = values.at("modulo"), z1 = values.at("dientes_1"), z2 = values.at("dientes_2");
        char text[256];
        std::snprintf(text, sizeof text,
                      "Relación %g:%g (la rueda 2 gira %.3f veces por vuelta de la 1) · distancia entre ejes %s · "
                      "Ø primitivos %s y %s",
                      z1, z2, z1 / z2, geometry::display::length(m * (z1 + z2) / 2.0 + values.at("juego")).c_str(),
                      geometry::display::length(m * z1).c_str(), geometry::display::length(m * z2).c_str());
        return text;
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        // Los diámetros van centrados en la rueda (los dientes son simétricos, así que el centro de la caja es el eje).
        const auto centeredOn = [](int body, std::function<double(const GeneratorValues&)> length = {}) {
            ArrowSpec spec{body, 'x', false, true};
            spec.at = [](const GeneratorValues&) { return std::array<double, 3>{kCenter, kCenter, kCenter}; };
            spec.length = std::move(length);
            return spec;
        };
        const auto pitch = [](const char* teeth) {
            return [teeth](const GeneratorValues& v) { return v.at("modulo") * v.at(teeth); };
        };
        std::map<std::string, ArrowSpec> all{
            {"ancho_rueda", {0, 'z', false}}, {"agujero_1", centeredOn(0)}, {"agujero_2", centeredOn(1)},
            {"modulo", centeredOn(0, pitch("dientes_1"))}, {"dientes_1", centeredOn(0, pitch("dientes_1"))},
            {"dientes_2", centeredOn(1, pitch("dientes_2"))}};
        addTuningArrows(all, [](const GeneratorValues& v) { return v.at("modulo") * v.at("dientes_1") / 2.0; });
        // El juego se suma a la distancia entre ejes: la flecha sale del eje de la rueda 2 sin juego (módulo·(z1 + z2)/2) y
        // mide el juego, a lo largo de la línea de ejes y a media altura de la rueda.
        all["juego"] = worldArrow('x', [](const GeneratorValues& v) {
            return std::array<double, 3>{v.at("modulo") * (v.at("dientes_1") + v.at("dientes_2")) / 2.0, 0.0, v.at("ancho_rueda") / 2.0};
        });
        return all;
    }

    // Los ángulos, en el punto primitivo de la rueda 1 (la que está en el origen): el de presión, entre la tangente a la
    // circunferencia primitiva y la línea de acción; el de hélice, entre el eje de la rueda y la dirección del diente (como en la
    // herramienta Engranaje).
    std::map<std::string, ArcSpec> arcs() const override
    {
        const auto pitchPoint = [](const GeneratorValues& v) {
            return std::array<double, 3>{v.at("modulo") * v.at("dientes_1") / 2.0, 0.0, 0.0};
        };
        const auto size = [](const GeneratorValues& v) { return std::max(3.0 * v.at("modulo"), 3.0); };
        ArcSpec pressure;
        pressure.axis = 'z';
        pressure.startAxis = 'y';
        pressure.center = pitchPoint;
        // El de presión es el más pequeño de las flechas: medio radio primitivo, proporcional a la rueda.
        pressure.radius = [size](const GeneratorValues& v) { return std::max(0.5 * v.at("modulo") * v.at("dientes_1") / 2.0, size(v)); };
        ArcSpec helix;
        helix.axis = 'x';
        helix.startAxis = 'z';
        helix.center = pitchPoint;
        helix.radius = [size](const GeneratorValues& v) { return 1.5 * size(v); };
        return {{"presion", pressure}, {"helice", helix}};
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        const std::string modulo = p("modulo"), z1 = p("dientes_1"), z2 = p("dientes_2"), presion = p("presion"),
                          ancho = p("ancho_rueda"), helice = p("helice"), bore1 = p("agujero_1"), bore2 = p("agujero_2"),
                          juego = p("juego"), giro = p("giro_rueda_2"), correccion = p("correccion");

        Recipe recipe;
        recipe.component = "Par de engranajes";
        recipe.bodyNames = {"Engranaje 1", "Engranaje 2"};
        const auto param = [&](const std::string& name, const std::string& expression) {
            recipe.parameters.push_back({name, expression});
        };
        param(modulo, number(values.at("modulo")));
        param(z1, number(values.at("dientes_1")));
        param(z2, number(values.at("dientes_2")));
        param(presion, number(values.at("presion")));
        param(ancho, number(values.at("ancho_rueda")));
        param(helice, number(values.at("helice")));
        param(bore1, number(values.at("agujero_1")));
        param(bore2, number(values.at("agujero_2")));
        param(juego, number(values.at("juego")));
        // Con pocos dientes la rueda 1 lleva corrección de perfil y la 2 la opuesta: así los ejes siguen a la misma
        // distancia. Solo si la rueda 2 aguanta perder cabeza (25 dientes o más).
        {
            const double kPi = 3.14159265358979323846;
            const double shift = values.at("dientes_2") >= 25.0
                                     ? geometry::recommendedProfileShift(int(values.at("dientes_1")), values.at("presion") * kPi / 180.0)
                                     : 0.0;
            param(correccion, number(shift));
        }
        addTuningParameters(recipe, values, suffix);
        // El giro de la rueda 2 (en grados): con un diente de la rueda 1 apuntando a la 2, la 2 debe tener un hueco
        // apuntando a la 1, es decir, 180° − medio paso angular, reducido a un paso (360°/dientes).
        const std::string halfStep = "180/" + z2;
        const std::string step = "360/" + z2;
        param(giro, "(180 - " + halfStep + ") - floor((180 - " + halfStep + ")/(" + step + "))*(" + step + ")");

        const auto wheel = [&](const std::string& name, const std::string& teeth, const std::string& bore,
                               const std::string& sign) {
            auto f = std::make_unique<GearFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->expressions = {{"module", modulo}, {"teeth", teeth}, {"pressureAngle", presion}, {"thickness", ancho},
                              {"bore", bore}, {"helixAngle", sign + helice}, {"profileShift", sign + correccion}};
            applyTuning(*f, suffix);
            f->spec.herringbone = tuningValue(values, "espina") > 0.5;  // los diseños anteriores no la traen: una hélice
            return f;
        };
        recipe.features.push_back(wheel("Engranaje: rueda 1", z1, bore1, ""));
        auto second = wheel("Engranaje: rueda 2", z2, bore2, "-");
        // Separadas para imprimir: a la suma de los radios de las puntas (m·(z/2 + 1) cada una) más 5 mm de aire.
        const bool apart = values.count("colocacion") != 0 && values.at("colocacion") > 0.5;
        second->expressions["x"] = apart ? modulo + "*(" + z1 + " + " + z2 + ")/2 + 2*" + modulo + " + 5"
                                         : modulo + "*(" + z1 + " + " + z2 + ")/2 + " + juego;
        second->expressions["rotation"] = giro;
        recipe.features.push_back(std::move(second));
        return recipe;
    }
};

// --- Engranaje interno (corona + piñón) ---------------------------------------------------------
// Una corona con los dientes hacia dentro y un piñón que engrana por dentro: mismo módulo y ángulo de presión, a la
// distancia entre ejes módulo·(z corona − z piñón)/2 (menos el juego: en un engranaje interno acercar los ejes
// separa los flancos). El primer hueco de la corona y el primer diente del piñón apuntan los dos por +X, así que
// encajan sin girar nada.

GeneratorField gearField(GeneratorField::Kind kind, std::string key, std::string label, double value, double min,
                         double max, std::string hint = {})
{
    GeneratorField f;
    f.kind = kind;
    f.key = std::move(key);
    f.label = std::move(label);
    f.value = value;
    f.min = min;
    f.max = max;
    f.hint = std::move(hint);
    return f;
}

// Una flecha de diámetro centrada en el cuerpo «body» (los dientes son simétricos: el centro de la caja es el eje).
Generator::ArrowSpec centeredArrow(int body, std::function<double(const GeneratorValues&)> length = {})
{
    Generator::ArrowSpec spec{body, 'x', false, true};
    spec.at = [](const GeneratorValues&) {
        return std::array<double, 3>{Generator::kCenter, Generator::kCenter, Generator::kCenter};
    };
    spec.length = std::move(length);
    return spec;
}

class InternalGear final : public Generator {
public:
    std::string category() const override { return "Engranajes"; }
    std::string id() const override { return "engranaje-interno"; }
    std::string title() const override { return "Engranaje interno"; }
    std::string icon() const override { return "gear-solid"; }
    std::string description() const override
    {
        return "Una corona con los dientes hacia dentro y un piñón que engrana en su interior, a la distancia entre "
               "ejes correcta y con el mismo módulo y ángulo de presión.";
    }

    std::vector<GeneratorField> fields() const override
    {
        using K = GeneratorField::Kind;
        return withGroups({gearField(K::Length, "modulo", "Módulo", 2.0, 0.3, 20.0, "El tamaño del diente: igual en la corona y el piñón"),
                gearField(K::Count, "dientes_corona", "Dientes de la corona", 36.0, 20.0, 300.0,
                          "Mejor al menos 8 más que el piñón (si no, los dientes se estorban)"),
                gearField(K::Count, "dientes_pinon", "Dientes del piñón", 12.0, 6.0, 300.0),
                gearField(K::Angle, "presion", "Ángulo de presión", 20.0, 5.0, 35.0, "Igual en los dos (20° es lo normal)"),
                gearField(K::Length, "ancho_rueda", "Ancho", 8.0, 1.0, 200.0, "A lo largo del eje"),
                gearField(K::Angle, "helice", "Ángulo de hélice", 0.0, 0.0, 45.0,
                          "0 = dientes rectos; si no, la corona y el piñón llevan el mismo sentido"),
                herringboneField("Una hélice (corona y piñón con el mismo sentido)"),
                gearField(K::Length, "aro", "Grosor del aro de la corona", 6.0, 1.0, 100.0,
                          "Material por fuera de los huecos de los dientes"),
                gearField(K::Length, "agujero_pinon", "Agujero del piñón", 5.0, 0.0, 100.0, "0 = macizo"),
                gearField(K::Length, "juego", "Juego entre dientes", 0.15, 0.0, 2.0,
                          "Aire para que giren sin atascarse al imprimir (acerca los ejes)"),
                tuningFields()[0], tuningFields()[1], tuningFields()[2]});
    }

    std::string summary(const GeneratorValues& values) const override
    {
        const double m = values.at("modulo"), zc = values.at("dientes_corona"), zp = values.at("dientes_pinon");
        char text[320];
        std::snprintf(text, sizeof text,
                      "Relación %g:%g (el piñón da %.3f vueltas por una de la corona, en el mismo sentido) · distancia "
                      "entre ejes %s · Ø primitivos %s y %s%s",
                      zp, zc, zc / zp, geometry::display::length(m * (zc - zp) / 2.0 - values.at("juego")).c_str(),
                      geometry::display::length(m * zc).c_str(), geometry::display::length(m * zp).c_str(),
                      zc - zp < 8.0 ? " · AVISO: con menos de 8 dientes de diferencia los dientes se estorban" : "");
        return text;
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        const auto pitch = [](const char* teeth) {
            return [teeth](const GeneratorValues& v) { return v.at("modulo") * v.at(teeth); };
        };
        std::map<std::string, ArrowSpec> all{
            {"ancho_rueda", {0, 'z', false}}, {"agujero_pinon", centeredArrow(1)},
            {"modulo", centeredArrow(0, pitch("dientes_corona"))},
            {"dientes_corona", centeredArrow(0, pitch("dientes_corona"))},
            {"dientes_pinon", centeredArrow(1, pitch("dientes_pinon"))},
            {"aro", {0, 'x', true}}};  // desde el borde de fuera de la corona, hacia dentro
        addTuningArrows(all, [](const GeneratorValues& v) { return v.at("modulo") * v.at("dientes_corona") / 2.0; });
        return all;
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        const std::string modulo = p("modulo"), zc = p("dientes_corona"), zp = p("dientes_pinon"), presion = p("presion"),
                          ancho = p("ancho_rueda"), aro = p("aro"), bore = p("agujero_pinon"), juego = p("juego");

        Recipe recipe;
        recipe.component = "Engranaje interno";
        recipe.bodyNames = {"Corona", "Piñón"};
        const std::string helice = p("helice");
        recipe.parameters.push_back({helice, number(values.count("helice") != 0 ? values.at("helice") : 0.0)});
        const auto param = [&](const std::string& name, const char* key) {
            recipe.parameters.push_back({name, number(values.at(key))});
        };
        param(modulo, "modulo");
        param(zc, "dientes_corona");
        param(zp, "dientes_pinon");
        param(presion, "presion");
        param(ancho, "ancho_rueda");
        param(aro, "aro");
        param(bore, "agujero_pinon");
        param(juego, "juego");
        addTuningParameters(recipe, values, suffix);

        auto ring = std::make_unique<GearFeature>();
        ring->setName("Engranaje: corona");
        ring->base.origin = OriginPlane::XY;
        ring->spec.type = geometry::GearType::Internal;
        ring->expressions = {{"module", modulo}, {"teeth", zc}, {"pressureAngle", presion}, {"thickness", ancho},
                             {"rim", aro}};
        applyTuning(*ring, suffix);
        ring->expressions["helixAngle"] = helice;  // los dos con el mismo sentido: en un engranaje interno engranan así
        ring->spec.herringbone = tuningValue(values, "espina") > 0.5;
        recipe.features.push_back(std::move(ring));

        auto pinion = std::make_unique<GearFeature>();
        pinion->setName("Engranaje: piñón");
        pinion->base.origin = OriginPlane::XY;
        pinion->expressions = {{"module", modulo}, {"teeth", zp}, {"pressureAngle", presion}, {"thickness", ancho},
                               {"bore", bore},
                               {"x", modulo + "*(" + zc + " - " + zp + ")/2 - " + juego}};
        applyTuning(*pinion, suffix);
        pinion->expressions["helixAngle"] = helice;
        pinion->spec.herringbone = tuningValue(values, "espina") > 0.5;
        recipe.features.push_back(std::move(pinion));
        return recipe;
    }
};

// --- Tren planetario ---------------------------------------------------------------------------------------
// Un sol en el centro, N planetas a su alrededor y una corona (engranaje interno) que los rodea: el «spinner» que en
// Fusion 360 se arma a mano. Los dientes de cada planeta ya llevan su fase para que engrane a la vez con el sol y con
// la corona (con 3 planetas a 120° hace falta que (dientes del sol + dientes de la corona) / N sea entero). Va con su
// portasatélites (una placa) y sus ejes (el central y uno por planeta), con la corona fija, una unión giratoria por
// rueda y por portasatélites, y un enlace de movimiento: al girar el sol, el portasatélites (con sus ejes y planetas)
// gira zs/(zs+zr) veces lo que el sol, y cada planeta gira además sobre su eje (fórmula de Willis, corona quieta).

class PlanetaryGear final : public Generator {
public:
    std::string category() const override { return "Engranajes"; }
    std::string id() const override { return "tren-planetario"; }
    std::string title() const override { return "Tren planetario"; }
    std::string icon() const override { return "gear-solid"; }
    std::string description() const override
    {
        return "Un sol, varios planetas y una corona que engranan a la vez, con el portasatélites, los ejes, las uniones "
               "giratorias y el enlace de movimiento puestos: gira el sol y los planetas lo siguen.";
    }

    std::vector<GeneratorField> fields() const override
    {
        using K = GeneratorField::Kind;
        GeneratorField thin = tuningFields()[0];
        thin.value = 0.1;  // un tren con tres engranes a la vez necesita aire para girar al imprimirlo
        return withGroups({gearField(K::Length, "modulo", "Módulo", 2.0, 0.3, 20.0, "El tamaño del diente: igual en el sol, los planetas y la corona"),
                gearField(K::Count, "dientes_sol", "Dientes del sol", 12.0, 6.0, 300.0),
                gearField(K::Count, "dientes_planeta", "Dientes de cada planeta", 12.0, 6.0, 300.0,
                          "La corona sale con dientes del sol + 2 × los del planeta"),
                gearField(K::Count, "planetas", "Planetas", 3.0, 2.0, 8.0,
                          "Repartidos a partes iguales; (dientes del sol + dientes de la corona) ÷ planetas debe ser entero"),
                gearField(K::Angle, "presion", "Ángulo de presión", 20.0, 5.0, 35.0, "Igual en todos (20° es lo normal)"),
                gearField(K::Length, "ancho_rueda", "Ancho", 8.0, 1.0, 200.0, "A lo largo del eje"),
                gearField(K::Angle, "helice", "Ángulo de hélice", 0.0, 0.0, 45.0,
                          "0 = dientes rectos; si no, el sol lleva un sentido y los planetas y la corona el contrario"),
                herringboneField("Una hélice (el sol en un sentido; los planetas y la corona en el otro)"),
                gearField(K::Length, "aro", "Grosor del aro de la corona", 6.0, 1.0, 100.0,
                          "Material por fuera de los huecos de los dientes"),
                gearField(K::Length, "agujero_sol", "Agujero del sol", 5.0, 1.0, 100.0, "Por él pasa el eje central"),
                gearField(K::Length, "agujero_planeta", "Agujero de cada planeta", 4.0, 1.0, 100.0, "Por él pasa su eje"),
                thin, tuningFields()[1], tuningFields()[2]});
    }

    std::string summary(const GeneratorValues& values) const override
    {
        const double zs = values.at("dientes_sol"), zp = values.at("dientes_planeta"), n = values.at("planetas");
        const double zr = zs + 2.0 * zp;
        const double check = (zs + zr) / n;
        char text[420];
        std::snprintf(text, sizeof text,
                      "Corona de %g dientes (fija) · por cada vuelta del sol, el portasatélites da %.3f vueltas y cada planeta gira %.3f veces sobre su eje%s",
                      zr, zs / (zs + zr), zr * zs / ((zs + zr) * zp),
                      std::abs(check - std::round(check)) > 1e-9
                          ? " · AVISO: (dientes del sol + de la corona) ÷ planetas no es entero: los planetas no pueden engranar todos a la vez"
                          : "");
        return text;
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        const auto pitch = [](const char* teeth) {
            return [teeth](const GeneratorValues& v) { return v.at("modulo") * v.at(teeth); };
        };
        std::map<std::string, ArrowSpec> all{
            {"ancho_rueda", {0, 'z', false}}, {"modulo", centeredArrow(0, pitch("dientes_sol"))},
            {"dientes_sol", centeredArrow(0, pitch("dientes_sol"))}, {"dientes_planeta", centeredArrow(1, pitch("dientes_planeta"))},
            {"agujero_sol", centeredArrow(0)}, {"agujero_planeta", centeredArrow(1)},
            // El aro, por fuera de los huecos de los dientes de la corona (que tiene sol + 2 × planeta dientes).
            {"aro", worldArrow('x', [](const GeneratorValues& v) {
                 const double teeth = v.at("dientes_sol") + 2.0 * v.at("dientes_planeta");
                 return std::array<double, 3>{v.at("modulo") * (teeth / 2.0 + 1.25), 0.0, v.at("ancho_rueda")};
             })}};
        addTuningArrows(all, [](const GeneratorValues& v) { return v.at("modulo") * v.at("dientes_sol") / 2.0; });
        return all;
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        const std::string modulo = p("modulo"), zs = p("dientes_sol"), zp = p("dientes_planeta"), zr = p("dientes_corona"),
                          n = p("planetas"), presion = p("presion"), ancho = p("ancho_rueda"), helice = p("helice"),
                          aro = p("aro"), boreSun = p("agujero_sol"), borePlanet = p("agujero_planeta"),
                          giro = p("giro_planeta");
        const int count = int(values.at("planetas"));

        Recipe recipe;
        recipe.component = "Tren planetario";
        const auto param = [&](const std::string& name, const std::string& expression) {
            recipe.parameters.push_back({name, expression});
        };
        const auto fromValue = [&](const std::string& name, const char* key) { param(name, number(values.at(key))); };
        fromValue(modulo, "modulo");
        fromValue(zs, "dientes_sol");
        fromValue(zp, "dientes_planeta");
        fromValue(n, "planetas");
        fromValue(presion, "presion");
        fromValue(ancho, "ancho_rueda");
        param(helice, number(values.count("helice") != 0 ? values.at("helice") : 0.0));
        fromValue(aro, "aro");
        fromValue(boreSun, "agujero_sol");
        fromValue(borePlanet, "agujero_planeta");
        param(zr, zs + " + 2*" + zp);
        addTuningParameters(recipe, values, suffix);
        // La fase de los planetas: igual que en un par de engranajes (un diente del sol apuntando al planeta, un hueco de
        // éste apuntando al sol), reducida a un paso.
        const std::string halfStep = "180/" + zp;
        const std::string step = "360/" + zp;
        param(giro, "(180 - " + halfStep + ") - floor((180 - " + halfStep + ")/(" + step + "))*(" + step + ")");
        const std::string orbit = modulo + "*(" + zs + " + " + zp + ")/2";  // radio de la órbita de los planetas

        const auto gear = [&](const std::string& name, const std::string& teeth, const std::string& helix) {
            auto f = std::make_unique<GearFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->expressions = {{"module", modulo}, {"teeth", teeth}, {"pressureAngle", presion}, {"thickness", ancho},
                              {"helixAngle", helix}};
            applyTuning(*f, suffix);
            f->spec.herringbone = tuningValue(values, "espina") > 0.5;
            return f;
        };
        const auto cylinder = [&](const std::string& name, const std::string& diameter, const std::string& z,
                                  const std::string& height) {
            auto f = std::make_unique<CylinderFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->expressions = {{"diameter", diameter}, {"z", z}, {"height", height}};
            return f;
        };

        // Los cuerpos salen en este orden: sol, planetas, corona, portasatélites, ejes de los planetas y eje central.
        // (El índice de cada operación es el que usan las referencias «#k» de las uniones.)
        std::vector<std::string> names;
        const std::size_t sun = recipe.features.size();
        {
            auto f = gear("Engranaje: sol", zs, helice);
            f->expressions["bore"] = boreSun;
            recipe.features.push_back(std::move(f));
            names.push_back("Sol");
        }
        std::vector<std::size_t> planets;
        for (int k = 0; k < count; ++k) {
            const std::string angle = "360*" + std::to_string(k) + "/" + n;
            auto f = gear("Engranaje: planeta " + std::to_string(k + 1), zp, "-" + helice);
            f->expressions["bore"] = borePlanet;
            f->expressions["x"] = orbit + "*cos(" + angle + ")";
            f->expressions["y"] = orbit + "*sin(" + angle + ")";
            f->expressions["rotation"] = giro + " + " + angle + "*(" + zs + " + " + zp + ")/" + zp;
            planets.push_back(recipe.features.size());
            recipe.features.push_back(std::move(f));
            names.push_back("Planeta " + std::to_string(k + 1));
        }
        {
            auto f = gear("Engranaje: corona", zr, "-" + helice);
            f->spec.type = geometry::GearType::Internal;
            f->expressions.erase("pressureAngle");
            f->expressions["pressureAngle"] = presion;
            f->expressions["rim"] = aro;
            f->expressions["rotation"] = giro + "*" + zp + "/" + zr;
            recipe.features.push_back(std::move(f));
            names.push_back("Corona");
            recipe.fixedBodies.push_back(int(names.size()) - 1);  // lo único fijo: el resto gira respecto a ella
        }
        // El portasatélites: una placa debajo, del tamaño de la corona, y los ejes encima de ella.
        const std::size_t plate = recipe.features.size();
        recipe.features.push_back(cylinder("Tren: portasatélites", modulo + "*" + zr + " + 2*" + aro, "-4", "3"));
        names.push_back("Portasatélites");
        std::vector<std::size_t> pins;
        for (int k = 0; k < count; ++k) {
            const std::string angle = "360*" + std::to_string(k) + "/" + n;
            auto f = cylinder("Tren: eje del planeta " + std::to_string(k + 1), borePlanet + " - 0.3", "-1", ancho + " + 2");
            f->expressions["x"] = orbit + "*cos(" + angle + ")";
            f->expressions["y"] = orbit + "*sin(" + angle + ")";
            pins.push_back(recipe.features.size());
            recipe.features.push_back(std::move(f));
            names.push_back("Eje " + std::to_string(k + 1));
        }
        const std::size_t centralPin = recipe.features.size();
        recipe.features.push_back(cylinder("Tren: eje central", boreSun + " - 0.3", "-1", ancho + " + 2"));
        names.push_back("Eje central");
        recipe.bodyNames = names;

        // Una unión giratoria por rueda: su eje (el del agujero) sobre el del eje fijo.
        const auto axisOf = [](std::size_t feature) {
            return geometry::ElementRef{"@axis:#" + std::to_string(feature), 0};
        };
        const auto joint = [&](const std::string& name, std::size_t pin, std::size_t wheel) {
            auto f = std::make_unique<JointFeature>();
            f->setName(name);
            f->fixedFace = axisOf(pin);
            f->movingFace = axisOf(wheel);
            f->type = JointType::Revolute;
            return f;
        };
        std::vector<std::size_t> joints;
        joints.push_back(recipe.features.size());
        recipe.features.push_back(joint("Tren: giro del sol", centralPin, sun));
        for (int k = 0; k < count; ++k) {
            joints.push_back(recipe.features.size());
            recipe.features.push_back(joint("Tren: giro del planeta " + std::to_string(k + 1), pins[std::size_t(k)], planets[std::size_t(k)]));
        }
        // El portasatélites gira alrededor del eje central y se lleva sus ejes y los planetas («#k» = el cuerpo de la
        // operación k). Su eje es el de la placa, que está más abajo que el eje central: el desfase (el centro de la placa
        // menos el del eje, a lo largo del eje) se da como distancia para que la unión no la mueva de sitio.
        const std::size_t carrier = recipe.features.size();
        {
            auto f = joint("Tren: giro del portasatélites", centralPin, plate);
            f->expressions["offset"] = "-2.5 - " + ancho + "/2";
            for (const std::size_t pin : pins) {
                f->alsoMove.push_back("#" + std::to_string(pin));
            }
            for (const std::size_t planet : planets) {
                f->alsoMove.push_back("#" + std::to_string(planet));
            }
            recipe.features.push_back(std::move(f));
        }
        // El enlace (Willis, con la corona fija): el sol gira θ; el portasatélites gira θ·zs/(zs + zr); cada planeta gira
        // sobre su eje −θ·zr·zs/((zs + zr)·zp) (el giro de órbita se lo da el portasatélites, que va después).
        auto link = std::make_unique<MotionLinkFeature>();
        link->setName("Tren: enlace de movimiento");
        link->members.push_back({kRecipeFeatureBase + FeatureId(joints[0]), 1.0});
        const double zsv = values.at("dientes_sol"), zpv = values.at("dientes_planeta");
        const double zrv = zsv + 2.0 * zpv;
        for (int k = 0; k < count; ++k) {
            link->members.push_back({kRecipeFeatureBase + FeatureId(joints[std::size_t(k) + 1]), -zrv * zsv / ((zsv + zrv) * zpv)});
        }
        link->members.push_back({kRecipeFeatureBase + FeatureId(carrier), zsv / (zsv + zrv)});
        recipe.features.push_back(std::move(link));
        return recipe;
    }
};

// --- Cremallera con rueda ----------------------------------------------------------------------
// Una barra dentada (dientes trapezoidales: la involuta de radio infinito) y la rueda que engrana con ella. La
// rueda está en el origen y la cremallera debajo, con la línea primitiva tangente a la circunferencia primitiva
// (más el juego); la rueda lleva un diente apuntando hacia la cremallera, justo sobre un hueco de ésta.

class RackAndPinion final : public Generator {
public:
    std::string category() const override { return "Engranajes"; }
    std::string id() const override { return "cremallera"; }
    std::string title() const override { return "Cremallera"; }
    std::string icon() const override { return "gear-solid"; }
    std::string description() const override
    {
        return "Una barra dentada (cremallera) y la rueda que engrana con ella: mismo módulo y ángulo de presión, a la "
               "distancia correcta y con un diente de la rueda sobre un hueco de la barra. El largo de la barra se da "
               "por número de dientes o en milímetros.";
    }

    std::vector<GeneratorField> fields() const override
    {
        using K = GeneratorField::Kind;
        GeneratorField mode;
        mode.kind = K::Choice;
        mode.key = "largo_modo";
        mode.label = "Largo de la barra";
        mode.choices = {"Por número de dientes", "Largo exacto (el último diente queda cortado)",
                        "Largo con dientes completos"};
        mode.hint = "Elige cómo darlo: contando dientes, o en milímetros (exacto, o ajustado a dientes enteros)";
        GeneratorField exact = gearField(K::Length, "largo_exacto", "Largo de la barra", 60.0, 8.0, 2000.0,
                                         "La barra mide justo esto; el último diente se corta si no cabe entero");
        exact.showKey = "largo_modo";
        exact.showIndex = 1;
        GeneratorField rounded = gearField(K::Length, "largo_aprox", "Largo aproximado", 60.0, 8.0, 2000.0,
                                           "Se ajusta al número entero de dientes más cercano (largo = dientes · π · módulo)");
        rounded.showKey = "largo_modo";
        rounded.showIndex = 2;
        GeneratorField teeth = gearField(K::Count, "dientes_cremallera", "Dientes de la cremallera", 10.0, 2.0, 300.0,
                                         "Largo de la barra = dientes · π · módulo");
        teeth.showKey = "largo_modo";
        teeth.showIndex = 0;
        return withGroups({gearField(K::Length, "modulo", "Módulo", 2.0, 0.3, 20.0, "El tamaño del diente: igual en la rueda y la barra"),
                gearField(K::Count, "dientes_rueda", "Dientes de la rueda", 20.0, 6.0, 300.0),
                mode,
                teeth,
                exact,
                rounded,
                gearField(K::Angle, "presion", "Ángulo de presión", 20.0, 5.0, 30.0, "Igual en los dos (20° es lo normal)"),
                gearField(K::Length, "ancho_rueda", "Ancho", 8.0, 1.0, 200.0, "A lo largo del eje"),
                gearField(K::Angle, "helice", "Ángulo de hélice", 0.0, 0.0, 45.0,
                          "0 = dientes rectos; si no, los dientes de la barra se inclinan lo mismo que los de la rueda"),
                herringboneField("Una hélice (la barra con la misma inclinación)"),
                gearField(K::Length, "base", "Grosor de la base de la barra", 5.0, 1.0, 100.0, "Bajo la raíz de los dientes"),
                gearField(K::Length, "agujero_rueda", "Agujero de la rueda", 5.0, 0.0, 100.0, "0 = macizo"),
                gearField(K::Length, "juego", "Juego entre dientes", 0.15, 0.0, 2.0,
                          "Aire para que engranen sin atascarse al imprimir (aleja la barra de la rueda)"),
                tuningFields()[0], tuningFields()[1], tuningFields()[2]});
    }

    // Lo que sale del modo de largo: cuántos dientes y cuánto mide la barra (los diseños hechos antes de que existiera
    // el modo no lo traen: cuentan como «por número de dientes»).
    struct RackSize {
        int mode = 0;
        int teeth = 10;
        double length = 0.0;
    };
    static RackSize rackSize(const GeneratorValues& values)
    {
        constexpr double kPi = 3.14159265358979323846;
        const auto get = [&](const char* key, double fallback) { return values.count(key) != 0 ? values.at(key) : fallback; };
        RackSize size;
        size.mode = int(get("largo_modo", 0.0));
        const double pitch = kPi * get("modulo", 2.0);
        if (size.mode == 1) {
            size.length = get("largo_exacto", 60.0);
            size.teeth = std::max(2, int(std::ceil(size.length / pitch - 1e-9)));
        } else if (size.mode == 2) {
            size.teeth = std::max(2, int(std::lround(get("largo_aprox", 60.0) / pitch)));
            size.length = size.teeth * pitch;
        } else {
            size.teeth = int(get("dientes_cremallera", 10.0));
            size.length = size.teeth * pitch;
        }
        return size;
    }

    std::string summary(const GeneratorValues& values) const override
    {
        const double m = values.at("modulo"), z = values.at("dientes_rueda");
        const RackSize rack = rackSize(values);
        constexpr double kPi = 3.14159265358979323846;
        char text[320];
        std::snprintf(text, sizeof text,
                      "La barra avanza %s por vuelta de la rueda · largo de la barra %s, %d dientes%s (%.2f "
                      "vueltas de la rueda) · Ø primitivo de la rueda %s",
                      geometry::display::length(kPi * m * z).c_str(), geometry::display::length(rack.length, 1).c_str(), rack.teeth,
                      rack.mode == 1 ? " (el último cortado)" : "", rack.length / (kPi * m * z),
                      geometry::display::length(m * z).c_str());
        return text;
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        const auto pitch = [](const GeneratorValues& v) { return v.at("modulo") * v.at("dientes_rueda"); };
        std::map<std::string, ArrowSpec> all{
            {"ancho_rueda", {0, 'z', false}}, {"agujero_rueda", centeredArrow(0)},
            {"modulo", centeredArrow(0, pitch)}, {"dientes_rueda", centeredArrow(0, pitch)},
            {"largo_exacto", {1, 'x', false}}, {"largo_aprox", {1, 'x', false}}, {"base", {1, 'y', false}}};
        addTuningArrows(all, [](const GeneratorValues& v) { return v.at("modulo") * v.at("dientes_rueda") / 2.0; });
        return all;
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        const std::string modulo = p("modulo"), z = p("dientes_rueda"), n = p("dientes_cremallera"), presion = p("presion"),
                          ancho = p("ancho_rueda"), base = p("base"), bore = p("agujero_rueda"), juego = p("juego"),
                          giro = p("giro_rueda"), largo = p("largo");
        const RackSize rack = rackSize(values);

        Recipe recipe;
        recipe.component = "Cremallera y rueda";
        recipe.bodyNames = {"Rueda", "Cremallera"};
        const std::string helice = p("helice");
        recipe.parameters.push_back({helice, number(values.count("helice") != 0 ? values.at("helice") : 0.0)});
        const auto param = [&](const std::string& name, const std::string& expression) {
            recipe.parameters.push_back({name, expression});
        };
        param(modulo, number(values.at("modulo")));
        param(z, number(values.at("dientes_rueda")));
        // El largo de la barra: contando dientes, o en milímetros (y entonces los dientes salen de ahí, ligados al
        // parámetro: al cambiar el largo o el módulo, se rehacen).
        if (rack.mode == 1) {
            param(largo, number(values.at("largo_exacto")));
            param(n, "ceil(" + largo + "/(pi*" + modulo + "))");
        } else if (rack.mode == 2) {
            param(largo, number(values.at("largo_aprox")));
            param(n, "max(2; round(" + largo + "/(pi*" + modulo + ")))");
        } else {
            param(n, number(values.at("dientes_cremallera")));
        }
        param(presion, number(values.at("presion")));
        param(ancho, number(values.at("ancho_rueda")));
        param(base, number(values.at("base")));
        param(bore, number(values.at("agujero_rueda")));
        param(juego, number(values.at("juego")));
        addTuningParameters(recipe, values, suffix);
        // Un diente de la rueda apunta hacia abajo (270°): el giro inicial se reduce a un paso angular (360°/dientes).
        const std::string step = "360/" + z;
        param(giro, "270 - floor(270/(" + step + "))*(" + step + ")");

        auto wheel = std::make_unique<GearFeature>();
        wheel->setName("Engranaje: rueda");
        wheel->base.origin = OriginPlane::XY;
        wheel->expressions = {{"module", modulo}, {"teeth", z}, {"pressureAngle", presion}, {"thickness", ancho},
                              {"bore", bore}, {"rotation", giro}};
        applyTuning(*wheel, suffix);
        wheel->expressions["helixAngle"] = helice;
        wheel->spec.herringbone = tuningValue(values, "espina") > 0.5;
        recipe.features.push_back(std::move(wheel));

        auto bar = std::make_unique<GearFeature>();
        bar->setName("Engranaje: cremallera");
        bar->base.origin = OriginPlane::XY;
        bar->spec.type = geometry::GearType::Rack;
        // El origen de la barra es un hueco; se corre un número entero de pasos para que quede uno bajo la rueda.
        bar->expressions = {{"module", modulo}, {"teeth", n}, {"pressureAngle", presion}, {"thickness", ancho},
                            {"rim", base},
                            {"x", "-floor(" + n + "/2)*" + modulo + "*pi"},
                            {"y", "-(" + modulo + "*" + z + "/2) - " + juego}};
        if (rack.mode == 1) {
            bar->expressions["length"] = largo;  // la barra se corta a esa medida
        }
        applyTuning(*bar, suffix);
        bar->expressions["helixAngle"] = helice;  // con el mismo ángulo y signo que la rueda, la barra sigue a sus dientes
        bar->spec.herringbone = tuningValue(values, "espina") > 0.5;
        recipe.features.push_back(std::move(bar));
        return recipe;
    }
};

// --- Tornillo sin fin y rueda (E4) ----------------------------------------------------------------
// Un tornillo de 1 a 4 entradas (perfil axial de cremallera) y la rueda helicoidal que engrana con él: el módulo es el
// axial del tornillo y el transversal de la rueda, y la rueda lleva como ángulo de hélice el ángulo de avance del
// tornillo, del mismo sentido. Los ejes se cruzan a 90°, a la distancia (Ø tornillo + Ø rueda)/2 (más el juego), y la
// rueda va girada para que un hueco de ella caiga sobre un filete del tornillo. La rueda es cilíndrica (sin garganta).

class WormAndWheel final : public Generator {
public:
    std::string category() const override { return "Engranajes"; }
    std::string id() const override { return "tornillo-sin-fin"; }
    std::string title() const override { return "Tornillo sin fin y rueda"; }
    std::string icon() const override { return "gear-solid"; }
    std::string description() const override
    {
        return "Un tornillo sin fin (de 1 a 4 entradas) y la rueda helicoidal que engrana con él, con los ejes a 90°, a la "
               "distancia correcta y con la rueda girada para que encajen. Reducciones grandes en poco espacio; con pocas "
               "entradas y un diámetro grande el tornillo no se deja mover por la rueda (autobloqueo).";
    }

    std::vector<GeneratorField> fields() const override
    {
        using K = GeneratorField::Kind;
        GeneratorField hand;
        hand.kind = K::Choice;
        hand.key = "mano";
        hand.label = "Sentido de la hélice";
        hand.value = 0.0;
        hand.choices = {"A derechas", "A izquierdas"};
        hand.hint = "La rueda lleva el mismo sentido";
        return withGroups({gearField(K::Length, "modulo", "Módulo", 2.0, 0.3, 20.0, "Axial en el tornillo y transversal en la rueda"),
                gearField(K::Count, "entradas", "Entradas del tornillo", 1.0, 1.0, 4.0, "Más entradas: más avance por vuelta y menos reducción"),
                gearField(K::Count, "dientes_rueda", "Dientes de la rueda", 30.0, 6.0, 300.0),
                gearField(K::Length, "diam_tornillo", "Diámetro primitivo del tornillo", 20.0, 5.0, 200.0,
                          "Suele valer de 8 a 12 módulos; más grueso, menos ángulo de avance"),
                gearField(K::Length, "largo_tornillo", "Largo del tornillo", 40.0, 8.0, 400.0, "Se ajusta a pasos axiales enteros"),
                hand,
                gearField(K::Angle, "presion", "Ángulo de presión", 20.0, 5.0, 25.0, "Axial en el tornillo (20° es lo normal)"),
                gearField(K::Length, "ancho_rueda", "Ancho de la rueda", 8.0, 1.0, 200.0, "A lo largo de su eje"),
                gearField(K::Length, "agujero_rueda", "Agujero de la rueda", 5.0, 0.0, 100.0, "0 = macizo"),
                gearField(K::Length, "juego", "Juego entre dientes", 0.15, 0.0, 2.0,
                          "Aire para que giren sin atascarse al imprimir (aleja el tornillo de la rueda)"),
                tuningFields()[0]});
    }

    std::string summary(const GeneratorValues& values) const override
    {
        constexpr double kPi = 3.14159265358979323846;
        const double m = values.at("modulo"), n = values.at("entradas"), z = values.at("dientes_rueda"),
                     d = values.at("diam_tornillo");
        const double lead = std::atan(n * m / d) * 180.0 / kPi;
        char text[320];
        std::snprintf(text, sizeof text,
                      "Reducción %g:%g (el tornillo da %g vueltas por una de la rueda) · ángulo de avance %.1f°%s · distancia "
                      "entre ejes %s · Ø primitivo de la rueda %s",
                      z, n, z / n, lead, lead < 5.0 ? " (probablemente autobloqueante)" : "",
                      geometry::display::length((d + m * z) / 2.0 + values.at("juego")).c_str(),
                      geometry::display::length(m * z).c_str());
        return text;
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        const auto pitch = [](const GeneratorValues& v) { return v.at("modulo") * v.at("dientes_rueda"); };
        // El tornillo va tumbado a lo largo de X: su diámetro se mide en vertical, por el centro.
        ArrowSpec screw{1, 'z', false, true};
        screw.at = [](const GeneratorValues&) { return std::array<double, 3>{kCenter, kCenter, kCenter}; };
        return {{"ancho_rueda", {0, 'z', false}}, {"modulo", centeredArrow(0, pitch)}, {"dientes_rueda", centeredArrow(0, pitch)},
                {"agujero_rueda", centeredArrow(0)}, {"diam_tornillo", screw}, {"largo_tornillo", {1, 'x', false}}};
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        const std::string modulo = p("modulo"), n = p("entradas"), z = p("dientes_rueda"), diam = p("diam_tornillo"),
                          largo = p("largo_tornillo"), mano = p("mano"), presion = p("presion"), ancho = p("ancho_rueda"),
                          bore = p("agujero_rueda"), juego = p("juego"), avance = p("avance"), helice = p("helice_rueda"),
                          giro = p("giro_rueda"), xrueda = p("x_rueda");

        Recipe recipe;
        recipe.component = "Tornillo sin fin y rueda";
        recipe.bodyNames = {"Rueda", "Tornillo sin fin"};
        const auto param = [&](const std::string& name, const std::string& expression) {
            recipe.parameters.push_back({name, expression});
        };
        param(modulo, number(values.at("modulo")));
        param(n, number(values.at("entradas")));
        param(z, number(values.at("dientes_rueda")));
        param(diam, number(values.at("diam_tornillo")));
        param(largo, number(values.at("largo_tornillo")));
        param(mano, number(values.count("mano") != 0 ? values.at("mano") : 0.0));
        param(presion, number(values.at("presion")));
        param(ancho, number(values.at("ancho_rueda")));
        param(bore, number(values.at("agujero_rueda")));
        param(juego, number(values.at("juego")));
        addTuningParameters(recipe, values, suffix, false);
        // Ángulo de avance del tornillo (grados) = ángulo de hélice de la rueda; con el sentido a izquierdas, negativo.
        param(avance, "atan(" + n + "*" + modulo + "/" + diam + ")");
        param(helice, "(1 - 2*" + mano + ")*" + avance);
        // La rueda se centra a un número entero de pasos axiales del extremo del tornillo, y se gira para que el hueco de
        // un diente (a mitad de su ancho, donde la hélice la ha girado la mitad) caiga sobre un filete.
        param(xrueda, modulo + "*pi*round(" + largo + "/(2*" + modulo + "*pi))");
        const std::string step = "360/" + z;
        const std::string start = "(-90 + 180/" + z + " - (" + ancho + "*tan(" + helice + ")/(" + modulo + "*" + z +
                                  "/2))*180/pi/2)";
        param(giro, start + " - floor(" + start + "/(" + step + "))*(" + step + ")");

        auto wheel = std::make_unique<GearFeature>();
        wheel->setName("Engranaje: rueda");
        wheel->base.origin = OriginPlane::XY;
        wheel->expressions = {{"module", modulo}, {"teeth", z}, {"pressureAngle", presion}, {"thickness", ancho},
                              {"bore", bore}, {"helixAngle", helice}, {"x", xrueda}, {"rotation", giro}};
        wheel->expressions["backlash"] = "adelgazar" + suffix;
        recipe.features.push_back(std::move(wheel));

        // El tornillo va por el plano YZ (su eje es el X del mundo), al otro lado de la rueda (Y negativa), a media altura.
        auto screw = std::make_unique<GearFeature>();
        screw->setName("Engranaje: tornillo sin fin");
        screw->base.origin = OriginPlane::YZ;
        screw->spec.type = geometry::GearType::Worm;
        screw->expressions = {{"module", modulo}, {"teeth", n}, {"wormDiameter", diam}, {"pressureAngle", presion},
                              {"thickness", largo}, {"leftHanded", mano},
                              {"x", "-((" + diam + " + " + modulo + "*" + z + ")/2 + " + juego + ")"}, {"y", ancho + "/2"}};
        recipe.features.push_back(std::move(screw));
        return recipe;
    }
};

// --- Engranajes cónicos (E5) -------------------------------------------------------------------
// Dos ruedas cónicas rectas con los ejes a 90°: el piñón (eje Z) y la corona (eje X), con el vértice común de los dos conos
// a un radio primitivo de cada uno. Mismo módulo (el del extremo grande) y ángulo de presión; los dientes son una
// aproximación: el perfil del extremo grande es el de una rueda recta de esos dientes con la cabeza y la raíz reducidas
// por el coseno del ángulo del cono, y el resto sale de reducirlo hacia el vértice (los flancos son rectas que pasan por él).

class BevelPair final : public Generator {
public:
    std::string category() const override { return "Engranajes"; }
    std::string id() const override { return "engranajes-conicos"; }
    std::string title() const override { return "Engranajes cónicos"; }
    std::string icon() const override { return "gear-solid"; }
    std::string description() const override
    {
        return "Dos ruedas cónicas rectas con los ejes a 90° (el piñón arriba y la corona de lado), con el vértice de los conos "
               "en común y una rueda girada para que los dientes encajen. Cambian la dirección del giro y la velocidad.";
    }

    std::vector<GeneratorField> fields() const override
    {
        using K = GeneratorField::Kind;
        return withGroups({gearField(K::Length, "modulo", "Módulo", 2.0, 0.3, 20.0, "El del extremo grande: igual en las dos ruedas"),
                gearField(K::Count, "dientes_1", "Dientes del piñón", 15.0, 6.0, 300.0, "Su eje es el vertical (Z)"),
                gearField(K::Count, "dientes_2", "Dientes de la corona", 30.0, 6.0, 300.0, "Su eje es el X"),
                gearField(K::Angle, "presion", "Ángulo de presión", 20.0, 5.0, 35.0, "Igual en las dos ruedas (20° es lo normal)"),
                gearField(K::Length, "ancho_cara", "Ancho de cara", 8.0, 1.0, 200.0,
                          "Medido sobre el cono; no debe pasar de un tercio de la distancia al vértice"),
                gearField(K::Length, "agujero_1", "Agujero del piñón", 5.0, 0.0, 100.0, "0 = macizo"),
                gearField(K::Length, "agujero_2", "Agujero de la corona", 5.0, 0.0, 100.0, "0 = macizo"),
                tuningFields()[0]});
    }

    std::string summary(const GeneratorValues& values) const override
    {
        constexpr double kPi = 3.14159265358979323846;
        const double m = values.at("modulo"), z1 = values.at("dientes_1"), z2 = values.at("dientes_2");
        const double cone = std::hypot(z1, z2) * m / 2.0;
        char text[320];
        std::snprintf(text, sizeof text,
                      "Relación %g:%g · conos de %.1f° y %.1f° · distancia al vértice %s (ancho de cara hasta %s) · Ø primitivos %s y %s",
                      z1, z2, std::atan2(z1, z2) * 180.0 / kPi, std::atan2(z2, z1) * 180.0 / kPi,
                      geometry::display::length(cone).c_str(), geometry::display::length(cone / 3.0).c_str(),
                      geometry::display::length(m * z1).c_str(), geometry::display::length(m * z2).c_str());
        return text;
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        // El piñón tiene el eje vertical; la corona, el eje X (su diámetro se mide a lo largo de Y).
        const auto pitch = [](const char* teeth) {
            return [teeth](const GeneratorValues& v) { return v.at("modulo") * v.at(teeth); };
        };
        const auto onCrown = [](std::function<double(const GeneratorValues&)> length = {}) {
            ArrowSpec spec{1, 'y', false, true};
            spec.at = [](const GeneratorValues&) { return std::array<double, 3>{kCenter, kCenter, kCenter}; };
            spec.length = std::move(length);
            return spec;
        };
        // El ancho de cara va por el cono: se dibuja lo que sube en vertical.
        ArrowSpec face{0, 'z', false};
        face.length = [](const GeneratorValues& v) { return v.at("ancho_cara") * std::cos(std::atan2(v.at("dientes_1"), v.at("dientes_2"))); };
        return {{"modulo", centeredArrow(0, pitch("dientes_1"))}, {"dientes_1", centeredArrow(0, pitch("dientes_1"))},
                {"dientes_2", onCrown(pitch("dientes_2"))}, {"agujero_1", centeredArrow(0)}, {"agujero_2", onCrown()},
                {"ancho_cara", face}};
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        const std::string modulo = p("modulo"), z1 = p("dientes_1"), z2 = p("dientes_2"), presion = p("presion"),
                          cara = p("ancho_cara"), bore1 = p("agujero_1"), bore2 = p("agujero_2"), giro1 = p("giro_1"),
                          giro2 = p("giro_2");

        Recipe recipe;
        recipe.component = "Engranajes cónicos";
        recipe.bodyNames = {"Piñón", "Corona"};
        const auto param = [&](const std::string& name, const std::string& expression) {
            recipe.parameters.push_back({name, expression});
        };
        param(modulo, number(values.at("modulo")));
        param(z1, number(values.at("dientes_1")));
        param(z2, number(values.at("dientes_2")));
        param(presion, number(values.at("presion")));
        param(cara, number(values.at("ancho_cara")));
        param(bore1, number(values.at("agujero_1")));
        param(bore2, number(values.at("agujero_2")));
        addTuningParameters(recipe, values, suffix, false);
        // Las ruedas se tocan en el origen. El piñón (plano XY, eje a x = su radio primitivo) tiene un diente apuntando a ese
        // punto (180°); la corona (plano YZ, eje a z = su radio primitivo) tiene un hueco apuntando a él (270°).
        const std::string step1 = "360/" + z1, step2 = "360/" + z2;
        param(giro1, "180 - floor(180/(" + step1 + "))*(" + step1 + ")");
        const std::string start2 = "(270 - 180/" + z2 + ")";
        param(giro2, start2 + " - floor(" + start2 + "/(" + step2 + "))*(" + step2 + ")");

        const auto wheel = [&](const char* name, OriginPlane plane, const std::string& teeth, const std::string& mate,
                               const std::string& bore, const std::string& x, const std::string& y, const std::string& turn) {
            auto f = std::make_unique<GearFeature>();
            f->setName(name);
            f->base.origin = plane;
            f->spec.type = geometry::GearType::Bevel;
            f->expressions = {{"module", modulo}, {"teeth", teeth}, {"mateTeeth", mate}, {"pressureAngle", presion},
                              {"thickness", cara}, {"bore", bore}, {"x", x}, {"y", y}, {"rotation", turn}};
            f->expressions["backlash"] = "adelgazar" + suffix;
            return f;
        };
        recipe.features.push_back(wheel("Engranaje: piñón cónico", OriginPlane::XY, z1, z2, bore1, modulo + "*" + z1 + "/2", "0", giro1));
        recipe.features.push_back(wheel("Engranaje: corona cónica", OriginPlane::YZ, z2, z1, bore2, "0", modulo + "*" + z2 + "/2", giro2));
        return recipe;
    }
};

} // namespace

namespace detail {

const Generator& gearPairGenerator()
{
    static const GearPair generator;
    return generator;
}

const Generator& internalGearGenerator()
{
    static const InternalGear generator;
    return generator;
}

const Generator& rackAndPinionGenerator()
{
    static const RackAndPinion generator;
    return generator;
}

const Generator& wormAndWheelGenerator()
{
    static const WormAndWheel generator;
    return generator;
}

const Generator& bevelPairGenerator()
{
    static const BevelPair generator;
    return generator;
}

const Generator& planetaryGearGenerator()
{
    static const PlanetaryGear generator;
    return generator;
}

} // namespace detail

} // namespace nuf::document
