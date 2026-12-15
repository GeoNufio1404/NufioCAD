// Tutorial de mecanismos (docs/tutorial/13…): repite con el motor real los pasos de cada ejercicio para comprobar que
// lo que dicen las hojas se puede hacer de verdad (uniones, enlaces, interferencias, generadores).

#include <nuf/document/Document.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/document/Generators.hpp>
#include <nuf/document/Interference.hpp>
#include <nuf/sketch/Solver.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <cstdio>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

using namespace nuf;
using namespace nuf::document;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kDeg = kPi / 180.0;

FeatureId box(Document& doc, double x, double y, double z, double w, double d, double h, Operation op = Operation::NewBody,
              OriginPlane plane = OriginPlane::XY)
{
    auto f = std::make_unique<BoxFeature>();
    f->base.origin = plane;
    f->x = x;
    f->y = y;
    f->z = z;
    f->width = w;
    f->depth = d;
    f->height = h;
    f->operation = op;
    return doc.addFeature(std::move(f));
}

FeatureId cyl(Document& doc, double x, double y, double z, double diameter, double height, Operation op = Operation::NewBody,
              OriginPlane plane = OriginPlane::XY)
{
    auto f = std::make_unique<CylinderFeature>();
    f->base.origin = plane;
    f->x = x;
    f->y = y;
    f->z = z;
    f->diameter = diameter;
    f->height = height;
    f->operation = op;
    return doc.addFeature(std::move(f));
}

std::unique_ptr<SketchFeature> sketchOn(sketch::Sketch s, OriginPlane plane)
{
    SketchAttachment at;
    at.origin = plane;
    return std::make_unique<SketchFeature>(std::move(s), at);
}

// Un polígono cerrado con las coordenadas del sketch (como se teclean con Línea).
sketch::Sketch polygon(const std::vector<sketch::Vec2>& points)
{
    sketch::Sketch s;
    for (std::size_t i = 0; i < points.size(); ++i) {
        s.addLine(points[i], points[(i + 1) % points.size()]);
    }
    return s;
}

// Sketch + extrusión de todos sus perfiles.
FeatureId extrudePolygon(Document& doc, const std::vector<sketch::Vec2>& points, OriginPlane plane, double distance,
                         Operation op = Operation::NewBody)
{
    const FeatureId sk = doc.addFeature(sketchOn(polygon(points), plane));
    auto f = std::make_unique<ExtrudeFeature>();
    const auto* feature = static_cast<const SketchFeature*>(doc.findFeature(sk));
    for (const sketch::Profile& p : sketch::findProfiles(feature->sketch())) {
        f->profiles.push_back(profileRef(sk, p));
    }
    f->spec.side1.distance = distance;
    f->operation = op;
    return doc.addFeature(std::move(f));
}

void requireHealthy(const Document& doc)
{
    for (std::size_t i = 0; i < doc.featureCount(); ++i) {
        INFO(doc.feature(i).name() << ": " << doc.status(doc.feature(i).id()).message);
        REQUIRE(doc.status(doc.feature(i).id()).health != Health::Error);
    }
}

void fix(Document& doc, const std::string& key)
{
    auto info = doc.bodyInfo();
    info[key].fixed = true;
    doc.setBodyInfo(info);
}

Body bodyWith(const Document& doc, const std::function<bool(const geometry::Box&)>& where)
{
    for (const Body& b : doc.result().bodies) {
        if (where(b.shape.bounds())) {
            return b;
        }
    }
    FAIL("no hay un cuerpo con esa forma");
    return doc.result().bodies.front();
}

// La cara cilíndrica (maciza o agujero) de un radio dado.
geometry::ElementRef roundFace(const geometry::Shape& shape, double radius, std::optional<bool> hole = std::nullopt)
{
    for (int i = 0; i < shape.faceCount(); ++i) {
        if (const auto info = shape.cylinderFace(i); info && std::abs(info->radius - radius) < 1e-6 && (!hole || info->hole == *hole)) {
            return shape.faceRef(i);
        }
    }
    FAIL("no hay una cara cilíndrica de ese radio");
    return {};
}

// La cara plana de normal dada («z» = +1/−1 en Z, etc.) que cae en el punto dado (a media cara basta con la altura).
geometry::ElementRef planeFace(const geometry::Shape& shape, const sketch::Vec3& normal, const std::function<bool(const sketch::Vec3&)>& centerOk)
{
    for (int i = 0; i < shape.faceCount(); ++i) {
        const auto plane = shape.facePlane(i);
        if (!plane) {
            continue;
        }
        const double dot = plane->normal.x * normal.x + plane->normal.y * normal.y + plane->normal.z * normal.z;
        if (dot > 0.99 && centerOk(shape.faceCenter(i))) {
            return shape.faceRef(i);
        }
    }
    FAIL("no hay esa cara plana");
    return {};
}

FeatureId joint(Document& doc, JointType type, const geometry::ElementRef& fixedFace, const geometry::ElementRef& movingFace,
                double offset = 0.0, double angle = 0.0, double slide = 0.0)
{
    auto j = std::make_unique<JointFeature>();
    j->type = type;
    j->fixedFace = fixedFace;
    j->movingFace = movingFace;
    j->offset = offset;
    j->angle = angle;
    j->slide = slide;
    return doc.addFeature(std::move(j));
}

void setJoint(Document& doc, FeatureId id, const std::function<void(JointFeature&)>& change)
{
    auto copy = std::unique_ptr<Feature>(doc.findFeature(id)->clone());
    change(static_cast<JointFeature&>(*copy));
    doc.replaceFeature(id, std::move(copy));
}


std::string boxText(const geometry::Box& b)
{
    char text[160];
    std::snprintf(text, sizeof text, "x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f", b.min.x, b.max.x, b.min.y, b.max.y, b.min.z, b.max.z);
    return text;
}

std::string interferenceText(const std::vector<InterferencePair>& pairs)
{
    std::string text;
    for (const auto& p : pairs) {
        char line[300];
        std::snprintf(line, sizeof line, " [%s x %s: %.3f mm3 en %s]", p.firstName.c_str(), p.secondName.c_str(), p.volume,
                      boxText(p.shape.bounds()).c_str());
        text += line;
    }
    return text;
}

} // namespace

// --- Ejercicio 13: bisagra con pasador ---------------------------------------------------------------------------------

namespace {

// Las dos hojas con sus nudillos, el agujero del pasador y el pasador como cuerpo aparte (fijo).
struct Hinge {
    Document doc;
    std::string pin, a, b;
};

void buildHinge(Hinge& h)
{
    Document& doc = h.doc;
    box(doc, -30, -1.5, 0, 25, 3, 40);                    // placa A
    cyl(doc, 0, 0, 0, 8, 12, Operation::Join);            // nudillo de abajo de A
    cyl(doc, 0, 0, 28, 8, 12, Operation::Join);           // nudillo de arriba de A
    box(doc, -5, -1.5, 0, 5, 3, 12, Operation::Join);     // almas de A
    box(doc, -5, -1.5, 28, 5, 3, 12, Operation::Join);
    box(doc, 5, -1.5, 0, 25, 3, 40);                      // placa B
    cyl(doc, 0, 0, 12.4, 8, 15.2, Operation::Join);       // nudillo de B
    box(doc, 0, -1.5, 12.4, 5, 3, 15.2, Operation::Join); // alma de B
    cyl(doc, 0, 0, -1, 3.4, 42, Operation::Cut);          // agujero del pasador (corta los dos cuerpos)
    cyl(doc, 0, 0, -1, 3.0, 42);                          // el pasador, aparte
}

} // namespace

TEST_CASE("Tutorial 13: la bisagra se arma, gira con límite y no se pisa", "[tutorial][t13]")
{
    Hinge h;
    buildHinge(h);
    Document& doc = h.doc;
    requireHealthy(doc);
    for (const Body& x : doc.result().bodies) {
        std::printf("T13 cuerpo %s (%s): %s  vol %.1f\n", x.key.c_str(), x.name.c_str(), boxText(x.shape.bounds()).c_str(), x.shape.volume());
    }
    REQUIRE(doc.result().bodies.size() == 3);
    const Body a = bodyWith(doc, [](const geometry::Box& b) { return b.min.x < -25; });
    const Body b = bodyWith(doc, [](const geometry::Box& bb) { return bb.max.x > 25; });
    const Body pin = bodyWith(doc, [](const geometry::Box& bb) { return bb.max.x - bb.min.x < 4; });
    const std::string keyA = a.key, keyB = b.key, keyPin = pin.key;
    {
        const auto before = findInterferences(doc.result());
        std::printf("T13 antes de unir:%s\n", interferenceText(before).c_str());
    }
    CHECK_THAT(a.shape.bounds().max.x, WithinAbs(4.0, 1e-6));
    CHECK_THAT(b.shape.bounds().min.x, WithinAbs(-4.0, 1e-6));
    const double volumeB = b.shape.volume();
    fix(doc, keyA);
    fix(doc, keyPin);

    // Unión giratoria entre la cara cilíndrica del pasador y el agujero del nudillo de B.
    const auto pinFace = roundFace(bodyWith(doc, [](const geometry::Box& bb) { return bb.max.x - bb.min.x < 4; }).shape, 1.5);
    const auto holeFace = roundFace(bodyWith(doc, [](const geometry::Box& bb) { return bb.max.x > 25; }).shape, 4.0, false);
    const FeatureId id = joint(doc, JointType::Revolute, pinFace, holeFace);
    REQUIRE(doc.status(id).health == Health::Ok);
    setJoint(doc, id, [](JointFeature& j) {
        j.limitAngle = true;
        j.angleMin = 0.0;
        j.angleMax = 110.0 * kDeg;
    });
    requireHealthy(doc);
    const auto afterJoint = [&](const char* key) -> const Body& {
        for (const Body& x : doc.result().bodies) {
            if (x.key == key) {
                return x;
            }
        }
        FAIL("falta el cuerpo");
        return doc.result().bodies.front();
    };
    for (const Body& x : doc.result().bodies) {
        std::printf("T13 tras la unión %s (%s): %s  vol %.1f\n", x.key.c_str(), x.name.c_str(), boxText(x.shape.bounds()).c_str(), x.shape.volume());
    }
    // Al unirla, B no se mueve (el pasador y el agujero comparten el centro de altura).
    CHECK_THAT(afterJoint(keyB.c_str()).shape.bounds().min.x, WithinAbs(-4.0, 1e-6));
    CHECK_THAT(afterJoint(keyB.c_str()).shape.bounds().min.z, WithinAbs(0.0, 1e-6));
    CHECK_THAT(afterJoint(keyB.c_str()).shape.volume(), WithinAbs(volumeB, 1e-3));
    const auto rest = findInterferences(doc.result());
    INFO(interferenceText(rest));
    CHECK(rest.empty());

    // A 100° la placa de B ya no está sobre +X.
    setJoint(doc, id, [](JointFeature& j) { j.angle = 100.0 * kDeg; });
    const geometry::Box open = afterJoint(keyB.c_str()).shape.bounds();
    char text[200];
    std::snprintf(text, sizeof text, "B a 100°: x %.2f..%.2f  y %.2f..%.2f  z %.2f..%.2f", open.min.x, open.max.x, open.min.y,
                  open.max.y, open.min.z, open.max.z);
    INFO(text);
    CHECK(open.max.x < 10.0);
    CHECK(open.max.y > 25.0);  // hacia +Y (detrás), para el sentido positivo del giro
    const auto openPairs = findInterferences(doc.result());
    INFO(interferenceText(openPairs));
    CHECK(openPairs.empty());

    // Pedir 180° se queda en el tope de 110° y avisa.
    setJoint(doc, id, [](JointFeature& j) { j.angle = 180.0 * kDeg; });
    CHECK(doc.status(id).health == Health::Warning);
    const geometry::Box stop = afterJoint(keyB.c_str()).shape.bounds();
    CHECK(stop.max.y < open.max.y + 1.0);  // 110° apenas pasa de 100°: la placa sigue hacia +Y
}

// --- Ejercicio 14: corredera de cola de milano -------------------------------------------------------------------------

TEST_CASE("Tutorial 14: el carro desliza por el riel sin pisarlo", "[tutorial][t14]")
{
    Document doc;
    // El riel: perfil en YZ desde el centro de la base, extruido 80 a lo largo de X.
    extrudePolygon(doc, {{15, 0}, {15, 6}, {5, 6}, {9.62, 14}, {-9.62, 14}, {-5, 6}, {-15, 6}, {-15, 0}}, OriginPlane::YZ, 80);
    // El carro: la ranura es la cola agrandada, dibujado desde la esquina de abajo a la izquierda de la ranura.
    extrudePolygon(doc,
                   {{0, 0}, {-4.62, 8.0}, {15.58, 8.0}, {10.96, 0}, {19.48, 0}, {19.48, 15.7}, {-8.52, 15.7}, {-8.52, 0}},
                   OriginPlane::YZ, 40);
    requireHealthy(doc);
    REQUIRE(doc.result().bodies.size() == 2);
    const Body& rail = doc.result().bodies[0];
    const Body& carriage = doc.result().bodies[1];
    const std::string railKey = rail.key;
    const std::string carriageKey = carriage.key;
    CHECK_THAT(rail.shape.bounds().max.x, WithinAbs(80.0, 1e-6));
    CHECK_THAT(rail.shape.bounds().max.z, WithinAbs(14.0, 1e-6));
    fix(doc, railKey);

    const auto top = planeFace(doc.result().bodies[0].shape, {0, 0, 1}, [](const sketch::Vec3& c) { return std::abs(c.z - 14.0) < 1e-6; });
    // El techo de la ranura del carro: la cara que mira hacia abajo, a 8 mm sobre su base.
    const auto ceiling = planeFace(doc.result().bodies[1].shape, {0, 0, -1}, [](const sketch::Vec3& c) { return std::abs(c.z - 8.0) < 1e-6; });
    const FeatureId id = joint(doc, JointType::Slider, top, ceiling, 0.3, 0.0, 0.0);
    REQUIRE(doc.status(id).health == Health::Ok);
    setJoint(doc, id, [](JointFeature& j) {
        j.limitSlide = true;
        j.slideMin = -20.0;
        j.slideMax = 20.0;
    });
    requireHealthy(doc);
    const auto carriageBox = [&]() {
        for (const Body& x : doc.result().bodies) {
            if (x.key == carriageKey) {
                return x.shape.bounds();
            }
        }
        return geometry::Box{};
    };
    char text[200];
    geometry::Box c = carriageBox();
    std::snprintf(text, sizeof text, "carro: x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f", c.min.x, c.max.x, c.min.y, c.max.y, c.min.z, c.max.z);
    INFO(text);
    CHECK_THAT((c.min.x + c.max.x) / 2.0, WithinAbs(40.0, 1e-6));  // centrado sobre el riel
    CHECK_THAT((c.min.y + c.max.y) / 2.0, WithinAbs(0.0, 1e-6));
    CHECK_THAT(c.min.z, WithinAbs(6.3, 1e-6));
    for (const double slide : {0.0, -20.0, 20.0, 35.0}) {
        setJoint(doc, id, [&](JointFeature& j) { j.slide = slide; });
        const auto pairs = findInterferences(doc.result());
        INFO("desplazamiento " << slide << interferenceText(pairs));
        CHECK(pairs.empty());
        c = carriageBox();
        const double expected = std::clamp(slide, -20.0, 20.0);
        CHECK_THAT((c.min.x + c.max.x) / 2.0, WithinAbs(40.0 + expected, 1e-6));
    }
}

// --- Utilidades para los generadores de engranajes ---------------------------------------------------------------------

namespace {

Body bodyNamed(const Document& doc, const std::string& name)
{
    for (const Body& b : doc.result().bodies) {
        if (b.name == name) {
            return b;
        }
    }
    FAIL("no hay un cuerpo llamado " << name);
    return doc.result().bodies.front();
}

// La cara cilíndrica de un radio dado cuyo eje pasa por (x, y).
geometry::ElementRef roundFaceAt(const geometry::Shape& shape, double radius, bool hole, double x, double y)
{
    for (int i = 0; i < shape.faceCount(); ++i) {
        const auto info = shape.cylinderFace(i);
        if (!info || std::abs(info->radius - radius) > 1e-6 || info->hole != hole) {
            continue;
        }
        const auto frame = shape.faceFrame(i);
        if (frame && std::abs(frame->origin.x - x) < 1e-3 && std::abs(frame->origin.y - y) < 1e-3) {
            return shape.faceRef(i);
        }
    }
    std::string found;
    for (int i = 0; i < shape.faceCount(); ++i) {
        if (const auto info = shape.cylinderFace(i)) {
            const auto frame = shape.faceFrame(i);
            char line[200];
            std::snprintf(line, sizeof line, " [r %.2f %s en (%.2f, %.2f, %.2f)]", info->radius, info->hole ? "agujero" : "macizo",
                          frame ? frame->origin.x : 0.0, frame ? frame->origin.y : 0.0, frame ? frame->origin.z : 0.0);
            found += line;
        }
    }
    FAIL("no hay una cara cilíndrica de radio " << radius << " en (" << x << ", " << y << "). Hay:" << found);
    return {};
}

FeatureId link(Document& doc, const std::vector<std::pair<FeatureId, double>>& members, double position = 0.0)
{
    auto l = std::make_unique<MotionLinkFeature>();
    for (const auto& [id, ratio] : members) {
        l->members.push_back({id, ratio});
    }
    l->position = position;
    return doc.addFeature(std::move(l));
}

void setLink(Document& doc, FeatureId id, double position)
{
    auto copy = std::unique_ptr<Feature>(doc.findFeature(id)->clone());
    static_cast<MotionLinkFeature&>(*copy).position = position;
    doc.replaceFeature(id, std::move(copy));
}


} // namespace

// --- Ejercicio 15: par de engranajes -----------------------------------------------------------------------------------

TEST_CASE("Tutorial 15: dos ruedas sobre sus ejes, unidas por un enlace 1 : −0,5", "[tutorial][t15]")
{
    const Generator* generator = findGenerator("par-engranajes");
    REQUIRE(generator != nullptr);
    Document doc;
    applyRecipe(doc, generator->make(generator->defaults(), ""));
    requireHealthy(doc);
    const double d = 2.0 * (12.0 + 24.0) / 2.0 + 0.15;  // módulo 2: distancia entre ejes
    // La base y los dos ejes (Ø4,6 para el agujero de Ø5): la base arriba a Z = −2 y los ejes salen de ella hasta Z = 10, así que la
    // parte que se ve de cada eje (de −2 a 10) tiene su centro a Z = 4, el de la rueda (0 a 8).
    box(doc, -25, -25, -4, 85, 50, 2);
    cyl(doc, 0, 0, -3, 4.6, 13, Operation::Join);
    cyl(doc, d, 0, -3, 4.6, 13, Operation::Join);
    requireHealthy(doc);
    const Body base = bodyWith(doc, [](const geometry::Box& b) { return b.max.x - b.min.x > 80; });
    fix(doc, base.key);
    const Body g1 = bodyNamed(doc, "Engranaje 1");
    const Body g2 = bodyNamed(doc, "Engranaje 2");
    const geometry::Box g1Before = g1.shape.bounds(), g2Before = g2.shape.bounds();
    const FeatureId j1 = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, 0, 0), roundFaceAt(g1.shape, 2.5, true, 0, 0));
    const FeatureId j2 = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, d, 0), roundFaceAt(g2.shape, 2.5, true, d, 0));
    requireHealthy(doc);
    const FeatureId l = link(doc, {{j1, 1.0}, {j2, -0.5}});
    requireHealthy(doc);
    // Las uniones no mueven las ruedas de su sitio.
    const geometry::Box g1After = bodyNamed(doc, "Engranaje 1").shape.bounds();
    INFO(boxText(g1Before) << " -> " << boxText(g1After));
    CHECK_THAT(g1After.min.z, WithinAbs(g1Before.min.z, 1e-6));
    CHECK_THAT(g1After.max.x, WithinAbs(g1Before.max.x, 1e-3));
    const geometry::Box g2After = bodyNamed(doc, "Engranaje 2").shape.bounds();
    CHECK_THAT(g2After.min.z, WithinAbs(g2Before.min.z, 1e-6));
    CHECK_THAT(g2After.max.x, WithinAbs(g2Before.max.x, 1e-3));
    const auto rest = findInterferences(doc.result(), 0.5);
    INFO(interferenceText(rest));
    CHECK(rest.empty());
    int checked = 0;
    const auto along = findInterferencesAlong(doc, l, 90.0 * kDeg, 9, &checked, 0.5);
    INFO(interferenceText(along));
    CHECK(along.empty());
    CHECK(checked == 10);
}

// --- Ejercicio 16: cremallera y piñón ----------------------------------------------------------------------------------

TEST_CASE("Tutorial 16: la cremallera corre por su guía al girar la rueda", "[tutorial][t16]")
{
    const Generator* generator = findGenerator("cremallera");
    REQUIRE(generator != nullptr);
    Document doc;
    applyRecipe(doc, generator->make(generator->defaults(), ""));
    requireHealthy(doc);
    const Body rack0 = bodyNamed(doc, "Cremallera");
    const geometry::Box rackBox = rack0.shape.bounds();
    INFO("cremallera " << boxText(rackBox));
    // Base con el eje de la rueda (Ø4,6), y la guía bajo la cremallera, centrada en ella y con 0,4 de aire.
    box(doc, -50, -45, -4, 100, 60, 2);
    cyl(doc, 0, 0, -3, 4.6, 13, Operation::Join);
    // La guía: una barra más larga que la cremallera, debajo de ella (cara de arriba a 0,4 de la parte de abajo de la barra).
    const double guideTop = rackBox.min.y - 0.4;
    box(doc, -50, guideTop - 4, -2, 100, 4, 12, Operation::Join);
    requireHealthy(doc);
    const Body base = bodyWith(doc, [](const geometry::Box& b) { return b.max.x - b.min.x > 90; });
    fix(doc, base.key);
    const Body wheel = bodyNamed(doc, "Rueda");
    const Body rack = bodyNamed(doc, "Cremallera");
    const auto guideFace = planeFace(base.shape, {0, 1, 0}, [&](const sketch::Vec3& c) { return std::abs(c.y - guideTop) < 1e-6; });
    const auto rackBottom = planeFace(rack.shape, {0, -1, 0}, [&](const sketch::Vec3& c) { return std::abs(c.y - rackBox.min.y) < 1e-6; });
    const FeatureId spin = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, 0, 0), roundFaceAt(wheel.shape, 2.5, true, 0, 0));
    const FeatureId slide = joint(doc, JointType::Slider, guideFace, rackBottom, 0.4);
    requireHealthy(doc);
    const geometry::Box rackAfter = bodyNamed(doc, "Cremallera").shape.bounds();
    INFO("cremallera tras unir " << boxText(rackAfter));
    CHECK_THAT(rackAfter.min.y, WithinAbs(rackBox.min.y, 1e-6));
    CHECK_THAT(rackAfter.min.x, WithinAbs(rackBox.min.x, 1e-3));
    CHECK(findInterferences(doc.result(), 0.5).empty());
    // La rueda gira +θ (antihorario): la parte de abajo va hacia +X, así que la barra tiene que ir a +X. El desplazamiento positivo
    // de una unión deslizante va por el eje X de la cara fija, y en la cara de arriba de la guía (normal +Y) ese eje es −X: razón −20.
    const double rp = 20.0;
    const FeatureId l = link(doc, {{spin, 1.0}, {slide, -rp}}, 90.0 * kDeg);
    requireHealthy(doc);
    const geometry::Box moved = bodyNamed(doc, "Cremallera").shape.bounds();
    INFO("tras 90°: " << boxText(moved));
    CHECK_THAT(moved.min.x - rackBox.min.x, WithinAbs(rp * kPi / 2.0, 1e-3));
    setLink(doc, l, 0.0);
    int checked = 0;
    const auto along = findInterferencesAlong(doc, l, 180.0 * kDeg, 12, &checked, 0.5);
    INFO(interferenceText(along));
    CHECK(along.empty());
}

// --- Utilidades comunes de los ejercicios con ejes -----------------------------------------------------------------------

namespace {

// Una base con ejes fijos que salen de ella (Ø del eje, de Z = 0 hacia arriba lo que dice «top»); la base se funde con ellos.
void addBase(Document& doc, double x, double y, double w, double d, double top, const std::vector<sketch::Vec2>& shafts, double diameter)
{
    box(doc, x, y, -4, w, d, 2);
    for (const auto& s : shafts) {
        cyl(doc, s.x, s.y, -3, diameter, top + 3.0, Operation::Join);
    }
}

} // namespace

// --- Ejercicio 17: trinquete y gatillo ---------------------------------------------------------------------------------

TEST_CASE("Tutorial 17: el trinquete deja pasar un sentido y bloquea el otro", "[tutorial][t17]")
{
    Document doc;
    // La rueda: un disco de Ø50, su agujero y 12 huecos con el mismo dibujo (un patrón circular de la operación de corte).
    cyl(doc, 0, 0, 0, 50, 6);
    cyl(doc, 0, 0, -1, 5, 8, Operation::Cut);
    const FeatureId pocket = extrudePolygon(doc, {{20, 0}, {32, 0}, {22.97, 22.5}}, OriginPlane::XY, 8, Operation::Cut);
    requireHealthy(doc);
    const Body wheelBefore = bodyNamed(doc, "Cilindro 1");
    const double volumeOnePocket = wheelBefore.shape.volume();
    auto pattern = std::make_unique<PatternFeature>();
    pattern->sourceFeature = pocket;
    pattern->layout = PatternLayout::Circular;
    pattern->axis = 2;
    pattern->count = 12;
    pattern->operation = Operation::Cut;
    const FeatureId patternId = doc.addFeature(std::move(pattern));
    INFO(doc.status(patternId).message);
    REQUIRE(doc.status(patternId).health != Health::Error);
    const double volumeTwelve = bodyNamed(doc, "Cilindro 1").shape.volume();
    std::printf("T17 volumen rueda: un hueco %.1f, doce huecos %.1f\n", volumeOnePocket, volumeTwelve);
    CHECK(volumeTwelve < volumeOnePocket - 11 * 100.0);

    // El gatillo: una barra con un agujero de pivote, y su pasador. La punta toca la cara radial del diente (en 0°).
    const sketch::Vec2 pivot{40, 15};
    // Una barra de 3 mm de ancho del pivote (40, 15) a la punta (22.6, 1.6), dibujada como un rectángulo girado.
    const double dx = 22.6 - pivot.x, dy = 1.6 - pivot.y, len = std::hypot(dx, dy);
    const double ux = dx / len, uy = dy / len, nx = -uy * 1.5, ny = ux * 1.5;
    const double ex = 5.0;  // la barra se alarga 5 mm más allá del pivote
    extrudePolygon(doc,
                   {{pivot.x - ux * ex + nx, pivot.y - uy * ex + ny}, {22.6 + nx, 1.6 + ny}, {22.6 - nx, 1.6 - ny}, {pivot.x - ux * ex - nx, pivot.y - uy * ex - ny}},
                   OriginPlane::XY, 6);
    cyl(doc, pivot.x, pivot.y, -1, 5, 8, Operation::Cut);  // agujero del pivote
    addBase(doc, -30, -30, 85, 65, 8.0, {{0, 0}, {pivot.x, pivot.y}}, 4.6);
    requireHealthy(doc);
    for (const Body& x : doc.result().bodies) {
        std::printf("T17 cuerpo %s: %s\n", x.name.c_str(), boxText(x.shape.bounds()).c_str());
    }
    const Body base = bodyWith(doc, [](const geometry::Box& b) { return b.max.x - b.min.x > 80; });
    const Body wheel = bodyWith(doc, [](const geometry::Box& b) { return b.max.x - b.min.x > 49 && b.max.x - b.min.x < 51; });
    const Body pawl = bodyWith(doc, [](const geometry::Box& b) { return b.min.x > 10 && b.max.x < 50 && b.max.x - b.min.x < 35; });
    fix(doc, base.key);
    const FeatureId spin = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, 0, 0), roundFaceAt(wheel.shape, 2.5, true, 0, 0));
    const FeatureId swing = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, pivot.x, pivot.y), roundFaceAt(pawl.shape, 2.5, true, pivot.x, pivot.y));
    requireHealthy(doc);
    const auto pairsAt = [&](double wheelDeg, double pawlDeg) {
        setJoint(doc, spin, [&](JointFeature& j) { j.angle = wheelDeg * kDeg; });
        setJoint(doc, swing, [&](JointFeature& j) { j.angle = pawlDeg * kDeg; });
        return findInterferences(doc.result(), 0.2);
    };
    std::printf("T17 reposo (0,0): %zu pares\n", pairsAt(0, 0).size());
    // Barrido de la rueda en los dos sentidos con el gatillo quieto: uno se bloquea (choca) antes que el otro.
    double blockedCcw = -1, blockedCw = -1;
    for (double a = 0; a <= 40 && (blockedCcw < 0 || blockedCw < 0); a += 0.5) {
        if (blockedCcw < 0 && !pairsAt(a, 0).empty()) {
            blockedCcw = a;
        }
        if (blockedCw < 0 && !pairsAt(-a, 0).empty()) {
            blockedCw = a;
        }
    }
    std::printf("T17 la rueda choca con el gatillo quieto: antihorario %.1f°, horario %.1f°\n", blockedCcw, blockedCw);
    CHECK(blockedCcw >= 0.0);
    // En el sentido libre el gatillo se levanta: para cada giro de la rueda, el ángulo más pequeño del gatillo sin choque.
    for (const double a : {-4.0, -8.0, -12.0, -16.0, -20.0, -24.0, -28.0}) {
        double best = 999;
        for (double g = 0; g <= 40; g += 0.5) {
            if (pairsAt(a, g).empty()) {
                best = g;
                break;
            }
            if (pairsAt(a, -g).empty()) {
                best = -g;
                break;
            }
        }
        std::printf("T17 rueda %.0f°: gatillo libre con %.1f°\n", a, best);
    }
    // Un paso de diente (30°) más allá, el gatillo vuelve a caer en el hueco siguiente sin chocar.
    CHECK(pairsAt(-30, 0).empty());
    CHECK(pairsAt(-60, 0).empty());
    CHECK(blockedCcw >= 0.0);
    CHECK(blockedCcw < 5.0);   // bloquea casi de inmediato
}

// --- Ejercicio 18: leva y seguidor -------------------------------------------------------------------------------------

TEST_CASE("Tutorial 18: la leva excéntrica empuja al seguidor 5·(1 − cos θ)", "[tutorial][t18]")
{
    Document doc;
    // La leva: un disco de Ø40 con su centro a 5 mm del eje (el eje queda en el origen).
    cyl(doc, -5, 0, 0, 40, 6);
    cyl(doc, 0, 0, -1, 5, 8, Operation::Cut);
    // El seguidor: una barra de 30 × 6 que toca la leva en X = 15 (con 0,4 de aire), y su guía fija debajo.
    box(doc, 15.4, -3, 0, 30, 6, 6);
    box(doc, 5.4, -8, -2, 50, 16, 2);  // la guía (centrada en la barra: X de 5,4 a 55,4)
    addBase(doc, -30, -30, 100, 60, 8.0, {{0, 0}}, 4.6);
    requireHealthy(doc);
    const Body cam = bodyNamed(doc, "Cilindro 1");
    const Body follower = bodyNamed(doc, "Caja 1");
    const Body guide = bodyNamed(doc, "Caja 2");
    const Body base = bodyWith(doc, [](const geometry::Box& b) { return b.max.x - b.min.x > 95; });
    fix(doc, base.key);
    fix(doc, guide.key);
    const FeatureId spin = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, 0, 0), roundFaceAt(cam.shape, 2.5, true, 0, 0));
    const auto guideTop = planeFace(guide.shape, {0, 0, 1}, [](const sketch::Vec3& c) { return std::abs(c.z) < 1e-6; });
    const auto followerBottom = planeFace(follower.shape, {0, 0, -1}, [](const sketch::Vec3& c) { return std::abs(c.z) < 1e-6; });
    const FeatureId slide = joint(doc, JointType::Slider, guideTop, followerBottom);
    requireHealthy(doc);
    const geometry::Box f0 = bodyNamed(doc, "Caja 1").shape.bounds();
    INFO("seguidor " << boxText(f0));
    CHECK_THAT(f0.min.x, WithinAbs(15.4, 1e-6));
    for (const double deg : {0.0, 45.0, 90.0, 135.0, 180.0, 225.0, 270.0, 315.0}) {
        const double s = 5.0 * (1.0 - std::cos(deg * kDeg));
        setJoint(doc, spin, [&](JointFeature& j) { j.angle = deg * kDeg; });
        setJoint(doc, slide, [&](JointFeature& j) { j.slide = s; });
        const auto touching = findInterferences(doc.result(), 0.05);
        INFO("θ " << deg << " s " << s << interferenceText(touching));
        CHECK(touching.empty());                       // con 0,4 de aire no se tocan
        setJoint(doc, slide, [&](JointFeature& j) { j.slide = s - 1.0; });
        const auto pushed = findInterferences(doc.result(), 0.05);
        CHECK_FALSE(pushed.empty());                   // 1 mm menos: el seguidor se mete en la leva
    }
}

// --- Ejercicio 19: biela-manivela --------------------------------------------------------------------------------------

TEST_CASE("Tutorial 19: biela-manivela con los ángulos de la tabla", "[tutorial][t19]")
{
    Document doc;
    const double r = 12.0, L = 50.0;
    // La manivela: barra de 24 × 8 × 6 con su agujero de Ø5 en el eje.
    box(doc, -6, -4, 0, 24, 8, 6);
    cyl(doc, 0, 0, -1, 5, 8, Operation::Cut);
    // La biela: barra de 62 × 8 × 4 a Z 6,4–10,4, con agujeros de Ø5 en B = (12, 0) y C = (62, 0). Los agujeros se cortan ANTES de
    // poner los pasadores y el bloque de la corredera, porque un corte atraviesa todo lo que toca.
    box(doc, 6, -4, 8.4, 62, 8, 4);
    cyl(doc, r, 0, 8.2, 5, 5, Operation::Cut);
    cyl(doc, r + L, 0, 8.2, 5, 5, Operation::Cut);
    // Los pasadores de Ø4,6 (de Z = 3 a 10,8: lo que sobresale de la pieza, de 6 a 10,8, tiene su centro a 8,4, el de la biela).
    cyl(doc, r, 0, 3, 4.6, 11.8, Operation::Join);
    // La corredera: bloque de 16 × 10 × 6 con su pasador en C.
    box(doc, 54, -5, 0, 16, 10, 6);
    cyl(doc, r + L, 0, 3, 4.6, 11.8, Operation::Join);
    box(doc, 22, -8, -2, 80, 16, 2);   // guía (centro X = 62)
    addBase(doc, -30, -30, 120, 60, 8.0, {{0, 0}}, 4.6);
    requireHealthy(doc);
    const Body crank = bodyNamed(doc, "Caja 1");
    const Body rod = bodyNamed(doc, "Caja 2");
    const Body slider = bodyNamed(doc, "Caja 3");
    const Body guide = bodyNamed(doc, "Caja 4");
    const Body base = bodyWith(doc, [](const geometry::Box& b) { return b.max.x - b.min.x > 115; });
    for (const Body& x : doc.result().bodies) {
        std::printf("T19 cuerpo %s: %s\n", x.name.c_str(), boxText(x.shape.bounds()).c_str());
    }
    fix(doc, base.key);
    fix(doc, guide.key);
    const FeatureId turn = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, 0, 0), roundFaceAt(crank.shape, 2.5, true, 0, 0));
    const FeatureId elbow = joint(doc, JointType::Revolute, roundFaceAt(crank.shape, 2.3, false, r, 0), roundFaceAt(rod.shape, 2.5, true, r, 0));
    const auto guideTop = planeFace(guide.shape, {0, 0, 1}, [](const sketch::Vec3& c) { return std::abs(c.z) < 1e-6; });
    const auto sliderBottom = planeFace(slider.shape, {0, 0, -1}, [](const sketch::Vec3& c) { return std::abs(c.z) < 1e-6; });
    const FeatureId slide = joint(doc, JointType::Slider, guideTop, sliderBottom);
    requireHealthy(doc);
    CHECK(findInterferences(doc.result(), 0.2).empty());
    for (const double deg : {0.0, 30.0, 60.0, 90.0, 120.0, 150.0, 180.0, 240.0, 300.0}) {
        const double th = deg * kDeg;
        const double phi = -std::asin(r * std::sin(th) / L);
        const double x = r * std::cos(th) + std::sqrt(L * L - r * r * std::sin(th) * std::sin(th));
        setJoint(doc, turn, [&](JointFeature& j) { j.angle = th; });
        setJoint(doc, elbow, [&](JointFeature& j) { j.angle = phi; });
        setJoint(doc, slide, [&](JointFeature& j) { j.slide = x - (r + L); });
        requireHealthy(doc);
        const auto pairs = findInterferences(doc.result(), 0.2);
        INFO("θ " << deg << " φ " << phi / kDeg << " x " << x << interferenceText(pairs));
        CHECK(pairs.empty());
        // Un grado de error en la biela ya no cierra: el pasador de la corredera choca con la biela.
        setJoint(doc, elbow, [&](JointFeature& j) { j.angle = phi + 2.0 * kDeg; });
        CHECK_FALSE(findInterferences(doc.result(), 0.2).empty());
    }
}

// --- Ejercicio 20: tornillo sin fin y rueda ----------------------------------------------------------------------------

namespace {

// La cara cilíndrica de un radio dado cuyo eje pasa por el punto (en 3D).
geometry::ElementRef roundFaceNear(const geometry::Shape& shape, double radius, bool hole, const sketch::Vec3& point, int axis)
{
    for (int i = 0; i < shape.faceCount(); ++i) {
        const auto info = shape.cylinderFace(i);
        if (!info || std::abs(info->radius - radius) > 1e-6 || info->hole != hole) {
            continue;
        }
        const auto frame = shape.faceFrame(i);
        if (!frame) {
            continue;
        }
        // Solo se compara lo que no es la posición a lo largo del eje.
        const double c[3] = {frame->origin.x, frame->origin.y, frame->origin.z};
        const double q[3] = {point.x, point.y, point.z};
        bool same = true;
        for (int k = 0; k < 3; ++k) {
            if (k != axis && std::abs(c[k] - q[k]) > 1e-3) {
                same = false;
            }
        }
        if (same) {
            return shape.faceRef(i);
        }
    }
    FAIL("no hay una cara cilíndrica de radio " << radius << " en ese eje");
    return {};
}

} // namespace

TEST_CASE("Tutorial 20: tornillo sin fin y rueda 30:1 sobre sus ejes", "[tutorial][t20]")
{
    const Generator* generator = findGenerator("tornillo-sin-fin");
    REQUIRE(generator != nullptr);
    Document doc;
    applyRecipe(doc, generator->make(generator->defaults(), ""));
    requireHealthy(doc);
    const Body wheel0 = bodyNamed(doc, "Rueda");
    const Body worm0 = bodyNamed(doc, "Tornillo sin fin");
    const geometry::Box wb = wheel0.shape.bounds(), sb = worm0.shape.bounds();
    std::printf("T20 rueda %s\nT20 tornillo %s\n", boxText(wb).c_str(), boxText(sb).c_str());
    const double xw = (wb.min.x + wb.max.x) / 2.0, yWorm = (sb.min.y + sb.max.y) / 2.0, zWorm = (sb.min.z + sb.max.z) / 2.0;
    const double x0 = sb.min.x, x1 = sb.max.x;
    // El agujero del tornillo (Ø5) a lo largo de su eje (el tornillo no trae agujero): solo lo toca a él.
    cyl(doc, yWorm, zWorm, x0 - 0.5, 5, x1 - x0 + 1.0, Operation::Cut, OriginPlane::YZ);
    // Base con el eje de la rueda (Ø4,6) y dos soportes del eje del tornillo, cada uno con su agujero (cortes acotados en X para
    // que no toquen al tornillo).
    box(doc, -15, yWorm - 12, -12, x1 + 30, 40 - yWorm + 12, 2);   // la base queda por debajo del tornillo (que baja hasta Z = −8)
    cyl(doc, xw, 0, -11, 4.6, 29, Operation::Join);              // el eje de la rueda: de −10 a 18 se ve, con su centro a Z = 4
    box(doc, x0 - 5, yWorm - 6, -10, 4, 12, 22, Operation::Join);          // soporte de la izquierda: X de −5 a −1
    box(doc, x1 + 1, yWorm - 6, -10, 4, 12, 22, Operation::Join);          // soporte de la derecha
    cyl(doc, yWorm, zWorm, x0 - 6, 5, 6, Operation::Cut, OriginPlane::YZ);     // agujero del soporte izquierdo (de x0−6 a x0)
    cyl(doc, yWorm, zWorm, x1 + 0.5, 5, 6, Operation::Cut, OriginPlane::YZ);  // agujero del soporte derecho
    // El eje del tornillo, aparte: Ø4,6, centrado en el tornillo.
    cyl(doc, yWorm, zWorm, x0 - 8, 4.6, x1 - x0 + 16, Operation::NewBody, OriginPlane::YZ);
    requireHealthy(doc);
    for (const Body& x : doc.result().bodies) {
        std::printf("T20 cuerpo %s: %s\n", x.name.c_str(), boxText(x.shape.bounds()).c_str());
    }
    for (const Body& x : doc.result().bodies) {
        for (int i = 0; i < x.shape.faceCount(); ++i) {
            if (const auto info = x.shape.cylinderFace(i)) {
                const auto frame = x.shape.faceFrame(i);
                std::printf("T20   %s cara %d: r %.2f %s en (%.2f, %.2f, %.2f) largo %.2f\n", x.name.c_str(), i, info->radius,
                            info->hole ? "agujero" : "macizo", frame->origin.x, frame->origin.y, frame->origin.z, info->length);
            }
        }
    }
    const Body base = bodyWith(doc, [&](const geometry::Box& b) { return b.min.z > -12.1 && b.min.z < -11.9 && b.max.x - b.min.x > 60; });
    const Body shaft = bodyWith(doc, [&](const geometry::Box& b) { return b.max.x - b.min.x > x1 - x0 + 10 && b.max.z - b.min.z < 5; });
    fix(doc, base.key);
    fix(doc, shaft.key);
    const Body wheel = bodyNamed(doc, "Rueda");
    const Body worm = bodyNamed(doc, "Tornillo sin fin");
    const FeatureId spinWheel = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, xw, 0), roundFaceAt(wheel.shape, 2.5, true, xw, 0));
    const FeatureId spinWorm = joint(doc, JointType::Revolute, roundFaceNear(shaft.shape, 2.3, false, {0, yWorm, zWorm}, 0),
                                     roundFaceNear(worm.shape, 2.5, true, {0, yWorm, zWorm}, 0));
    requireHealthy(doc);
    const geometry::Box wormAfter = bodyNamed(doc, "Tornillo sin fin").shape.bounds();
    INFO("tornillo tras unir " << boxText(wormAfter));
    CHECK_THAT(wormAfter.min.x, WithinAbs(x0, 1e-3));
    const auto rest = findInterferences(doc.result(), 0.5);
    INFO(interferenceText(rest));
    CHECK(rest.empty());
    // Probar los dos signos del enlace en pocas posiciones (el tornillo es lento de comprobar): solo uno puede girar sin chocar.
    for (const double sign : {-1.0, 1.0}) {
        const FeatureId l = link(doc, {{spinWorm, 1.0}, {spinWheel, sign / 30.0}});
        bool anyHit = false;
        for (const double deg : {45.0, 90.0, 180.0}) {
            setLink(doc, l, deg * kDeg);
            const auto hits = findInterferences(doc.result(), 0.5);
            anyHit = anyHit || !hits.empty();
            if (sign < 0) {
                CHECK(hits.empty());   // el signo bueno: la rueda gira sin chocar
            }
            std::printf("T20 razón %+.4f a %.0f°: %zu parejas que se pisan%s\n", sign / 30.0, deg, hits.size(), interferenceText(hits).c_str());
        }
        if (sign > 0) {
            CHECK(anyHit);   // el signo malo: los dientes se pisan
        }
        doc.removeFeature(l);
    }
}

// --- Ejercicio 22: caja con bisagra y clips ----------------------------------------------------------------------------

TEST_CASE("Tutorial 22: la tapa de la caja con bisagra gira sobre un eje de construcción", "[tutorial][t22]")
{
    const Generator* generator = findGenerator("caja-con-tapa");
    REQUIRE(generator != nullptr);
    GeneratorValues values = generator->defaults();
    values["bisagra"] = 1.0;
    values["clips"] = 1.0;
    Document doc;
    applyRecipe(doc, generator->make(values, ""));
    requireHealthy(doc);
    for (const Body& x : doc.result().bodies) {
        std::printf("T22 cuerpo %s (%s): %s\n", x.name.c_str(), x.key.c_str(), boxText(x.shape.bounds()).c_str());
        for (int i = 0; i < x.shape.faceCount(); ++i) {
            if (const auto info = x.shape.cylinderFace(i); info && info->radius < 1.5 && info->hole) {
                const auto frame = x.shape.faceFrame(i);
                std::printf("T22   agujero r %.3f en (%.2f, %.2f, %.2f) largo %.2f dir (%.1f %.1f %.1f)\n", info->radius, frame->origin.x,
                            frame->origin.y, frame->origin.z, info->length, frame->direction.x, frame->direction.y, frame->direction.z);
            }
        }
    }
    CHECK(findInterferences(doc.result(), 0.5).empty());
    // El eje de la bisagra: la recta (Y = 32,5; Z = 36,5) paralela a X, como cruce de dos planos de construcción.
    const double axisY = 32.5, axisZ = 36.5;
    auto planeY = std::make_unique<ConstructionPlaneFeature>();
    planeY->base.origin = OriginPlane::XZ;   // su normal es −Y: con −32,5 el plano queda en Y = +32,5
    planeY->offset = -axisY;
    const FeatureId py = doc.addFeature(std::move(planeY));
    auto planeZ = std::make_unique<ConstructionPlaneFeature>();
    planeZ->base.origin = OriginPlane::XY;
    planeZ->offset = axisZ;
    const FeatureId pz = doc.addFeature(std::move(planeZ));
    auto axis = std::make_unique<ConstructionAxisFeature>();
    axis->first.origin.reset();
    axis->first.reference = py;
    axis->second.origin.reset();
    axis->second.reference = pz;
    const FeatureId axisId = doc.addFeature(std::move(axis));
    requireHealthy(doc);
    const Body lid = bodyNamed(doc, "Tapa");
    for (const double deg : {-20.0, 10.0, 20.0, 30.0, 45.0, 60.0, 100.0, 120.0}) {
        auto move = std::make_unique<MoveFeature>();
        move->body = lid.key;
        move->axisRef = axisId;
        move->angle = deg * kDeg;
        const FeatureId id = doc.addFeature(std::move(move));
        requireHealthy(doc);
        const geometry::Box b = bodyNamed(doc, "Tapa").shape.bounds();
        const auto pairs = findInterferences(doc.result(), 0.5);
        std::printf("T22 tapa girada %+.0f°: %s | %zu parejas%s\n", deg, boxText(b).c_str(), pairs.size(), interferenceText(pairs).c_str());
        if (deg > 0.0) {
            CHECK(pairs.empty());   // al abrir, el labio no roza la pared de atrás en ningún ángulo (antes rozaba entre 5° y 40°)
        }
        if (deg == -20.0) {
            CHECK_FALSE(pairs.empty());   // hacia el otro lado se hunde en la caja
        }
        doc.removeFeature(id);
    }
}

// --- Ejercicio 23: cajón con cremallera y pomo --------------------------------------------------------------------------

TEST_CASE("Tutorial 23: un cajón pegado a la cremallera sale al girar el pomo", "[tutorial][t23]")
{
    const Generator* generator = findGenerator("cremallera");
    REQUIRE(generator != nullptr);
    Document doc;
    applyRecipe(doc, generator->make(generator->defaults(), ""));
    const geometry::Box rackBox = bodyNamed(doc, "Cremallera").shape.bounds();
    // El pomo: un disco de Ø24 con agujero, de Z = 8,4 a 14, sobre la rueda (que va de 0 a 8): se funde con ella (toca su cara de arriba).
    cyl(doc, 0, 0, 8, 24, 6, Operation::Join);
    cyl(doc, 0, 0, -0.5, 5, 15, Operation::Cut);   // el agujero atraviesa rueda y pomo (la rueda del generador no trae agujero)
    // El cajón: un bloque de 60 × 40 al otro lado de la barra, pegado a su base (se funde con la cremallera).
    box(doc, rackBox.min.x, rackBox.min.y - 40, 0, rackBox.max.x - rackBox.min.x, 40, 8, Operation::Join);
    requireHealthy(doc);
    for (const Body& x : doc.result().bodies) {
        std::printf("T23 cuerpo %s: %s\n", x.name.c_str(), boxText(x.shape.bounds()).c_str());
    }
    const double trayBottom = rackBox.min.y - 40;
    // Base, eje (de −2 a 16: su centro, Z = 7, es el del agujero de la rueda con el pomo, de 0 a 14) y guía bajo el cajón.
    box(doc, -50, -90, -4, 100, 110, 2);
    cyl(doc, 0, 0, -3, 4.6, 19, Operation::Join);
    box(doc, -50, trayBottom - 4.4, -2, 100, 4, 12, Operation::NewBody);   // guía, con 0,4 de aire bajo el cajón
    requireHealthy(doc);
    const Body base = bodyWith(doc, [](const geometry::Box& b) { return b.max.x - b.min.x > 95 && b.min.z < -3.9; });
    const Body guide = bodyWith(doc, [](const geometry::Box& b) { return b.min.z > -2.1 && b.min.z < -1.9 && b.max.x - b.min.x > 95; });
    fix(doc, base.key);
    fix(doc, guide.key);
    const Body wheel = bodyNamed(doc, "Rueda");
    const Body rack = bodyNamed(doc, "Cremallera");
    const auto guideFace = planeFace(guide.shape, {0, 1, 0}, [&](const sketch::Vec3& c) { return std::abs(c.y - (trayBottom - 0.4)) < 1e-6; });
    const auto trayBottomFace = planeFace(rack.shape, {0, -1, 0}, [&](const sketch::Vec3& c) { return std::abs(c.y - trayBottom) < 1e-6; });
    const FeatureId spin = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, 0, 0), roundFaceAt(wheel.shape, 2.5, true, 0, 0));
    const FeatureId slide = joint(doc, JointType::Slider, guideFace, trayBottomFace, 0.4);
    requireHealthy(doc);
    const geometry::Box tray0 = bodyNamed(doc, "Cremallera").shape.bounds();
    INFO("cajón: " << boxText(rackBox) << " -> " << boxText(tray0));
    CHECK_THAT(tray0.min.y, WithinAbs(trayBottom, 1e-6));
    CHECK_THAT(tray0.min.x, WithinAbs(rackBox.min.x, 1e-3));
    CHECK_THAT(bodyNamed(doc, "Rueda").shape.bounds().min.z, WithinAbs(0.0, 1e-6));
    const FeatureId l = link(doc, {{spin, 1.0}, {slide, -20.0}});
    int checked = 0;
    const auto along = findInterferencesAlong(doc, l, 270.0 * kDeg, 9, &checked, 0.5);
    INFO(interferenceText(along));
    CHECK(along.empty());
    setLink(doc, l, 180.0 * kDeg);
    CHECK_THAT(bodyNamed(doc, "Cremallera").shape.bounds().min.x - rackBox.min.x, WithinAbs(20.0 * kPi, 1e-3));
}

// --- Ejercicio 24: el corazón del push-push -----------------------------------------------------------------------------
// Las mismas coordenadas (u = lado = Y del dibujo, v = recorrido = X del dibujo) que `docs/tutorial/_generador/pushpush.py`.

namespace {

using UV = std::pair<double, double>;   // (u, v)

const std::vector<UV> kPushContorno = {{-5.75, -1.0}, {-4.06, -1.0}, {5.75, 4.1}, {5.75, 13.4}, {4.1, 13.4},
                                        {-0.6, 11.43}, {-0.6, 13.4}, {-1.88, 13.4}, {-5.75, 11.08}};
const std::vector<UV> kPushCorazon = {{0, 3.6}, {3.0, 6.0}, {2.9, 7.6}, {2.0, 8.6}, {0, 7.0}, {-2.0, 8.6}, {-2.9, 7.6}, {-3.0, 6.0}};
constexpr double kPushTope = 12.4;    // recorrido total del émbolo (centro del pasador)
constexpr double kPushSuelto = -5.0;  // «soltar»: el muelle empuja hasta que el pasador topa con el suelo de la ranura

bool pushInside(UV p, const std::vector<UV>& poly)
{
    bool c = false;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const UV a = poly[i], b = poly[(i + 1) % poly.size()];
        if ((a.second > p.second) != (b.second > p.second) &&
            p.first < (b.first - a.first) * (p.second - a.second) / (b.second - a.second) + a.first) {
            c = !c;
        }
    }
    return c;
}

double pushDist(UV p, const std::vector<UV>& poly)
{
    double best = 1e9;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const UV a = poly[i], b = poly[(i + 1) % poly.size()];
        const double dx = b.first - a.first, dy = b.second - a.second;
        const double t = std::clamp(((p.first - a.first) * dx + (p.second - a.second) * dy) / (dx * dx + dy * dy), 0.0, 1.0);
        best = std::min(best, std::hypot(p.first - a.first - t * dx, p.second - a.second - t * dy));
    }
    return best;
}

// Con una varilla que pivota (largo «arm»), la punta se queda atrás un arco al desviarse de lado; 0 = movimiento recto.
bool pushFree(double u, double v, double r, double arm)
{
    if (arm > 0.0) {
        v += std::sqrt(arm * arm - u * u) - arm;
    }
    return pushInside({u, v}, kPushContorno) && pushDist({u, v}, kPushContorno) >= r - 1e-9 && !pushInside({u, v}, kPushCorazon) &&
           pushDist({u, v}, kPushCorazon) >= r - 1e-9;
}

// El émbolo manda v; el pasador solo se mueve de lado: si su sitio choca, resbala al u libre más cercano (hasta 0,15); si no hay,
// el émbolo se atasca. Devuelve donde se detiene.
UV pushMove(UV pos, double target, double r, double arm)
{
    auto [u, v] = pos;
    const double sg = target > v ? 1.0 : -1.0;
    while (sg > 0 ? v < target - 1e-9 : v > target + 1e-9) {
        const double nv = sg > 0 ? std::min(target, v + 0.02) : std::max(target, v - 0.02);
        if (pushFree(u, nv, r, arm)) {
            v = nv;
            continue;
        }
        bool moved = false;
        for (int i = 1; i <= 15 && !moved; ++i) {
            for (const double s : {-1.0, 1.0}) {
                if (pushFree(u + s * i * 0.01, nv, r, arm)) {
                    u += s * i * 0.01;
                    v = nv;
                    moved = true;
                    break;
                }
            }
        }
        if (!moved) {
            break;
        }
    }
    return {u, v};
}

// Tres vueltas completas; la última debe repetir a la anterior y pasar por los estados ② a ⑤ del ejercicio.
bool pushCycleWorks(double r, double arm)
{
    UV pos = pushMove({-4.3, 1.0}, kPushSuelto, r, arm);   // el pasador se asienta en el reposo
    UV last[4]{}, before[4]{};
    for (int turn = 0; turn < 3; ++turn) {
        for (int k = 0; k < 4; ++k) {
            before[k] = last[k];
            pos = pushMove(pos, k % 2 == 0 ? kPushTope : kPushSuelto, r, arm);
            last[k] = pos;
        }
    }
    bool same = true;
    for (int k = 0; k < 4; ++k) {
        same = same && std::abs(last[k].first - before[k].first) < 1e-6 && std::abs(last[k].second - before[k].second) < 1e-6;
    }
    return same && std::abs(last[0].second - kPushTope) < 1e-6 &&           // ② a tope
           std::abs(last[1].first) < 0.1 && last[1].second > 7.0 && last[1].second < 9.5 &&   // ③ bloqueado en la hendidura
           last[2].first > 3.0 &&                                           // ④ a tope, ya en el carril de la derecha
           last[3].first < -3.0;                                            // ⑤ vuelve al reposo por la izquierda
}

}   // namespace

TEST_CASE("Tutorial 24: el pasador recorre el corazón (pulsar, bloquear, pulsar, soltar) y el ciclo se repite", "[tutorial][t24]")
{
    // Pasador Ø1,7 a Ø2,0, con la varilla recta o pivotando (60, 34 o 28 mm): el mismo ciclo, sin atascarse.
    for (const double arm : {0.0, 60.0, 34.0, 28.0}) {
        for (const double r : {0.85, 0.875, 0.9, 1.0}) {
            INFO("varilla " << arm << " mm, radio " << r);
            CHECK(pushCycleWorks(r, arm));
        }
    }
    // Demasiado fino (Ø1,6) o demasiado grueso (Ø2,6): no sigue el camino. Lo dice el ejercicio.
    CHECK_FALSE(pushCycleWorks(0.8, 0.0));
    CHECK_FALSE(pushCycleWorks(1.3, 0.0));
}

TEST_CASE("Tutorial 24: el émbolo se construye con los pasos y el pasador cabe en cada posición del camino", "[tutorial][t24]")
{
    Document doc;
    // El émbolo, con la ranura en la cara de abajo (Z = 0): el boceto sale hacia +Z desde el plano XY, así que el corte entra 1,6.
    // Dibujo (X, Y) = (v, u).
    box(doc, -8, -12, 0, 26, 24, 6);
    std::vector<sketch::Vec2> outline, heart;
    for (const auto& [u, v] : kPushContorno) {
        outline.push_back({v, u});
    }
    for (const auto& [u, v] : kPushCorazon) {
        heart.push_back({v, u});
    }
    extrudePolygon(doc, outline, OriginPlane::XY, 1.6, Operation::Cut);
    // La isla vuelve a su sitio (Unir): la ranura es el contorno menos la isla.
    extrudePolygon(doc, heart, OriginPlane::XY, 1.6, Operation::Join);
    requireHealthy(doc);
    const double volume = bodyNamed(doc, "Caja 1").shape.volume();
    std::printf("T24 volumen del émbolo %.2f\n", volume);
    // El pasador (Ø1,75) entra 1,4 mm por la cara de la ranura. v = X del pasador, u = Y.
    struct State { const char* name; double v, u; bool free; };
    const State states[] = {
        {"① suelto", -0.1, -4.3, true},          {"② a tope", 12.4, -1.8, true},       {"③ bloqueado en la hendidura", 8.15, 0, true},
        {"④ a tope, a la derecha", 12.4, 4.05, true}, {"⑤ bajando bajo la punta", 2.4, 0.5, true},
        {"subiendo por la izquierda", 6.0, -4.3, true}, {"bajando por la derecha", 8.0, 4.05, true},
        {"control: dentro de la isla", 5.0, 0, false},  {"control: fuera del contorno", -3, 0, false},
        {"control: el techo inclinado cierra el paso recto", 12.4, 0, false},
    };
    for (const State& s : states) {
        const FeatureId id = cyl(doc, s.v, s.u, -2, 1.75, 3.4, Operation::NewBody);
        requireHealthy(doc);
        const auto hits = findInterferences(doc.result(), 0.001);
        std::printf("T24 %-28s -> %s\n", s.name, hits.empty() ? "libre" : "choca");
        INFO(s.name);
        CHECK(hits.empty() == s.free);
        doc.removeFeature(id);
    }
}

// --- Ejercicio 25: la caja push-push ---------------------------------------------------------------------------------------
// La carcasa (con el canal de la varilla, la ranura del pasador y el agujero del pivote), el cajón con el corazón grabado en su cara de
// abajo y el pasador, en cada estado. Para no usar un plano de construcción, el cajón se apoya en Z = 0 y el suelo de la carcasa llega a
// Z = −0,3 (en el ejercicio es al revés: suelo en 0 y cajón a 0,3; la geometría relativa es la misma).

TEST_CASE("Tutorial 25: la caja push-push, con el pasador en cada estado, no choca con nada", "[tutorial][t25]")
{
    constexpr double kTipX = 8.0;   // X de la punta del pasador (fijo)
    struct State { const char* name; double d, u; bool free; };
    // d = lo que se ha metido el cajón desde el reposo (v + 0,1); u = Y de la punta del pasador.
    const State states[] = {
        {"① suelto", 0.0, -4.3, true},         {"② a tope", 12.5, -1.8, true},      {"③ bloqueado", 8.25, 0.0, true},
        {"④ a tope, a la derecha", 12.5, 4.05, true}, {"⑤ bajando bajo la punta", 2.5, 0.5, true},
        {"control: a tope con la punta en la hendidura", 12.5, 0.0, false},
        {"control: cajón en reposo con la punta a la derecha", 0.0, 4.05, false},
    };
    for (const State& s : states) {
        Document doc;
        // Carcasa: 70 × 50 × 26, abierta por +X; suelo de 3 (Z de −3,3 a −0,3), paredes de 3.
        box(doc, -35, -25, -3.3, 70, 50, 26);
        box(doc, -32, -22, -0.3, 67, 44, 20, Operation::Cut);
        // (El canal en abanico de la cara de abajo, por donde pasa la varilla, no toca al pasador: la ranura lo atraviesa de arriba abajo.)
        // Ranura del pasador y agujero del pivote.
        box(doc, kTipX - 1.4, -5.4, -3.3, 2.8, 10.6, 3.0, Operation::Cut);
        cyl(doc, -29, 0, -3.3, 1.9, 3.0, Operation::Cut);
        // Cajón: 60 × 43,2 × 19,4, hueco por arriba (pared y suelo de 3), con el corazón grabado en la cara de abajo (Z = 0).
        box(doc, -19.5 - s.d, -21.6, 0, 60, 43.2, 19.4);
        box(doc, -16.5 - s.d, -18.6, 3, 54, 37.2, 20, Operation::Cut);
        std::vector<sketch::Vec2> outline, heart;
        for (const auto& [u, v] : kPushContorno) {
            outline.push_back({v + kTipX + 0.1 - s.d, u});
        }
        for (const auto& [u, v] : kPushCorazon) {
            heart.push_back({v + kTipX + 0.1 - s.d, u});
        }
        extrudePolygon(doc, outline, OriginPlane::XY, 1.6, Operation::Cut);
        extrudePolygon(doc, heart, OriginPlane::XY, 1.6, Operation::Join);
        // El pasador (Ø1,75): de Z −2,3 (dentro del canal) a 1,4 (entra 1,4 en la ranura).
        cyl(doc, kTipX, s.u, -2.3, 1.75, 3.7, Operation::NewBody);
        requireHealthy(doc);
        const auto hits = findInterferences(doc.result(), 0.001);
        std::printf("T25 %-50s -> %s\n", s.name, hits.empty() ? "libre" : "choca");
        INFO(s.name);
        CHECK(hits.empty() == s.free);
    }
}

// =============================================================================================================================
// Ejercicios nuevos (26 en adelante): pines a presión, bisagra flexible, bisagra con pasador cónico, mecanismos de barras,
// engranajes cónicos, muelles y rueda de Ginebra.
// =============================================================================================================================


namespace {

// Una barra de «p» a «q» (con 5 mm de sobra en cada extremo), ancho «w», entre z0 y z0 + h. Se dibuja a Z = 0 y, si hace falta,
// se sube con Mover (así se hace también en la interfaz).
void barBetween(Document& doc, sketch::Vec2 p, sketch::Vec2 q, double w, double z0, double h)
{
    const double dx = q.x - p.x, dy = q.y - p.y, len = std::hypot(dx, dy);
    const double ux = dx / len, uy = dy / len, nx = -uy * w / 2.0, ny = ux * w / 2.0;
    const sketch::Vec2 a{p.x - 5 * ux, p.y - 5 * uy}, b{q.x + 5 * ux, q.y + 5 * uy};
    extrudePolygon(doc, {{a.x + nx, a.y + ny}, {b.x + nx, b.y + ny}, {b.x - nx, b.y - ny}, {a.x - nx, a.y - ny}}, OriginPlane::XY, h);
    if (z0 != 0.0) {
        const double mx = (p.x + q.x) / 2.0, my = (p.y + q.y) / 2.0;
        const Body bar = bodyWith(doc, [&](const geometry::Box& b2) {
            const double cx = (b2.min.x + b2.max.x) / 2.0, cy = (b2.min.y + b2.max.y) / 2.0;
            return std::abs(b2.min.z) < 1e-6 && std::abs(b2.max.z - h) < 1e-6 && std::abs(cx - mx) < 1e-3 && std::abs(cy - my) < 1e-3;
        });
        auto move = std::make_unique<MoveFeature>();
        move->body = bar.key;
        move->translation = {0, 0, z0};
        doc.addFeature(std::move(move));
    }
}

// Cierra un cuadrilátero articulado: manivela «a» desde (0,0) a ángulo θ, acoplador «b» y balancín «c» desde (d,0). Devuelve la
// articulación B más cercana a «near» (la rama de montaje continua).
bool closeFourBar(double a, double b, double c, double d, double thetaDeg, sketch::Vec2 near, sketch::Vec2& out)
{
    const double th = thetaDeg * kDeg;
    const sketch::Vec2 A{a * std::cos(th), a * std::sin(th)};
    const double dx = d - A.x, dy = -A.y, dist = std::hypot(dx, dy);
    if (dist > b + c || dist < std::abs(b - c)) {
        return false;
    }
    const double l = (b * b - c * c + dist * dist) / (2 * dist), h = std::sqrt(std::max(0.0, b * b - l * l));
    const sketch::Vec2 m{A.x + l * dx / dist, A.y + l * dy / dist};
    const sketch::Vec2 s1{m.x - h * dy / dist, m.y + h * dx / dist}, s2{m.x + h * dy / dist, m.y - h * dx / dist};
    out = std::hypot(s1.x - near.x, s1.y - near.y) <= std::hypot(s2.x - near.x, s2.y - near.y) ? s1 : s2;
    return true;
}

// Monta cuatro barras con pasadores sueltos y prueba cada ángulo de la manivela: sin choques con la pose calculada; con 3° de error
// en el balancín, sí. Devuelve cuántas poses se probaron.
int runFourBar(double a, double b, double c, double d, const std::vector<double>& thetas, const char* tag)
{
    sketch::Vec2 B0{};
    REQUIRE(closeFourBar(a, b, c, d, 0, {d, 30}, B0));
    const sketch::Vec2 A0{a, 0};
    Document doc;
    barBetween(doc, {0, 0}, A0, 8, 0, 6);          // manivela, z 0..6
    barBetween(doc, A0, B0, 8, 8.4, 4);            // acoplador, z 8.4..12.4
    barBetween(doc, {d, 0}, B0, 8, 0, 6);          // balancín, z 0..6
    cyl(doc, 0, 0, -0.5, 5, 7, Operation::Cut);
    cyl(doc, d, 0, -0.5, 5, 7, Operation::Cut);
    cyl(doc, A0.x, A0.y, 8.2, 5, 4.4, Operation::Cut);
    cyl(doc, B0.x, B0.y, 8.2, 5, 4.4, Operation::Cut);
    box(doc, -20, -40, -4, d + 40, 100, 2);
    cyl(doc, 0, 0, -3, 4.6, 11, Operation::Join);
    cyl(doc, d, 0, -3, 4.6, 11, Operation::Join);
    cyl(doc, A0.x, A0.y, 3, 4.6, 11.8, Operation::Join);
    cyl(doc, B0.x, B0.y, 3, 4.6, 11.8, Operation::Join);
    requireHealthy(doc);
    for (const Body& x : doc.result().bodies) {
        std::printf("%s cuerpo %s: %s\n", tag, x.name.c_str(), boxText(x.shape.bounds()).c_str());
    }
    const Body base = bodyWith(doc, [](const geometry::Box& bb) { return bb.min.z < -3.9; });
    const Body crank = bodyWith(doc, [&](const geometry::Box& bb) { return bb.min.z > -0.5 && bb.min.z < 0.5 && bb.max.x < d - 5 && bb.max.z > 14; });
    const Body coupler = bodyWith(doc, [](const geometry::Box& bb) { return bb.min.z > 8.0 && bb.min.z < 9.0; });
    const Body rocker = bodyWith(doc, [&](const geometry::Box& bb) { return bb.min.z > -0.5 && bb.min.z < 0.5 && bb.max.x > d - 5 && bb.max.z > 14; });
    fix(doc, base.key);
    const FeatureId j1 = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, 0, 0), roundFaceAt(crank.shape, 2.5, true, 0, 0));
    const FeatureId j2 = joint(doc, JointType::Revolute, roundFaceAt(crank.shape, 2.3, false, A0.x, A0.y), roundFaceAt(coupler.shape, 2.5, true, A0.x, A0.y));
    const FeatureId j3 = joint(doc, JointType::Revolute, roundFaceAt(base.shape, 2.3, false, d, 0), roundFaceAt(rocker.shape, 2.5, true, d, 0));
    requireHealthy(doc);
    CHECK(findInterferences(doc.result(), 0.2).empty());
    const double phi0 = std::atan2(B0.y - A0.y, B0.x - A0.x), psi0 = std::atan2(B0.y, B0.x - d);
    sketch::Vec2 prev = B0, lastB = B0;
    double lastTheta = 0;
    int poses = 0;
    for (const double theta : thetas) {
        sketch::Vec2 B{};
        if (!closeFourBar(a, b, c, d, theta, prev, B)) {
            std::printf("%s θ=%3.0f°: la barra no cierra (tope)\n", tag, theta);
            continue;
        }
        prev = B;
        lastB = B;
        lastTheta = theta;
        const sketch::Vec2 A{a * std::cos(theta * kDeg), a * std::sin(theta * kDeg)};
        const double phi = std::atan2(B.y - A.y, B.x - A.x) - phi0, psi = std::atan2(B.y, B.x - d) - psi0;
        setJoint(doc, j1, [&](JointFeature& j) { j.angle = theta * kDeg; });
        setJoint(doc, j2, [&](JointFeature& j) { j.angle = phi; });
        setJoint(doc, j3, [&](JointFeature& j) { j.angle = psi; });
        const auto hits = findInterferences(doc.result(), 0.2);
        std::printf("%s θ=%3.0f°: B=(%.2f, %.2f) φ=%.1f° ψ=%.1f° -> %zu choques%s\n", tag, theta, B.x, B.y, phi / kDeg, psi / kDeg, hits.size(),
                    interferenceText(hits).c_str());
        CHECK(hits.empty());
        ++poses;
    }
    // Pose falsa: 3° de error en el balancín → los pasadores no caben.
    const sketch::Vec2 A{a * std::cos(lastTheta * kDeg), a * std::sin(lastTheta * kDeg)};
    setJoint(doc, j3, [&](JointFeature& j) { j.angle = std::atan2(lastB.y, lastB.x - d) - psi0 + 3.0 * kDeg; });
    (void)A;
    CHECK_FALSE(findInterferences(doc.result(), 0.2).empty());
    return poses;
}

} // namespace

TEST_CASE("Tutorial 30: cuatro barras manivela-balancín con pasadores sueltos", "[tutorial][t30]")
{
    const int poses = runFourBar(15, 40, 30, 40, {0, 30, 60, 90, 120, 150, 180, 210, 240, 270, 300, 330}, "T30");
    CHECK(poses == 12);
}

TEST_CASE("Tutorial 30: el solver del sketch calcula las cuatro barras (la calculadora del reto)", "[tutorial][t30][solver]")
{
    // Cuatro líneas con cotas a = 15, b = 40, c = 30, d = 40 y una cota de ángulo para la manivela; se cambia ese ángulo y se lee dónde
    // queda el pasador B. Debe coincidir con la cuenta de la tabla (closeFourBar).
    using namespace nuf::sketch;
    Sketch s;
    const EntityId ground = s.addLine({0, 0}, {40, 0});
    const EntityId crank = s.addLine({0, 0}, {15, 0});
    const EntityId coupler = s.addLine({15, 0}, {40.5, 27});
    const EntityId rocker = s.addLine({40, 0}, {40.5, 27});
    s.addConstraint(Constraint::coincident(Ref::start(ground), Ref::of(Sketch::kOrigin)));
    s.addConstraint(Constraint::horizontal(ground));
    s.addConstraint(Constraint::length(ground, 40));
    s.addConstraint(Constraint::coincident(Ref::start(crank), Ref::start(ground)));
    s.addConstraint(Constraint::coincident(Ref::end(crank), Ref::start(coupler)));
    s.addConstraint(Constraint::coincident(Ref::end(coupler), Ref::end(rocker)));
    s.addConstraint(Constraint::coincident(Ref::start(rocker), Ref::end(ground)));
    s.addConstraint(Constraint::length(crank, 15));
    s.addConstraint(Constraint::length(coupler, 40));
    s.addConstraint(Constraint::length(rocker, 30));
    const ConstraintId theta = s.addConstraint(Constraint::angle(ground, crank, 0.0));
    auto solver = makePlaneGcsSolver();
    int checked = 0;
    for (const double deg : {0.0, 5.0, 10.0, 20.0, 30.0, 45.0, 60.0, 75.0, 90.0, 120.0, 150.0, 180.0}) {
        s.constraint(theta)->value = deg * kDeg;
        const auto result = solver->solve(s);
        REQUIRE(result.status == SolveStatus::Solved);
        const auto a = s.point(Ref::end(crank));
        const auto b = s.point(Ref::end(rocker));
        REQUIRE(a.has_value());
        REQUIRE(b.has_value());
        sketch::Vec2 expected{};
        REQUIRE(closeFourBar(15, 40, 30, 40, deg, {b->x, b->y}, expected));
        std::printf("T30 solver θ=%.0f°: A (%.3f, %.3f), B (%.3f, %.3f), cuenta (%.3f, %.3f)\n", deg, a->x, a->y, b->x, b->y, expected.x, expected.y);
        CHECK_THAT(std::hypot(a->x, a->y), WithinAbs(15.0, 1e-4));
        CHECK_THAT(std::hypot(b->x - expected.x, b->y - expected.y), WithinAbs(0.0, 1e-3));
        ++checked;
    }
    CHECK(checked == 12);
}

TEST_CASE("Tutorial 31: la pinza de acción rápida llega al punto muerto", "[tutorial][t31]")
{
    // Palanca 25, bieleta 20, balancín 25, bancada 40: alineados (bieleta + balancín) cuando |O4A| = 45 → θ ≈ 84,2°.
    const int poses = runFourBar(25, 20, 25, 40, {0, 20, 40, 60, 75, 82, 84, 85}, "T31");
    CHECK(poses >= 7);
}

TEST_CASE("Tutorial 32: engranajes cónicos del generador con sus ejes y un enlace", "[tutorial][t32]")
{
    const Generator* generator = findGenerator("engranajes-conicos");
    REQUIRE(generator != nullptr);
    Document doc;
    applyRecipe(doc, generator->make(generator->defaults(), ""));
    requireHealthy(doc);
    struct Bore { Body body; geometry::Shape::CylinderInfo info; };
    std::vector<Bore> bores;
    for (const Body& x : doc.result().bodies) {
        std::printf("T32 cuerpo %s: %s\n", x.name.c_str(), boxText(x.shape.bounds()).c_str());
        for (int i = 0; i < x.shape.faceCount(); ++i) {
            if (const auto info = x.shape.cylinderFace(i); info && info->hole) {
                std::printf("T32   agujero r %.2f desde (%.2f %.2f %.2f) dir (%.1f %.1f %.1f) largo %.2f\n", info->radius, info->start.x,
                            info->start.y, info->start.z, info->direction.x, info->direction.y, info->direction.z, info->length);
                bores.push_back({x, *info});
            }
        }
    }
    REQUIRE(bores.size() == 2);
    // Un eje fijo Ø4,6 por cada agujero, centrado en él (20 mm de largo).
    for (const Bore& bore : bores) {
        const auto mid = bore.info.start;
        const auto dir = bore.info.direction;
        const double half = bore.info.length / 2.0;
        const double cx = mid.x + dir.x * half, cy = mid.y + dir.y * half, cz = mid.z + dir.z * half;
        if (std::abs(dir.z) > 0.5) {
            cyl(doc, cx, cy, cz - 10, 4.6, 20, Operation::NewBody, OriginPlane::XY);
        } else {
            cyl(doc, cy, cz, cx - 10, 4.6, 20, Operation::NewBody, OriginPlane::YZ);
        }
    }
    requireHealthy(doc);
    const Body pinion = bodyNamed(doc, "Piñón");
    const Body crown = bodyNamed(doc, "Corona");
    FeatureId joints[2];
    int n = 0;
    for (const Bore& bore : bores) {
        const auto dir = bore.info.direction;
        const Body& wheel = bore.body.name == "Piñón" ? pinion : crown;
        const auto mid = bore.info.start;
        const double cx = mid.x + dir.x * bore.info.length / 2, cy = mid.y + dir.y * bore.info.length / 2, cz = mid.z + dir.z * bore.info.length / 2;
        const Body shaft = bodyWith(doc, [&](const geometry::Box& bb) {
            return std::abs((bb.min.x + bb.max.x) / 2 - cx) < 0.01 && std::abs((bb.min.y + bb.max.y) / 2 - cy) < 0.01
                   && std::abs((bb.min.z + bb.max.z) / 2 - cz) < 0.01 && std::abs(bb.max.x - bb.min.x) < 20.1 && std::abs(bb.max.y - bb.min.y) < 20.1;
        });
        fix(doc, shaft.key);
        const Body fresh = bodyNamed(doc, wheel.name);
        joints[n++] = joint(doc, JointType::Revolute, roundFaceNear(shaft.shape, 2.3, false, {cx, cy, cz}, std::abs(dir.z) > 0.5 ? 2 : 0),
                            roundFaceNear(fresh.shape, 2.5, true, {cx, cy, cz}, std::abs(dir.z) > 0.5 ? 2 : 0));
    }
    requireHealthy(doc);
    const auto rest = findInterferences(doc.result(), 0.2);
    std::printf("T32 en reposo: %zu choques%s\n", rest.size(), interferenceText(rest).c_str());
    CHECK(rest.size() <= 1);   // los dientes del generador no llevan holgura: solo se tocan unos mm³
    for (const double sign : {-0.5, 0.5}) {
        const FeatureId l = link(doc, {{joints[0], 1.0}, {joints[1], sign}});
        for (const double deg : {3.0, 6.0, 9.0, 18.0, 30.0}) {
            setLink(doc, l, deg * kDeg);
            const auto hits = findInterferences(doc.result(), 0.2);
            std::printf("T32 razón %+.2f a %.0f°: %zu choques%s\n", sign, deg, hits.size(), interferenceText(hits).c_str());
        }
        doc.removeFeature(l);
    }
}

TEST_CASE("Tutorial 26: el gancho a presión necesita 1,1 mm de flexión y se traba", "[tutorial][t26]")
{
    // Perfil del gancho en voladizo (XY, 6 mm de ancho en Z): viga de 2 × 13, gancho de 1,2 mm con rampa de entrada arriba.
    Document doc;
    extrudePolygon(doc, {{0, 0}, {2, 0}, {2, 10}, {3.2, 10}, {3.2, 11}, {2, 13}, {0, 13}}, OriginPlane::XY, 6);
    requireHealthy(doc);
    // La placa con la ventana (la viga cabe con 0,1 de holgura): x ≥ 2,1, 1,5 de grueso, con su cara de arriba en y = P.
    // Al subir la viga (o bajar la placa) P va de 16 (sin tocar) a 8 (el gancho ya pasó): se mide cuánto invade el gancho.
    const std::vector<std::pair<double, bool>> cases = {{16, false}, {14, true}, {12, true}, {11.5, true}, {10.5, true}, {10, false}, {8, false}};
    for (const auto& [top, expectHit] : cases) {
        const FeatureId plate = box(doc, 2.1, top - 1.5, -1, 20, 1.5, 8, Operation::NewBody);
        requireHealthy(doc);
        const auto hits = findInterferences(doc.result(), 0.001);
        double depth = 0;
        for (const auto& h : hits) {
            depth = std::max(depth, h.shape.bounds().max.x - 2.1);
        }
        std::printf("T26 cara de arriba de la placa a y=%4.1f: %s, el gancho invade %.2f mm\n", top, hits.empty() ? "libre" : "toca", depth);
        CHECK(hits.empty() != expectHit);
        if (expectHit && top <= 11) {
            CHECK_THAT(depth, WithinAbs(1.1, 0.02));
        }
        doc.removeFeature(plate);
    }
    // Retención: con la placa debajo del gancho (P = 10), tirar hacia atrás (placa +0,01) vuelve a tocar: no sale sin flexar.
    const FeatureId plate = box(doc, 2.1, 10.01 - 1.5, -1, 20, 1.5, 8, Operation::NewBody);
    CHECK_FALSE(findInterferences(doc.result(), 0.00001).empty());
    doc.removeFeature(plate);
}

// --- Ejercicio 28: bisagra flexible --------------------------------------------------------------------------------------

TEST_CASE("Tutorial 28: una pieza con bisagra flexible sigue siendo una sola", "[tutorial][t28]")
{
    Document doc;
    box(doc, -30, 0, 0, 60, 40, 3);                        // las dos placas y la banda
    box(doc, -1.5, -1, 0.5, 3, 42, 3, Operation::Cut);     // surco por arriba que deja 0,5 de banda (z 0..0,5)
    requireHealthy(doc);
    const auto& bodies = doc.result().bodies;
    REQUIRE(bodies.size() == 1);
    const double expected = 60.0 * 40 * 3 - 3.0 * 40 * 2.5;
    CHECK_THAT(bodies[0].shape.volume(), Catch::Matchers::WithinRel(expected, 1e-6));
    CHECK(bodies[0].shape.solidCount() == 1);
    // La banda no pasa si tiene menos de 0,4: una caja de 0,45 de alto pegada al suelo, en la zona del surco, choca; una de 0,55, no cabe
    // entera dentro de la banda. (Se comprueba el espesor con dos cajas de prueba que atraviesan la banda.)
    const FeatureId thin = box(doc, -1, 5, 0.0, 2, 5, 0.45, Operation::NewBody);
    const auto hit = findInterferences(doc.result(), 0.001);
    CHECK_FALSE(hit.empty());      // la banda mide ≥ 0,45
    doc.removeFeature(thin);
    const FeatureId above = box(doc, -1, 5, 0.5, 2, 5, 0.45, Operation::NewBody);
    CHECK(findInterferences(doc.result(), 0.001).empty());   // por encima de 0,5 ya es aire (el surco)
    doc.removeFeature(above);
}

TEST_CASE("Tutorial 28: la placa gira sobre la banda hasta unos 62° antes de tocar la otra", "[tutorial][t28][doblado]")
{
    // La banda queda en z −0,5..0 (su cara de arriba en z = 0, sobre el eje Y del origen) y las placas llegan a z = 2,5 con 3 mm de surco:
    // las dos caras interiores se tocan cuando 2·atan(1,5 / 2,5) = 61,9°. Aquí se miden las placas solas (la banda no estorba al girar).
    const auto run = [](double deg, double sign) {
        Document doc;
        box(doc, -30, 0, -0.5, 28.5, 40, 3);                 // placa A (x −30..−1,5)
        const FeatureId plateB = box(doc, 1.5, 0, -0.5, 28.5, 40, 3, Operation::NewBody);
        (void)plateB;
        requireHealthy(doc);
        const Body b = bodyWith(doc, [](const geometry::Box& bx) { return bx.min.x > 0; });
        auto move = std::make_unique<MoveFeature>();
        move->body = b.key;
        move->axis = 1;
        move->aroundOrigin = true;
        move->angle = sign * deg * kDeg;
        doc.addFeature(std::move(move));
        requireHealthy(doc);
        return findInterferences(doc.result(), 0.001).size();
    };
    int closing = 0;
    for (const double sign : {1.0, -1.0}) {
        const std::size_t at55 = run(55, sign);
        const std::size_t at68 = run(68, sign);
        std::printf("T28 doblado signo %+.0f: a 55° %zu choques, a 68° %zu choques\n", sign, at55, at68);
        CHECK(at55 == 0);
        if (at68 > 0) {
            ++closing;
        }
    }
    CHECK(closing == 1);   // en un sentido las placas se cierran sobre el surco (y se tocan a 62°); en el otro se abren
}

// --- Ejercicio 29: bisagra con pasador cónico --------------------------------------------------------------------------

namespace {

// La cara cónica de un cuerpo (la única que tiene marco y no es plana ni cilíndrica).
geometry::ElementRef coneFace(const geometry::Shape& shape)
{
    for (int i = 0; i < shape.faceCount(); ++i) {
        if (shape.faceFrame(i) && !shape.facePlane(i) && !shape.cylinderFace(i)) {
            return shape.faceRef(i);
        }
    }
    FAIL("no hay cara cónica");
    return {};
}

FeatureId revolveZ(Document& doc, const std::vector<sketch::Vec2>& points, Operation op)
{
    const FeatureId sk = doc.addFeature(sketchOn(polygon(points), OriginPlane::XZ));
    auto f = std::make_unique<RevolveFeature>();
    for (const sketch::Profile& p : sketch::findProfiles(static_cast<const SketchFeature*>(doc.findFeature(sk))->sketch())) {
        f->profiles.push_back(profileRef(sk, p));
    }
    f->axis.kind = AxisRef::Kind::OriginZ;
    f->spec.extent = geometry::RevolveExtent::Full;
    f->operation = op;
    return doc.addFeature(std::move(f));
}

} // namespace

TEST_CASE("Tutorial 29: bisagra con pasador cónico que gira sin tocar", "[tutorial][t29]")
{
    Document doc;
    box(doc, -25, -10, 0, 30, 20, 4);                       // hoja A, z 0..4
    box(doc, -5, -10, 4.4, 30, 20, 4);                      // hoja B, z 4,4..8,4 (0,4 de aire sobre A)
    // Pasador cónico: radio 2,5 en z = 3 y 3,3 en z = 8,8 (más ancho arriba: la hoja B queda cautiva).
    const auto pinR = [](double z) { return 2.5 + (3.3 - 2.5) * (z - 3.0) / 5.8; };
    // Agujero cónico de B = cono del pasador + 0,4 de holgura en el radio. Va ANTES que el pasador: un Cortar afecta a todos los
    // cuerpos que toca, y el cono con holgura rodea al pasador y se lo comería.
    revolveZ(doc, {{0, 4.3}, {pinR(4.3) + 0.4, 4.3}, {pinR(8.5) + 0.4, 8.5}, {0, 8.5}}, Operation::Cut);
    requireHealthy(doc);
    revolveZ(doc, {{0, 3}, {pinR(3), 3}, {pinR(8.8), 8.8}, {0, 8.8}}, Operation::Join);   // se une a A: a B no la toca (0,4 de aire)
    requireHealthy(doc);
    for (const Body& x : doc.result().bodies) {
        std::printf("T29 cuerpo %s: %s\n", x.name.c_str(), boxText(x.shape.bounds()).c_str());
    }
    const geometry::Box pinBox = bodyWith(doc, [](const geometry::Box& b) { return b.min.x < -20; }).shape.bounds();
    CHECK_THAT(pinBox.max.z, WithinAbs(8.8, 1e-6));     // el eje Z del revolve es el Z del mundo
    REQUIRE(doc.result().bodies.size() == 2);
    const Body a = bodyWith(doc, [](const geometry::Box& b) { return b.min.x < -20; });
    const Body bBody = bodyWith(doc, [](const geometry::Box& b) { return b.max.x > 20; });
    fix(doc, a.key);
    CHECK(findInterferences(doc.result(), 0.001).empty());
    const FeatureId hinge = joint(doc, JointType::Revolute, coneFace(a.shape), coneFace(bBody.shape));
    requireHealthy(doc);
    for (const Body& x : doc.result().bodies) {
        std::printf("T29 tras la articulación %s: %s\n", x.name.c_str(), boxText(x.shape.bounds()).c_str());
    }
    // El marco de una cara cónica está a media altura de la cara (antes quedaba hacia la base grande y la hoja B saltaba): al unir,
    // B no se mueve en Z y no hace falta ningún desfase.
    const double jump = 4.4 - bodyNamed(doc, "Caja 2").shape.bounds().min.z;
    std::printf("T29 salto de B: %.4f\n", jump);
    CHECK_THAT(jump, WithinAbs(0.0, 1e-3));
    for (const double deg : {0.0, 45.0, 90.0, 135.0, 180.0, 270.0}) {
        setJoint(doc, hinge, [&](JointFeature& j) { j.angle = deg * kDeg; });
        const geometry::Box moved = bodyNamed(doc, "Caja 2").shape.bounds();
        const auto hits = findInterferences(doc.result(), 0.001);
        std::printf("T29 %3.0f°: B z %.2f..%.2f, %zu choques\n", deg, moved.min.z, moved.max.z, hits.size());
        CHECK(hits.empty());
        CHECK_THAT(moved.min.z, WithinAbs(4.4, 1e-3));
    }
}

// --- Ejercicio 33: muelles impresos ------------------------------------------------------------------------------------

TEST_CASE("Tutorial 33: muelle de zigzag y muelle helicoidal con la herramienta Rosca", "[tutorial][t33]")
{
    {
        // Zigzag plano: cuatro barras de 7,2 × 1,2 unidas por tres montantes, con 6 mm de ancho en Z (todo con Cajas y Unir).
        Document doc;
        box(doc, 0, 0, 0, 7.2, 1.2, 6);
        for (const double y : {3.2, 6.4, 9.6}) {
            box(doc, 0, y, 0, 7.2, 1.2, 6, Operation::Join);
        }
        box(doc, 6.0, 0, 0, 1.2, 4.4, 6, Operation::Join);
        box(doc, 0.0, 3.2, 0, 1.2, 4.4, 6, Operation::Join);
        box(doc, 6.0, 6.4, 0, 1.2, 4.4, 6, Operation::Join);
        requireHealthy(doc);
        REQUIRE(doc.result().bodies.size() == 1);
        const auto& zig = doc.result().bodies[0].shape;
        std::printf("T33 zigzag: volumen %.1f, sólidos %d, caja %s\n", zig.volume(), zig.solidCount(), boxText(zig.bounds()).c_str());
        CHECK(zig.solidCount() == 1);
        CHECK(zig.isValid());
    }
    // Helicoidal: varilla roscada Ø12 de paso 5 y 30 de largo; se le vacía el núcleo (Ø8) y queda un hilo helicoidal.
    Document doc;
    auto thread = std::make_unique<ThreadFeature>();
    thread->base.origin = OriginPlane::XY;
    thread->spec.diameter = 12;
    thread->spec.pitch = 5;
    thread->spec.length = 30;
    thread->operation = Operation::NewBody;
    doc.addFeature(std::move(thread));
    requireHealthy(doc);
    const double rodVolume = doc.result().bodies.at(0).shape.volume();
    cyl(doc, 0, 0, -1, 8, 32, Operation::Cut);
    requireHealthy(doc);
    REQUIRE(doc.result().bodies.size() == 1);
    const Body spring = doc.result().bodies.at(0);
    std::printf("T29/T33 muelle: volumen %.1f (varilla %.1f), sólidos %d, caja %s\n", spring.shape.volume(), rodVolume, spring.shape.solidCount(),
                boxText(spring.shape.bounds()).c_str());
    CHECK(spring.shape.solidCount() == 1);
    CHECK(spring.shape.isValid());
    CHECK(spring.shape.volume() < rodVolume * 0.5);
    // Rigidez: la sección del filete se mide con una loncha fina por el eje (volumen / grosor de la loncha) y se pasa a un muelle de hilo
    // redondo equivalente (mismo área): k = G·d⁴ / (8·D³·n), con G ≈ 780 MPa (PETG: E ≈ 2100, ν ≈ 0,35), D = diámetro medio, n = vueltas.
    const FeatureId slab = box(doc, 0, -0.05, -1, 8, 0.1, 32, Operation::Intersect);
    requireHealthy(doc);
    double slabVolume = 0.0;
    for (const Body& x : doc.result().bodies) {
        slabVolume += x.shape.volume();
    }
    doc.removeFeature(slab);
    const double area = slabVolume / 0.1;                        // mm² de sección del hilo a un lado del eje, por todas las vueltas
    const double turns = 30.0 / 5.0;
    const double perTurn = area / turns;                          // la loncha corta el hilo una vez por vuelta
    const double dEq = std::sqrt(4.0 * perTurn / kPi);
    const double meanD = 10.0;
    const double k = 780.0 * std::pow(dEq, 4) / (8.0 * std::pow(meanD, 3) * turns);
    std::printf("T33 sección del hilo: loncha %.3f mm³ → %.2f mm² en total, %.2f mm² por corte; d equivalente %.2f mm; k ≈ %.2f N/mm\n",
                slabVolume, area, perTurn, dEq, k);
    CHECK(area > 0.0);
}

// --- Ejercicio 34: rueda de Ginebra ------------------------------------------------------------------------------------

namespace {

struct GenevaRun {
    int engagedHits = 0;      // choques en las poses con el pasador dentro de la ranura
    int lockedHits = 0;       // choques en las poses con la rueda bloqueada
    int lockProofs = 0;       // poses bloqueadas en las que 3° de giro de la rueda sí chocan
    int lockPoses = 0;
};

GenevaRun runGeneva(double notchHalfAngleDeg, bool verbose)
{
    const double r = 14.0, a = r / std::sin(kPi / 4.0), rho = 11.0, gap = 0.3, pinR = 1.5;
    const double slotBottom = (a - r) - pinR - 0.2;   // la ranura llega más adentro que el pasador
    Document doc;
    // Rueda conducida: disco de radio r con 4 arcos de bloqueo (círculos de radio rho+gap centrados donde estaría el eje conductor
    // en cada cuarto de vuelta) y 4 ranuras de 3,4 que parten de slotBottom.
    cyl(doc, a, 0, 0, 2 * r, 4);
    const double h = a * std::sqrt(0.5);
    for (const auto& c : {std::pair<double, double>{a - h, h}, {a + h, h}, {a - h, -h}, {a + h, -h}}) {
        cyl(doc, c.first, c.second, -0.5, 2 * (rho + gap), 5, Operation::Cut);
    }
    const double len = 16 - slotBottom;
    box(doc, a - 16, -1.7, -0.5, len, 3.4, 5, Operation::Cut);          // hacia −X (hacia el eje conductor)
    box(doc, a + slotBottom, -1.7, -0.5, len, 3.4, 5, Operation::Cut);  // hacia +X
    box(doc, a - 1.7, slotBottom, -0.5, 3.4, len, 5, Operation::Cut);   // hacia +Y
    box(doc, a - 1.7, -16, -0.5, 3.4, len, 5, Operation::Cut);          // hacia −Y
    cyl(doc, a, 0, -0.5, 5, 5, Operation::Cut);
    // Conductor: disco de bloqueo con muesca, brazo encima, cubo y pasador.
    std::vector<sketch::Vec2> disc{{0, 0}};
    for (double ang = notchHalfAngleDeg; ang <= 360.0 - notchHalfAngleDeg + 1e-9; ang += 5.0) {
        disc.push_back({rho * std::cos(ang * kDeg), rho * std::sin(ang * kDeg)});
    }
    extrudePolygon(doc, disc, OriginPlane::XY, 4);
    const double tip = r + 2.5;
    extrudePolygon(doc, {{-3, -2.5}, {tip, -2.5}, {tip, 2.5}, {-3, 2.5}}, OriginPlane::XY, 4);
    {
        const Body arm = bodyWith(doc, [&](const geometry::Box& b) { return std::abs(b.max.x - tip) < 1e-6 && std::abs(b.min.z) < 1e-6; });
        auto move = std::make_unique<MoveFeature>();
        move->body = arm.key;
        move->translation = {0, 0, 4.4};
        doc.addFeature(std::move(move));
    }
    cyl(doc, 0, 0, 0, 8, 8.4, Operation::Join);
    cyl(doc, r, 0, 0.6, 2 * pinR, 7.8, Operation::Join);
    cyl(doc, 0, 0, -0.5, 5, 9.4, Operation::Cut);
    cyl(doc, 0, 0, -6, 4.6, 20.4, Operation::NewBody);
    cyl(doc, a, 0, -8, 4.6, 20, Operation::NewBody);
    requireHealthy(doc);
    if (verbose) {
        for (const Body& x : doc.result().bodies) {
            std::printf("T34 cuerpo %s: %s volumen %.1f\n", x.name.c_str(), boxText(x.shape.bounds()).c_str(), x.shape.volume());
        }
    }
    const Body wheel = bodyWith(doc, [&](const geometry::Box& b) { return b.max.z < 4.5 && b.min.z > -0.5 && b.max.x > a + 5; });
    const Body driver = bodyWith(doc, [](const geometry::Box& b) { return b.min.x < -5 && b.max.z > 8; });
    const Body shaft1 = bodyWith(doc, [](const geometry::Box& b) { return std::abs(b.min.z + 6) < 1e-6; });
    const Body shaft2 = bodyWith(doc, [](const geometry::Box& b) { return std::abs(b.min.z + 8) < 1e-6; });
    fix(doc, shaft1.key);
    fix(doc, shaft2.key);
    const FeatureId j1 = joint(doc, JointType::Revolute, roundFaceAt(shaft1.shape, 2.3, false, 0, 0), roundFaceAt(driver.shape, 2.5, true, 0, 0));
    const FeatureId j2 = joint(doc, JointType::Revolute, roundFaceAt(shaft2.shape, 2.3, false, a, 0), roundFaceAt(wheel.shape, 2.5, true, a, 0));
    requireHealthy(doc);
    GenevaRun run;
    const auto beta = [&](double alphaDeg) {
        if (alphaDeg > -45.0 && alphaDeg < 45.0) {
            const double al = alphaDeg * kDeg;
            return -std::atan2(std::sin(al), a / r - std::cos(al)) / kDeg;   // la rueda gira al revés que el conductor
        }
        return alphaDeg >= 45.0 ? -45.0 : 45.0;
    };
    const auto pose = [&](double alphaDeg, double betaDeg) {
        setJoint(doc, j1, [&](JointFeature& j) { j.angle = alphaDeg * kDeg; });
        setJoint(doc, j2, [&](JointFeature& j) { j.angle = betaDeg * kDeg; });
        return findInterferences(doc.result(), 0.05);
    };
    for (const double alpha : {-44.0, -35.0, -20.0, -10.0, 0.0, 10.0, 20.0, 35.0, 44.0}) {
        const auto hits = pose(alpha, beta(alpha));
        if (verbose) {
            std::printf("T34 ω=%.0f α=%+4.0f° β=%+6.2f° -> %zu choques%s\n", notchHalfAngleDeg, alpha, beta(alpha), hits.size(), interferenceText(hits).c_str());
        }
        run.engagedHits += static_cast<int>(hits.size());
    }
    for (const double alpha : {50.0, 75.0, 100.0, 135.0, 180.0, 225.0, 260.0, -50.0, -90.0}) {
        const double b0 = alpha > 0 ? -45.0 : 45.0;
        const auto hits = pose(alpha, b0);
        if (verbose) {
            std::printf("T34 ω=%.0f α=%+4.0f° bloqueada -> %zu choques%s\n", notchHalfAngleDeg, alpha, hits.size(), interferenceText(hits).c_str());
        }
        run.lockedHits += static_cast<int>(hits.size());
        const auto turned = pose(alpha, b0 + 3.0);
        ++run.lockPoses;
        if (!turned.empty()) {
            ++run.lockProofs;
        }
    }
    return run;
}

} // namespace

TEST_CASE("Tutorial 34: rueda de Ginebra de 4 ranuras, pasa y se bloquea", "[tutorial][t34]")
{
    // Con la muesca de ±45° alrededor del brazo: el pasador entra y sale sin chocar y, con la rueda parada, el disco la bloquea
    // (girarla 3° sí choca, salvo justo a la salida del pasador).
    const GenevaRun run = runGeneva(45.0, false);
    std::printf("T34 muesca ±45°: choques con el pasador dentro %d, bloqueada %d, pruebas de bloqueo %d/%d\n", run.engagedHits, run.lockedHits,
                run.lockProofs, run.lockPoses);
    CHECK(run.engagedHits == 0);
    CHECK(run.lockedHits == 0);
    CHECK(run.lockProofs >= 7);
}

// --- Ejercicio 27: caja con tapa deslizante ----------------------------------------------------------------------------

TEST_CASE("Tutorial 27: la tapa desliza por las ranuras de la caja", "[tutorial][t27]")
{
    Document doc;
    box(doc, -30, -20, 0, 60, 40, 20);                                   // la caja entera
    box(doc, -27, -17, 2, 60, 34, 20, Operation::Cut);                    // el hueco: abierto por arriba y por +X
    box(doc, -27, -18.5, 15, 60, 37, 2.4, Operation::Cut);                // las dos ranuras (1,5 mm en cada pared)
    box(doc, -27, -18.2, 15.2, 57, 36.4, 2);                              // la tapa: 0,3 de aire a los lados y 0,2 arriba y abajo
    requireHealthy(doc);
    REQUIRE(doc.result().bodies.size() == 2);
    const Body boxBody = bodyWith(doc, [](const geometry::Box& b) { return b.min.z < 0.5; });
    const Body lid = bodyWith(doc, [](const geometry::Box& b) { return b.min.z > 15.0; });
    fix(doc, boxBody.key);
    const auto floorFace = planeFace(boxBody.shape, {0, 0, 1}, [](const sketch::Vec3& c) { return std::abs(c.z - 2.0) < 1e-6; });
    const auto lidBottom = planeFace(lid.shape, {0, 0, -1}, [](const sketch::Vec3& c) { return std::abs(c.z - 15.2) < 1e-6; });
    const FeatureId slide = joint(doc, JointType::Slider, floorFace, lidBottom, 13.2);
    setJoint(doc, slide, [](JointFeature& j) { j.limitSlide = true; j.slideMin = 0.0; j.slideMax = 50.0; });
    requireHealthy(doc);
    const geometry::Box closed = bodyNamed(doc, "Caja 2").shape.bounds();
    INFO("tapa " << boxText(closed));
    CHECK_THAT(closed.min.x, WithinAbs(-27.0, 1e-6));
    CHECK_THAT(closed.min.z, WithinAbs(15.2, 1e-6));
    for (const double s : {0.0, 10.0, 25.0, 50.0}) {
        setJoint(doc, slide, [&](JointFeature& j) { j.slide = s; });
        const auto hits = findInterferences(doc.result(), 0.001);
        const geometry::Box b = bodyNamed(doc, "Caja 2").shape.bounds();
        std::printf("T27 tapa a %.0f: x %.1f..%.1f, %zu choques%s\n", s, b.min.x, b.max.x, hits.size(), interferenceText(hits).c_str());
        CHECK(hits.empty());
        CHECK_THAT(b.min.x, WithinAbs(-27.0 + s, 1e-6));
    }
}
