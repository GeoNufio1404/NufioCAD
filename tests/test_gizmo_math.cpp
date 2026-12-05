// GZ1: matemática pura del arrastre del gizmo (cuadrado de plano, giro libre en pantalla).
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <nuf/render/GizmoMath.hpp>

#include <cmath>
#include <numbers>

using Catch::Approx;
namespace gz = nuf::render::gizmo;

namespace {
gz::Triple applyTo(const gz::Matrix3& m, const gz::Triple& v)
{
    return {m[0] * v[0] + m[1] * v[1] + m[2] * v[2], m[3] * v[0] + m[4] * v[1] + m[5] * v[2],
            m[6] * v[0] + m[7] * v[1] + m[8] * v[2]};
}
}

TEST_CASE("GZ1: el rayo corta el plano XY en el punto esperado", "[gizmo]")
{
    // Un rayo desde (3, 4, 10) hacia -Z corta el plano Z = 2 en (3, 4, 2).
    const auto hit = gz::rayPlaneHit({3, 4, 10}, {0, 0, -1}, {0, 0, 2}, {0, 0, 1});
    REQUIRE(hit.has_value());
    CHECK((*hit)[0] == Approx(3.0));
    CHECK((*hit)[1] == Approx(4.0));
    CHECK((*hit)[2] == Approx(2.0));
    // Inclinado: el corte sigue en el plano.
    const auto slanted = gz::rayPlaneHit({0, 0, 10}, {1, 2, -2}, {0, 0, 0}, {0, 0, 1});
    REQUIRE(slanted.has_value());
    CHECK((*slanted)[2] == Approx(0.0).margin(1e-12));
    CHECK((*slanted)[0] == Approx(5.0));
    CHECK((*slanted)[1] == Approx(10.0));
}

TEST_CASE("GZ1: un plano visto de canto o un rayo nulo no dan punto", "[gizmo]")
{
    CHECK_FALSE(gz::rayPlaneHit({0, 0, 10}, {1, 0, 0}, {0, 0, 0}, {0, 0, 1}).has_value());   // paralelo
    CHECK_FALSE(gz::rayPlaneHit({0, 0, 10}, {1, 0, -0.02}, {0, 0, 0}, {0, 0, 1}).has_value());  // casi de canto
    CHECK_FALSE(gz::rayPlaneHit({0, 0, 10}, {0, 0, 0}, {0, 0, 0}, {0, 0, 1}).has_value());   // rayo nulo
    CHECK_FALSE(gz::rayPlaneHit({0, 0, 10}, {0, 0, -1}, {0, 0, 0}, {0, 0, 0}).has_value());  // normal nula
}

TEST_CASE("GZ1: la diferencia de ángulos se envuelve a media vuelta", "[gizmo]")
{
    constexpr double pi = std::numbers::pi;
    CHECK(gz::wrapAngle(0.3) == Approx(0.3));
    CHECK(gz::wrapAngle(pi + 0.1) == Approx(-pi + 0.1));
    CHECK(gz::wrapAngle(-pi - 0.1) == Approx(pi - 0.1));
    CHECK(gz::wrapAngle(4.0 * pi + 0.2) == Approx(0.2));
}

TEST_CASE("GZ1: el giro alrededor de un eje cualquiera", "[gizmo]")
{
    constexpr double pi = std::numbers::pi;
    // Alrededor de Z, 90°: X pasa a Y.
    const auto z = applyTo(gz::rotationMatrix({0, 0, 1}, pi / 2.0), {1, 0, 0});
    CHECK(z[0] == Approx(0.0).margin(1e-12));
    CHECK(z[1] == Approx(1.0));
    CHECK(z[2] == Approx(0.0).margin(1e-12));
    // Alrededor de Y (la vista de frente), 90°: Z pasa a X (regla de la mano derecha).
    const auto y = applyTo(gz::rotationMatrix({0, 1, 0}, pi / 2.0), {0, 0, 1});
    CHECK(y[0] == Approx(1.0));
    CHECK(y[2] == Approx(0.0).margin(1e-12));
    // El eje no hace falta unitario y los puntos del eje no se mueven.
    const gz::Triple axis{1, 1, 1};
    const auto fixedPoint = applyTo(gz::rotationMatrix({2, 2, 2}, 1.234), axis);
    for (int i = 0; i < 3; ++i) {
        CHECK(fixedPoint[std::size_t(i)] == Approx(1.0));
    }
    // Un tercio de vuelta alrededor de (1,1,1) lleva X a Y, Y a Z y Z a X.
    const auto third = applyTo(gz::rotationMatrix({1, 1, 1}, 2.0 * pi / 3.0), {1, 0, 0});
    CHECK(third[0] == Approx(0.0).margin(1e-12));
    CHECK(third[1] == Approx(1.0));
    CHECK(third[2] == Approx(0.0).margin(1e-12));
    // Es una rotación: conserva la longitud y la composición con el giro inverso es la identidad.
    const auto there = applyTo(gz::rotationMatrix({0.3, -0.5, 0.8}, 0.7), {1.5, -2.0, 0.25});
    CHECK(std::sqrt(there[0] * there[0] + there[1] * there[1] + there[2] * there[2]) ==
          Approx(std::sqrt(1.5 * 1.5 + 4.0 + 0.0625)));
    const auto back = applyTo(gz::rotationMatrix({0.3, -0.5, 0.8}, -0.7), there);
    CHECK(back[0] == Approx(1.5));
    CHECK(back[1] == Approx(-2.0));
    CHECK(back[2] == Approx(0.25));
    // Eje nulo: identidad.
    const auto none = applyTo(gz::rotationMatrix({0, 0, 0}, 1.0), {1, 2, 3});
    CHECK(none[0] == Approx(1.0));
    CHECK(none[2] == Approx(3.0));
}
