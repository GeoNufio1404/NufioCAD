// MD5: un enlace de movimiento puede llevar, en un miembro, una expresión de la posición del enlace («p», en grados) en
// vez de una razón fija. La expresión vive en Feature::expressions con la clave «member<id de la unión>».

#include <nuf/document/Document.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/io/DocumentFile.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <cmath>
#include <filesystem>
#include <numbers>
#include <optional>

using namespace nuf;
using namespace nuf::document;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kDeg = kPi / 180.0;

FeatureId addBox(Document& doc, double x, double y, double z, double w, double d, double h)
{
    auto box = std::make_unique<BoxFeature>();
    box->base.origin = OriginPlane::XY;
    box->x = x;
    box->y = y;
    box->z = z;
    box->width = w;
    box->depth = d;
    box->height = h;
    return doc.addFeature(std::move(box));
}

geometry::ElementRef flatFace(const geometry::Shape& shape, double z)
{
    std::optional<geometry::ElementRef> found;
    for (int i = 0; i < shape.faceCount() && !found; ++i) {
        if (const auto plane = shape.facePlane(i); plane && plane->normal.z * z > 0.9) {
            found = shape.faceRef(i);
        }
    }
    if (!found) {
        FAIL("no hay cara plana");
    }
    return *found;
}

const Body& body(const Document& doc, std::size_t index)
{
    return doc.result().bodies.at(index);
}

// Una placa de 100×100×5 en x y un bloque de 20×10×5 unido con una unión de ese tipo; devuelve el id de la unión.
FeatureId plateWithBlock(Document& doc, double x, JointType type)
{
    addBox(doc, x, 0, 0, 100, 100, 5);
    addBox(doc, x + 300, 0, 0, 20, 10, 5);
    const std::size_t plate = doc.result().bodies.size() - 2;
    auto joint = std::make_unique<JointFeature>();
    joint->fixedFace = flatFace(body(doc, plate).shape, 1.0);
    joint->movingFace = flatFace(body(doc, plate + 1).shape, -1.0);
    joint->type = type;
    return doc.addFeature(std::move(joint));
}

std::string keyOf(FeatureId joint)
{
    return "member" + std::to_string(joint);
}

// Dos deslizantes: la primera de razón 1 y la segunda con la expresión dada (mm de la posición en grados).
struct Sliders {
    Document doc;
    FeatureId a = 0;
    FeatureId b = 0;
    FeatureId link = 0;
};

void makeSliders(Sliders& s, const std::string& expression, double positionDegrees)
{
    s.a = plateWithBlock(s.doc, 0, JointType::Slider);
    s.b = plateWithBlock(s.doc, 1000, JointType::Slider);
    auto link = std::make_unique<MotionLinkFeature>();
    link->members = {{s.a, 1.0}, {s.b, 1.0}};
    link->position = positionDegrees * kDeg;
    link->expressions[keyOf(s.b)] = expression;
    s.link = s.doc.addFeature(std::move(link));
}

void setPosition(Document& doc, FeatureId link, double positionDegrees)
{
    auto moved = std::unique_ptr<Feature>(doc.findFeature(link)->clone());
    static_cast<MotionLinkFeature&>(*moved).position = positionDegrees * kDeg;
    doc.replaceFeature(link, std::move(moved));
}

// El bloque centrado sobre su placa empieza en x + 40; lo que se desliza se suma.
double blockX(const Document& doc, std::size_t bodyIndex)
{
    return body(doc, bodyIndex).shape.bounds().min.x;
}

// Dónde empiezan los bloques sin enlace (las cajas se ensanchan una pizca al medir): lo que mueve el enlace se suma a eso.
double base(std::size_t bodyIndex)
{
    static const Document reference = [] {
        Document doc;
        plateWithBlock(doc, 0, JointType::Slider);
        plateWithBlock(doc, 1000, JointType::Slider);
        return doc;
    }();
    return blockX(reference, bodyIndex);
}

} // namespace

TEST_CASE("Un miembro con expresión no lineal se mueve según ella y el otro sigue con su razón", "[motion-expression]")
{
    Sliders s;
    makeSliders(s, "10*sin(p)", 30.0);
    REQUIRE(s.doc.status(s.link).health == Health::Ok);
    for (const double degrees : {30.0, 90.0, 150.0, 200.0, 0.0}) {
        setPosition(s.doc, s.link, degrees);
        REQUIRE(s.doc.status(s.link).health == Health::Ok);
        // Razón 1: «mm por radián» × la posición en radianes (como hasta ahora).
        CHECK_THAT(blockX(s.doc, 1), WithinAbs(base(1) + degrees * kDeg, 1e-9));
        // Expresión: «p» son los grados que muestra la ventana; el resultado, mm.
        CHECK_THAT(blockX(s.doc, 3), WithinAbs(base(3) + 10.0 * std::sin(degrees * kDeg), 1e-9));
    }
}

TEST_CASE("Una expresión de un miembro giratorio da grados", "[motion-expression]")
{
    Document doc;
    const FeatureId a = plateWithBlock(doc, 0, JointType::Revolute);
    const FeatureId b = plateWithBlock(doc, 1000, JointType::Revolute);
    auto link = std::make_unique<MotionLinkFeature>();
    link->members = {{a, 1.0}, {b, 1.0}};
    link->position = 45.0 * kDeg;
    link->expressions[keyOf(b)] = "2*p";  // 90°: el bloque queda de 10×20
    const FeatureId id = doc.addFeature(std::move(link));
    REQUIRE(doc.status(id).health == Health::Ok);
    const geometry::Box first = body(doc, 1).shape.bounds();
    const geometry::Box second = body(doc, 3).shape.bounds();
    CHECK_THAT(first.max.x - first.min.x, WithinAbs((20.0 + 10.0) / std::sqrt(2.0), 1e-6));
    CHECK_THAT(second.max.x - second.min.x, WithinAbs(10.0, 1e-6));
    CHECK_THAT(second.max.y - second.min.y, WithinAbs(20.0, 1e-6));
}

TEST_CASE("La expresión usa los parámetros del diseño y se recalcula al cambiarlos", "[motion-expression]")
{
    Sliders s;
    s.doc.setParameters({{"amp", "10"}});
    makeSliders(s, "amp*sin(p)", 90.0);
    REQUIRE(s.doc.status(s.link).health == Health::Ok);
    CHECK_THAT(blockX(s.doc, 3), WithinAbs(base(3) + 10.0, 1e-9));
    s.doc.setParameters({{"amp", "2.5*4 + 10"}});
    REQUIRE(s.doc.status(s.link).health == Health::Ok);
    CHECK_THAT(blockX(s.doc, 3), WithinAbs(base(3) + 20.0, 1e-9));
    // Un parámetro llamado «p» no tapa la posición: dentro del enlace, «p» es la posición.
    s.doc.setParameters({{"amp", "10"}, {"p", "1000"}});
    REQUIRE(s.doc.status(s.link).health == Health::Ok);
    CHECK_THAT(blockX(s.doc, 3), WithinAbs(base(3) + 10.0, 1e-9));
}

TEST_CASE("La expresión del enlace se guarda y se abre; sin expresión se abre como antes", "[motion-expression]")
{
    Sliders s;
    s.doc.setParameters({{"amp", "10"}});
    makeSliders(s, "amp*sin(p)", 30.0);
    REQUIRE(s.doc.status(s.link).health == Health::Ok);
    // Un segundo enlace solo con razones (el formato de siempre).
    Sliders plain;
    plain.a = plateWithBlock(plain.doc, 0, JointType::Slider);
    plain.b = plateWithBlock(plain.doc, 1000, JointType::Slider);
    auto ratios = std::make_unique<MotionLinkFeature>();
    ratios->members = {{plain.a, 1.0}, {plain.b, -2.0}};
    ratios->position = 30.0 * kDeg;
    plain.link = plain.doc.addFeature(std::move(ratios));

    const auto roundTrip = [](const Document& doc) {
        const auto path = std::filesystem::temp_directory_path() / "nuf_enlace_expr.nuf";
        std::filesystem::remove(path);
        io::saveDocument(path, doc, {});
        auto reopened = std::make_unique<Document>();
        io::ViewState view;
        io::loadDocument(path, *reopened, view);
        std::filesystem::remove(path);
        return reopened;
    };

    const auto again = roundTrip(s.doc);
    const auto* link = dynamic_cast<const MotionLinkFeature*>(again->findFeature(s.link));
    REQUIRE(link != nullptr);
    REQUIRE(link->expressions.contains(keyOf(s.b)));
    CHECK(link->expressions.at(keyOf(s.b)) == "amp*sin(p)");
    CHECK_FALSE(link->expressions.contains(keyOf(s.a)));
    REQUIRE(again->status(s.link).health == Health::Ok);
    CHECK_THAT(blockX(*again, 3), WithinAbs(base(3) + 10.0 * std::sin(30.0 * kDeg), 1e-9));

    const auto old = roundTrip(plain.doc);
    const auto* oldLink = dynamic_cast<const MotionLinkFeature*>(old->findFeature(plain.link));
    REQUIRE(oldLink != nullptr);
    CHECK(oldLink->expressions.empty());
    REQUIRE(old->status(plain.link).health == Health::Ok);
    CHECK_THAT(blockX(*old, 1), WithinAbs(base(1) + 30.0 * kDeg, 1e-9));
    CHECK_THAT(blockX(*old, 3), WithinAbs(base(3) - 2.0 * 30.0 * kDeg, 1e-9));
}

TEST_CASE("Una expresión inválida da un error claro y el resto del modelo queda igual", "[motion-expression]")
{
    // El modelo de referencia: lo mismo pero sin el enlace.
    Document reference;
    plateWithBlock(reference, 0, JointType::Slider);
    plateWithBlock(reference, 1000, JointType::Slider);

    struct Case {
        std::string expression;
        std::string expected;  // un trozo del mensaje
    };
    const std::vector<Case> cases = {{"2*", "Miembro 2"},
                                     {"", "Miembro 2"},
                                     {"inexistente*p", "inexistente"},
                                     {"1/(p-30)", "Miembro 2"},
                                     {"p+", "Miembro 2"}};
    for (const Case& c : cases) {
        INFO("expresión: «" << c.expression << "»");
        Sliders s;
        makeSliders(s, c.expression, 30.0);
        const FeatureStatus status = s.doc.status(s.link);
        CHECK(status.health == Health::Error);
        CHECK_THAT(status.message, ContainsSubstring(c.expected));
        // Ningún cuerpo se movió: ni siquiera el miembro 1, que estaba bien.
        REQUIRE(s.doc.result().bodies.size() == reference.result().bodies.size());
        for (std::size_t i = 0; i < reference.result().bodies.size(); ++i) {
            CHECK_THAT(blockX(s.doc, i), WithinAbs(blockX(reference, i), 1e-12));
        }
    }
}

TEST_CASE("La huella de la operación cambia al cambiar la expresión de un miembro", "[motion-expression]")
{
    Sliders s;
    makeSliders(s, "10*sin(p)", 30.0);
    const Feature* link = s.doc.findFeature(s.link);
    const std::string print = io::featureFingerprint(*link);
    CHECK(io::featureFingerprint(*link->clone()) == print);  // estable
    auto changed = link->clone();
    changed->expressions[keyOf(s.b)] = "10*sin(p) + 1";
    CHECK(io::featureFingerprint(*changed) != print);
    auto removed = link->clone();
    removed->expressions.clear();
    CHECK(io::featureFingerprint(*removed) != print);
}
