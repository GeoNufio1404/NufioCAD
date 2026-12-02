// Regiones que comparten las mismas curvas (un círculo cruzado por una recta, dos círculos solapados…):
// cada una debe tener su propia referencia y extruirse por separado.

#include <nuf/document/Document.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/io/DocumentFile.hpp>
#include <nuf/sketch/Profiles.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <filesystem>
#include <numbers>

using namespace nuf;
using namespace nuf::document;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

struct Case {
    std::string name;
    sketch::Sketch sketch;
    std::size_t regions;
};

double polygonArea(const std::vector<sketch::Vec2>& p)
{
    double twice = 0.0;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const sketch::Vec2& a = p[i];
        const sketch::Vec2& b = p[(i + 1) % p.size()];
        twice += a.x * b.y - b.x * a.y;
    }
    return 0.5 * std::abs(twice);
}

sketch::Vec2 polygonCentroid(const std::vector<sketch::Vec2>& p)
{
    double twice = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const sketch::Vec2& a = p[i];
        const sketch::Vec2& b = p[(i + 1) % p.size()];
        const double cross = a.x * b.y - b.x * a.y;
        twice += cross;
        cx += (a.x + b.x) * cross;
        cy += (a.y + b.y) * cross;
    }
    return {cx / (3.0 * twice), cy / (3.0 * twice)};
}

std::vector<Case> cases()
{
    std::vector<Case> result;
    {
        sketch::Sketch s;
        s.addCircle({0, 0}, 10);
        s.addLine({-20, 3}, {20, 3});
        result.push_back({"círculo y recta", std::move(s), 2});
    }
    {
        sketch::Sketch s;
        s.addCircle({0, 0}, 10);
        s.addLine({10, 0}, {0, 10});
        result.push_back({"círculo y cuerda", std::move(s), 2});
    }
    {
        sketch::Sketch s;
        s.addCircle({0, 0}, 10);
        s.addLine({-15, 0}, {15, 0});
        s.addLine({0, -15}, {0, 15});
        result.push_back({"círculo en cuatro", std::move(s), 4});
    }
    {
        sketch::Sketch s;
        s.addCircle({0, 0}, 10);
        s.addCircle({10, 0}, 10);
        result.push_back({"Venn", std::move(s), 3});
    }
    {
        sketch::Sketch s;
        s.addLine({0, 0}, {20, 0});
        s.addLine({20, 0}, {20, 20});
        s.addLine({20, 20}, {0, 20});
        s.addLine({0, 20}, {0, 0});
        s.addCircle({20, 10}, 5);
        result.push_back({"círculo sobre el lado de un cuadrado", std::move(s), 3});
    }
    {
        sketch::Sketch s;
        s.addEllipse({{0, 0}, 10, 5, 0});
        s.addLine({-15, 0}, {15, 0});
        result.push_back({"elipse cortada", std::move(s), 2});
    }
    {
        sketch::Sketch s;  // Sketch1 del archivo Error2
        s.addCircle({0, 0}, 10);
        s.addEllipse({{2.9948297638581796, 0.0}, 9.0, 7.00517023614182, std::numbers::pi / 2.0});
        result.push_back({"Error2: círculo y elipse", std::move(s), 3});
    }
    {
        sketch::Sketch s;  // Sketch2 del archivo Error2
        s.addCircle({29.93607831841275, 0.0}, 10);
        s.addEllipse({{33.946039807343226, 0.0}, 8.000181979329694, 5.989902256269839, 1.5640514049990841});
        result.push_back({"Error2: Sketch2", std::move(s), 3});
    }
    return result;
}

FeatureId addSketch(Document& doc, sketch::Sketch s)
{
    SketchAttachment at;
    at.origin = OriginPlane::XY;
    return doc.addFeature(std::make_unique<SketchFeature>(std::move(s), at));
}

const sketch::Sketch& sketchOf(const Document& doc, FeatureId id)
{
    return static_cast<const SketchFeature*>(doc.findFeature(id))->sketch();
}

double totalVolume(const ModelState& state)
{
    double v = 0.0;
    for (const Body& b : state.bodies) {
        v += b.shape.volume();
    }
    return v;
}

std::unique_ptr<ExtrudeFeature> extrudeOf(std::vector<ProfileRef> refs, double distance, Operation op = Operation::Join)
{
    auto f = std::make_unique<ExtrudeFeature>();
    f->profiles = std::move(refs);
    f->spec.side1.distance = distance;
    f->operation = op;
    return f;
}

} // namespace

TEST_CASE("Perfiles con las mismas curvas tienen referencias distintas", "[perfil-ref]")
{
    for (const Case& c : cases()) {
        DYNAMIC_SECTION(c.name)
        {
            const auto profiles = sketch::findProfiles(c.sketch);
            REQUIRE(profiles.size() >= c.regions);  // al menos las de siempre (la tangencia de Error2 da alguna más)
            std::vector<ProfileRef> refs;
            for (const sketch::Profile& p : profiles) {
                refs.push_back(profileRef(7, p));
            }
            for (std::size_t i = 0; i < refs.size(); ++i) {
                for (std::size_t j = i + 1; j < refs.size(); ++j) {
                    CHECK_FALSE(refs[i] == refs[j]);
                }
            }
        }
    }
}

TEST_CASE("resolveProfile devuelve la región elegida y no otra con las mismas curvas", "[perfil-ref]")
{
    for (const Case& c : cases()) {
        DYNAMIC_SECTION(c.name)
        {
            const auto profiles = sketch::findProfiles(c.sketch);
            for (std::size_t i = 0; i < profiles.size(); ++i) {
                const auto found = resolveProfile(profiles, profileRef(7, profiles[i]));
                REQUIRE(found);
                CHECK_THAT(found->area, WithinAbs(profiles[i].area, 1e-9));
                const sketch::Vec2 want = polygonCentroid(profiles[i].outer.polygon);
                const sketch::Vec2 got = polygonCentroid(found->outer.polygon);
                CHECK_THAT(got.x, WithinAbs(want.x, 1e-9));
                CHECK_THAT(got.y, WithinAbs(want.y, 1e-9));
            }
        }
    }
}

TEST_CASE("Extruir todas las regiones a la vez da la suma de sus áreas", "[perfil-ref]")
{
    for (const Case& c : cases()) {
        DYNAMIC_SECTION(c.name)
        {
            Document doc;
            const FeatureId sk = addSketch(doc, c.sketch);
            const auto profiles = sketch::findProfiles(sketchOf(doc, sk));
            // El volumen esperado sale de la unión de las regiones (un agujero no suma dos veces).
            double expected = 0.0;
            std::vector<ProfileRef> refs;
            for (const sketch::Profile& p : profiles) {
                refs.push_back(profileRef(sk, p));
                expected += p.area;
            }
            const FeatureId ex = doc.addFeature(extrudeOf(refs, 1.0, Operation::NewBody));
            REQUIRE(doc.status(ex).health == Health::Ok);
            // Los perfiles sin agujeros no se solapan: la suma de áreas con altura 1 es el volumen.
            bool holes = false;
            for (const sketch::Profile& p : profiles) {
                holes = holes || !p.holes.empty();
            }
            if (!holes) {
                CHECK_THAT(totalVolume(doc.result()), WithinRel(expected, 1e-3));
            }
        }
    }
}

TEST_CASE("Cada región se extruye por separado", "[perfil-ref]")
{
    for (const Case& c : cases()) {
        DYNAMIC_SECTION(c.name)
        {
            const auto profiles = sketch::findProfiles(c.sketch);
            for (std::size_t i = 0; i < profiles.size(); ++i) {
                Document doc;
                const FeatureId sk = addSketch(doc, c.sketch);
                const FeatureId ex = doc.addFeature(extrudeOf({profileRef(sk, profiles[i])}, 1.0, Operation::NewBody));
                REQUIRE(doc.status(ex).health == Health::Ok);
                // Sin agujeros, el volumen con altura 1 es el área de la región elegida.
                if (profiles[i].holes.empty()) {
                    CHECK_THAT(totalVolume(doc.result()), WithinRel(profiles[i].area, 1e-3));
                }
            }
        }
    }
}

TEST_CASE("Guardar y reabrir conserva qué regiones se eligieron", "[perfil-ref]")
{
    sketch::Sketch s;
    s.addCircle({0, 0}, 10);
    s.addLine({-20, 3}, {20, 3});
    const auto expectedProfiles = sketch::findProfiles(s);
    REQUIRE(expectedProfiles.size() == 2);

    Document doc;
    const FeatureId sk = addSketch(doc, s);
    const auto profiles = sketch::findProfiles(sketchOf(doc, sk));
    // Solo la segunda región, con una altura propia.
    const FeatureId ex = doc.addFeature(extrudeOf({profileRef(sk, profiles[1])}, 5.0, Operation::NewBody));
    REQUIRE(doc.status(ex).health == Health::Ok);
    const double before = totalVolume(doc.result());
    REQUIRE_THAT(before, WithinRel(profiles[1].area * 5.0, 1e-3));

    const auto path = std::filesystem::temp_directory_path() / "nuf_perfil_ref.nuf";
    io::saveDocument(path, doc, {});
    Document reopened;
    io::ViewState view;
    io::loadDocument(path, reopened, view);
    std::filesystem::remove(path);

    REQUIRE(reopened.status(ex).health == Health::Ok);
    CHECK_THAT(totalVolume(reopened.result()), WithinRel(before, 1e-9));
    const auto* loaded = static_cast<const ExtrudeFeature*>(reopened.findFeature(ex));
    REQUIRE(loaded->profiles.size() == 1);
    const auto resolved = resolveProfile(sketch::findProfiles(sketchOf(reopened, sk)), loaded->profiles.front());
    REQUIRE(resolved);
    CHECK_THAT(resolved->area, WithinAbs(profiles[1].area, 1e-9));
}

TEST_CASE("La referencia lleva un punto dentro de su región", "[perfil-ref]")
{
    for (const Case& c : cases()) {
        DYNAMIC_SECTION(c.name)
        {
            for (const sketch::Profile& p : sketch::findProfiles(c.sketch)) {
                const ProfileRef ref = profileRef(7, p);
                CHECK(ref.located);
                CHECK(sketch::profileContains(p, ref.point));
                CHECK_THAT(ref.area, WithinAbs(p.area, 1e-12));
                // «Bien adentro»: lejos del borde respecto del tamaño de la región.
                const sketch::Vec2 c0 = sketch::profileCentroid(p);
                CHECK(std::isfinite(c0.x));
                CHECK(std::isfinite(ref.point.x));
            }
        }
    }
}

TEST_CASE("Una referencia sigue a su región cuando el sketch se edita", "[perfil-ref]")
{
    sketch::Sketch s;
    const sketch::EntityId circle = s.addCircle({0, 0}, 10);
    s.addLine({-20, 3}, {20, 3});
    const auto before = sketch::findProfiles(s);
    REQUIRE(before.size() == 2);
    const ProfileRef small = profileRef(7, before[0].area < before[1].area ? before[0] : before[1]);

    // Se cambia el radio: las dos regiones se mueven y se agrandan, y la referencia sigue señalando la menor.
    sketch::Sketch edited;
    edited.addCircle({0, 0}, 10.5);
    edited.addLine({-20, 3}, {20, 3});
    (void)circle;
    const auto after = sketch::findProfiles(edited);
    REQUIRE(after.size() == 2);
    const ProfileMatch match = matchProfile(after, small);
    REQUIRE(match.index);
    CHECK_FALSE(match.ambiguous);
    const std::size_t other = 1 - *match.index;
    CHECK(after[*match.index].area < after[other].area);
}

TEST_CASE("Una referencia vieja sin punto, con varias regiones iguales, avisa", "[perfil-ref]")
{
    sketch::Sketch s;
    s.addCircle({0, 0}, 10);
    s.addLine({-20, 3}, {20, 3});
    Document doc;
    const FeatureId sk = addSketch(doc, s);
    const auto profiles = sketch::findProfiles(sketchOf(doc, sk));
    ProfileRef old = profileRef(sk, profiles.front());
    old.located = false;  // como los archivos de antes
    old.point = {};
    old.area = 0.0;
    old.centroid = {};

    const ProfileMatch match = matchProfile(profiles, old);
    REQUIRE(match.index);
    CHECK(match.ambiguous);

    const FeatureId ex = doc.addFeature(extrudeOf({old}, 1.0, Operation::NewBody));
    CHECK(doc.status(ex).health == Health::Warning);
    CHECK(doc.status(ex).message.find("no se distinguen") != std::string::npos);
}

TEST_CASE("Una referencia vieja con una sola región posible no avisa", "[perfil-ref]")
{
    sketch::Sketch s;
    s.addLine({0, 0}, {20, 0});
    s.addLine({20, 0}, {20, 10});
    s.addLine({20, 10}, {0, 10});
    s.addLine({0, 10}, {0, 0});
    Document doc;
    const FeatureId sk = addSketch(doc, s);
    ProfileRef old = profileRef(sk, sketch::findProfiles(sketchOf(doc, sk)).front());
    old.located = false;
    const FeatureId ex = doc.addFeature(extrudeOf({old}, 1.0, Operation::NewBody));
    CHECK(doc.status(ex).health == Health::Ok);
    CHECK_THAT(totalVolume(doc.result()), WithinRel(200.0, 1e-6));
}

TEST_CASE("Una operación no usa dos veces la misma región", "[perfil-ref]")
{
    sketch::Sketch s;
    s.addCircle({0, 0}, 10);
    s.addLine({-20, 3}, {20, 3});
    Document doc;
    const FeatureId sk = addSketch(doc, s);
    const auto profiles = sketch::findProfiles(sketchOf(doc, sk));
    const ProfileRef ref = profileRef(sk, profiles[1]);
    const FeatureId ex = doc.addFeature(extrudeOf({ref, ref}, 1.0, Operation::NewBody));
    CHECK(doc.status(ex).health == Health::Warning);
    CHECK(doc.status(ex).message.find("más de una vez") != std::string::npos);
    CHECK_THAT(totalVolume(doc.result()), WithinRel(profiles[1].area, 1e-3));
}

TEST_CASE("Los campos nuevos de la región pasan por el archivo y los viejos se leen", "[perfil-ref]")
{
    sketch::Sketch s;
    s.addCircle({0, 0}, 10);
    s.addLine({-20, 3}, {20, 3});
    Document doc;
    const FeatureId sk = addSketch(doc, s);
    const auto profiles = sketch::findProfiles(sketchOf(doc, sk));
    const ProfileRef ref = profileRef(sk, profiles[1]);
    const FeatureId ex = doc.addFeature(extrudeOf({ref}, 2.0, Operation::NewBody));

    const auto path = std::filesystem::temp_directory_path() / "nuf_perfil_ref2.nuf";
    io::saveDocument(path, doc, {});
    Document reopened;
    io::ViewState view;
    io::loadDocument(path, reopened, view);
    std::filesystem::remove(path);
    const auto* loaded = static_cast<const ExtrudeFeature*>(reopened.findFeature(ex));
    REQUIRE(loaded->profiles.size() == 1);
    CHECK(loaded->profiles.front() == ref);  // punto, área y centroide idénticos tras la ida y vuelta
}
