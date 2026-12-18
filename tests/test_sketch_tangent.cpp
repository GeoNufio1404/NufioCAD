// Figuras que se tocan o se cruzan cerca de una tangencia: la elipse y el
// círculo del archivo del usuario y los casos de la misma familia.
//
// Cada caso comprueba lo que el usuario necesita para extruir: que cada
// región sea un perfil, que cada perfil dé un sólido válido (con el
// modelador de verdad, no solo el grafo del sketch) y que las regiones cubran
// exactamente lo dibujado (la suma de sus áreas es el área de la unión de las
// figuras: ni falta una región ni dos se solapan).

#include <nuf/geometry/Modeling.hpp>
#include <nuf/sketch/Profiles.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

using namespace nuf;
using Catch::Matchers::WithinRel;

namespace {

constexpr double kPi = std::numbers::pi;

// Sketch1 del archivo del usuario: la elipse toca el círculo en (10, 0) y,
// ojo, además lo cruza en (5,196; ±8,544): cerca de (10, 0) la elipse es más
// plana que el círculo y queda por fuera (hasta 0,186).
const sketch::Ellipse kUserEllipse1{{2.9948297638581796, 0}, 9, 7.00517023614182, kPi / 2};
const sketch::Ellipse kUserEllipse2{{33.946039807343226, 0}, 8.000181979329694, 5.989902256269839,
                                    1.5640514049990841};

sketch::Sketch userSketch1()
{
    sketch::Sketch s;
    s.addCircle({0, 0}, 10);
    s.addEllipse(kUserEllipse1);
    return s;
}

// Sketch2: la elipse algo girada; cruza el círculo en cuatro puntos y entre
// dos de ellos entra en él solo 7,6e-4.
sketch::Sketch userSketch2()
{
    sketch::Sketch s;
    s.addCircle({29.93607831841275, 0}, 10);
    s.addEllipse(kUserEllipse2);
    return s;
}

struct Extruded {
    bool solid = false;  // la extrusión no lanzó y es válida
    double volume = 0.0;
    std::string error;
};

Extruded extrudeOne(const sketch::Sketch& s, const sketch::Profile& p, double height = 1.0)
{
    Extruded r;
    try {
        geometry::ExtrudeSpec spec;
        spec.side1.distance = height;
        const geometry::Shape shape = geometry::extrude("f1", {&s, sketch::Plane::xy(), {p}}, spec);
        r.solid = shape.isValid();
        r.volume = shape.volume();
    } catch (const std::exception& e) {
        r.error = e.what();
    }
    return r;
}

bool insideCircle(sketch::Vec2 c, double r, sketch::Vec2 p) { return std::hypot(p.x - c.x, p.y - c.y) < r; }

bool insideEllipse(const sketch::Ellipse& e, sketch::Vec2 p)
{
    const double dx = p.x - e.center.x;
    const double dy = p.y - e.center.y;
    const double c = std::cos(e.rotation);
    const double s = std::sin(e.rotation);
    const double u = (dx * c + dy * s) / e.majorRadius;
    const double v = (-dx * s + dy * c) / e.minorRadius;
    return u * u + v * v < 1.0;
}

// Área de una figura (dada por «dentro») contando celdas de una rejilla fina.
double gridArea(const std::function<bool(sketch::Vec2)>& in, double x0, double y0, double x1, double y1)
{
    constexpr int kN = 2000;
    const double dx = (x1 - x0) / kN;
    const double dy = (y1 - y0) / kN;
    long long count = 0;
    for (int i = 0; i < kN; ++i) {
        for (int j = 0; j < kN; ++j) {
            count += in({x0 + (i + 0.5) * dx, y0 + (j + 0.5) * dy}) ? 1 : 0;
        }
    }
    return double(count) * dx * dy;
}

// Todos los perfiles se extruyen en un sólido válido (altura 1) con el
// volumen de su área; devuelve la suma de los volúmenes.
double requireAllExtrudable(const sketch::Sketch& s, const std::vector<sketch::Profile>& profiles)
{
    double total = 0.0;
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        INFO("perfil " << i << " de " << profiles.size() << ", área " << profiles[i].area);
        const Extruded x = extrudeOne(s, profiles[i]);
        INFO("error: " << x.error << ", volumen " << x.volume);
        CHECK(x.error.empty());
        CHECK(x.solid);
        CHECK(std::abs(x.volume - profiles[i].area) <= std::max(1e-6, 1e-4 * profiles[i].area));
        total += x.volume;
    }
    return total;
}

constexpr const char* kPinchWarning = "Las figuras se tocan casi en un punto: sepáralas o solápalas un poco";

// Como requireAllExtrudable, pero una región que pasa dos veces por un punto
// puede, en vez de extruirse, dar el aviso de las figuras que se tocan en un
// punto (nunca otro error ni un sólido no válido). Devuelve la suma de los
// volúmenes más el área de las avisadas; «warned» cuenta los avisos.
double requireExtrudableOrWarned(const sketch::Sketch& s, const std::vector<sketch::Profile>& profiles, int& warned)
{
    double total = 0.0;
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        INFO("perfil " << i << " de " << profiles.size() << ", área " << profiles[i].area);
        const Extruded x = extrudeOne(s, profiles[i]);
        INFO("error: " << x.error << ", volumen " << x.volume);
        if (x.error == kPinchWarning) {
            ++warned;
            total += profiles[i].area;
            continue;
        }
        CHECK(x.error.empty());
        CHECK(x.solid);
        CHECK(std::abs(x.volume - profiles[i].area) <= std::max(1e-6, 1e-4 * profiles[i].area));
        total += x.volume;
    }
    return total;
}

void dump(const char* name, const sketch::Sketch& s)
{
    const auto profiles = sketch::findProfiles(s);
    std::printf("\n== %s: %zu perfiles\n", name, profiles.size());
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        const auto& p = profiles[i];
        const Extruded x = extrudeOne(s, p);
        std::printf("  perfil %zu: area %.6f, %zu aristas, %zu agujeros, solido %d, volumen %.6f %s\n", i, p.area,
                    p.outer.edges.size(), p.holes.size(), int(x.solid), x.volume, x.error.c_str());
        for (const auto& e : p.outer.edges) {
            if (e.trim) {
                std::printf("    e%llu tramo (%.9f, %.9f) -> (%.9f, %.9f)\n", (unsigned long long)e.entity,
                            e.trim->start.x, e.trim->start.y, e.trim->end.x, e.trim->end.y);
            } else {
                std::printf("    e%llu entera\n", (unsigned long long)e.entity);
            }
        }
    }
}

// Círculo de radio 10 en el origen y otro de radio 5 dentro, a «gap» de
// tocarlo por dentro en (10, 0) (gap < 0: lo pasa).
sketch::Sketch innerCircles(double gap)
{
    sketch::Sketch s;
    s.addCircle({0, 0}, 10);
    s.addCircle({5 - gap, 0}, 5);
    return s;
}

} // namespace

TEST_CASE("Tangencias: la elipse y el círculo del usuario (Sketch1) dan todas sus regiones extruibles",
          "[sketch][tangencias]")
{
    const sketch::Sketch s = userSketch1();
    const auto profiles = sketch::findProfiles(s);
    // La parte común, lo del círculo fuera de la elipse y las dos puntas de la
    // elipse fuera del círculo (que se tocan en (10, 0)).
    CHECK(profiles.size() == 4);
    const double total = requireAllExtrudable(s, profiles);
    const double expected = gridArea(
        [](sketch::Vec2 p) { return insideCircle({0, 0}, 10, p) || insideEllipse(kUserEllipse1, p); }, -11, -11, 11,
        11);
    CHECK_THAT(total, WithinRel(expected, 3e-3));
}

TEST_CASE("Tangencias: la elipse y el círculo del usuario (Sketch2) dan todas sus regiones extruibles",
          "[sketch][tangencias]")
{
    const sketch::Sketch s = userSketch2();
    const auto profiles = sketch::findProfiles(s);
    // Común, círculo fuera de la elipse, dos puntas fuera y la lente fina
    // (7,6e-4) donde la elipse entra en el círculo.
    CHECK(profiles.size() == 5);
    const double total = requireAllExtrudable(s, profiles);
    const double expected = gridArea(
        [](sketch::Vec2 p) { return insideCircle({29.93607831841275, 0}, 10, p) || insideEllipse(kUserEllipse2, p); },
        19, -11, 41, 11);
    CHECK_THAT(total, WithinRel(expected, 3e-3));
}

TEST_CASE("Tangencias: una elipse cruzada por una recta da dos regiones extruibles", "[sketch][tangencias]")
{
    sketch::Sketch s;
    s.addEllipse({{0, 0}, 10, 5, 0.3});
    s.addLine({-20, 1}, {20, 1});
    const auto profiles = sketch::findProfiles(s);
    CHECK(profiles.size() == 2);
    CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(kPi * 10 * 5, 1e-3));
}

TEST_CASE("Tangencias: elipse dentro del círculo tocándolo en un punto", "[sketch][tangencias]")
{
    // Eje mayor de la elipse a lo largo de X, de -8 a 10: toca el círculo
    // solo en (10, 0) (allí es más curva que él, así que queda por dentro).
    sketch::Sketch s;
    s.addCircle({0, 0}, 10);
    s.addEllipse({{1, 0}, 9, 5, 0.0});
    const auto profiles = sketch::findProfiles(s);
    REQUIRE(profiles.size() == 2);
    CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(kPi * 100, 1e-3));
    const auto smaller = std::ranges::min_element(profiles, {}, &sketch::Profile::area);
    CHECK_THAT(smaller->area, WithinRel(kPi * 9 * 5, 1e-3));  // la elipse sola
}

TEST_CASE("Tangencias: círculo dentro de otro tocándolo en un punto", "[sketch][tangencias]")
{
    const sketch::Sketch s = innerCircles(0.0);
    const auto profiles = sketch::findProfiles(s);
    // El círculo pequeño y la «luna» entre los dos (no el círculo grande
    // entero encima del pequeño: las dos regiones no se solapan).
    REQUIRE(profiles.size() == 2);
    CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(kPi * 100, 1e-3));
}

TEST_CASE("Tangencias: dos círculos que se tocan por fuera", "[sketch][tangencias]")
{
    sketch::Sketch s;
    s.addCircle({0, 0}, 5);
    s.addCircle({10, 0}, 5);
    const auto profiles = sketch::findProfiles(s);
    REQUIRE(profiles.size() == 2);
    CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(2 * kPi * 25, 1e-3));
}

TEST_CASE("Tangencias: círculo inscrito en un cuadrado (rectas tangentes)", "[sketch][tangencias]")
{
    sketch::Sketch s;
    s.addCircle({0, 0}, 5);
    s.addLine({-5, -5}, {5, -5});
    s.addLine({5, -5}, {5, 5});
    s.addLine({5, 5}, {-5, 5});
    s.addLine({-5, 5}, {-5, -5});
    const auto profiles = sketch::findProfiles(s);
    // El círculo y las cuatro esquinas.
    REQUIRE(profiles.size() == 5);
    CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(100.0, 1e-3));
}

TEST_CASE("Tangencias: casi tangentes según la tolerancia (1e-6)", "[sketch][tangencias]")
{
    SECTION("separados 1e-4: el pequeño es un agujero del grande")
    {
        const sketch::Sketch s = innerCircles(1e-4);
        const auto profiles = sketch::findProfiles(s);
        REQUIRE(profiles.size() == 2);
        CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(kPi * 100, 1e-3));
        CHECK(std::ranges::any_of(profiles, [](const sketch::Profile& p) { return p.holes.size() == 1; }));
    }
    SECTION("separados 1e-9: se tocan, como la tangencia exacta")
    {
        const sketch::Sketch s = innerCircles(1e-9);
        const auto profiles = sketch::findProfiles(s);
        REQUIRE(profiles.size() == 2);
        CHECK(std::ranges::none_of(profiles, [](const sketch::Profile& p) { return !p.holes.empty(); }));
        CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(kPi * 100, 1e-3));
    }
    // Separados 1e-6 o 1e-7, o solapados 1e-9 o 1e-7: para el sketch se tocan
    // (dentro de la tolerancia) y salen las mismas dos regiones; el círculo
    // pequeño siempre se extruye. La «luna» se extruye o da el aviso de las
    // figuras que se tocan en un punto: ver la prueba de la luna girada.
    for (const double gap : {1e-6, 1e-7, -1e-9, -1e-7}) {
        DYNAMIC_SECTION("separados " << gap << ": las dos regiones de una tangencia")
        {
            const sketch::Sketch s = innerCircles(gap);
            const auto profiles = sketch::findProfiles(s);
            REQUIRE(profiles.size() == 2);
            CHECK(std::ranges::none_of(profiles, [](const sketch::Profile& p) { return !p.holes.empty(); }));
            CHECK_THAT(profiles[0].area + profiles[1].area, WithinRel(kPi * 100, 1e-3));
            const auto disk = std::ranges::min_element(profiles, {}, &sketch::Profile::area);
            CHECK_THAT(disk->area, WithinRel(kPi * 25, 1e-6));
            const Extruded x = extrudeOne(s, *disk);
            CHECK(x.solid);
            CHECK_THAT(x.volume, WithinRel(kPi * 25, 1e-6));
        }
    }
}

// --- Escenas giradas (casos de la revisión R-T1) ------------------------------
//
// Girar la escena mueve el punto de contacto respecto a la costura de los
// círculos (ángulo 0), donde la arista cerrada empieza y acaba.

namespace {

sketch::Vec2 rot(sketch::Vec2 p, double a)
{
    return {p.x * std::cos(a) - p.y * std::sin(a), p.x * std::sin(a) + p.y * std::cos(a)};
}

sketch::Geometry rotated(const sketch::Geometry& g, double a)
{
    if (const auto* l = std::get_if<sketch::Line>(&g)) {
        return sketch::Line{rot(l->start, a), rot(l->end, a)};
    }
    if (const auto* c = std::get_if<sketch::Circle>(&g)) {
        return sketch::Circle{rot(c->center, a), c->radius};
    }
    if (const auto* r = std::get_if<sketch::Arc>(&g)) {
        return sketch::Arc{rot(r->center, a), r->radius, r->startAngle + a, r->endAngle + a};
    }
    if (const auto* e = std::get_if<sketch::Ellipse>(&g)) {
        return sketch::Ellipse{rot(e->center, a), e->majorRadius, e->minorRadius, e->rotation + a};
    }
    if (const auto* b = std::get_if<sketch::BSpline>(&g)) {
        sketch::BSpline s = *b;
        for (auto& p : s.poles) {
            p = rot(p, a);
        }
        return s;
    }
    return g;
}

std::vector<sketch::Geometry> rect(double x0, double y0, double x1, double y1)
{
    return {sketch::Line{{x0, y0}, {x1, y0}}, sketch::Line{{x1, y0}, {x1, y1}}, sketch::Line{{x1, y1}, {x0, y1}},
            sketch::Line{{x0, y1}, {x0, y0}}};
}

struct Scene {
    std::string name;
    std::vector<sketch::Geometry> items;
    int count = 0;       // perfiles esperados
    double area = 0.0;   // área de la unión de las figuras (= suma de los perfiles)
    double rel = 1e-6;   // margen relativo del área
};

double lensArea(double r, double d) { return 2 * r * r * std::acos(d / (2 * r)) - (d / 2) * std::sqrt(4 * r * r - d * d); }

std::vector<Scene> rotatedScenes()
{
    std::vector<Scene> v;
    v.push_back({"círculos tangentes por fuera", {sketch::Circle{{0, 0}, 5}, sketch::Circle{{10, 0}, 5}}, 2, 50 * kPi});
    v.push_back({"círculos tangentes por dentro", {sketch::Circle{{0, 0}, 10}, sketch::Circle{{5, 0}, 5}}, 2, 100 * kPi});
    v.push_back({"círculos tangentes por dentro a 130°",
                 {sketch::Circle{{0, 0}, 10}, sketch::Circle{{4 * std::cos(2.27), 4 * std::sin(2.27)}, 6}}, 2, 100 * kPi});
    v.push_back({"elipse tangente por dentro (eje mayor)", {sketch::Circle{{0, 0}, 10}, sketch::Ellipse{{1, 0}, 9, 5, 0}}, 2,
                 100 * kPi});
    v.push_back({"elipse tangente por dentro (eje menor)", {sketch::Circle{{0, 0}, 10}, sketch::Ellipse{{0, 7}, 4, 3, 0}}, 2,
                 100 * kPi});
    v.push_back({"elipse tangente por fuera", {sketch::Circle{{0, 0}, 5}, sketch::Ellipse{{14, 0}, 9, 4, 0}}, 2, 61 * kPi});
    {
        Scene c{"4 círculos tangentes entre sí y a un rectángulo", {}, 14, 16.0};
        for (int k = 0; k < 4; ++k) {
            c.items.push_back(sketch::Circle{{2.0 * k, 0}, 1});
        }
        for (auto& g : rect(-1, -1, 7, 1)) {
            c.items.push_back(g);
        }
        v.push_back(c);
    }
    {
        Scene c{"elipse inscrita en un rectángulo", {sketch::Ellipse{{0, 0}, 6, 3, 0}}, 5, 72.0};
        for (auto& g : rect(-6, -3, 6, 3)) {
            c.items.push_back(g);
        }
        v.push_back(c);
    }
    v.push_back({"círculo interior separado 1e-9", {sketch::Circle{{0, 0}, 10}, sketch::Circle{{5 - 1e-9, 0}, 5}}, 2,
                 100 * kPi});
    v.push_back({"círculo interior separado 1e-4", {sketch::Circle{{0, 0}, 10}, sketch::Circle{{5 - 1e-4, 0}, 5}}, 2,
                 100 * kPi});
    v.push_back({"elipse interior separada 1e-9", {sketch::Circle{{0, 0}, 10}, sketch::Ellipse{{1 - 1e-9, 0}, 9, 5, 0}}, 2,
                 100 * kPi});
    v.push_back({"elipse interior separada 1e-4", {sketch::Circle{{0, 0}, 10}, sketch::Ellipse{{1 - 1e-4, 0}, 9, 5, 0}}, 2,
                 100 * kPi});
    for (double d : {1e-2, 1e-3}) {
        v.push_back({"lente fina " + std::to_string(d), {sketch::Circle{{0, 0}, 10}, sketch::Circle{{20 - d, 0}, 10}}, 3,
                     200 * kPi - lensArea(10, 20 - d)});
    }
    return v;
}

} // namespace

TEST_CASE("Tangencias: la misma escena girada da las mismas regiones extruibles", "[sketch][tangencias]")
{
    for (const Scene& sc : rotatedScenes()) {
        for (const double angle : {0.0, 0.3, kPi / 2, kPi, 1.234}) {
            for (const bool reversedOrder : {false, true}) {
                DYNAMIC_SECTION(sc.name << " | giro " << angle << (reversedOrder ? " | orden inverso" : ""))
                {
                    sketch::Sketch s;
                    for (std::size_t k = 0; k < sc.items.size(); ++k) {
                        s.addGeometry(rotated(sc.items[reversedOrder ? sc.items.size() - 1 - k : k], angle));
                    }
                    const auto profiles = sketch::findProfiles(s);
                    CHECK(int(profiles.size()) == sc.count);
                    double sum = 0.0;
                    for (const auto& p : profiles) {
                        sum += p.area;
                    }
                    // La suma de las áreas exactas es la unión: ni falta ni se solapa nada.
                    CHECK_THAT(sum, WithinRel(sc.area, sc.rel));
                    // Cada región se extruye o, si pasa dos veces por un punto
                    // y el modelador no la da válida, avisa de ello en español.
                    int warned = 0;
                    CHECK_THAT(requireExtrudableOrWarned(s, profiles, warned), WithinRel(sc.area, 1e-3));
                }
            }
        }
    }
}

TEST_CASE("Tangencias: elipse cerca del círculo por dentro, sin tocarlo, es un agujero", "[sketch][tangencias]")
{
    for (const double gap : {1e-4, 1e-3, 3e-3, 1e-2}) {
        for (const double angle : {0.0, 0.3, 1.0, 2.0}) {
            DYNAMIC_SECTION("separación " << gap << " | giro " << angle)
            {
                sketch::Sketch s;
                s.addGeometry(rotated(sketch::Circle{{0, 0}, 10}, angle));
                s.addGeometry(rotated(sketch::Ellipse{{1 - gap, 0}, 9, 5, 0}, angle));
                const auto profiles = sketch::findProfiles(s);
                REQUIRE(profiles.size() == 2);
                CHECK(profiles[0].holes.size() + profiles[1].holes.size() == 1);
                CHECK_THAT(profiles[0].area + profiles[1].area, WithinRel(100 * kPi, 1e-6));
            }
        }
    }
}

namespace {

sketch::BSpline wavySpline(double dy)
{
    sketch::BSpline sp;
    for (int k = 0; k < 60; ++k) {
        sp.poles.push_back({double(k), std::sin(k * 0.7) * 3 + dy});
        sp.weights.push_back(1);
    }
    return sp;
}

// Sketches con curvas encimadas o casi encimadas (copiar y pegar en el sitio,
// redibujar una curva encima…).
std::vector<std::pair<std::string, sketch::Sketch>> overlappingSketches()
{
    std::vector<std::pair<std::string, sketch::Sketch>> v;
    {
        sketch::Sketch s;
        s.addCircle({0, 0}, 10);
        s.addCircle({0, 0}, 10);
        v.emplace_back("círculo duplicado", s);
    }
    {
        sketch::Sketch s;
        s.addBSpline(wavySpline(0));
        s.addBSpline(wavySpline(0));
        s.addLine({0, 0}, {59, std::sin(59 * 0.7) * 3});
        v.emplace_back("spline de 60 polos duplicada + recta", s);
    }
    {
        sketch::Sketch s;
        s.addBSpline(wavySpline(0));
        s.addBSpline(wavySpline(1e-7));
        s.addLine({0, 0}, {59, std::sin(59 * 0.7) * 3});
        v.emplace_back("spline de 60 polos y su copia a 1e-7 + recta", s);
    }
    {
        sketch::Sketch s;  // referencia: la misma spline sin copia
        s.addBSpline(wavySpline(0));
        s.addLine({0, 0}, {59, std::sin(59 * 0.7) * 3});
        v.emplace_back("spline de 60 polos + recta (sin copia)", s);
    }
    {
        sketch::Sketch s;
        for (int k = 0; k < 20; ++k) {
            s.addEllipse({{0, 0}, 10, 10 - 1e-3 * k, 0.0});
        }
        v.emplace_back("20 elipses casi iguales (se tocan en los vértices)", s);
    }
    {
        sketch::Sketch s;
        for (int k = 0; k < 20; ++k) {
            s.addCircle({0, 0}, 10);
        }
        v.emplace_back("20 círculos iguales", s);
    }
    {
        sketch::Sketch s;
        s.addEllipse({{0, 0}, 10, 5, 0.0});
        s.addEllipse({{0, 0}, 10, 5, 0.0});
        v.emplace_back("elipse duplicada", s);
    }
    return v;
}

} // namespace

TEST_CASE("Tangencias: una curva cerrada duplicada es una sola región", "[sketch][tangencias]")
{
    SECTION("círculo")
    {
        sketch::Sketch s;
        s.addCircle({0, 0}, 10);
        s.addCircle({0, 0}, 10);
        const auto profiles = sketch::findProfiles(s);
        REQUIRE(profiles.size() == 1);
        CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(100 * kPi, 1e-6));
    }
    SECTION("20 círculos iguales")
    {
        sketch::Sketch s;
        for (int k = 0; k < 20; ++k) {
            s.addCircle({0, 0}, 10);
        }
        CHECK(sketch::findProfiles(s).size() == 1);
    }
    SECTION("círculo duplicado y cortado por un diámetro")
    {
        sketch::Sketch s;
        s.addCircle({3, 4}, 10);
        s.addCircle({3, 4}, 10);
        s.addLine({-7, 4}, {13, 4});
        const auto profiles = sketch::findProfiles(s);
        REQUIRE(profiles.size() == 2);
        CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(100 * kPi, 1e-6));
    }
    SECTION("elipse")
    {
        sketch::Sketch s;
        s.addEllipse({{0, 0}, 10, 5, 0.4});
        s.addEllipse({{0, 0}, 10, 5, 0.4});
        CHECK(sketch::findProfiles(s).size() == 1);
    }
    SECTION("spline duplicada (y su copia a 1e-7) cerrada por una recta: como una sola")
    {
        sketch::Sketch single;
        single.addBSpline(wavySpline(0));
        single.addLine({0, 0}, {59, std::sin(59 * 0.7) * 3});
        const auto expected = sketch::findProfiles(single);
        for (const double dy : {0.0, 1e-7}) {
            sketch::Sketch s;
            s.addBSpline(wavySpline(0));
            s.addBSpline(wavySpline(dy));
            s.addLine({0, 0}, {59, std::sin(59 * 0.7) * 3});
            const auto profiles = sketch::findProfiles(s);
            CHECK(profiles.size() == expected.size());
        }
    }
}

TEST_CASE("Tangencias: las curvas encimadas no congelan findProfiles (menos de 5 s)", "[sketch][tangencias]")
{
    for (const auto& [name, s] : overlappingSketches()) {
        const auto start = std::chrono::steady_clock::now();
        const auto profiles = sketch::findProfiles(s);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        INFO(name << ": " << ms << " ms, " << profiles.size() << " perfiles");
        // Vigila la congelación (antes del arreglo: 50 s o más), no el tiempo fino: con la máquina cargada
        // (otras compilaciones) las 20 elipses tardan 1-2 s. El banco [.bench-tangencias] mide el tiempo.
        CHECK(ms < 5000.0);
    }
}

TEST_CASE("Tangencias: tiempo de findProfiles con curvas encimadas", "[.bench-encimadas]")
{
    for (const auto& [name, s] : overlappingSketches()) {
        constexpr int kRuns = 3;
        std::size_t count = 0;
        const auto start = std::chrono::steady_clock::now();
        for (int k = 0; k < kRuns; ++k) {
            count = sketch::findProfiles(s).size();
        }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / kRuns;
        std::printf("%-55s %10.2f ms, %zu perfiles\n", name.c_str(), ms, count);
    }
}

TEST_CASE("Tangencias: la luna de una casi tangencia se extruye o avisa en español", "[sketch][tangencias]")
{
    for (const double gap : {1e-6, 1e-7, -1e-9, -1e-7}) {
        for (const double angle : {0.0, 0.3, kPi / 2, kPi, 1.234}) {
            DYNAMIC_SECTION("separados " << gap << " | giro " << angle)
            {
                sketch::Sketch s;
                s.addCircle({0, 0}, 10);
                s.addCircle(rot({5 - gap, 0}, angle), 5);
                int warned = 0;
                CHECK_THAT(requireExtrudableOrWarned(s, sketch::findProfiles(s), warned), WithinRel(kPi * 100, 1e-3));
            }
        }
    }
}

// Regresiones de la vuelta 2 (R-T1b): lo que develop ya resolvía bien con
// rectas y círculos no puede empeorar.
namespace {

double sumAreas(const std::vector<sketch::Profile>& profiles)
{
    double sum = 0.0;
    for (const auto& p : profiles) {
        sum += p.area;
    }
    return sum;
}

// Área del casquete de un círculo de radio r cortado a profundidad d.
double capArea(double r, double d)
{
    return r * r * std::acos((r - d) / r) - (r - d) * std::sqrt(2 * r * d - d * d);
}

} // namespace

TEST_CASE("Tangencias: una recta mucho más larga que el círculo lo parte en dos", "[sketch][tangencias]")
{
    for (const double half : {8.0, 50.0, 200.0}) {
        for (const double d : {0.01, 0.1, 0.5, 1.0, 2.0, 5.0}) {
            for (const double angle : {0.0, 0.3, 1.234, kPi / 2}) {
                sketch::Sketch s;
                s.addGeometry(rotated(sketch::Circle{{0, 0}, 5}, angle));
                s.addGeometry(rotated(sketch::Line{{half, 5 - d}, {-half, 5 - d}}, angle));
                const auto profiles = sketch::findProfiles(s);
                INFO("semilargo " << half << ", profundidad " << d << ", giro " << angle);
                CHECK(profiles.size() == 2);
                CHECK(std::abs(sumAreas(profiles) - 25 * kPi) < 1e-3);
            }
        }
    }
}

TEST_CASE("Tangencias: un círculo que asoma por un lado de un rectángulo no hace desaparecer nada", "[sketch][tangencias]")
{
    for (const double d : {2e-6, 3.9e-6, 4.1e-6, 8e-6, 1e-5, 1e-4, 1e-3, 1e-2, 0.1, 1.0, 3.0}) {
        for (const double angle : {0.0, 0.3, 1.234, kPi / 2}) {
            sketch::Sketch s;
            s.addGeometry(rotated(sketch::Circle{{0, 0}, 5}, angle));
            for (const auto& g : rect(-8, -8, 8, 5 - d)) {
                s.addGeometry(rotated(g, angle));
            }
            const auto profiles = sketch::findProfiles(s);
            INFO("asoma " << d << ", giro " << angle);
            CHECK(profiles.size() >= 2);
            if (d >= 1e-2) {
                CHECK(profiles.size() == 3);
            }
            CHECK(std::abs(sumAreas(profiles) - (16 * (13 - d) + capArea(5, d))) < 1e-4);
        }
    }
}

TEST_CASE("Tangencias: un círculo que asoma 1e-4 por debajo de un cuadrado sigue dando sus regiones", "[sketch][tangencias]")
{
    for (const double angle : {0.0, 0.3, 1.234, kPi / 2, kPi, -kPi / 3, 2.5}) {
        sketch::Sketch s;
        s.addGeometry(rotated(sketch::Circle{{0, 0}, 5}, angle));
        for (const auto& g : rect(-5, -5 + 1e-4, 5, 5)) {
            s.addGeometry(rotated(g, angle));
        }
        const auto profiles = sketch::findProfiles(s);
        INFO("giro " << angle);
        CHECK(profiles.size() >= 5);
        CHECK(std::abs(sumAreas(profiles) - 99.999) < 1e-3);
    }
}

TEST_CASE("Tangencias: las dos rectas del adversario (semilla 20261202) cubren todas las figuras", "[sketch][tangencias]")
{
    {
        sketch::Sketch s;
        s.addCircle({0, 4}, 2);
        s.addCircle({5, 4}, 2);
        s.addLine({7, 4}, {0, 2});
        const auto profiles = sketch::findProfiles(s);
        CHECK(std::abs(sumAreas(profiles) - 8 * kPi) < 1e-6);
    }
    {
        sketch::Sketch s;
        s.addCircle({3, 5}, 1);
        for (const auto& g : rect(1, 1, 6, 2)) {
            s.addGeometry(g);
        }
        s.addLine({2, 5}, {3, 2});
        const auto profiles = sketch::findProfiles(s);
        CHECK(std::abs(sumAreas(profiles) - (kPi + 5.0)) < 1e-6);
    }
}

TEST_CASE("Tangencias: BSpline::pointAt con un parámetro que no es un número no se cae", "[sketch][tangencias]")
{
    sketch::BSpline b;
    b.degree = 3;
    for (int k = 0; k < 6; ++k) {
        b.poles.push_back({double(k), double(k % 2)});
        b.weights.push_back(1.0);
    }
    const auto p = b.pointAt(std::numeric_limits<double>::quiet_NaN());
    CHECK(std::isnan(p.x));
    CHECK(std::isnan(p.y));
}

TEST_CASE("Tangencias: tiempo de findProfiles con curvas que se cruzan", "[.bench-tangencias]")
{
    // 30 círculos y 30 elipses en una rejilla, cada uno cruzando a sus vecinos.
    sketch::Sketch s;
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 5; ++j) {
            s.addCircle({i * 8.0, j * 8.0}, 5.0);
            s.addEllipse({{i * 8.0 + 4.0, j * 8.0 + 4.0}, 6.0, 3.0, 0.1 * (i + j)});
        }
    }
    const auto start = std::chrono::steady_clock::now();
    constexpr int kRuns = 5;
    std::size_t count = 0;
    for (int k = 0; k < kRuns; ++k) {
        count = sketch::findProfiles(s).size();
    }
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / kRuns;
    std::printf("\nfindProfiles con 60 curvas que se cruzan: %.1f ms, %zu perfiles\n", ms, count);
}

TEST_CASE("Tangencias: diagnóstico de la luna girada con BRepCheck", "[.diag-luna]")
{
    for (const Scene& sc : rotatedScenes()) {
        for (const double angle : {0.0, 0.3, kPi / 2, kPi, 1.234}) {
            sketch::Sketch s;
            for (const auto& g : sc.items) {
                s.addGeometry(rotated(g, angle));
            }
            std::printf("%s | giro %.3f:", sc.name.c_str(), angle);
            for (const auto& p : sketch::findProfiles(s)) {
                const Extruded x = extrudeOne(s, p);
                std::printf(" [%.3f %s]", p.area,
                            x.error == kPinchWarning ? "aviso" : x.solid ? "ok" : x.error.empty() ? "MAL" : "error");
            }
            std::printf("\n");
            std::fflush(stdout);
        }
    }
}

TEST_CASE("Tangencias: diagnóstico de los sketches del usuario", "[.diag-tangencias]")
{
    dump("Sketch1", userSketch1());
    dump("Sketch2", userSketch2());
    dump("circulo dentro de circulo, tangentes en (10, 0)", innerCircles(0.0));
    {
        sketch::Sketch poke;
        poke.addCircle({0, 0}, 10);
        poke.addCircle(rot({5 + 1e-9, 0}, 0.3), 5);
        dump("circulo que asoma 1e-9, girado 0.3", poke);
    }
    for (const double angle : {0.0, kPi / 2}) {
        sketch::Sketch lens;
        lens.addGeometry(rotated(sketch::Circle{{0, 0}, 10}, angle));
        lens.addGeometry(rotated(sketch::Circle{{20 - 1e-2, 0}, 10}, angle));
        dump(angle == 0.0 ? "lente 1e-2 sin girar" : "lente 1e-2 girada pi/2", lens);
    }

    sketch::Sketch outer;  // tangencia externa exacta
    outer.addCircle({0, 0}, 5);
    outer.addCircle({10, 0}, 5);
    dump("dos circulos tangentes por fuera", outer);

    sketch::Sketch ellipseIn;
    ellipseIn.addCircle({0, 0}, 10);
    ellipseIn.addEllipse({{1, 0}, 9, 5, 0.0});
    dump("elipse dentro del circulo, tangente en (10, 0)", ellipseIn);

    sketch::Sketch ellipseLine;  // elipse cruzada por una recta (sin tangencias)
    ellipseLine.addEllipse({{0, 0}, 10, 5, 0.3});
    ellipseLine.addLine({-20, 1}, {20, 1});
    dump("elipse cruzada por una recta", ellipseLine);

    for (double gap : {1e-4, 1e-6, 1e-7, 1e-9, -1e-9, -1e-7}) {
        char name[96];
        std::snprintf(name, sizeof name, "circulo interior separado %g", gap);
        dump(name, innerCircles(gap));
    }
}

TEST_CASE("Tangencias: círculos tangentes por dentro extruyen sin aviso en todos los giros", "[sketch][tangencias]")
{
    const double r10 = kPi * 100;
    const double r5 = kPi * 25;
    for (const double gap : {0.0, 1e-9}) {
        for (const double angle : {0.0, 0.3, kPi / 2, kPi, 1.234, -kPi / 3, kPi / 7}) {
            DYNAMIC_SECTION("separación " << gap << " | giro " << angle)
            {
                sketch::Sketch s;
                s.addGeometry(rotated(sketch::Circle{{0, 0}, 10}, angle));
                s.addGeometry(rotated(sketch::Circle{{5 - gap, 0}, 5}, angle));
                const auto profiles = sketch::findProfiles(s);
                REQUIRE(profiles.size() == 2);
                // Ninguna región da el aviso: cada una es un sólido válido.
                CHECK_THAT(requireAllExtrudable(s, profiles), WithinRel(r10, 1e-3));
                const auto smaller = std::ranges::min_element(profiles, {}, &sketch::Profile::area);
                CHECK_THAT(smaller->area, WithinRel(r5, 1e-3));
            }
        }
    }
}

TEST_CASE("Tangencias: un contorno en ocho nunca pierde un lóbulo sin avisar", "[sketch][tangencias]")
{
    // Perfil hecho a mano (findProfiles no lo genera): un contorno que pasa
    // dos veces por (0,0) con dos lóbulos que NO están uno dentro del otro.
    // La cara partida no puede quedarse con un lóbulo (volumen 8 de 16).
    for (const double angle : {0.0, 0.3, kPi / 2, kPi, -kPi / 3}) {
        DYNAMIC_SECTION("giro " << angle)
        {
            const auto rot = [angle](sketch::Vec2 p) {
                return sketch::Vec2{p.x * std::cos(angle) - p.y * std::sin(angle),
                                    p.x * std::sin(angle) + p.y * std::cos(angle)};
            };
            const std::vector<sketch::Vec2> pts{{0, 0}, {4, -2}, {4, 2}, {0, 0}, {-4, 2}, {-4, -2}, {0, 0}};
            sketch::Sketch s;
            sketch::Profile p;
            for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
                const sketch::EntityId id = s.addGeometry(sketch::Line{rot(pts[i]), rot(pts[i + 1])});
                p.outer.edges.push_back({id, false, std::nullopt});
                p.outer.polygon.push_back(rot(pts[i]));
            }
            p.outer.area = 16.0;
            p.area = 16.0;
            const Extruded x = extrudeOne(s, p);
            INFO("error: " << x.error << ", volumen " << x.volume);
            if (x.error.empty()) {
                CHECK(std::abs(x.volume - 16.0) < 1e-3);
            }
        }
    }
}
