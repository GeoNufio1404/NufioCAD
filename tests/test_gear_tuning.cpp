// Ajustes de impresión de los engranajes: juego entre dientes (adelgaza el diente) y chaflán en la base.
#include <nuf/document/Document.hpp>
#include <nuf/document/Generators.hpp>
#include <nuf/geometry/Modeling.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <numbers>
#include <string>

using namespace nuf;

namespace {

sketch::Plane xy()
{
    return sketch::Plane::fromPointAndNormal({0, 0, 0}, {0, 0, 1});
}

geometry::GearSpec spur()
{
    geometry::GearSpec spec;
    spec.teeth = 20;
    spec.module = 2.0;
    spec.thickness = 10.0;
    spec.bore = 5.0;
    return spec;
}

int countNamed(const geometry::Shape& shape, const std::string& part)
{
    int n = 0;
    for (int i = 0; i < shape.faceCount(); ++i) {
        n += shape.faceName(i).find(part) != std::string::npos ? 1 : 0;
    }
    return n;
}

} // namespace

TEST_CASE("El juego adelgaza cada diente sin cambiar el diámetro exterior", "[gear][tuning]")
{
    const geometry::Shape plain = geometry::gear("g", xy(), spur());
    geometry::GearSpec loose = spur();
    loose.backlash = 0.2;
    const geometry::Shape thin = geometry::gear("g", xy(), loose);
    REQUIRE(thin.isValid());
    REQUIRE(thin.faceCount() == plain.faceCount());
    REQUIRE_THAT(thin.bounds().max.x, Catch::Matchers::WithinAbs(plain.bounds().max.x, 1e-6));
    // Cada diente pierde ~0,2 mm de grueso a lo largo de su altura (2,25 módulos) y de todo el ancho.
    const double lost = plain.volume() - thin.volume();
    const double expected = 20 * 0.2 * 2.25 * 2.0 * 10.0;
    REQUIRE(lost > 0.6 * expected);
    REQUIRE(lost < 1.4 * expected);
    // Más juego, más delgado.
    loose.backlash = 0.4;
    REQUIRE(geometry::gear("g", xy(), loose).volume() < thin.volume());
}

TEST_CASE("El juego también adelgaza el diente de la corona y el de la cremallera", "[gear][tuning]")
{
    geometry::GearSpec ring;
    ring.type = geometry::GearType::Internal;
    ring.teeth = 40;
    ring.thickness = 8.0;
    const geometry::Shape plainRing = geometry::gear("c", xy(), ring);
    ring.backlash = 0.2;
    const geometry::Shape looseRing = geometry::gear("c", xy(), ring);
    REQUIRE(looseRing.isValid());
    REQUIRE(looseRing.volume() < plainRing.volume());

    geometry::GearSpec rack;
    rack.type = geometry::GearType::Rack;
    rack.teeth = 6;
    rack.thickness = 8.0;
    const geometry::Shape plainRack = geometry::gear("r", xy(), rack);
    rack.backlash = 0.2;
    const geometry::Shape looseRack = geometry::gear("r", xy(), rack);
    REQUIRE(looseRack.isValid());
    REQUIRE(looseRack.volume() < plainRack.volume());
}

TEST_CASE("Un juego negativo o que deja el diente sin cuerpo se rechaza", "[gear][tuning]")
{
    geometry::GearSpec spec = spur();
    spec.backlash = -0.1;
    REQUIRE_THROWS_AS(geometry::gear("g", xy(), spec), geometry::GeometryError);
    spec.backlash = 5.0;  // más que el grueso del diente en la primitiva (π·módulo/2 = 3,14)
    REQUIRE_THROWS_AS(geometry::gear("g", xy(), spec), geometry::GeometryError);
}

TEST_CASE("El chaflán de la base achaflana el contorno de la primera capa y no el agujero", "[gear][tuning]")
{
    const geometry::Shape plain = geometry::gear("g", xy(), spur());
    geometry::GearSpec spec = spur();
    spec.baseChamfer = 0.2;
    const geometry::Shape chamfered = geometry::gear("g", xy(), spec);
    REQUIRE(chamfered.isValid());
    REQUIRE(chamfered.solidCount() == 1);
    REQUIRE_THAT(chamfered.bounds().max.x, Catch::Matchers::WithinAbs(plain.bounds().max.x, 0.2));  // la caja de una superficie curva es aproximada
    REQUIRE_THAT(chamfered.bounds().max.z, Catch::Matchers::WithinAbs(10.0, 1e-3));
    // Quita un poco de material, y solo en la base.
    const double lost = plain.volume() - chamfered.volume();
    REQUIRE(lost > 0.0);
    REQUIRE(lost < 20 * 14.0 * 0.2 * 0.2);  // el contorno mide menos de ~14 mm por diente
    REQUIRE(countNamed(chamfered, ":chaflan:") > 0);
    // Las caras de la tapa final y el agujero siguen con su nombre.
    REQUIRE(countNamed(chamfered, "g:fin") == 1);
    REQUIRE(countNamed(chamfered, "g:lado:agujero") == 1);
}

TEST_CASE("El chaflán de la base sirve en la cremallera", "[gear][tuning]")
{
    geometry::GearSpec rack;
    rack.type = geometry::GearType::Rack;
    rack.teeth = 6;
    rack.thickness = 8.0;
    const double before = geometry::gear("r", xy(), rack).volume();
    rack.baseChamfer = 0.2;
    const geometry::Shape chamfered = geometry::gear("r", xy(), rack);
    REQUIRE(chamfered.isValid());
    REQUIRE(chamfered.volume() < before);
}

TEST_CASE("El chaflán de la base con hélice se rechaza con un mensaje claro", "[gear][tuning]")
{
    geometry::GearSpec helical = spur();
    helical.helixAngle = 0.35;
    helical.baseChamfer = 0.15;
    REQUIRE_THROWS_AS(geometry::gear("h", xy(), helical), geometry::GeometryError);
}

TEST_CASE("Un chaflán de la base negativo o enorme se rechaza", "[gear][tuning]")
{
    geometry::GearSpec spec = spur();
    spec.baseChamfer = -1.0;
    REQUIRE_THROWS_AS(geometry::gear("g", xy(), spec), geometry::GeometryError);
    spec.baseChamfer = 3.0;  // más que el módulo
    REQUIRE_THROWS_AS(geometry::gear("g", xy(), spec), geometry::GeometryError);
}

#include <nuf/document/Document.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/io/DocumentFile.hpp>

#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <filesystem>

TEST_CASE("El juego y el chaflán de la base se guardan y se ligan a parámetros", "[gear][tuning][io]")
{
    using namespace nuf::document;
    Document doc;
    doc.setParameters({{"juego", "0.2"}});
    auto gear = std::make_unique<GearFeature>();
    gear->base.origin = OriginPlane::XY;
    gear->spec.teeth = 20;
    gear->spec.thickness = 10.0;
    gear->spec.baseChamfer = 0.2;
    gear->expressions["backlash"] = "juego";
    const FeatureId id = doc.addFeature(std::move(gear));
    const double volume = doc.result().bodies.front().shape.volume();

    const auto path = std::filesystem::temp_directory_path() / "nuf_engranaje_ajustes.nuf";
    std::filesystem::remove(path);
    io::saveDocument(path, doc, {});
    Document reopened;
    io::ViewState view;
    io::loadDocument(path, reopened, view);
    std::filesystem::remove(path);
    const auto* again = static_cast<const GearFeature*>(reopened.findFeature(id));
    REQUIRE(again->expressions.at("backlash") == "juego");  // el valor sale del parámetro al calcular
    REQUIRE_THAT(again->spec.baseChamfer, Catch::Matchers::WithinAbs(0.2, 1e-12));
    REQUIRE_THAT(reopened.result().bodies.front().shape.volume(), Catch::Matchers::WithinRel(volume, 1e-9));
    // Cambiar el parámetro rehace el diente.
    reopened.setParameters({{"juego", "0.4"}});
    REQUIRE(reopened.result().bodies.front().shape.volume() < volume);
}

#include <nuf/commands/AddRecipe.hpp>
#include <nuf/document/Generators.hpp>

namespace {

double totalVolume(nuf::document::Document& doc)
{
    double sum = 0.0;
    for (const auto& body : doc.result().bodies) {
        sum += body.shape.volume();
    }
    return sum;
}

} // namespace

TEST_CASE("Los generadores de engranajes dan juego del diente y chaflán de la base, y los diseños viejos siguen igual", "[generator][gear][tuning]")
{
    using namespace nuf::document;
    for (const char* id : {"par-engranajes", "engranaje-interno", "cremallera"}) {
        INFO(id);
        const Generator* generator = findGenerator(id);
        REQUIRE(generator != nullptr);
        GeneratorValues values = generator->defaults();
        REQUIRE(values.count("adelgazar") == 1);
        REQUIRE(values.count("chaflan_base") == 1);

        Document plain;
        applyRecipe(plain, generator->make(values, ""));
        const double base = totalVolume(plain);

        // Un diseño guardado antes de estos campos no trae las claves: sale igual que con 0.
        GeneratorValues old = values;
        old.erase("adelgazar");
        old.erase("chaflan_base");
        Document legacy;
        applyRecipe(legacy, generator->make(old, ""));
        REQUIRE_THAT(totalVolume(legacy), Catch::Matchers::WithinRel(base, 1e-9));

        values["adelgazar"] = 0.2;
        Document thin;
        applyRecipe(thin, generator->make(values, ""));
        for (std::size_t i = 0; i < thin.featureCount(); ++i) {
            INFO(thin.feature(i).name());
            REQUIRE(thin.status(thin.feature(i).id()).health != Health::Error);
        }
        REQUIRE(totalVolume(thin) < base);

        values["adelgazar"] = 0.0;
        values["chaflan_base"] = 0.2;  // con los dientes por defecto de los tres generadores el kernel lo admite
        Document chamfered;
        applyRecipe(chamfered, generator->make(values, ""));
        for (std::size_t i = 0; i < chamfered.featureCount(); ++i) {
            INFO(chamfered.feature(i).name());
            REQUIRE(chamfered.status(chamfered.feature(i).id()).health != Health::Error);
        }
        REQUIRE(totalVolume(chamfered) < base);
    }
}

TEST_CASE("La espina de pescado tiene el mismo volumen que el engranaje helicoidal y dos mitades con la hélice contraria", "[gear][herringbone]")
{
    geometry::GearSpec helical = spur();
    helical.helixAngle = 0.35;
    const geometry::Shape single = geometry::gear("h", xy(), helical);
    geometry::GearSpec fish = helical;
    fish.herringbone = true;
    const geometry::Shape both = geometry::gear("h", xy(), fish);
    REQUIRE(both.isValid());
    REQUIRE(both.solidCount() == 1);
    // Mismo volumen (la hélice no cambia cuánto material hay) y mismo tamaño.
    REQUIRE_THAT(both.volume(), Catch::Matchers::WithinRel(single.volume(), 0.01));
    REQUIRE_THAT(both.bounds().max.z, Catch::Matchers::WithinAbs(10.0, 1e-3));
    REQUIRE_THAT(both.bounds().min.z, Catch::Matchers::WithinAbs(0.0, 1e-3));
    REQUIRE_THAT(both.bounds().max.x, Catch::Matchers::WithinAbs(single.bounds().max.x, 0.05));
    // Dos mitades de caras laterales: las de la segunda llevan «:m2».
    REQUIRE(countNamed(both, ":m2") > 0);
    REQUIRE(countNamed(both, ":m2") * 2 + 3 >= both.faceCount() - 3);
    // Las dos tapas y el agujero siguen con su nombre.
    REQUIRE(countNamed(both, "h:inicio") == 1);
    REQUIRE(countNamed(both, "h:fin") == 1);
    REQUIRE(countNamed(both, "h:lado:agujero") == 1);
}

TEST_CASE("La espina de pescado pide hélice, en cualquier tipo de rueda", "[gear][herringbone]")
{
    geometry::GearSpec spec = spur();
    spec.herringbone = true;  // sin ángulo de hélice
    REQUIRE_THROWS_AS(geometry::gear("h", xy(), spec), geometry::GeometryError);
    spec.type = geometry::GearType::Internal;
    REQUIRE_THROWS_AS(geometry::gear("h", xy(), spec), geometry::GeometryError);
    spec.type = geometry::GearType::Rack;
    REQUIRE_THROWS_AS(geometry::gear("h", xy(), spec), geometry::GeometryError);
}

TEST_CASE("El par de engranajes en espina de pescado sale válido y la opción se guarda", "[generator][gear][herringbone][io]")
{
    using namespace nuf::document;
    const Generator* generator = findGenerator("par-engranajes");
    REQUIRE(generator != nullptr);
    GeneratorValues values = generator->defaults();
    REQUIRE(values.count("espina") == 1);
    values["helice"] = 15.0;
    values["espina"] = 1.0;
    Document doc;
    applyRecipe(doc, generator->make(values, ""));
    REQUIRE(doc.result().bodies.size() == 2);
    for (std::size_t i = 0; i < doc.featureCount(); ++i) {
        INFO(doc.feature(i).name());
        REQUIRE(doc.status(doc.feature(i).id()).health != Health::Error);
        REQUIRE(static_cast<const GearFeature&>(doc.feature(i)).spec.herringbone);
    }
    // Se guarda y se vuelve a leer.
    const auto path = std::filesystem::temp_directory_path() / "nuf_espina.nuf";
    std::filesystem::remove(path);
    io::saveDocument(path, doc, {});
    Document reopened;
    io::ViewState view;
    io::loadDocument(path, reopened, view);
    std::filesystem::remove(path);
    REQUIRE(static_cast<const GearFeature&>(reopened.feature(0)).spec.herringbone);
}

TEST_CASE("Con pocos dientes la corrección de perfil evita el diente puntiagudo", "[gear][shift]")
{
    CHECK(geometry::recommendedProfileShift(20, 20.0 * std::numbers::pi / 180.0) == 0.0);
    CHECK(geometry::recommendedProfileShift(10, 20.0 * std::numbers::pi / 180.0) > 0.2);
    for (int z = 6; z <= 16; ++z) {
        INFO("dientes " << z);
        geometry::GearSpec spec = spur();
        spec.teeth = z;
        spec.bore = 0.0;
        const double x = geometry::recommendedProfileShift(z, spec.pressureAngle);
        spec.profileShift = x;
        const auto shifted = geometry::gear("g", xy(), spec);
        REQUIRE(shifted.isValid());
        // El diente corregido es más grueso: hay más material que sin corrección
        spec.profileShift = 0.0;
        double plainVolume = 0.0;
        try {
            plainVolume = geometry::gear("g", xy(), spec).volume();
        } catch (const geometry::GeometryError&) {
        }
        CHECK(shifted.volume() > plainVolume);
    }
    geometry::GearSpec bad = spur();
    bad.profileShift = 1.5;
    CHECK_THROWS_AS(geometry::gear("g", xy(), bad), geometry::GeometryError);
    // MD1: la corona admite la corrección (en ella ensancha el hueco y aleja su raíz x·módulo; el aro se mide desde la raíz,
    // así que el diámetro de fuera crece lo mismo).
    geometry::GearSpec ring = spur();
    ring.type = geometry::GearType::Internal;
    ring.teeth = 40;
    const double plainOuter = geometry::gear("g", xy(), ring).bounds().max.x;
    ring.profileShift = 0.3;
    CHECK(geometry::gear("g", xy(), ring).bounds().max.x == Catch::Approx(plainOuter + 0.3 * ring.module).margin(1e-6));
    ring.profileShift = 1.5;
    CHECK_THROWS_AS(geometry::gear("g", xy(), ring), geometry::GeometryError);
}

TEST_CASE("El par con pocos dientes corrige la rueda 1 y la 2 lleva la corrección opuesta", "[gear][shift][params]")
{
    const document::Generator* pair = document::findGenerator("par-engranajes");
    REQUIRE(pair != nullptr);
    document::GeneratorValues values = pair->defaults();
    values["dientes_1"] = 10.0;
    values["dientes_2"] = 30.0;
    values["helice"] = 0.0;
    document::Document doc;
    document::applyRecipe(doc, pair->make(values, ""));
    REQUIRE(doc.result().bodies.size() == 2);
    geometry::GearSpec plainSpec;
    plainSpec.module = values.at("modulo");
    plainSpec.teeth = 10;
    plainSpec.thickness = values.at("ancho_rueda");
    plainSpec.bore = values.at("agujero_1");
    plainSpec.pressureAngle = values.at("presion") * std::numbers::pi / 180.0;
    // La rueda 1 sale con corrección: más material que la misma rueda sin ella.
    CHECK(doc.result().bodies[0].shape.volume() > geometry::gear("g", xy(), plainSpec).volume() + 1.0);
    // Con 20 dientes no hace falta ninguna: el cuerpo es el mismo que sin corrección.
    values["dientes_1"] = 20.0;
    document::Document plain;
    document::applyRecipe(plain, pair->make(values, ""));
    plainSpec.teeth = 20;
    CHECK(plain.result().bodies[0].shape.volume() == Catch::Approx(geometry::gear("g", xy(), plainSpec).volume()).epsilon(1e-6));
}

TEST_CASE("El surco central de la espina de pescado quita material solo entre la raíz y la cabeza", "[gear][herringbone]")
{
    geometry::GearSpec spec = spur();
    spec.helixAngle = 20.0 * std::numbers::pi / 180.0;
    spec.herringbone = true;
    const auto plain = geometry::gear("g", xy(), spec);
    spec.herringboneGroove = 1.0;
    const auto grooved = geometry::gear("g", xy(), spec);
    REQUIRE(grooved.isValid());
    const double removed = plain.volume() - grooved.volume();
    // Una corona de 1 mm de alto entre la raíz (r = 17,5) y la cabeza (r = 22): menos que el anillo entero y más que nada
    const double ring = std::numbers::pi * (22.0 * 22.0 - 17.5 * 17.5);
    CHECK(removed > 0.3 * ring);
    CHECK(removed < 1.0 * ring);
    // El núcleo sigue de una pieza: el sólido es uno
    CHECK(grooved.bounds().max.z == Catch::Approx(10.0).margin(1e-6));
    spec.herringbone = false;
    CHECK_THROWS_AS(geometry::gear("g", xy(), spec), geometry::GeometryError);
    spec.herringbone = true;
    spec.herringboneGroove = 6.0;
    CHECK_THROWS_AS(geometry::gear("g", xy(), spec), geometry::GeometryError);
}

TEST_CASE("El surco central de la espina de pescado también va en la corona y en la cremallera", "[gear][herringbone]")
{
    const double helix = 20.0 * std::numbers::pi / 180.0;
    // Corona: quita un anillo entre dentro de las cabezas y la raíz de sus dientes, a media altura.
    geometry::GearSpec ring;
    ring.type = geometry::GearType::Internal;
    ring.teeth = 40;
    ring.thickness = 10.0;
    ring.helixAngle = helix;
    ring.herringbone = true;
    const geometry::Shape plainRing = geometry::gear("c", xy(), ring);
    ring.herringboneGroove = 1.0;
    const geometry::Shape grooveRing = geometry::gear("c", xy(), ring);
    REQUIRE(grooveRing.isValid());
    const double removedRing = plainRing.volume() - grooveRing.volume();
    const double rp = ring.module * ring.teeth / 2.0;
    const double band = std::numbers::pi * ((rp + 1.25 * ring.module) * (rp + 1.25 * ring.module) -
                                            (rp - ring.module) * (rp - ring.module));
    CHECK(removedRing > 0.2 * band);
    CHECK(removedRing < 1.0 * band);

    // Cremallera: una losa a media altura que quita los dientes de un extremo al otro.
    geometry::GearSpec rack;
    rack.type = geometry::GearType::Rack;
    rack.teeth = 8;
    rack.thickness = 10.0;
    rack.helixAngle = helix;
    rack.herringbone = true;
    const geometry::Shape plainRack = geometry::gear("r", xy(), rack);
    rack.herringboneGroove = 1.0;
    const geometry::Shape grooveRack = geometry::gear("r", xy(), rack);
    REQUIRE(grooveRack.isValid());
    const double removedRack = plainRack.volume() - grooveRack.volume();
    // Los dientes de 1 mm de alto de la barra: menos que la banda entera (largo × alto del diente × 1) y más que nada.
    const double bar = rack.teeth * std::numbers::pi * rack.module * 2.25 * rack.module * 1.0;
    CHECK(removedRack > 0.1 * bar);
    CHECK(removedRack < 1.0 * bar);
    CHECK(grooveRack.bounds().max.z == Catch::Approx(10.0).margin(1e-4));
}

TEST_CASE("Los generadores de engranajes con espina de pescado ofrecen el surco central", "[gear][herringbone][generator]")
{
    for (const char* id : {"par-engranajes", "engranaje-interno", "cremallera"}) {
        const document::Generator* gen = document::findGenerator(id);
        INFO(id);
        REQUIRE(gen != nullptr);
        document::GeneratorValues values = gen->defaults();
        REQUIRE(values.count("surco") == 1);
        values["helice"] = 20.0;
        values["espina"] = 1.0;
        values["surco"] = 0.0;
        document::Document plain;
        document::applyRecipe(plain, gen->make(values, ""));
        values["surco"] = 1.0;
        document::Document grooved;
        document::applyRecipe(grooved, gen->make(values, ""));
        REQUIRE(plain.result().bodies.size() == grooved.result().bodies.size());
        double plainVolume = 0.0;
        double groovedVolume = 0.0;
        for (const auto& b : plain.result().bodies) {
            plainVolume += b.shape.volume();
        }
        for (const auto& b : grooved.result().bodies) {
            groovedVolume += b.shape.volume();
        }
        CHECK(groovedVolume < plainVolume);
        // Sin espina de pescado el surco no cuenta (y no da error).
        values["espina"] = 0.0;
        document::Document single;
        document::applyRecipe(single, gen->make(values, ""));
        for (std::size_t i = 0; i < single.featureCount(); ++i) {
            CHECK(single.status(single.feature(i).id()).health != document::Health::Error);
        }
    }
}

TEST_CASE("El par de engranajes puede salir con las ruedas separadas para imprimir", "[gear][generator]")
{
    const document::Generator* pair = document::findGenerator("par-engranajes");
    REQUIRE(pair != nullptr);
    document::GeneratorValues values = pair->defaults();
    REQUIRE(values.count("colocacion") == 1);
    values["helice"] = 0.0;

    document::Document meshed;
    document::applyRecipe(meshed, pair->make(values, ""));
    REQUIRE(meshed.result().bodies.size() == 2);
    // Engranadas: las cajas de las dos ruedas se pisan (los dientes entran en los huecos).
    CHECK(meshed.result().bodies[1].shape.bounds().min.x < meshed.result().bodies[0].shape.bounds().max.x);

    values["colocacion"] = 1.0;
    document::Document apart;
    document::applyRecipe(apart, pair->make(values, ""));
    REQUIRE(apart.result().bodies.size() == 2);
    const double gap = apart.result().bodies[1].shape.bounds().min.x - apart.result().bodies[0].shape.bounds().max.x;
    CHECK(gap > 3.0);  // unos 5 mm de aire entre las puntas
    CHECK(gap < 7.0);
    // Las mismas ruedas: el volumen no cambia.
    CHECK(apart.result().bodies[0].shape.volume() == Catch::Approx(meshed.result().bodies[0].shape.volume()).epsilon(1e-6));
}

// --- MD1: corrección de perfil automática en el engranaje interno y en la cremallera (casilla E3) ---------------------

namespace {

constexpr double kPiMd1 = std::numbers::pi;

// Un cuerpo girado «angle» (rad) alrededor del eje Z que pasa por (cx, cy).
geometry::Shape turnedAround(const geometry::Shape& body, double cx, double cy, double angle)
{
    geometry::Axis axis;
    axis.point = {cx, cy, 0.0};
    axis.direction = {0.0, 0.0, 1.0};
    return geometry::moveBody("g", body, {0.0, 0.0, 0.0}, axis, angle, false);
}

// Cuánto volumen comparten dos cuerpos (0 = engranan sin pisarse).
double sharedVolume(const geometry::Shape& a, const geometry::Shape& b)
{
    return geometry::boolean(geometry::BooleanOp::Common, a, b).volume();
}

} // namespace

TEST_CASE("El engranaje interno con un piñón de pocos dientes lo corrige y la corona lleva la misma corrección", "[gear][shift][generator]")
{
    const document::Generator* generator = document::findGenerator("engranaje-interno");
    REQUIRE(generator != nullptr);
    for (const int pinionTeeth : {10, 11, 12}) {
        INFO("dientes del piñón " << pinionTeeth);
        document::GeneratorValues values = generator->defaults();
        values["dientes_pinon"] = pinionTeeth;
        values["dientes_corona"] = 40.0;
        values["helice"] = 0.0;
        document::Document doc;
        document::applyRecipe(doc, generator->make(values, ""));
        REQUIRE(doc.result().bodies.size() == 2);
        for (const auto& body : doc.result().bodies) {
            REQUIRE(body.shape.isValid());
        }
        const double x = geometry::recommendedProfileShift(pinionTeeth, values.at("presion") * kPiMd1 / 180.0);
        REQUIRE(x > 0.0);
        // El piñón sale con la corrección recomendada y la corona con la MISMA (en un engranaje interno el hueco de la
        // corona se ensancha lo que engruesa el diente del piñón; en uno exterior serían opuestas): se compara con los
        // mismos engranajes hechos a mano.
        geometry::GearSpec pinionSpec;
        pinionSpec.module = values.at("modulo");
        pinionSpec.teeth = pinionTeeth;
        pinionSpec.thickness = values.at("ancho_rueda");
        pinionSpec.bore = values.at("agujero_pinon");
        pinionSpec.pressureAngle = values.at("presion") * kPiMd1 / 180.0;
        geometry::GearSpec ringSpec = pinionSpec;
        ringSpec.type = geometry::GearType::Internal;
        ringSpec.teeth = 40;
        ringSpec.bore = 0.0;
        ringSpec.rim = values.at("aro");
        const double plainPinion = geometry::gear("g", xy(), pinionSpec).volume();
        const double plainRing = geometry::gear("g", xy(), ringSpec).volume();
        pinionSpec.profileShift = x;
        ringSpec.profileShift = x;
        CHECK(doc.result().bodies[1].shape.volume() > plainPinion + 1.0);  // más material: diente más grueso
        CHECK(doc.result().bodies[1].shape.volume() == Catch::Approx(geometry::gear("g", xy(), pinionSpec).volume()).epsilon(1e-6));
        CHECK(doc.result().bodies[0].shape.bounds().max.x ==  // la raíz de la corona (y su aro) se aleja x·módulo
              Catch::Approx(geometry::gear("g", xy(), ringSpec).bounds().max.x).margin(1e-6));
        CHECK(doc.result().bodies[0].shape.volume() != Catch::Approx(plainRing).epsilon(1e-4));  // no es la corona sin corrección
        CHECK(doc.result().bodies[0].shape.volume() == Catch::Approx(geometry::gear("g", xy(), ringSpec).volume()).epsilon(1e-6));
        for (std::size_t i = 0; i < doc.featureCount(); ++i) {
            CHECK(doc.status(doc.feature(i).id()).health != document::Health::Error);
        }

        // A la distancia nominal (menos el juego) engranan a lo largo de un paso sin pisarse.
        const double m = values.at("modulo");
        const double centre = m * (40.0 - pinionTeeth) / 2.0 - values.at("juego");
        const geometry::Shape& ring = doc.result().bodies[0].shape;
        const geometry::Shape& pinion = doc.result().bodies[1].shape;
        for (const double turn : {0.0, 0.25, 0.5, 0.75}) {
            const double phi = turn * 2.0 * kPiMd1 / pinionTeeth;
            const double shared = sharedVolume(turnedAround(ring, 0.0, 0.0, phi * pinionTeeth / 40.0),
                                               turnedAround(pinion, centre, 0.0, phi));
            INFO("giro de " << turn << " paso: volumen común " << shared);
            CHECK(shared < 0.5);  // mm³ (el piñón mide unos 400 mm³ de diente)
        }
    }
}

TEST_CASE("La cremallera con una rueda de pocos dientes la corrige y aleja la barra x·módulo", "[gear][shift][generator]")
{
    const document::Generator* generator = document::findGenerator("cremallera");
    REQUIRE(generator != nullptr);
    for (const int wheelTeeth : {10, 11, 12}) {
        INFO("dientes de la rueda " << wheelTeeth);
        document::GeneratorValues values = generator->defaults();
        values["dientes_rueda"] = wheelTeeth;
        values["helice"] = 0.0;
        document::Document doc;
        document::applyRecipe(doc, generator->make(values, ""));
        REQUIRE(doc.result().bodies.size() == 2);
        for (const auto& body : doc.result().bodies) {
            REQUIRE(body.shape.isValid());
        }
        const double x = geometry::recommendedProfileShift(wheelTeeth, values.at("presion") * kPiMd1 / 180.0);
        REQUIRE(x > 0.0);
        const double m = values.at("modulo");
        geometry::GearSpec wheelSpec;
        wheelSpec.module = m;
        wheelSpec.teeth = wheelTeeth;
        wheelSpec.thickness = values.at("ancho_rueda");
        wheelSpec.bore = values.at("agujero_rueda");
        wheelSpec.pressureAngle = values.at("presion") * kPiMd1 / 180.0;
        const double plainWheel = geometry::gear("g", xy(), wheelSpec).volume();
        wheelSpec.profileShift = x;
        CHECK(doc.result().bodies[0].shape.volume() > plainWheel + 1.0);
        CHECK(doc.result().bodies[0].shape.volume() == Catch::Approx(geometry::gear("g", xy(), wheelSpec).volume()).epsilon(1e-6));
        // La línea de paso de la barra se aleja x·módulo de la rueda (la barra se coloca respecto de ella): su base queda
        // en −(Rp + x·m) − juego − 1,25·m − grosor de la base.
        CHECK(doc.result().bodies[1].shape.bounds().min.y ==
              Catch::Approx(-(m * wheelTeeth / 2.0 + x * m) - values.at("juego") - 1.25 * m - values.at("base")).margin(1e-6));

        // Rodando sobre la barra, sin pisarse.
        const geometry::Shape& wheel = doc.result().bodies[0].shape;
        const geometry::Shape& bar = doc.result().bodies[1].shape;
        const double rp = m * wheelTeeth / 2.0;
        for (const double step : {0.0, 0.3, 0.6}) {
            const double slide = step * kPiMd1 * m;
            geometry::Axis none;
            const geometry::Shape movedBar = geometry::moveBody("g", bar, {slide, 0.0, 0.0}, none, 0.0, false);
            const double shared = sharedVolume(turnedAround(wheel, 0.0, 0.0, slide / rp), movedBar);
            INFO("la barra avanza " << slide << " mm: volumen común " << shared);
            CHECK(shared < 0.5);
        }
    }
}

// --- MD1: rendimiento del engranaje helicoidal (casilla E8) ------------------------------------------------------------

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <set>
#include <vector>

namespace {

// Los nombres de las caras, ordenados: dos sólidos con los mismos nombres dan la misma lista.
std::set<std::string> faceNameSet(const geometry::Shape& shape)
{
    std::set<std::string> names;
    for (int i = 0; i < shape.faceCount(); ++i) {
        names.insert(shape.faceName(i));
    }
    return names;
}

geometry::GearSpec helical(int teeth)
{
    geometry::GearSpec spec = spur();
    spec.teeth = teeth;
    spec.helixAngle = 20.0 * std::numbers::pi / 180.0;
    return spec;
}

} // namespace

// Los nombres que deben llevar las caras de un engranaje exterior helicoidal (dientes y tapas), con el mismo esquema que los rectos.
std::set<std::string> expectedHelicalNames(const geometry::GearSpec& spec, bool herringbone)
{
    const double rp = spec.module * spec.teeth / 2.0;
    const bool radial = rp * std::cos(spec.pressureAngle) > rp - 1.25 * spec.module + 1e-9;
    std::set<std::string> names{"g:inicio", "g:fin"};
    if (spec.bore > 0.0) {
        names.insert("g:lado:agujero");
    }
    std::vector<std::string> parts{"flanco_d", "cabeza", "flanco_i", "raiz"};
    if (radial) {
        parts.insert(parts.begin(), "rad_d");
        parts.insert(parts.begin() + 4, "rad_i");
    }
    for (int tooth = 1; tooth <= spec.teeth; ++tooth) {
        for (const std::string& part : parts) {
            names.insert("g:lado:d" + std::to_string(tooth) + ":" + part);
            if (herringbone) {
                names.insert("g:lado:d" + std::to_string(tooth) + ":" + part + ":m2");
            }
        }
    }
    return names;
}

TEST_CASE("El engranaje helicoidal hecho con un solo diente repetido es válido, con el mismo volumen y los mismos nombres de cara", "[gear][perf]")
{
    // Volúmenes que daba el engranaje helicoidal cuando se hacía el loft del contorno entero (módulo 2, ancho 10, agujero 5, hélice 20°).
    struct Known {
        int teeth;
        double volume;
    };
    for (const Known known : {Known{20, 12064.690089}, Known{40, 49632.556774}, Known{80, 200144.167644}}) {
        INFO("dientes " << known.teeth);
        const geometry::GearSpec spec = helical(known.teeth);
        const geometry::Shape shape = geometry::gear("g", xy(), spec);
        REQUIRE(shape.isValid());
        CHECK(shape.volume() == Catch::Approx(known.volume).epsilon(0.005));
        CHECK(faceNameSet(shape) == expectedHelicalNames(spec, false));
        CHECK(shape.faceCount() == int(expectedHelicalNames(spec, false).size()));  // ninguna cara sin nombre ni repetida
    }
    // Espina de pescado: dos mitades, las de la segunda con «:m2».
    geometry::GearSpec fish = helical(24);
    fish.herringbone = true;
    const geometry::Shape shape = geometry::gear("g", xy(), fish);
    REQUIRE(shape.isValid());
    CHECK(faceNameSet(shape) == expectedHelicalNames(fish, true));
    // Con la misma hélice, el volumen de la espina es el del helicoidal de una pieza.
    CHECK(shape.volume() == Catch::Approx(geometry::gear("g", xy(), helical(24)).volume()).epsilon(0.005));
}

// Medida (no se corre sola): «nuf_tests "[.medir-helicoidal]"». Imprime el mejor de 3 tiempos, el volumen y el número de caras.
TEST_CASE("Medida del tiempo del engranaje helicoidal", "[.medir-helicoidal]")
{
    for (const int teeth : {20, 40, 80}) {
        double best = 1e18;
        geometry::Shape last;
        for (int run = 0; run < 3; ++run) {
            const auto start = std::chrono::steady_clock::now();
            last = geometry::gear("g", xy(), helical(teeth));
            best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        }
        std::size_t digest = 0;
        for (const std::string& name : faceNameSet(last)) {
            digest = digest * 1000003u + std::hash<std::string>{}(name);
        }
        std::printf("MEDIDA dientes=%d tiempo=%.0f ms volumen=%.6f caras=%d nombres=%zu\n", teeth, best, last.volume(), last.faceCount(),
                    faceNameSet(last).size());
    }
}

TEST_CASE("La corrección recomendada nunca deja la punta del diente más fina que 0,25 módulos", "[gear][shift]")
{
    const auto inv = [](double a) { return std::tan(a) - a; };
    for (const double degrees : {14.5, 20.0, 25.0}) {
        const double alpha = degrees * kPiMd1 / 180.0;
        for (int z = 6; z <= 30; ++z) {
            const double x = geometry::recommendedProfileShift(z, alpha);
            // Ancho de la cabeza (en módulos) a la altura de la punta: arco del círculo de cabeza entre los dos flancos.
            const double rp = z / 2.0, rb = rp * std::cos(alpha), ra = rp + 1.0 + x;
            const double half = (kPiMd1 / 2.0 + 2.0 * x * std::tan(alpha)) / z - (inv(std::acos(std::min(1.0, rb / ra))) - inv(alpha));
            INFO("alfa " << degrees << " dientes " << z << " x " << x << " punta " << 2.0 * half * ra);
            CHECK(2.0 * half * ra >= 0.25);
            // Con la corrección el sólido sale (y con la mayor que quita el socavado, sin pasarse de 1).
            CHECK(x <= 1.0);
            if (z <= 16 && degrees == 20.0) {
                geometry::GearSpec spec = spur();
                spec.teeth = z;
                spec.pressureAngle = alpha;
                spec.profileShift = x;
                CHECK(geometry::gear("g", xy(), spec).isValid());
            }
        }
    }
}

TEST_CASE("La diferencia mínima de dientes del engranaje interno separa los pares que se pisan de los que engranan", "[gear][shift]")
{
    CHECK(geometry::minimumInternalTeethDifference(24) == 8);
    CHECK(geometry::minimumInternalTeethDifference(17) == 8);
    CHECK(geometry::minimumInternalTeethDifference(12) == 8);
    CHECK(geometry::minimumInternalTeethDifference(10) == 9);
    CHECK(geometry::minimumInternalTeethDifference(8) == 16);
    CHECK(geometry::minimumInternalTeethDifference(9) == 12);  // hallazgo de la revisión: con 10 de diferencia se pisa 3,8 mm³
    CHECK(geometry::minimumInternalTeethDifference(7) == 0);   // demasiado pocos dientes: el aviso lo dice aparte
    for (int z = geometry::kMinInternalPinionTeeth; z < 40; ++z) {
        CHECK(geometry::minimumInternalTeethDifference(z) >= geometry::minimumInternalTeethDifference(z + 1));
    }
    // Con los sólidos reales (módulo 2, 20°, corrección recomendada en piñón y corona, ejes casi a la distancia nominal):
    // en la diferencia mínima no se pisan y con tres dientes menos sí.
    for (const int pinionTeeth : {8, 10, 12, 17}) {
        INFO("piñón de " << pinionTeeth << " dientes");
        const int needed = geometry::minimumInternalTeethDifference(pinionTeeth);
        // La regla pide 8 con margen: lo que de verdad se pisa empieza 2 o 3 dientes por debajo (6 con 17 dientes, 8 con 12).
        // Con 8 dientes el roce crece más despacio al bajar la diferencia: se mira la de 10 (3,8 mm³ según la revisión).
        const int below = pinionTeeth == 8 ? 10 : needed - 3;
        for (const int delta : {needed, below}) {
            geometry::GearSpec pinionSpec;
            pinionSpec.module = 2.0;
            pinionSpec.teeth = pinionTeeth;
            pinionSpec.thickness = 4.0;
            pinionSpec.profileShift = geometry::recommendedProfileShift(pinionTeeth, pinionSpec.pressureAngle);
            geometry::GearSpec ringSpec = pinionSpec;
            ringSpec.type = geometry::GearType::Internal;
            ringSpec.teeth = pinionTeeth + delta;
            ringSpec.rim = 4.0;
            const geometry::Shape pinion = geometry::gear("p", xy(), pinionSpec);
            const geometry::Shape ring = geometry::gear("r", xy(), ringSpec);
            double worst = 0.0;
            for (int k = 0; k < 24; ++k) {  // 24 fases por paso: con 8 se escapaba el roce del piñón de 8 dientes
                const double phi = k / 24.0 * 2.0 * kPiMd1 / pinionTeeth;
                worst = std::max(worst, sharedVolume(turnedAround(ring, 0.0, 0.0, phi * pinionTeeth / ringSpec.teeth),
                                                     turnedAround(pinion, double(delta) - 0.02, 0.0, phi)));
            }
            INFO("diferencia " << delta << ": volumen común " << worst);
            if (delta == needed) {
                CHECK(worst < 0.5);
            } else {
                CHECK(worst > 1.0);
            }
        }
    }
}

// Medida (no se corre sola): «nuf_tests "[.medir-interno]"». Para cada ángulo de presión y piñón, el volumen que se pisan la corona
// y el piñón (con la corrección recomendada en los dos) según la diferencia de dientes: sirve para fijar la regla del mínimo.
TEST_CASE("Medida de la interferencia del engranaje interno", "[.medir-interno]")
{
    for (const double degrees : {14.5, 20.0, 25.0}) {
        for (const int z1 : {10, 12, 17, 24}) {
            for (int delta = 3; delta <= 16; ++delta) {
                geometry::GearSpec pinionSpec;
                pinionSpec.module = 2.0;
                pinionSpec.teeth = z1;
                pinionSpec.thickness = 4.0;
                pinionSpec.pressureAngle = degrees * kPiMd1 / 180.0;
                pinionSpec.profileShift = geometry::recommendedProfileShift(z1, pinionSpec.pressureAngle);
                geometry::GearSpec ringSpec = pinionSpec;
                ringSpec.type = geometry::GearType::Internal;
                ringSpec.teeth = z1 + delta;
                ringSpec.rim = 4.0;
                double worst = -1.0;
                std::string note;
                try {
                    const geometry::Shape pinion = geometry::gear("p", xy(), pinionSpec);
                    const geometry::Shape ring = geometry::gear("r", xy(), ringSpec);
                    const double centre = 2.0 * delta / 2.0 - 0.02;
                    worst = 0.0;
                    for (int k = 0; k < 8; ++k) {
                        const double phi = k / 8.0 * 2.0 * kPiMd1 / z1;
                        worst = std::max(worst, sharedVolume(turnedAround(ring, 0.0, 0.0, phi * z1 / (z1 + delta)), turnedAround(pinion, centre, 0.0, phi)));
                    }
                } catch (const geometry::GeometryError& e) {
                    note = e.what();
                }
                std::printf("INTERNO alfa=%.1f z1=%d dif=%d x=%.2f pisado=%.3f %s\n", degrees, z1, delta, pinionSpec.profileShift, worst, note.c_str());
            }
        }
    }
}
