// Generadores de cajas y tarros: Lightbox, Caja con tapa y Bote con tapa.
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

class Lightbox final : public Generator {
public:
    std::string category() const override { return "Cajas"; }
    std::string id() const override { return "lightbox"; }
    std::string title() const override { return "Lightbox"; }
    std::string description() const override
    {
        return "Caja de luz para imprimir, como la de MakerLab: caja abierta por delante y tapa delantera de un solo "
               "cuerpo, con su labio que entra en la caja.";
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
        GeneratorField shape;
        shape.key = "forma";
        shape.label = "Forma";
        shape.kind = K::Choice;
        shape.choices = {"Rectangular", "Redonda"};
        GeneratorField channel;
        channel.key = "canal";
        channel.label = "Canal para tira LED";
        channel.kind = K::Choice;
        channel.choices = {"Sin canal", "Canal por dentro, junto a las paredes"};
        channel.hint = "Un muro bajo que deja entre él y la pared un canal donde va pegada la tira LED";
        GeneratorField cableWall;
        cableWall.key = "pared_cable";
        cableWall.label = "Salida del cable";
        cableWall.kind = K::Choice;
        cableWall.choices = {"Atrás (en el fondo)", "Pared de abajo", "Pared de arriba", "Pared izquierda", "Pared derecha"};
        cableWall.hint = "Por dónde sale el cable de la tira LED";
        return grouped({shape,
                length("ancho", "Ancho (exterior)", 175.0, 30.0, 1000.0, "La imagen mide esto menos 2 paredes", "forma", 0),
                length("alto", "Alto (exterior)", 131.0, 30.0, 1000.0, {}, "forma", 0),
                length("diametro", "Diámetro (exterior)", 150.0, 30.0, 1000.0, {}, "forma", 1),
                length("profundidad", "Profundidad total", 37.0, 10.0, 500.0, "Fondo + hueco, sin la tapa delantera"),
                length("pared", "Pared", 2.0, 0.8, 20.0, "Un múltiplo del ancho de la boquilla"),
                length("fondo", "Fondo de la caja", 2.0, 0.8, 20.0, "La pared de atrás"),
                length("frente", "Frente (marco e imagen)", 0.8, 0.4, 10.0, "Grosor de la tapa: más fino, más luz pasa"),
                length("esquina", "Radio de esquinas", 2.0, 0.0, 30.0, "Solo la parte exterior", "forma", 0),
                length("labio", "Alto del labio", 5.0, 1.0, 30.0, "Lo que entra en la caja"),
                length("labio_pared", "Grosor del labio", 1.0, 0.4, 10.0),
                length("holgura", "Holgura del labio", 0.1, 0.0, 2.0, "Aire entre el labio y la pared, por cada lado"),
                length("cable", "Agujero del cable", 6.0, 0.0, 50.0, "0 = sin agujero"),
                cableWall,
                channel,
                length("tira_ancho", "Ancho de la tira LED", 10.0, 3.0, 50.0, "El ancho del canal entre la pared y el muro (una tira de 8 mm: 10)", "canal", 1),
                length("canal_alto", "Alto del muro del canal", 8.0, 2.0, 60.0, "Desde el fondo de la caja", "canal", 1),
                length("canal_pared", "Grosor del muro del canal", 1.2, 0.4, 10.0, {}, "canal", 1)}, {{"forma", "Medidas de la caja"}, {"labio", "Tapa y labio"}, {"cable", "Cable y tira LED"}});
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        const auto topCorner = [](const GeneratorValues& v) { return std::array<double, 3>{0.0, 0.0, v.at("profundidad")}; };
        ArrowSpec corner{0, 'x', false};
        corner.at = topCorner;  // el radio de la esquina, a lo largo del borde de arriba que sale de ella
        // La tapa es el cuerpo 1: el frente va de su cara de abajo (Z = 0), el labio se mide desde su borde de arriba
        // y el grosor del labio empieza en su pared exterior (a pared + holgura del borde de la tapa).
        ArrowSpec lipWall{1, 'x', false};
        lipWall.at = [](const GeneratorValues& v) {
            return std::array<double, 3>{v.at("pared") + v.at("holgura"), kCenter, v.at("frente") + v.at("labio") / 2.0};
        };
        // El cable: por el fondo, o por una pared (las de arriba y abajo se miden a lo ancho; las de los lados, a lo alto).
        const auto width = [](const GeneratorValues& v) { return v.at("forma") >= 0.5 ? v.at("diametro") : v.at("ancho"); };
        const auto height = [](const GeneratorValues& v) { return v.at("forma") >= 0.5 ? v.at("diametro") : v.at("alto"); };
        ArrowSpec cable = worldArrow('x', [width, height](const GeneratorValues& v) {
            const double z = v.at("fondo") + (v.at("profundidad") - v.at("fondo")) / 2.0;
            switch (int(answer(v, "pared_cable"))) {
            case 1: return std::array<double, 3>{0.0, -height(v) / 2.0, z};
            case 2: return std::array<double, 3>{0.0, height(v) / 2.0, z};
            case 3: return std::array<double, 3>{-width(v) / 2.0, 0.0, z};
            case 4: return std::array<double, 3>{width(v) / 2.0, 0.0, z};
            default: return std::array<double, 3>{0.0, -height(v) / 4.0, 0.0};
            }
        }, {}, true);
        cable.axisOf = [](const GeneratorValues& v) { return answer(v, "pared_cable") >= 2.5 ? 'y' : 'x'; };
        // El canal de la tira LED, en la pared izquierda: el hueco, y el muro con su alto y su grosor.
        const ArrowSpec strip = worldArrow('x', [width](const GeneratorValues& v) {
            return std::array<double, 3>{-width(v) / 2.0 + v.at("pared"), 0.0, v.at("fondo")};
        });
        const ArrowSpec wallHeight = worldArrow('z', [width](const GeneratorValues& v) {
            return std::array<double, 3>{-width(v) / 2.0 + v.at("pared") + answer(v, "tira_ancho"), 0.0, v.at("fondo")};
        });
        const ArrowSpec wallThick = worldArrow('x', [width](const GeneratorValues& v) {
            return std::array<double, 3>{-width(v) / 2.0 + v.at("pared") + answer(v, "tira_ancho"), 0.0,
                                         v.at("fondo") + answer(v, "canal_alto")};
        });
        // La holgura: el aire entre la cara interior de la pared de la caja y el labio de la tapa.
        ArrowSpec gap{1, 'x', false};
        gap.at = [](const GeneratorValues& v) {
            return std::array<double, 3>{v.at("pared"), kCenter, v.at("frente") + v.at("labio") / 2.0};
        };
        return {{"ancho", {0, 'x', false}}, {"diametro", {0, 'x', false}}, {"alto", {0, 'y', false}},
                {"profundidad", {0, 'z', false}}, {"pared", {0, 'x', true}}, {"fondo", {0, 'z', false}},
                {"frente", {1, 'z', false}}, {"labio", {1, 'z', true}}, {"labio_pared", lipWall},
                {"esquina", corner}, {"holgura", gap}, {"cable", cable}, {"tira_ancho", strip}, {"canal_alto", wallHeight},
                {"canal_pared", wallThick}};
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const auto v = [&](const char* key) { return values.at(key); };
        const bool round = v("forma") >= 0.5;
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        const std::string profundidad = p("profundidad"), pared = p("pared"), fondo = p("fondo"), frente = p("frente"),
                          esquina = p("esquina"), labio = p("labio"), labioPared = p("labio_pared"),
                          holgura = p("holgura"), cable = p("cable");
        const std::string ancho = p("ancho"), alto = p("alto"), diametro = p("diametro");

        Recipe recipe;
        recipe.component = "Lightbox";
        recipe.bodyNames = {"Caja", "Tapa"};
        const auto param = [&](const std::string& name, double value) {
            recipe.parameters.push_back({name, number(value)});
        };
        if (round) {
            param(diametro, v("diametro"));
        } else {
            param(ancho, v("ancho"));
            param(alto, v("alto"));
            param(esquina, v("esquina"));
        }
        param(profundidad, v("profundidad"));
        param(pared, v("pared"));
        param(fondo, v("fondo"));
        param(frente, v("frente"));
        param(labio, v("labio"));
        param(labioPared, v("labio_pared"));
        param(holgura, v("holgura"));
        const bool hasCable = v("cable") > 0.0;
        if (hasCable) {
            param(cable, v("cable"));
        }

        const auto addBox = [&](const std::string& name, Operation operation) {
            auto f = std::make_unique<BoxFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->centered = true;
            f->operation = operation;
            return f;
        };
        const auto addCylinder = [&](const std::string& name, Operation operation) {
            auto f = std::make_unique<CylinderFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->operation = operation;
            return f;
        };
        // «Pieza» de planta rectangular o redonda con un tamaño dado por expresiones (ancho/alto o diámetro).
        // Con «x»: la posición X de la pieza (la tapa va al lado).
        const auto shapeAt = [&](const std::string& name, Operation operation, const std::string& w, const std::string& h,
                                 const std::string& z, const std::string& height, const std::string& x,
                                 const std::string& radius) -> std::unique_ptr<Feature> {
            if (round) {
                auto f = addCylinder(name, operation);
                f->expressions = {{"diameter", w}, {"z", z}, {"height", height}};
                if (!x.empty()) {
                    f->expressions["x"] = x;
                }
                return f;
            }
            auto f = addBox(name, operation);
            f->expressions = {{"width", w}, {"depth", h}, {"z", z}, {"height", height}};
            if (!x.empty()) {
                f->expressions["x"] = x;
            }
            if (!radius.empty()) {
                f->expressions["radius"] = radius;
            }
            return f;
        };
        const std::string W = round ? diametro : ancho;   // tamaño exterior (el diámetro hace de ancho y de alto)
        const std::string H = round ? diametro : alto;
        const std::string inW = W + " - 2*" + pared;       // interior de la pared = tamaño de la imagen
        const std::string inH = H + " - 2*" + pared;
        const std::string lipW = inW + " - 2*" + holgura;  // el labio entra con holgura
        const std::string lipH = inH + " - 2*" + holgura;
        const std::string lipInW = lipW + " - 2*" + labioPared;
        const std::string lipInH = lipH + " - 2*" + labioPared;
        const std::string beside = W + " + 10";            // la tapa se imprime al lado

        // 1. La caja, con el fondo en Z = 0 (apoyado en la cama) y abierta por delante (+Z).
        recipe.features.push_back(shapeAt("Lightbox: caja", Operation::NewBody, W, H, "0", profundidad, "", esquina));
        // 2. El hueco, desde el fondo hasta salir por delante (esquinas interiores vivas).
        recipe.features.push_back(shapeAt("Lightbox: hueco", Operation::Cut, inW, inH, fondo, profundidad, "", ""));
        // 3. El agujero del cable: por detrás (atraviesa el fondo) o por una pared.
        const int wall = int(v("pared_cable"));
        if (hasCable) {
            auto f = addCylinder("Lightbox: agujero del cable", Operation::Cut);
            if (wall == 0) {
                f->expressions = {{"diameter", cable}, {"y", "-(" + H + ")/4"}, {"z", "-1"}, {"height", fondo + " + 2"}};
            } else {
                // El plano XZ mira hacia -Y y el YZ hacia +X: «z» es hacia fuera de la pared de abajo / de la
                // derecha, y su opuesto hacia la de arriba / la izquierda.
                const bool alongY = wall <= 2;  // abajo o arriba
                f->base.origin = alongY ? OriginPlane::XZ : OriginPlane::YZ;
                f->symmetric = true;
                const std::string half = (alongY ? H : W) + "/2 - " + pared + "/2";
                const bool positive = wall == 1 || wall == 4;  // abajo y derecha
                f->expressions = {{"diameter", cable},
                                  {"y", fondo + " + (" + profundidad + " - " + fondo + ")/2"},
                                  {"z", positive ? half : "-(" + half + ")"},
                                  {"height", pared + " + 2"}};
            }
            recipe.features.push_back(std::move(f));
        }
        // 3b. El canal para la tira LED: un muro (un anillo) a «tira_ancho» de la pared, desde el fondo; la tira se pega en el
        // fondo entre la pared y el muro y la luz sale por encima de él.
        if (values.count("canal") != 0 && values.at("canal") >= 0.5) {
            const double strip = v("tira_ancho"), wallThick = v("canal_pared");
            const double inner = (round ? v("diametro") : std::min(v("ancho"), v("alto"))) - 2.0 * v("pared");
            if (inner - 2.0 * strip - 2.0 * wallThick < 10.0) {
                throw std::runtime_error("La tira LED es demasiado ancha para esa caja: no queda sitio para el muro del canal");
            }
            const std::string stripP = p("tira_ancho"), wallP = p("canal_pared"), highP = p("canal_alto");
            param(stripP, strip);
            param(wallP, wallThick);
            param(highP, v("canal_alto"));
            const std::string ringW = inW + " - 2*" + stripP, ringH = inH + " - 2*" + stripP;
            recipe.features.push_back(shapeAt("Lightbox: muro del canal", Operation::Join, ringW, ringH, fondo + " - 0.01", highP + " + 0.01", "", ""));
            recipe.features.push_back(shapeAt("Lightbox: hueco del muro", Operation::Cut, ringW + " - 2*" + wallP, ringH + " - 2*" + wallP,
                                              fondo, highP + " + 1", "", ""));
            // El cable tiene que poder pasar: el muro del canal se agujerea por donde sale el cable (si no se cruzan, no quita nada).
            if (hasCable) {
                auto pass = addCylinder("Lightbox: paso del cable por el muro", Operation::Cut);
                if (wall == 0) {
                    pass->expressions = {{"diameter", cable}, {"y", "-(" + H + ")/4"}, {"z", "-1"}, {"height", fondo + " + " + highP + " + 2"}};
                } else {
                    const bool alongY = wall <= 2;
                    pass->base.origin = alongY ? OriginPlane::XZ : OriginPlane::YZ;
                    pass->symmetric = true;
                    // Desde 1 mm fuera de la pared hasta 1 mm más allá del muro: pared + canal + muro + 2 de largo.
                    const std::string reach = pared + " + " + stripP + " + " + wallP + " + 2";
                    const std::string centre = (alongY ? H : W) + "/2 + 1 - (" + reach + ")/2";
                    const bool positive = wall == 1 || wall == 4;
                    pass->expressions = {{"diameter", cable},
                                         {"y", fondo + " + (" + profundidad + " - " + fondo + ")/2"},
                                         {"z", positive ? centre : "-(" + centre + ")"},
                                         {"height", reach}};
                }
                recipe.features.push_back(std::move(pass));
            }
        }
        // 4. La tapa, un solo cuerpo: la placa del tamaño de la caja (marco y cara central juntos)...
        recipe.features.push_back(shapeAt("Lightbox: tapa", Operation::NewBody, W, H, "0", frente, beside, esquina));
        // 5. ...y el labio: un anillo que sale hacia atrás desde la cara interior de la tapa y entra en la caja. Se
        // une a la placa (empieza 0,01 mm dentro de ella para que la unión sea firme).
        recipe.features.push_back(
            shapeAt("Lightbox: labio", Operation::Join, lipW, lipH, frente + " - 0.01", labio + " + 0.01", beside, ""));
        recipe.features.push_back(
            shapeAt("Lightbox: hueco del labio", Operation::Cut, lipInW, lipInH, frente, labio + " + 1", beside, ""));
        return recipe;
    }
};

// --- Caja con tapa -------------------------------------------------------------------------
// Una caja rectangular abierta por arriba y su tapa, que cierra con un labio a presión o con tornillos en las
// esquinas. Sirve para electrónica, cajas de regalo, organizadores…

class BoxWithLid final : public Generator {
public:
    std::string category() const override { return "Cajas"; }
    std::string id() const override { return "caja-con-tapa"; }
    std::string title() const override { return "Caja con tapa"; }
    std::string icon() const override { return "box-solid"; }
    std::string description() const override
    {
        return "Caja rectangular o redonda, abierta por arriba, y su tapa, que cierra con un labio a presión o con "
               "tornillos en las esquinas; opcionalmente con bisagra, clips, ranuras de ventilación, divisiones y patas.";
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
        GeneratorField closure;
        closure.key = "cierre";
        closure.label = "Cierre";
        closure.kind = K::Choice;
        closure.choices = {"Labio a presión", "Tornillos en las esquinas"};
        GeneratorField screwSize;
        screwSize.key = "medida_tornillo";
        screwSize.label = "Tornillo";
        screwSize.kind = K::Choice;
        screwSize.choices = {"Medidas a mano", "M2", "M2,5", "M3", "M4", "M5", "M6"};
        screwSize.hint = "Pone el poste, el agujero para roscar y el de la tapa de ese tornillo";
        screwSize.showKey = "cierre";
        screwSize.showIndex = 1;
        GeneratorField feet;
        feet.key = "patas";
        feet.label = "Patas";
        feet.kind = K::Choice;
        feet.choices = {"Sin patas", "4 patas redondas"};
        GeneratorField dividers;
        dividers.key = "divisiones";
        dividers.label = "Divisiones interiores";
        dividers.kind = K::Count;
        dividers.value = 0.0;
        dividers.min = 0.0;
        dividers.max = 8.0;
        dividers.hint = "Paredes que reparten la caja a lo ancho en compartimentos iguales";
        GeneratorField slots;
        slots.key = "ranuras";
        slots.label = "Ranuras de ventilación";
        slots.kind = K::Count;
        slots.value = 0.0;
        slots.min = 0.0;
        slots.max = 20.0;
        slots.hint = "Ranuras que atraviesan la tapa, repartidas por el centro";
        GeneratorField shape;
        shape.key = "forma";
        shape.label = "Forma";
        shape.kind = K::Choice;
        shape.choices = {"Rectangular", "Redonda"};
        GeneratorField hinge;
        hinge.key = "bisagra";
        hinge.label = "Bisagra";
        hinge.kind = K::Choice;
        hinge.choices = {"Sin bisagra (la tapa va aparte)", "Bisagra atrás (con pasador de filamento)"};
        hinge.hint = "La tapa sale cerrada sobre la caja, unida por una bisagra de nudillos que se imprime en su sitio; el pasador es un trozo de filamento";
        hinge.showKey = "forma";
        hinge.showIndex = 0;
        GeneratorField wallVents;
        wallVents.key = "paredes_ranuras";
        wallVents.label = "Paredes con ranuras";
        wallVents.kind = K::Choice;
        wallVents.choices = {"Las largas (delante y detrás)", "Las cortas (los lados)", "Las cuatro"};
        wallVents.showKey = "forma";
        wallVents.showIndex = 0;
        GeneratorField wallSlotCount = length("ranuras_pared", "Ranuras por pared", 0.0, 0.0, 8.0,
                                              "0 = sin ranuras; cada una de 2 mm de alto, una sobre otra", "forma", 0);
        wallSlotCount.kind = K::Count;  // una cantidad: sin «mm»
        GeneratorField clips;
        clips.key = "clips";
        clips.label = "Clips para cerrarla";
        clips.kind = K::Choice;
        clips.choices = {"Sin clips", "2 clips en los lados"};
        clips.hint = "Dos lengüetas con gancho en la tapa que encajan en un resalte de la caja; el cierre por labio o por tornillos sigue funcionando";
        clips.showKey = "forma";
        clips.showIndex = 0;
        GeneratorField clipType;
        clipType.key = "clip_tipo";
        clipType.label = "Tipo de clips";
        clipType.kind = K::Choice;
        clipType.choices = {"Desmontables (con pestaña)", "Fijos (cara recta, sin pestaña)"};
        clipType.hint = "Desmontables: la cara de retención del gancho va a 45° y cada brazo lleva una pestaña para soltarlo con el dedo o una uña. Fijos: cara recta, agarran más y casi no se sueltan";
        clipType.showKey = "clips";
        clipType.showIndex = 1;
        return grouped({shape,
                length("ancho", "Ancho (exterior)", 100.0, 20.0, 1000.0, {}, "forma", 0),
                length("fondo", "Fondo (exterior)", 60.0, 20.0, 1000.0, "El otro lado de la planta", "forma", 0),
                length("diametro", "Diámetro (exterior)", 100.0, 20.0, 1000.0, {}, "forma", 1),
                length("alto", "Alto de la caja", 40.0, 10.0, 500.0, "Sin la tapa"),
                length("pared", "Pared", 2.0, 0.8, 20.0, "Un múltiplo del ancho de la boquilla"),
                length("base", "Base", 2.0, 0.8, 20.0, "Grosor del fondo"),
                length("interior", "Redondeo del fondo por dentro", 2.0, 0.0, 10.0,
                       "Redondea por dentro la unión de la pared con el fondo: refuerza donde más fuerza se aplica (0 = esquina viva)",
                       "forma", 1),
                length("esquina", "Radio de esquinas", 3.0, 0.0, 30.0),
                length("tapa", "Grosor de la tapa", 2.0, 0.8, 20.0),
                closure,
                length("labio", "Alto del labio", 3.0, 1.0, 30.0, "Lo que entra la tapa en la caja", "cierre", 0),
                length("labio_pared", "Grosor del labio", 1.2, 0.4, 10.0, {}, "cierre", 0),
                length("holgura", "Holgura del labio", 0.2, 0.0, 2.0, "Aire entre el labio y la pared, por cada lado",
                       "cierre", 0),
                length("poste", "Diámetro de los postes", 8.0, 4.0, 30.0, "Uno en cada esquina, por dentro", "cierre", 1),
                length("tornillo", "Agujero del poste", 2.5, 1.0, 10.0, "Para roscar el tornillo (M3: 2,5)", "cierre", 1),
                length("pasante", "Agujero de la tapa", 3.4, 1.0, 12.0, "Para que el tornillo pase (M3: 3,4)", "cierre", 1),
                screwSize,
                dividers,
                slots,
                feet,
                length("pata_diametro", "Diámetro de las patas", 10.0, 4.0, 40.0, {}, "patas", 1),
                length("pata_alto", "Alto de las patas", 3.0, 1.0, 20.0, "Salen por debajo del fondo", "patas", 1),
                wallSlotCount,
                wallVents,
                hinge,
                length("bisagra_diametro", "Diámetro de los nudillos", 7.0, 5.0, 20.0, {}, "bisagra", 1),
                length("bisagra_largo", "Largo de la bisagra", 40.0, 15.0, 400.0, "Tres nudillos: dos de la caja y uno de la tapa", "bisagra", 1),
                length("bisagra_pasador", "Pasador (filamento)", 1.75, 1.0, 6.0, "El agujero queda 0,3 mm más ancho", "bisagra", 1),
                clips,
                clipType,
                length("clip_ancho", "Ancho de los clips", 10.0, 4.0, 60.0, {}, "clips", 1),
                length("clip_largo", "Largo de los clips", 8.0, 6.0, 30.0, "Lo que baja el brazo por fuera de la caja: más largo flexa con menos esfuerzo (con 8 mm la deformación es de ~2 %)", "clips", 1),
                length("clip_holgura", "Holgura de los clips", 0.2, 0.0, 0.6,
                       "Aire entre el gancho y la pared de la caja: más holgura encaja más fácil pero agarra menos (0,2 va bien en la mayoría de las impresoras)", "clips", 1),
                length("clip_chaflan", "Chaflán de entrada del gancho", 0.0, 0.0, 1.0,
                       "Rampa en la punta del gancho (la que toca el resalte al cerrar) para que la tapa encaje sin forzar; se hace en tres escalones (0 = sin chaflán)", "clips", 1)}, {{"forma", "Medidas de la caja"}, {"tapa", "Tapa y cierre"}, {"divisiones", "Interior y ventilación"}, {"patas", "Patas"}, {"ranuras_pared", "Ranuras en las paredes"}, {"bisagra", "Bisagra"}, {"clips", "Clips"}});
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        // Todo en coordenadas del diseño: la caja de cada cuerpo se corre con las patas, los clips o la bisagra.
        using Point = std::array<double, 3>;
        const auto round = [](const GeneratorValues& v) { return answer(v, "forma") >= 0.5; };
        const auto width = [round](const GeneratorValues& v) { return round(v) ? v.at("diametro") : v.at("ancho"); };
        const auto depth = [round](const GeneratorValues& v) { return round(v) ? v.at("diametro") : v.at("fondo"); };
        const auto hinged = [round](const GeneratorValues& v) { return !round(v) && answer(v, "bisagra") >= 0.5; };
        // El centro de la tapa y la altura de su cara de abajo.
        const auto lidX = [width, hinged](const GeneratorValues& v) { return hinged(v) ? 0.0 : width(v) + 10.0; };
        const auto lidZ = [hinged](const GeneratorValues& v) { return hinged(v) ? v.at("alto") + 0.2 : 0.0; };
        // A media altura del labio (sale hacia arriba con la tapa aparte y hacia abajo con la tapa puesta).
        const auto lipZ = [hinged, lidZ](const GeneratorValues& v) {
            return hinged(v) ? lidZ(v) - answer(v, "labio") / 2.0 : v.at("tapa") + answer(v, "labio") / 2.0;
        };
        // El poste y la pata de la esquina de X e Y máximos (en la redonda, a 45°).
        const auto corner = [round](const GeneratorValues& v, double inset) {
            const double r = std::cos(std::numbers::pi / 4.0);
            return round(v) ? std::array<double, 2>{(v.at("diametro") / 2.0 - inset) * r, (v.at("diametro") / 2.0 - inset) * r}
                            : std::array<double, 2>{v.at("ancho") / 2.0 - inset, v.at("fondo") / 2.0 - inset};
        };
        const auto post = [corner](const GeneratorValues& v) { return corner(v, v.at("pared") + answer(v, "poste") / 2.0 - 0.5); };
        const auto leg = [corner](const GeneratorValues& v) { return corner(v, v.at("pared") + answer(v, "pata_diametro") / 2.0); };
        const auto onPost = worldArrow('x', [post](const GeneratorValues& v) {
            return Point{post(v)[0], post(v)[1], v.at("alto")};
        }, {}, true);
        const auto hingeAt = [](const GeneratorValues& v) {
            const double d = answer(v, "bisagra_diametro");
            return Point{-answer(v, "bisagra_largo") / 2.0, v.at("fondo") / 2.0 + d / 2.0 - 1.0, v.at("alto") - d / 2.0};
        };
        return {
            {"ancho", worldArrow('x', [depth, width](const GeneratorValues& v) { return Point{-width(v) / 2.0, -depth(v) / 2.0, v.at("alto")}; })},
            {"fondo", worldArrow('y', [depth, width](const GeneratorValues& v) { return Point{-width(v) / 2.0, -depth(v) / 2.0, v.at("alto")}; })},
            {"diametro", worldArrow('x', [](const GeneratorValues& v) { return Point{0.0, 0.0, v.at("alto")}; }, {}, true)},
            {"alto", worldArrow('z', [width, depth, round](const GeneratorValues& v) {
                 return Point{-width(v) / 2.0, round(v) ? 0.0 : -depth(v) / 2.0, 0.0};
             })},
            {"pared", worldArrow('x', [width](const GeneratorValues& v) { return Point{width(v) / 2.0, 0.0, v.at("alto")}; }, backwards("pared"))},
            {"base", worldArrow('z', [depth](const GeneratorValues& v) { return Point{0.0, -depth(v) / 2.0, 0.0}; })},
            {"interior", worldArrow('z', [width](const GeneratorValues& v) { return Point{width(v) / 2.0 - v.at("pared"), 0.0, v.at("base")}; })},
            {"esquina", worldArrow('x', [depth, width](const GeneratorValues& v) { return Point{-width(v) / 2.0, -depth(v) / 2.0, v.at("alto")}; })},
            {"tapa", worldArrow('z', [lidX, lidZ, width](const GeneratorValues& v) { return Point{lidX(v) + width(v) / 2.0, 0.0, lidZ(v)}; })},
            {"labio", worldArrow('z', [lidX, lidZ, width, hinged](const GeneratorValues& v) {
                 return Point{lidX(v) - width(v) / 2.0 + v.at("pared") + v.at("holgura"), 0.0, hinged(v) ? lidZ(v) : v.at("tapa")};
             }, [hinged](const GeneratorValues& v) { return hinged(v) ? -v.at("labio") : v.at("labio"); })},
            {"labio_pared", worldArrow('x', [lidX, lipZ, width](const GeneratorValues& v) {
                 return Point{lidX(v) - width(v) / 2.0 + v.at("pared") + v.at("holgura"), 0.0, lipZ(v)};
             })},
            {"holgura", worldArrow('x', [lidX, lipZ, width](const GeneratorValues& v) {
                 return Point{lidX(v) - width(v) / 2.0 + v.at("pared"), 0.0, lipZ(v)};
             })},
            {"poste", onPost},
            {"tornillo", onPost},
            {"pasante", worldArrow('x', [post, lidX, lidZ](const GeneratorValues& v) {
                 return Point{lidX(v) + post(v)[0], post(v)[1], lidZ(v) + v.at("tapa")};
             }, {}, true)},
            {"pata_diametro", worldArrow('x', [leg](const GeneratorValues& v) { return Point{leg(v)[0], leg(v)[1], -answer(v, "pata_alto")}; }, {}, true)},
            {"pata_alto", worldArrow('z', [leg](const GeneratorValues& v) { return Point{leg(v)[0], leg(v)[1], 0.0}; }, backwards("pata_alto"))},
            {"bisagra_diametro", worldArrow('z', hingeAt, {}, true)},
            {"bisagra_largo", worldArrow('x', hingeAt)},
            {"bisagra_pasador", worldArrow('z', hingeAt, {}, true)},
            {"clip_ancho", worldArrow('y', [lidX, lidZ, hinged, width](const GeneratorValues& v) {
                 const double reach = answer(v, "clip_largo");
                 return Point{lidX(v) + width(v) / 2.0 + 2.6, 0.0, hinged(v) ? lidZ(v) - reach : v.at("tapa") + reach};
             }, {}, true)},
            {"clip_largo", worldArrow('z', [lidX, lidZ, hinged, width](const GeneratorValues& v) {
                 return Point{lidX(v) + width(v) / 2.0 + 2.6, 0.0, hinged(v) ? lidZ(v) : v.at("tapa")};
             }, [hinged](const GeneratorValues& v) { return hinged(v) ? -answer(v, "clip_largo") : answer(v, "clip_largo"); })},
            // El aire entre el gancho y la pared, a media altura del gancho (que mide 1,5 de alto en la punta de la lengüeta).
            {"clip_holgura", worldArrow('x', [lidX, lidZ, hinged, width](const GeneratorValues& v) {
                 const double reach = answer(v, "clip_largo");
                 return Point{lidX(v) + width(v) / 2.0, 0.0, hinged(v) ? lidZ(v) - reach + 0.75 : v.at("tapa") + reach - 0.75};
             })},
            // El chaflán, desde la cara de la punta del gancho (la de abajo con la tapa cerrada; la de arriba con la tapa aparte).
            {"clip_chaflan", worldArrow('z', [lidX, lidZ, hinged, width](const GeneratorValues& v) {
                 const double reach = answer(v, "clip_largo");
                 return Point{lidX(v) + width(v) / 2.0 + answer(v, "clip_holgura", 0.2), 0.0, hinged(v) ? lidZ(v) - reach : v.at("tapa") + reach};
             }, [hinged](const GeneratorValues& v) { return hinged(v) ? answer(v, "clip_chaflan") : -answer(v, "clip_chaflan"); })}};
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const bool screws = values.at("cierre") >= 0.5;
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        // La medida de tornillo del catálogo manda sobre las tres medidas sueltas (poste, agujero de roscar y agujero de
        // paso, en mm); «medidas a mano» las deja como están. Los diseños anteriores no traen las preguntas nuevas.
        GeneratorValues used = values;
        if (const int size = values.count("medida_tornillo") != 0 ? int(values.at("medida_tornillo")) : 0; size >= 1 && size <= 6) {
            struct Screw {
                double post, pilot, clear;
            };
            static constexpr Screw kCatalog[] = {{6.0, 1.6, 2.4}, {7.0, 2.05, 2.9}, {8.0, 2.5, 3.4}, {10.0, 3.3, 4.5}, {12.0, 4.2, 5.5}, {14.0, 5.0, 6.6}};
            used["poste"] = kCatalog[size - 1].post;
            used["tornillo"] = kCatalog[size - 1].pilot;
            used["pasante"] = kCatalog[size - 1].clear;
        }
        const auto v = [&](const char* key) { return used.at(key); };
        const auto opt = [&](const char* key) { return values.count(key) != 0 ? values.at(key) : 0.0; };
        const bool round = opt("forma") >= 0.5;
        const bool hinge = !round && opt("bisagra") >= 0.5;
        const bool clips = !round && opt("clips") >= 0.5;
        const std::string ancho = p("ancho"), fondo = p("fondo"), diametro = p("diametro"), alto = p("alto"), pared = p("pared"),
                          base = p("base"), esquina = p("esquina"), tapa = p("tapa"), labio = p("labio"), labioPared = p("labio_pared"),
                          holgura = p("holgura"), poste = p("poste"), tornillo = p("tornillo"), pasante = p("pasante");

        Recipe recipe;
        recipe.component = "Caja con tapa";
        recipe.bodyNames = {"Caja", "Tapa"};
        const auto param = [&](const std::string& name, double value) {
            recipe.parameters.push_back({name, number(value)});
        };
        if (round) {
            param(diametro, v("diametro"));
        } else {
            param(ancho, v("ancho"));
            param(fondo, v("fondo"));
            param(esquina, v("esquina"));
        }
        param(alto, v("alto"));
        param(pared, v("pared"));
        param(base, v("base"));
        param(tapa, v("tapa"));
        const std::string interior = p("interior");
        if (round && opt("interior") > 0.0) {
            param(interior, opt("interior"));
        }
        if (screws) {
            // Un poste con menos de 1,2 mm de pared (tres líneas de boquilla) alrededor del agujero se rompe al atornillar.
            if ((v("poste") - v("tornillo")) / 2.0 < 1.2) {
                throw std::runtime_error("El poste queda con menos de 1,2 mm de pared alrededor del agujero y se rompería al atornillar: usa un poste más ancho o un agujero más pequeño");
            }
            param(poste, v("poste"));
            param(tornillo, v("tornillo"));
            param(pasante, v("pasante"));
        } else {
            param(labio, v("labio"));
            param(labioPared, v("labio_pared"));
            param(holgura, v("holgura"));
        }

        const auto addBox = [&](const std::string& name, Operation operation, const std::string& w, const std::string& d,
                                const std::string& z, const std::string& h, const std::string& x, const std::string& radius,
                                const std::string& y = {}) {
            auto f = std::make_unique<BoxFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->centered = true;
            f->operation = operation;
            f->expressions = {{"width", w}, {"depth", d}, {"z", z}, {"height", h}};
            if (!x.empty()) {
                f->expressions["x"] = x;
            }
            if (!y.empty()) {
                f->expressions["y"] = y;
            }
            if (!radius.empty()) {
                f->expressions["radius"] = radius;
            }
            return f;
        };
        const auto addCylinder = [&](const std::string& name, Operation operation, const std::string& diameterExpr,
                                     const std::string& x, const std::string& y, const std::string& z, const std::string& h) {
            auto f = std::make_unique<CylinderFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->operation = operation;
            f->expressions = {{"diameter", diameterExpr}, {"x", x}, {"y", y}, {"z", z}, {"height", h}};
            return f;
        };
        // Un cilindro con el eje a lo largo de X (la bisagra): va por el plano YZ, donde «x» es Y, «y» es Z y «z» es X.
        const auto addBarrel = [&](const std::string& name, Operation operation, const std::string& diameterExpr, const std::string& y,
                                   const std::string& z, const std::string& xStart, const std::string& length) {
            auto f = std::make_unique<CylinderFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::YZ;
            f->operation = operation;
            f->expressions = {{"diameter", diameterExpr}, {"x", y}, {"y", z}, {"z", xStart}, {"height", length}};
            return f;
        };
        // La planta de una pieza: rectangular (ancho × fondo, con el radio de las esquinas) o redonda (un cilindro de ese
        // diámetro). «w» es el ancho o el diámetro y «d» el fondo (el cilindro lo ignora).
        const auto piece = [&](const std::string& name, Operation operation, const std::string& w, const std::string& d,
                               const std::string& z, const std::string& h, const std::string& x, const std::string& radius) -> std::unique_ptr<Feature> {
            if (!round) {
                return addBox(name, operation, w, d, z, h, x, radius);
            }
            auto f = std::make_unique<CylinderFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->operation = operation;
            f->expressions = {{"diameter", w}, {"z", z}, {"height", h}};
            if (!x.empty()) {
                f->expressions["x"] = x;
            }
            return f;
        };
        const std::string W = round ? diametro : ancho;
        const std::string D = round ? diametro : fondo;
        const std::string inW = W + " - 2*" + pared;
        const std::string inD = D + " - 2*" + pared;
        const std::string beside = W + " + 10";
        // La tapa: aparte, al lado y apoyada en la cama; con bisagra, cerrada sobre la caja (a 0,2 mm para que no se peguen).
        const std::string lidX = hinge ? std::string() : beside;
        const std::string lidZ = hinge ? alto + " + 0.2" : std::string("0");
        const std::string lidXs = lidX.empty() ? std::string("0") : lidX;

        // 1. La caja y su hueco (abierta por arriba).
        recipe.features.push_back(piece("Caja: cuerpo", Operation::NewBody, W, D, "0", alto, "", esquina));
        recipe.features.push_back(piece("Caja: hueco", Operation::Cut, inW, inD, base, alto, "", ""));
        if (round && opt("interior") > 0.0) {
            // El hueco redondo con el borde de su fondo redondeado: al cortarlo, la unión pared-fondo queda reforzada.
            recipe.features.back()->expressions["baseRound"] = "min(" + interior + "; min((" + inW + ")/2 - 0.1; " + alto + " - " + base + " - 0.1))";
        }

        // Los postes de las cuatro esquinas, tangentes a la pared por dentro (con 0,5 mm metidos en ella para que se unan),
        // con su agujero para roscar; en la caja redonda van sobre la circunferencia, a 45°.
        const std::string px = round ? "(" + diametro + "/2 - " + pared + " - " + poste + "/2 + 0.5)*cos(45)"
                                     : ancho + "/2 - " + pared + " - " + poste + "/2 + 0.5";
        const std::string py = round ? px : fondo + "/2 - " + pared + " - " + poste + "/2 + 0.5";
        const std::string depth = "min(10; " + alto + " - " + base + " - 1)";  // el agujero, como mucho 10 mm
        const char* corners[4][2] = {{"", ""}, {"-", ""}, {"", "-"}, {"-", "-"}};
        if (screws) {
            for (int i = 0; i < 4; ++i) {
                const std::string sx = corners[i][0], sy = corners[i][1];
                recipe.features.push_back(addCylinder("Caja: poste " + std::to_string(i + 1), Operation::Join, poste,
                                                       sx + "(" + px + ")", sy + "(" + py + ")", base + " - 0.5",
                                                       alto + " - " + base + " + 0.5"));
            }
            for (int i = 0; i < 4; ++i) {
                const std::string sx = corners[i][0], sy = corners[i][1];
                recipe.features.push_back(addCylinder("Caja: agujero del poste " + std::to_string(i + 1), Operation::Cut,
                                                       tornillo, sx + "(" + px + ")", sy + "(" + py + ")",
                                                       alto + " - " + depth, depth + " + 1"));
            }
        }

        // Las divisiones (caja rectangular): paredes del grosor de la pared que reparten el interior a lo ancho; llegan 3 mm
        // por debajo del borde (para no estorbar al labio de la tapa) y se hunden 0,5 mm en las paredes y en la base.
        const int dividerCount = round ? 0 : int(opt("divisiones"));
        if (dividerCount > 0) {
            const std::string dividersP = p("divisiones");
            param(dividersP, double(dividerCount));
            for (int k = 1; k <= dividerCount; ++k) {
                const std::string x = "-(" + inW + ")/2 + (" + inW + ")*" + std::to_string(k) + "/(" + dividersP + " + 1)";
                recipe.features.push_back(addBox("Caja: división " + std::to_string(k), Operation::Join, pared, inD + " + 1", base + " - 0.5",
                                                 alto + " - " + base + " - 3 + 0.5", x, ""));
            }
        }
        // Las patas: cuatro discos bajo el fondo, hacia dentro de cada esquina (en la redonda, a 45°).
        if (opt("patas") >= 0.5) {
            const std::string legD = p("pata_diametro"), legH = p("pata_alto");
            param(legD, v("pata_diametro"));
            param(legH, v("pata_alto"));
            const std::string lx = round ? "(" + diametro + "/2 - " + legD + "/2 - " + pared + ")*cos(45)"
                                         : ancho + "/2 - " + legD + "/2 - " + pared;
            const std::string ly = round ? lx : fondo + "/2 - " + legD + "/2 - " + pared;
            for (int i = 0; i < 4; ++i) {
                const std::string sx = corners[i][0], sy = corners[i][1];
                recipe.features.push_back(addCylinder("Caja: pata " + std::to_string(i + 1), Operation::Join, legD, sx + "(" + lx + ")",
                                                       sy + "(" + ly + ")", "-" + legH, legH + " + 0.5"));
            }
        }
        // Las ranuras de ventilación en las paredes (caja rectangular): N ranuras de 2 mm una sobre otra, a media altura, que
        // atraviesan la pared; en las largas miden la mitad del ancho y en las cortas la mitad del fondo.
        const int wallSlots = round ? 0 : int(opt("ranuras_pared"));
        if (wallSlots > 0) {
            const std::string slotsP = p("ranuras_pared");
            param(slotsP, double(wallSlots));
            const int which = int(opt("paredes_ranuras"));  // 0 largas, 1 cortas, 2 las cuatro
            const std::string mid = base + " + (" + alto + " - " + base + ")/2";
            for (int k = 0; k < wallSlots; ++k) {
                const std::string z = mid + " + (" + std::to_string(k) + " - (" + slotsP + " - 1)/2)*4 - 1";
                if (which == 0 || which == 2) {
                    for (int side = 0; side < 2; ++side) {
                        const std::string sign = side == 0 ? "" : "-";
                        recipe.features.push_back(addBox("Caja: ranura larga " + std::to_string(k + 1) + (side == 0 ? "a" : "b"), Operation::Cut,
                                                         "(" + inW + ")*0.5", pared + " + 2", z, "2", "", "", sign + "(" + fondo + "/2 - " + pared + "/2)"));
                    }
                }
                if (which == 1 || which == 2) {
                    for (int side = 0; side < 2; ++side) {
                        const std::string sign = side == 0 ? "" : "-";
                        recipe.features.push_back(addBox("Caja: ranura corta " + std::to_string(k + 1) + (side == 0 ? "a" : "b"), Operation::Cut,
                                                         pared + " + 2", "(" + inD + ")*0.5", z, "2", sign + "(" + ancho + "/2 - " + pared + "/2)", ""));
                    }
                }
            }
        }

        // La bisagra de nudillos (caja rectangular), a lo largo del borde de atrás (+Y) y a la altura del borde de arriba: dos
        // nudillos de la caja y uno de la tapa entre ellos, con 0,4 mm de aire; el agujero del pasador los cruza.
        std::string hingeAxisZ;
        std::string hingeAxisY;
        std::string hingeHoleX0;
        std::string hingeTotal;
        if (hinge) {
            const std::string hd = p("bisagra_diametro"), total = p("bisagra_largo"), pin = p("bisagra_pasador");
            param(hd, v("bisagra_diametro"));
            param(total, v("bisagra_largo"));
            param(pin, v("bisagra_pasador"));
            if (v("bisagra_largo") > v("ancho") - 6.0) {
                throw std::runtime_error("La bisagra es demasiado larga para el ancho de la caja");
            }
            // El nudillo se rompe si le queda menos de 1,2 mm de pared alrededor del agujero del pasador (que va 0,3 más ancho).
            if ((v("bisagra_diametro") - v("bisagra_pasador") - 0.3) / 2.0 < 1.2) {
                throw std::runtime_error("El pasador deja menos de 1,2 mm de pared en el nudillo y se rompería: usa nudillos más gruesos o un pasador más fino");
            }
            // El eje queda «diámetro/2» bajo el borde de arriba de la caja: así la parte de arriba de los nudillos de la caja llega
            // justo al borde y no se mete en la tapa, que está 0,2 mm más arriba; la tapa los alcanza por un puente.
            hingeAxisZ = alto + " - " + hd + "/2";
            hingeTotal = total;
            const std::string knuckle = "(" + total + " - 0.8)/3";           // el largo de cada nudillo
            const std::string left = "-(" + total + ")/2";                     // X donde empieza el primero
            hingeHoleX0 = left;
            // El eje queda por fuera de la pared (a «diámetro/2 − 1» de su cara exterior) para que los nudillos no entren en la
            // caja: solo se hunden 1 mm en la pared (y en la placa de la tapa) para unirse a ellas.
            const std::string y = fondo + "/2 + " + hd + "/2 - 1";
            hingeAxisY = y;
            // Los dos nudillos de la caja (se unen a la pared de atrás, por debajo del borde).
            recipe.features.push_back(addBarrel("Caja: nudillo 1", Operation::Join, hd, y, hingeAxisZ, left, knuckle));
            recipe.features.push_back(addBarrel("Caja: nudillo 2", Operation::Join, hd, y, hingeAxisZ, "(" + total + ")/2 - " + knuckle, knuckle));
            // El hueco en la pared para el nudillo de la tapa (algo más ancho que él, para que gire).
            const std::string between = "(" + total + " - 2*" + knuckle + ") - 0.02";  // el hueco que dejan los dos nudillos
            recipe.features.push_back(addBarrel("Caja: hueco del nudillo de la tapa", Operation::Cut, hd + " + 0.8", y, hingeAxisZ,
                                                left + " + " + knuckle + " + 0.01", between));
            // Y la pared se rebaja 2 mm en ese tramo, para que pase el puente que une el nudillo de la tapa con su placa.
            recipe.features.push_back(addBox("Caja: hueco del puente de la tapa", Operation::Cut, between, "4.5", alto + " - 2", "3.5", "",
                                             "", fondo + "/2 - 0.2"));
        }

        // 2. La tapa (al lado, apoyada en la cama; con bisagra, cerrada sobre la caja).
        recipe.features.push_back(piece("Tapa: placa", Operation::NewBody, W, D, lidZ, tapa, lidX, esquina));
        if (hinge) {
            const std::string hd = p("bisagra_diametro"), total = p("bisagra_largo");
            const std::string knuckle = "(" + total + " - 0.8)/3";
            // El puente: baja de la placa hasta el nudillo, en el tramo de la tapa.
            recipe.features.push_back(addBox("Tapa: puente de la bisagra", Operation::Join, "(" + total + " - 2*" + knuckle + ") - 0.8", "2",
                                             alto + " - 1", "1.21", "", "", fondo + "/2"));
            recipe.features.push_back(addBarrel("Tapa: nudillo", Operation::Join, hd, hingeAxisY, hingeAxisZ,
                                                "-(" + total + ")/2 + " + knuckle + " + 0.4", "(" + total + ") - 2*" + knuckle + " - 0.8"));
        }
        // Las ranuras de ventilación de la tapa: cortes alargados (2 mm de ancho) repartidos por el centro.
        const int slotCount = int(opt("ranuras"));
        if (slotCount > 0) {
            const std::string slotsP = p("ranuras");
            param(slotsP, double(slotCount));
            for (int k = 0; k < slotCount; ++k) {
                const std::string x = lidXs + " + (" + inW + ")*0.6*(" + std::to_string(k) + " + 0.5)/" + slotsP + " - (" + inW + ")*0.3";
                recipe.features.push_back(addBox("Tapa: ranura " + std::to_string(k + 1), Operation::Cut, "2", "(" + inD + ")*0.5", lidZ + " - 1",
                                                 tapa + " + 2", x, ""));
            }
        }
        if (screws) {
            for (int i = 0; i < 4; ++i) {
                const std::string sx = corners[i][0], sy = corners[i][1];
                recipe.features.push_back(addCylinder("Tapa: agujero " + std::to_string(i + 1), Operation::Cut, pasante,
                                                       lidXs + (sx.empty() ? " + " : " - ") + "(" + px + ")", sy + "(" + py + ")",
                                                       lidZ + " - 1", tapa + " + 2"));
            }
        } else {
            // El labio: un anillo que sale de la placa hacia la caja (hacia arriba si la tapa va aparte, hacia abajo si va
            // cerrada) y entra en ella con holgura.
            const std::string lipW = inW + " - 2*" + holgura, lipD = inD + " - 2*" + holgura;
            const std::string lipInW = lipW + " - 2*" + labioPared, lipInD = lipD + " - 2*" + labioPared;
            if (hinge) {
                recipe.features.push_back(piece("Tapa: labio", Operation::Join, lipW, lipD, lidZ + " - " + labio, labio + " + 0.01", lidX, ""));
                recipe.features.push_back(piece("Tapa: hueco del labio", Operation::Cut, lipInW, lipInD, lidZ + " - " + labio + " - 1",
                                                labio + " + 1", lidX, ""));
                // Al abrir, el labio gira sobre un eje que queda por fuera de la pared de atrás y por debajo del borde: su parte de
                // atrás se mueve hacia la pared y la roza entre unos 5° y 40°. Se le quita el lado de atrás (1,9 mm de fondo).
                recipe.features.push_back(addBox("Tapa: holgura del labio junto a la bisagra", Operation::Cut, lipW, "1.9",
                                                 lidZ + " - " + labio + " - 1", labio + " + 1", "", "",
                                                 fondo + "/2 - " + pared + " - " + holgura + " - 0.9"));
            } else {
                recipe.features.push_back(piece("Tapa: labio", Operation::Join, lipW, lipD, tapa + " - 0.01", labio + " + 0.01", lidX, ""));
                recipe.features.push_back(piece("Tapa: hueco del labio", Operation::Cut, lipInW, lipInD, tapa, labio + " + 1", lidX, ""));
            }
        }

        // 3. Los clips (caja rectangular): en cada lado corto (±X) un resalte en la caja y, en la tapa, un brazo con gancho que lo
        // abraza. Medidas (mm), con «x» hacia fuera desde la pared de la caja y «s» a lo largo del brazo desde la tapa:
        //  · Resalte de la caja: de x = −0,5 a 1,0 y 1,5 de alto, con su cara de la punta a s = largo − 2,6.
        //  · Brazo: su cara de dentro a x = 2; en cuña: 1,8 de grueso en la raíz y 1,0 en la punta (cuatro escalones, cada uno con
        //    el grosor del punto medio: 1,7 · 1,5 · 1,3 · 1,1), la regla de los clips a presión (punta ≈ 0,55 de la raíz); así
        //    flexa con ~2 % de deformación (ver docs/generadores.md) y el esfuerzo se reparte a lo largo del brazo.
        //  · Raíz redondeada: en el rincón de dentro (brazo con tapa) un radio de 0,8, que reparte la tensión donde se rompen.
        //  · Gancho: entra hasta «holgura» de la pared. Desmontable: la cara de retención va a 45° (en seis escalones, por debajo de
        //    la rampa, que pasa a 0,3 mm de la esquina del resalte); fijo: cara recta (90°) a 0,3 mm del resalte.
        //  · Pestaña (solo desmontables): una cuña de 2 mm que sale hacia fuera en la punta del brazo, para tirar de ella con el dedo
        //    o hacer palanca con una uña o un destornillador plano.
        // Con la tapa cerrada el gancho queda bajo el resalte, a 0,3 de él.
        if (clips) {
            const std::string cw = p("clip_ancho"), cl = p("clip_largo"), gap = p("clip_holgura"), chamfer = p("clip_chaflan");
            param(cw, v("clip_ancho"));
            param(cl, v("clip_largo"));
            // Los diseños anteriores no traen estas tres: 0,2 de holgura, sin chaflán y desmontables.
            const double chamferSize = answer(values, "clip_chaflan");
            const double gapSize = answer(values, "clip_holgura", 0.2);
            const bool removable = answer(values, "clip_tipo") < 0.5;
            param(gap, gapSize);
            param(chamfer, chamferSize);
            constexpr double kArm = 2.0;        // x de la cara de dentro del brazo
            constexpr double kRootThick = 1.8;  // grosor del brazo en la raíz y en la punta
            constexpr double kTipThick = 1.0;
            constexpr int kArmSteps = 4;
            constexpr double kRadius = 0.8;     // redondeo de la raíz
            constexpr double kWedge = 2.0;      // largo de la pestaña y lo que sale
            constexpr int kWedgeSteps = 4;
            constexpr int kHookSteps = 6;
            const auto sign = [](int side) { return side == 0 ? std::string(" + ") : std::string(" - "); };
            // La posición s (desde la tapa, hacia la punta del brazo) → Z: de «sLo» a «sHi» (sLo < sHi), como inicio y alto.
            const std::string rootZ = hinge ? "(" + lidZ + ")" : "(" + tapa + ")";
            const auto zStart = [&](const std::string& sLo, const std::string& sHi) {
                return hinge ? rootZ + " - (" + sHi + ")" : rootZ + " + (" + sLo + ")";
            };
            const auto zHeight = [](const std::string& sLo, const std::string& sHi) { return "(" + sHi + ") - (" + sLo + ")"; };
            for (int side = 0; side < 2; ++side) {
                const std::string tag = side == 0 ? "a" : "b";
                const auto xAt = [&](const std::string& offset) { return lidXs + sign(side) + "(" + ancho + "/2 + " + offset + ")"; };
                // El resalte, en la pared exterior: de s = largo − 4,1 a largo − 2,6.
                recipe.features.push_back(addBox("Caja: resalte del clip " + tag, Operation::Join, "1.5", cw + " + 2",
                                                 alto + " + 0.2 - " + cl + " + 2.6", "1.5", (side == 0 ? "" : "-") + std::string("(") + ancho + "/2 + 0.25)", ""));
                // La tapa: un puente que va de la pared al brazo (de x = −0,5 a lo que mide el brazo en la raíz).
                const double bridgeEnd = kArm + kRootThick;
                recipe.features.push_back(addBox("Tapa: puente del clip " + tag, Operation::Join, number(bridgeEnd + 0.5), cw,
                                                 hinge ? lidZ : "0", tapa, xAt(number((bridgeEnd - 0.5) / 2.0)), ""));
                // El brazo, en cuña: cuatro tramos de la raíz a la punta (el primero entra 0,01 en la tapa para unirse firme).
                for (int k = 0; k < kArmSteps; ++k) {
                    const double thick = kRootThick - (kRootThick - kTipThick) * (k + 0.5) / kArmSteps;
                    const std::string sLo = k == 0 ? "-0.01" : std::to_string(k) + "*" + cl + "/" + std::to_string(kArmSteps);
                    const std::string sHi = std::to_string(k + 1) + "*" + cl + "/" + std::to_string(kArmSteps);
                    recipe.features.push_back(addBox("Tapa: brazo del clip " + tag + ", tramo " + std::to_string(k + 1), Operation::Join, number(thick), cw,
                                                     zStart(sLo, sHi), zHeight(sLo, sHi), xAt(number(kArm + thick / 2.0)), ""));
                }
                // La raíz redondeada: un relleno cuadrado en el rincón de dentro y, restado, un cilindro (eje a lo ancho del clip)
                // tangente al brazo y a la tapa.
                recipe.features.push_back(addBox("Tapa: relleno de la raíz del clip " + tag, Operation::Join, number(kRadius), cw,
                                                 zStart("-0.01", number(kRadius)), zHeight("-0.01", number(kRadius)), xAt(number(kArm - kRadius / 2.0)), ""));
                auto rounding = std::make_unique<CylinderFeature>();
                rounding->setName("Tapa: redondeo de la raíz del clip " + tag);
                rounding->base.origin = OriginPlane::XZ;
                rounding->symmetric = true;
                rounding->operation = Operation::Cut;
                rounding->expressions = {{"diameter", number(2.0 * kRadius)},
                                      {"x", xAt(number(kArm - kRadius))},
                                      {"y", hinge ? rootZ + " - " + number(kRadius) : rootZ + " + " + number(kRadius)},
                                      {"height", cw + " + 2"}};
                recipe.features.push_back(std::move(rounding));
                // El gancho, de «holgura» de la pared hasta dentro del brazo (la holgura le quita material por dentro). Desmontable:
                // la cara de retención sube 1 por cada 1 que se aleja de la pared (45°); fijo: recta. El chaflán de entrada recorta
                // la arista de la punta del lado de la pared (a 45°).
                std::vector<double> edges;     // los x de los escalones, de la pared al brazo
                if (removable) {
                    for (int j = 0; j <= kHookSteps; ++j) {
                        edges.push_back(gapSize + j * (kArm - gapSize) / kHookSteps);
                    }
                } else if (chamferSize > 0.0) {
                    edges = {gapSize, gapSize + chamferSize / 3.0, gapSize + 2.0 * chamferSize / 3.0, gapSize + chamferSize, kArm};
                } else {
                    edges = {gapSize, kArm};
                }
                const auto edgeExpr = [&](std::size_t i) -> std::string {
                    if (i + 1 == edges.size()) {
                        return number(kArm + 0.2);  // el último entra 0,2 en el brazo
                    }
                    if (removable) {
                        return "(" + gap + " + " + std::to_string(i) + "*(" + number(kArm) + " - " + gap + ")/" + std::to_string(kHookSteps) + ")";
                    }
                    if (i == 0) {
                        return "(" + gap + ")";
                    }
                    return chamferSize > 0.0 && i <= 3 ? "(" + gap + " + " + std::to_string(i) + "*" + chamfer + "/3)" : number(kArm);
                };
                for (std::size_t i = 0; i + 1 < edges.size(); ++i) {
                    const std::string xLo = edgeExpr(i), xHi = edgeExpr(i + 1);
                    const std::string xMid = "(" + xLo + " + " + xHi + ")/2";
                    // La cara de retención (hacia la raíz) y la de la punta.
                    const std::string sLo = removable ? "(" + cl + " - 1.3 - " + xLo + ")" : "(" + cl + " - 2.3)";
                    const bool chamfered = chamferSize > 0.0 && (edges[i] + edges[i + 1]) / 2.0 < gapSize + chamferSize;
                    const std::string sHi = chamfered ? "(" + cl + " - " + chamfer + " + " + xMid + " - " + gap + ")" : cl;
                    recipe.features.push_back(addBox("Tapa: gancho del clip " + tag + (edges.size() > 2 ? ", escalón " + std::to_string(i + 1) : std::string()),
                                                     Operation::Join, "(" + xHi + ") - (" + xLo + ")", cw, zStart(sLo, sHi), zHeight(sLo, sHi),
                                                     xAt(xMid), ""));
                }
                // La pestaña para quitar el clip: una cuña en la punta, por fuera del brazo (la cara de arriba, plana; la de abajo, a 45°).
                if (removable) {
                    const double tipThick = kRootThick - (kRootThick - kTipThick) * (kArmSteps - 0.5) / kArmSteps;
                    for (int j = 0; j < kWedgeSteps; ++j) {
                        const double stick = (j + 0.5) * kWedge / kWedgeSteps;
                        const std::string sLo = cl + " - " + number(kWedge - j * kWedge / kWedgeSteps);
                        const std::string sHi = cl + " - " + number(kWedge - (j + 1) * kWedge / kWedgeSteps);
                        const double inner = kArm + 0.5, outer = kArm + tipThick + stick;
                        recipe.features.push_back(addBox("Tapa: pestaña del clip " + tag + ", escalón " + std::to_string(j + 1), Operation::Join,
                                                         number(outer - inner), cw, zStart(sLo, sHi), zHeight(sLo, sHi),
                                                         xAt(number((inner + outer) / 2.0)), ""));
                    }
                }
            }
        }

        // El agujero del pasador de la bisagra cruza los tres nudillos (la tapa y la caja a la vez).
        if (hinge) {
            const std::string pin = p("bisagra_pasador");
            recipe.features.push_back(addBarrel("Bisagra: agujero del pasador", Operation::Cut, pin + " + 0.3", hingeAxisY, hingeAxisZ,
                                                hingeHoleX0 + " - 1", hingeTotal + " + 2"));
        }
        return recipe;
    }
};

// --- Letrero y llavero con texto -----------------------------------------------------------
// Una placa con el texto en relieve (cuerpo aparte, para otro color) o grabado, con o sin anilla para llavero. Las
// letras salen del contorno de la fuente elegida y quedan en un sketch editable.

// --- Bote con tapa --------------------------------------------------------------------------
// Un bote redondo con tapa de rosca o de bayoneta, o una caja rectangular con tapa deslizante. La tapa sale aparte,
// al lado, y se imprime con la cara de arriba sobre la cama. Una sola holgura de ajuste manda en todos los cierres.
class JarWithLid final : public Generator {
public:
    std::string category() const override { return "Cajas"; }
    std::string id() const override { return "bote-con-tapa"; }
    std::string title() const override { return "Bote con tapa"; }
    std::string icon() const override { return "box-solid"; }
    std::string description() const override
    {
        return "Bote redondo con tapa de rosca o de bayoneta, o caja rectangular con tapa deslizante. La holgura de "
               "ajuste es la misma para todos y se puede cambiar según tu impresora.";
    }

    std::vector<GeneratorField> fields() const override
    {
        using K = GeneratorField::Kind;
        const auto length = [](std::string key, std::string label, double value, double min, double max, std::string hint = {},
                               std::string showKey = {}, int showIndex = 0) {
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
        const auto choice = [](std::string key, std::string label, std::vector<std::string> choices, std::string hint,
                               std::string showKey = {}, int showIndex = 0) {
            GeneratorField f;
            f.key = std::move(key);
            f.label = std::move(label);
            f.kind = K::Choice;
            f.choices = std::move(choices);
            f.hint = std::move(hint);
            f.showKey = std::move(showKey);
            f.showIndex = showIndex;
            return f;
        };
        return grouped({choice("forma", "Forma", {"Redonda", "Rectangular"}, "La redonda cierra con rosca o bayoneta; la rectangular, con una tapa que se desliza"),
                        length("diametro", "Diámetro (exterior)", 60.0, 20.0, 500.0, {}, "forma", 0),
                        length("ancho", "Ancho (exterior)", 80.0, 20.0, 500.0, {}, "forma", 1),
                        length("fondo", "Fondo (exterior)", 50.0, 20.0, 500.0, "Hacia donde se desliza la tapa", "forma", 1),
                        length("alto", "Alto total", 50.0, 15.0, 500.0, "Con la rosca o el cuello incluidos"),
                        length("pared", "Pared", 2.4, 1.2, 20.0, "Un múltiplo del ancho de la boquilla"),
                        length("base", "Base", 2.0, 0.8, 20.0, "Grosor del fondo"),
                        length("interior", "Redondeo del fondo por dentro", 2.0, 0.0, 10.0,
                               "Redondea por dentro la unión de la pared con el fondo: la refuerza (0 = esquina viva)", "forma", 0),
                        length("esquina", "Radio de esquinas", 3.0, 0.0, 30.0, {}, "forma", 1),
                        length("tapa", "Grosor de la tapa", 2.4, 0.8, 20.0),
                        length("holgura", "Holgura de ajuste", 0.3, 0.0, 2.0,
                               "Aire entre las piezas que encajan, por cada lado: sube si queda apretado, baja si baila"),
                        choice("cierre", "Cierre", {"Rosca", "Bayoneta"}, "Rosca: se enrosca varias vueltas. Bayoneta: entra, gira hasta el tope y descansa en una grada; para abrir hay que levantarla", "forma", 0),
                        length("paso", "Paso de la rosca", 3.0, 1.0, 8.0, "Avance por vuelta: más grande imprime mejor", "cierre", 0),
                        length("rosca_alto", "Alto de la rosca", 10.0, 4.0, 40.0, "Lo que sube el cuello roscado", "cierre", 0),
                        length("pin_diametro", "Diámetro de los pines", 4.0, 2.0, 12.0, "Cuatro pines en el cuello", "cierre", 1),
                        length("pin_sale", "Lo que salen los pines", 2.5, 1.0, 8.0, {}, "cierre", 1),
                        length("pin_baja", "Altura de los pines", 6.0, 3.0, 40.0, "Desde el borde del bote hacia abajo", "cierre", 1),
                        length("cuello", "Alto del cuello", 12.0, 6.0, 40.0, "Lo que entra la tapa", "cierre", 1),
                        length("grada", "Altura de la grada", 1.5, 0.6, 4.0,
                               "Cuánto hay que levantar la tapa para sacar los pines de la grada donde descansan al cerrar", "cierre", 1),
                        length("ranura", "Hondo de la guía", 1.2, 0.6, 6.0, "Cuánto entra en la pared; deja al menos 0,8 mm", "forma", 1),
                        length("labio", "Labio sobre la tapa", 1.6, 0.8, 6.0, "El borde de pared que sujeta la tapa por arriba", "forma", 1)},
                       {{"forma", "Medidas"}, {"tapa", "Tapa y ajuste"}, {"cierre", "Cierre"}});
    }

    std::map<std::string, ArrowSpec> arrows() const override
    {
        using Point = std::array<double, 3>;
        const auto round = [](const GeneratorValues& v) { return v.at("forma") < 0.5; };
        const auto bayonet = [round](const GeneratorValues& v) { return round(v) && v.at("cierre") >= 0.5; };
        const auto halfX = [round](const GeneratorValues& v) { return (round(v) ? v.at("diametro") : v.at("ancho")) / 2.0; };
        const auto halfY = [round](const GeneratorValues& v) { return (round(v) ? v.at("diametro") : v.at("fondo")) / 2.0; };
        // Donde acaba el cuerpo (en el de rosca, debajo del cuello).
        const auto bodyTop = [round, bayonet](const GeneratorValues& v) {
            return round(v) && !bayonet(v) ? v.at("alto") - v.at("rosca_alto") : v.at("alto");
        };
        // El centro de la tapa y su radio por fuera.
        const auto lidX = [round](const GeneratorValues& v) {
            return round(v) ? v.at("diametro") + v.at("pared") + 12.0 : v.at("ancho") + 10.0;
        };
        const auto lidR = [bayonet](const GeneratorValues& v) {
            return v.at("diametro") / 2.0 + v.at("pared") + (bayonet(v) ? answer(v, "pin_sale") : 0.0);
        };
        const auto neckR = [](const GeneratorValues& v) { return v.at("diametro") / 2.0 - 0.3; };
        const auto pinZ = [](const GeneratorValues& v) { return v.at("alto") - v.at("pin_baja"); };
        // La guía de la tapa deslizante: donde empieza en altura.
        const auto slotZ = [](const GeneratorValues& v) { return v.at("alto") - v.at("labio") - v.at("tapa") - 2.0 * v.at("holgura"); };
        return {
            {"diametro", worldArrow('x', [bodyTop](const GeneratorValues& v) { return Point{0.0, 0.0, bodyTop(v)}; }, {}, true)},
            {"ancho", worldArrow('x', [halfX, halfY](const GeneratorValues& v) { return Point{-halfX(v), -halfY(v), v.at("alto")}; })},
            {"fondo", worldArrow('y', [halfX, halfY](const GeneratorValues& v) { return Point{-halfX(v), -halfY(v), v.at("alto")}; })},
            {"alto", worldArrow('z', [halfX, halfY, round](const GeneratorValues& v) { return Point{-halfX(v), round(v) ? 0.0 : -halfY(v), 0.0}; })},
            {"pared", worldArrow('x', [halfX, bodyTop](const GeneratorValues& v) { return Point{halfX(v), 0.0, bodyTop(v)}; }, backwards("pared"))},
            {"base", worldArrow('z', [halfY](const GeneratorValues& v) { return Point{0.0, -halfY(v), 0.0}; })},
            {"interior", worldArrow('z', [halfX](const GeneratorValues& v) { return Point{halfX(v) - v.at("pared"), 0.0, v.at("base")}; })},
            {"esquina", worldArrow('x', [halfX, halfY](const GeneratorValues& v) { return Point{-halfX(v), -halfY(v), v.at("alto")}; })},
            {"tapa", worldArrow('z', [lidX, lidR, round](const GeneratorValues& v) { return Point{lidX(v) + (round(v) ? lidR(v) : 0.0), 0.0, 0.0}; })},
            {"holgura", worldArrow('x', [round, bayonet, lidX, neckR, slotZ](const GeneratorValues& v) {
                 if (!round(v)) {
                     return Point{v.at("ancho") / 2.0 - v.at("pared") + v.at("ranura") - v.at("holgura"), 0.0, slotZ(v)};
                 }
                 return bayonet(v) ? Point{lidX(v) + v.at("diametro") / 2.0, 0.0, v.at("tapa") + v.at("cuello")}
                                   : Point{lidX(v) + neckR(v), 0.0, v.at("tapa") + v.at("rosca_alto") + 1.0};
             })},
            {"paso", worldArrow('z', [neckR, bodyTop](const GeneratorValues& v) { return Point{neckR(v), 0.0, bodyTop(v)}; })},
            {"rosca_alto", worldArrow('z', [neckR, bodyTop](const GeneratorValues& v) { return Point{-neckR(v), 0.0, bodyTop(v)}; })},
            {"pin_diametro", worldArrow('z', [pinZ](const GeneratorValues& v) { return Point{v.at("diametro") / 2.0 + v.at("pin_sale"), 0.0, pinZ(v)}; }, {}, true)},
            {"pin_sale", worldArrow('x', [pinZ](const GeneratorValues& v) { return Point{v.at("diametro") / 2.0, 0.0, pinZ(v)}; })},
            {"pin_baja", worldArrow('z', [](const GeneratorValues& v) { return Point{v.at("diametro") / 2.0, 0.0, v.at("alto")}; }, backwards("pin_baja"))},
            {"cuello", worldArrow('z', [lidX, lidR](const GeneratorValues& v) { return Point{lidX(v) + lidR(v), 0.0, v.at("tapa")}; })},
            {"grada", worldArrow('z', [lidX](const GeneratorValues& v) {
                 return Point{lidX(v) + v.at("diametro") / 2.0 + v.at("pin_sale") + v.at("holgura"), 0.0,
                              v.at("tapa") + v.at("pin_baja") - v.at("pin_diametro") / 2.0 - v.at("holgura")};
             })},
            {"ranura", worldArrow('x', [slotZ](const GeneratorValues& v) { return Point{v.at("ancho") / 2.0 - v.at("pared"), 0.0, slotZ(v)}; })},
            {"labio", worldArrow('z', [](const GeneratorValues& v) { return Point{v.at("ancho") / 2.0 - v.at("pared"), 0.0, v.at("alto")}; }, backwards("labio"))}};
    }

    // Las medidas con las que el bote no puede funcionar, dichas por su nombre (si no, saldría un sólido válido que no cierra,
    // o un error del kernel que no dice qué cambiar).
    static void checkSizes(const GeneratorValues& v, bool round, bool bayonet)
    {
        const auto fail = [](const char* text) { throw std::runtime_error(text); };
        const double wall = v.at("pared"), base = v.at("base"), gap = v.at("holgura"), height = v.at("alto");
        if (!round) {
            if (std::min(v.at("ancho"), v.at("fondo")) - 2.0 * wall < 5.0) {
                fail("La pared es demasiado gruesa para esas medidas: no queda hueco");
            }
            // La guía tiene que dejar al menos 0,8 mm de pared (dos líneas de boquilla), como dice su ayuda.
            if (v.at("ranura") > wall - 0.8) {
                fail("El hondo de la guía deja menos de 0,8 mm de pared: usa menos hondo de guía o más pared");
            }
            if (v.at("ranura") < gap + 0.3) {
                fail("El hondo de la guía es menor que la holgura: la tapa no se sujetaría; usa más hondo de guía o menos holgura");
            }
            if (height - base - v.at("labio") - v.at("tapa") - 2.0 * gap < 3.0) {
                fail("El bote es demasiado bajo para esa tapa y ese labio");
            }
            return;
        }
        const double diameter = v.at("diametro");
        if (diameter - 2.0 * wall < 5.0) {
            fail("La pared es demasiado gruesa para ese diámetro: no queda hueco");
        }
        if (!bayonet) {
            const double depth = 0.6134 * v.at("paso");
            if (diameter - 0.6 - 2.0 * (depth + wall) < 5.0) {
                fail("El cuello sale macizo: usa menos pared, menos paso de rosca o más diámetro");
            }
            if (height - v.at("rosca_alto") - base < 3.0) {
                fail("El bote es demasiado bajo para esa rosca: usa más alto o menos alto de rosca");
            }
            if (v.at("rosca_alto") < v.at("paso")) {
                fail("La rosca debe medir al menos un paso de alto");
            }
            return;
        }
        const double pin = v.at("pin_diametro"), out = v.at("pin_sale"), drop = v.at("pin_baja");
        const double groove = pin + 2.0 * gap;
        if (drop < groove / 2.0 + 0.3) {
            fail("Los pines quedan pegados al borde: usa más «Altura de los pines» o pines más finos");
        }
        if (height - base < drop + pin / 2.0 + 1.0) {
            fail("El bote es demasiado bajo para la altura de esos pines");
        }
        // Encima de la guía tiene que quedar material en la tapa: es lo que sujeta los pines.
        if (v.at("cuello") < drop + groove / 2.0 + gap + answer(v, "grada", 1.5) + 0.8) {
            fail("El cuello de la tapa es demasiado corto: los pines no quedarían sujetos; usa más «Alto del cuello» o menos «Altura de los pines»");
        }
        if (out < gap + 0.5) {
            fail("Los pines salen menos que la holgura: la tapa no se sujetaría; usa «Lo que salen los pines» mayor");
        }
        // El tope y la grada ocupan un tramo de la guía al lado de cada entrada: en un bote muy estrecho no caben.
        const double end = groove / 2.0 + 0.8 * pin + groove + 0.2 * pin;
        const double neck = diameter / 2.0 + gap, guide = diameter / 2.0 + out + gap;
        if (end * end + 0.81 * neck * neck > guide * guide) {
            fail("El bote es demasiado estrecho para esos pines: usa pines más finos o más diámetro");
        }
    }

    Recipe make(const GeneratorValues& values, const std::string& suffix) const override
    {
        const bool round = values.at("forma") < 0.5;
        const bool bayonet = round && values.at("cierre") >= 0.5;
        checkSizes(values, round, bayonet);
        const auto p = [&](const char* name) { return std::string(name) + suffix; };
        const auto v = [&](const char* key) { return values.at(key); };
        Recipe recipe;
        recipe.component = "Bote con tapa";
        recipe.bodyNames = {"Bote", "Tapa"};
        const auto param = [&](const std::string& name, double value) { recipe.parameters.push_back({name, number(value)}); };
        const std::string alto = p("alto"), pared = p("pared"), base = p("base"), tapa = p("tapa"), holgura = p("holgura"),
                          diametro = p("diametro"), ancho = p("ancho"), fondo = p("fondo"), esquina = p("esquina"),
                          interior = p("interior"), paso = p("paso"), roscaAlto = p("rosca_alto"), pinD = p("pin_diametro"),
                          pinSale = p("pin_sale"), pinBaja = p("pin_baja"), cuello = p("cuello"), grada = p("grada"), ranura = p("ranura"),
                          labio = p("labio");
        param(alto, v("alto"));
        param(pared, v("pared"));
        param(base, v("base"));
        param(tapa, v("tapa"));
        param(holgura, v("holgura"));
        const auto box = [&](const std::string& name, Operation op, const std::string& w, const std::string& d, const std::string& z,
                             const std::string& h, const std::string& x, const std::string& y, const std::string& radius) {
            auto f = std::make_unique<BoxFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->centered = true;
            f->operation = op;
            f->expressions = {{"width", w}, {"depth", d}, {"z", z}, {"height", h}};
            if (!x.empty()) {
                f->expressions["x"] = x;
            }
            if (!y.empty()) {
                f->expressions["y"] = y;
            }
            if (!radius.empty()) {
                f->expressions["radius"] = radius;
            }
            return f;
        };
        const auto cylinder = [&](const std::string& name, Operation op, const std::string& diameter, const std::string& z,
                                  const std::string& h, const std::string& x, OriginPlane plane = OriginPlane::XY,
                                  const std::string& y = {}) {
            auto f = std::make_unique<CylinderFeature>();
            f->setName(name);
            f->base.origin = plane;
            f->operation = op;
            f->expressions = {{"diameter", diameter}, {"z", z}, {"height", h}};
            if (!x.empty()) {
                f->expressions["x"] = x;
            }
            if (!y.empty()) {
                f->expressions["y"] = y;
            }
            return f;
        };
        const auto thread = [&](const std::string& name, Operation op, const std::string& diameter, const std::string& z,
                                const std::string& length, const std::string& x) {
            auto f = std::make_unique<ThreadFeature>();
            f->setName(name);
            f->base.origin = OriginPlane::XY;
            f->operation = op;
            f->expressions = {{"diameter", diameter}, {"pitch", paso}, {"length", length}, {"z", z}, {"x", x}};
            if (op == Operation::Cut) {
                f->expressions["clearance"] = holgura;
            } else {
                f->expressions["entryChamfer"] = "0.6*" + paso;
            }
            return f;
        };

        if (round) {
            param(diametro, v("diametro"));
            const std::string inD = diametro + " - 2*" + pared;
            const std::string beside = diametro + " + " + pared + " + 12";
            if (!bayonet) {
                // Rosca: primero el vaso liso con su hueco (cilindros, al instante) y solo después el cuello roscado, así las
                // operaciones con la rosca (las caras) son dos. El hueco acaba en un hombro a 45° hasta la boca, que es más
                // estrecha que el cuerpo: sin él, el cuello colgaría de un anillo de medio milímetro. El cuello es un poco más
                // delgado que el cuerpo (crestas y pared en la misma superficie dan booleanas lentas y frágiles).
                param(paso, v("paso"));
                param(roscaAlto, v("rosca_alto"));
                const std::string depth = "0.6134*" + paso;
                const std::string bodyH = alto + " - " + roscaAlto;
                const std::string neckD = diametro + " - 0.6";
                const std::string mouth = neckD + " - 2*(" + depth + " + " + pared + ")";
                const std::string hollowTop = bodyH + " - 0.4*" + pared;
                const std::string hollowH = "(" + hollowTop + " - " + base + ")";
                recipe.features.push_back(cylinder("Bote: cuerpo", Operation::NewBody, diametro, "0", bodyH, ""));
                auto hollow = cylinder("Bote: hueco", Operation::Cut, inD, base, hollowH, "");
                hollow->expressions["topChamfer"] = "min((" + inD + " - (" + mouth + "))/2; 0.45*" + hollowH + ")";
                if (v("interior") > 0.0) {
                    param(interior, v("interior"));
                    hollow->expressions["baseRound"] = "min(" + interior + "; min((" + inD + ")/2 - 0.1; 0.45*" + hollowH + "))";
                }
                recipe.features.push_back(std::move(hollow));
                recipe.features.push_back(thread("Bote: rosca", Operation::Join, neckD, alto, "-(" + roscaAlto + " + 0.2*" + pared + ")", "0"));
                recipe.features.push_back(cylinder("Bote: boca", Operation::Cut, mouth, hollowTop + " - 0.2",
                                                   roscaAlto + " + 0.4*" + pared + " + 1.2", ""));
                // La tapa: un vaso con la rosca por dentro (la misma rosca, más la holgura).
                recipe.features.push_back(cylinder("Tapa: cuerpo", Operation::NewBody, diametro + " + 2*" + pared, "0",
                                                   tapa + " + " + roscaAlto + " + 1", beside));
                recipe.features.push_back(thread("Tapa: rosca", Operation::Cut, neckD, tapa, roscaAlto + " + 2", beside));
            } else {
                // Bayoneta: cuatro pines en el cuello y, en la tapa, una guía redonda con cuatro entradas.
                param(pinD, v("pin_diametro"));
                param(pinSale, v("pin_sale"));
                param(pinBaja, v("pin_baja"));
                param(cuello, v("cuello"));
                param(grada, v("grada"));
                const std::string span = diametro + " + 2*" + pinSale;
                const std::string pinZ = alto + " - " + pinBaja;
                recipe.features.push_back(cylinder("Bote: cuerpo", Operation::NewBody, diametro, "0", alto, ""));
                // Dos barras que cruzan el bote por la altura de los pines (en X y en Y); el hueco las deja en cuatro pines.
                // En los planos YZ y XZ la «y» del plano es la altura; centrados sobre el plano (simétricos), de lado a lado.
                for (const auto& [name, plane] : {std::pair<const char*, OriginPlane>{"Bote: pines en X", OriginPlane::YZ},
                                                  std::pair<const char*, OriginPlane>{"Bote: pines en Y", OriginPlane::XZ}}) {
                    auto pins = cylinder(name, Operation::Join, pinD, "0", span, "0", plane, "(" + pinZ + ")");
                    pins->symmetric = true;
                    recipe.features.push_back(std::move(pins));
                }
                auto hollow = cylinder("Bote: hueco", Operation::Cut, inD, base, alto + " - " + base + " + 1", "");
                if (v("interior") > 0.0) {
                    param(interior, v("interior"));
                    hollow->expressions["baseRound"] = "min(" + interior + "; min((" + inD + ")/2 - 0.1; " + alto + " - " + base + " - 0.1))";
                }
                recipe.features.push_back(std::move(hollow));
                // La tapa: un vaso con la guía de los pines. Cada pin entra por una de las cuatro entradas, se levanta la
                // tapa para girar por la guía hasta el tope (no puede seguir hasta la entrada siguiente) y al soltarla los
                // pines bajan a la grada (un escalón más hondo que la guía) donde descansan. Para abrir hay que volver a
                // levantar la tapa por encima del escalón antes de girar de vuelta.
                const std::string capD = span + " + 2*" + pared;
                const std::string capH = tapa + " + " + cuello;
                const std::string groove = pinD + " + 2*" + holgura;
                const std::string lift = "(" + holgura + " + " + grada + ")";  // lo que sube la guía sobre las entradas y la grada
                const std::string grooveZ = tapa + " + " + pinBaja + " - (" + groove + ")/2";
                const std::string neckR = "((" + diametro + " + 2*" + holgura + ")/2)";
                const std::string guideR = "((" + span + " + 2*" + holgura + ")/2)";
                const std::string outerR = "min(" + guideR + " + 0.3; (" + capD + ")/2 - 0.1)";
                const std::string g = "(" + groove + ")";
                const std::string stopW = "(0.8*" + pinD + ")";
                // El tope llega un poco más allá de la guía (para unirse a la pared), sin que su esquina asome por fuera de la tapa.
                const std::string stopEnd = "(" + g + "/2 + " + stopW + ")";
                const std::string stopR = "min(" + outerR + "; sqrt(((" + capD + ")/2)*((" + capD + ")/2) - " + stopEnd + "*" + stopEnd + ") - 0.05)";
                const std::string midR = "((" + neckR + " + " + stopR + ")/2)";
                const std::string lenR = "(" + stopR + " - " + neckR + ")";
                // El hueco de cierre empieza más adentro: el pin, ya girado, entra en él inclinado respecto del radio.
                const std::string pocketR0 = "(0.9*" + neckR + ")";
                const std::string pocketMid = "((" + pocketR0 + " + " + outerR + ")/2)";
                const std::string pocketLen = "(" + outerR + " - " + pocketR0 + ")";
                recipe.features.push_back(cylinder("Tapa: cuerpo", Operation::NewBody, capD, "0", capH, beside));
                recipe.features.push_back(cylinder("Tapa: hueco", Operation::Cut, diametro + " + 2*" + holgura, tapa, cuello + " + 1", beside));
                // La guía va un peldaño más arriba que las entradas y que el hueco de cierre: los pines solo la recorren
                // levantando la tapa un poco.
                const std::string pathZ = grooveZ + " + " + lift;
                recipe.features.push_back(cylinder("Tapa: guía de los pines", Operation::Cut, span + " + 2*" + holgura, pathZ, groove, beside));
                // Los topes: un muro junto a cada entrada, del lado hacia donde llega el pin al girar.
                // (cx, cy) y (w, d) se giran 90° para cada una de las cuatro entradas.
                struct Piece {
                    const char* name;
                    Operation op;
                    std::string cx, w;  // a lo largo del giro
                    std::string cy, d;  // a lo largo del radio
                    std::string z, h;
                };
                const std::vector<Piece> pieces = {
                    {"tope", Operation::Join, "(" + g + "/2 + " + stopW + "/2)", stopW, midR, lenR, pathZ, groove},
                    {"grada de cierre", Operation::Cut, "(" + g + "/2 + " + stopW + " + (" + g + " + 0.2*" + pinD + ")/2)",
                     "(" + g + " + 0.2*" + pinD + ")", pocketMid, pocketLen, grooveZ, groove + " + " + lift}};
                std::vector<std::unique_ptr<Feature>> later;
                for (const Piece& piece : pieces) {
                    for (int k = 0; k < 4; ++k) {
                        std::string cx = piece.cx, cy = piece.cy, w = piece.w, d = piece.d;
                        for (int turn = 0; turn < k; ++turn) {
                            const std::string nx = "-(" + cy + ")", ny = cx;
                            cx = nx;
                            cy = ny;
                            std::swap(w, d);
                        }
                        const std::string name = std::string("Tapa: ") + piece.name + " " + std::to_string(k + 1);
                        auto part = box(name, piece.op, w, d, piece.z, piece.h, beside + " + (" + cx + ")", cy, "");
                        if (piece.op == Operation::Join) {
                            recipe.features.push_back(std::move(part));
                        } else {
                            later.push_back(std::move(part));
                        }
                    }
                }
                // Las gradas y las entradas bajan hasta el suelo hondo, y se cortan después de poner los topes.
                for (auto& part : later) {
                    recipe.features.push_back(std::move(part));
                }
                // Las gradas son rectas y sus esquinas llegan más afuera que la guía, que es redonda (con algunos pines, hasta
                // atravesar la pared): la pared vuelve a ponerse entera por fuera, así la grada acaba justo en el fondo del carril.
                auto wall = cylinder("Tapa: pared de la guía", Operation::Join, capD, grooveZ, groove + " + " + lift, beside);
                wall->expressions["innerDiameter"] = span + " + 2*" + holgura;
                recipe.features.push_back(std::move(wall));
                recipe.features.push_back(box("Tapa: entradas en X", Operation::Cut, span + " + 2*" + pared + " + 2", groove, grooveZ,
                                              capH + " - (" + grooveZ + ") + 1", beside, "", ""));
                recipe.features.push_back(box("Tapa: entradas en Y", Operation::Cut, groove, span + " + 2*" + pared + " + 2", grooveZ,
                                              capH + " - (" + grooveZ + ") + 1", beside, "", ""));
            }
        } else {
            // Tapa deslizante: guías en las paredes largas y una ranura en la pared de delante para meter la tapa.
            param(ancho, v("ancho"));
            param(fondo, v("fondo"));
            param(esquina, v("esquina"));
            param(ranura, v("ranura"));
            param(labio, v("labio"));
            const std::string inW = ancho + " - 2*" + pared, inD = fondo + " - 2*" + pared;
            const std::string slotH = tapa + " + 2*" + holgura;                     // alto de la guía
            const std::string slotZ = alto + " - " + labio + " - (" + slotH + ")";  // dónde empieza
            const std::string beside = ancho + " + 10";
            recipe.features.push_back(box("Bote: cuerpo", Operation::NewBody, ancho, fondo, "0", alto, "", "", esquina));
            recipe.features.push_back(box("Bote: hueco", Operation::Cut, inW, inD, base, alto, "", "", ""));
            // La guía: una ranura a lo ancho (más ancha que el hueco), del frente hasta la pared de atrás, que queda cerrada.
            recipe.features.push_back(box("Bote: guías de la tapa", Operation::Cut, inW + " + 2*" + ranura,
                                          fondo + " - " + pared + " + 1", slotZ, slotH, "", "-(1 + " + pared + ")/2", ""));
            // La tapa: una placa que entra por delante, apoyada en las guías (más estrecha por la holgura).
            const std::string lidW = inW + " + 2*(" + ranura + " - " + holgura + ")";
            const std::string lidD = fondo + " - " + pared + " - " + holgura;
            recipe.features.push_back(box("Tapa: placa", Operation::NewBody, lidW, lidD, "0", tapa, beside,
                                          "-(" + pared + " + " + holgura + ")/2", ""));
        }
        return recipe;
    }
};

} // namespace

namespace detail {

const Generator& lightboxGenerator()
{
    static const Lightbox generator;
    return generator;
}

const Generator& boxWithLidGenerator()
{
    static const BoxWithLid generator;
    return generator;
}

const Generator& jarWithLidGenerator()
{
    static const JarWithLid generator;
    return generator;
}

} // namespace detail

} // namespace nuf::document
