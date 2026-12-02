// Figuras que se tocan o se cruzan cerca de una tangencia: la elipse dentro
// del círculo del archivo del usuario y los casos de la misma familia.

#include <nuf/geometry/Modeling.hpp>
#include <nuf/sketch/Profiles.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

using namespace nuf;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kPi = std::numbers::pi;

// Sketch1 del archivo del usuario: la elipse toca el círculo en (10, 0).
sketch::Sketch userSketch1()
{
    sketch::Sketch s;
    s.addCircle({0, 0}, 10);
    s.addEllipse({{2.9948297638581796, 0}, 9, 7.00517023614182, kPi / 2});
    return s;
}

// Sketch2: casi la misma figura, con la elipse algo girada.
sketch::Sketch userSketch2()
{
    sketch::Sketch s;
    s.addCircle({29.93607831841275, 0}, 10);
    s.addEllipse({{33.946039807343226, 0}, 8.000181979329694, 5.989902256269839, 1.5640514049990841});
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

} // namespace

TEST_CASE("Tangencias: diagnóstico de los sketches del usuario", "[.diag-tangencias]")
{
    dump("Sketch1", userSketch1());
    dump("Sketch2", userSketch2());

    sketch::Sketch inner;  // tangencia interna exacta de dos círculos
    inner.addCircle({0, 0}, 10);
    inner.addCircle({5, 0}, 5);
    dump("circulo dentro de circulo, tangentes en (10, 0)", inner);

    sketch::Sketch outer;  // tangencia externa exacta
    outer.addCircle({0, 0}, 5);
    outer.addCircle({10, 0}, 5);
    dump("dos circulos tangentes por fuera", outer);

    sketch::Sketch lineGap;  // rectángulo con una esquina abierta 5e-7
    lineGap.addLine({0, 0}, {10, 0});
    lineGap.addLine({10, 0}, {10, 10});
    lineGap.addLine({10, 10}, {0, 10});
    lineGap.addLine({0, 10}, {0, 5e-7});
    dump("rectangulo con una esquina abierta 5e-7", lineGap);

    sketch::Sketch ellipseLine;  // elipse cruzada por una recta (sin tangencias)
    ellipseLine.addEllipse({{0, 0}, 10, 5, 0.3});
    ellipseLine.addLine({-20, 1}, {20, 1});
    dump("elipse cruzada por una recta", ellipseLine);

    for (double gap : {1e-4, 1e-6, 1e-7, 1e-9}) {
        sketch::Sketch s;
        s.addCircle({0, 0}, 10);
        s.addCircle({5 - gap, 0}, 5);
        char name[96];
        std::snprintf(name, sizeof name, "circulo interior separado %g", gap);
        dump(name, s);
    }
}
