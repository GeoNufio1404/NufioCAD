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
    // pequeño siempre se extruye. La «luna» no la puede construir hoy el
    // modelador (tolerancia de OpenCASCADE 1e-7 < 1e-6 del sketch): ver la
    // prueba oculta [.tangencias-pendiente].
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

TEST_CASE("Tangencias: la luna de una casi tangencia se extruye (pendiente del modelador)",
          "[.tangencias-pendiente]")
{
    for (const double gap : {1e-6, 1e-7, -1e-9, -1e-7}) {
        DYNAMIC_SECTION("separados " << gap)
        {
            const sketch::Sketch s = innerCircles(gap);
            CHECK_THAT(requireAllExtrudable(s, sketch::findProfiles(s)), WithinRel(kPi * 100, 1e-3));
        }
    }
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

TEST_CASE("Tangencias: diagnóstico de los sketches del usuario", "[.diag-tangencias]")
{
    dump("Sketch1", userSketch1());
    dump("Sketch2", userSketch2());
    dump("circulo dentro de circulo, tangentes en (10, 0)", innerCircles(0.0));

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
