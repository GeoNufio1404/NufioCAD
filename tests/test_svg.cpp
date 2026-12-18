// Importar dibujos SVG a un sketch (G1).
#include <nuf/sketch/Profiles.hpp>
#include <nuf/sketch/Sketch.hpp>
#include <nuf/sketch/Svg.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numbers>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

using namespace nuf::sketch;
using Catch::Approx;

namespace {

DxfDrawing read(const std::string& text)
{
    std::istringstream in(text);
    return readSvg(in);
}

template <typename T>
int countOf(const DxfDrawing& d)
{
    int n = 0;
    for (const Geometry& g : d.geometry) {
        n += std::holds_alternative<T>(g) ? 1 : 0;
    }
    return n;
}

struct Bounds {
    double minX = 1e300, minY = 1e300, maxX = -1e300, maxY = -1e300;
};

Bounds boundsOf(const DxfDrawing& d)
{
    Bounds b;
    for (const Geometry& g : d.geometry) {
        for (const Vec2& p : polyline(g)) {
            b.minX = std::min(b.minX, p.x);
            b.maxX = std::max(b.maxX, p.x);
            b.minY = std::min(b.minY, p.y);
            b.maxY = std::max(b.maxY, p.y);
        }
    }
    return b;
}

// Si algún aviso de la importación contiene «part».
bool warns(const DxfDrawing& d, std::string_view part)
{
    return std::ranges::any_of(d.skipped, [&](const std::string& s) { return s.find(part) != std::string::npos; });
}

std::string allWarnings(const DxfDrawing& d)
{
    std::string out;
    for (const std::string& s : d.skipped) {
        out += "[" + s + "] ";
    }
    return out;
}

bool allFinite(const DxfDrawing& d)
{
    for (const Geometry& g : d.geometry) {
        for (const Vec2& p : polyline(g)) {
            if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
                return false;
            }
        }
    }
    return true;
}

std::vector<Circle> circlesOf(const DxfDrawing& d)
{
    std::vector<Circle> out;
    for (const Geometry& g : d.geometry) {
        if (const auto* c = std::get_if<Circle>(&g)) {
            out.push_back(*c);
        }
    }
    std::ranges::sort(out, [](const Circle& a, const Circle& b) { return a.center.x != b.center.x ? a.center.x < b.center.x : a.center.y < b.center.y; });
    return out;
}

} // namespace

TEST_CASE("SVG: un rectángulo en milímetros con viewBox sale del tamaño pedido y con el eje Y invertido", "[svg]")
{
    const auto d = read(R"svg(<?xml version="1.0"?>
<svg xmlns="http://www.w3.org/2000/svg" width="40mm" height="20mm" viewBox="0 0 400 200">
  <rect x="100" y="50" width="200" height="100"/>
</svg>)svg");
    REQUIRE(countOf<Line>(d) == 4);
    const Bounds b = boundsOf(d);
    // 400 unidades = 40 mm: 0,1 mm por unidad; la base del viewBox es y = 0 y el rectángulo queda de y = 5 a 15
    CHECK(b.minX == Approx(10.0));
    CHECK(b.maxX == Approx(30.0));
    CHECK(b.minY == Approx(5.0));
    CHECK(b.maxY == Approx(15.0));
}

TEST_CASE("SVG: círculos, elipses y transformaciones de grupo", "[svg]")
{
    const auto d = read(R"svg(<svg width="100" height="100" viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg">
  <g transform="translate(10 20) scale(2)">
    <circle cx="5" cy="5" r="3"/>
    <ellipse cx="30" cy="5" rx="6" ry="3"/>
  </g>
</svg>)svg");
    REQUIRE(countOf<Circle>(d) == 1);
    REQUIRE(countOf<Ellipse>(d) == 1);
    const double mm = 25.4 / 96.0;  // sin unidades: 1 px = 25,4/96 mm... con viewBox y sin ancho en mm el factor es el de px
    for (const Geometry& g : d.geometry) {
        if (const auto* c = std::get_if<Circle>(&g)) {
            CHECK(c->radius == Approx(6.0 * mm));
            CHECK(c->center.x == Approx((10 + 10) * mm));
            CHECK(c->center.y == Approx((100 - (20 + 10)) * mm));
        }
    }
}

TEST_CASE("SVG: trazados con líneas, curvas de Bézier, arcos y cierre", "[svg]")
{
    const auto d = read(R"svg(<svg width="100mm" height="100mm" viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg">
  <path d="M10 10 L50 10 H60 v10 C70 30 80 30 90 20 S90 50 60 50 Q40 60 20 50 T10 30 A10 10 0 0 1 10 10 Z"/>
</svg>)svg");
    CHECK(countOf<Line>(d) >= 3);
    CHECK(countOf<BSpline>(d) == 4);  // C, S, Q y T
    CHECK(countOf<Arc>(d) == 1);
    // Los trozos encadenan: se pueden importar a un sketch y forman un perfil cerrado
    Sketch s;
    importDrawing(s, d);
    CHECK(!findProfiles(s).empty());
}

TEST_CASE("SVG: un arco circular y uno de elipse, y las abreviaturas de números pegados", "[svg]")
{
    // Media circunferencia de radio 10 por arriba, y un trazado con números pegados («.5.5», «-3-4»)
    const auto d = read(R"svg(<svg width="100mm" height="100mm" viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg">
  <path d="M10 50 A10 10 0 0 1 30 50"/>
  <path d="M0 0 l.5.5-3-4"/>
  <path d="M60 50 a20 10 0 0 1 20 0"/>
</svg>)svg");
    REQUIRE(countOf<Arc>(d) == 1);
    REQUIRE(countOf<EllipseArc>(d) == 1);
    REQUIRE(countOf<Line>(d) == 2);
    for (const Geometry& g : d.geometry) {
        if (const auto* a = std::get_if<Arc>(&g)) {
            CHECK(a->radius == Approx(10.0));
            CHECK(a->center.x == Approx(20.0));
            CHECK(a->center.y == Approx(50.0));  // el arco va por encima en SVG (y menor): tras voltear queda por encima (y mayor)
            const Vec2 mid = polyline(g)[polyline(g).size() / 2];
            CHECK(mid.y > 50.0);
        }
    }
}

TEST_CASE("SVG: lo que no se importa se avisa y lo oculto o los defs se ignoran", "[svg]")
{
    const auto d = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="10mm" height="10mm" viewBox="0 0 10 10">
  <defs><path id="a" d="M0 0 L5 5"/></defs>
  <text x="1" y="5">hola</text>
  <line x1="0" y1="0" x2="10" y2="0" style="display:none"/>
  <polygon points="0,0 10,0 10,10"/>
  <use href="#a"/>
</svg>)svg");
    CHECK(countOf<Line>(d) == 4);  // el polígono y la copia del trazado de los defs (el de los defs no se dibuja solo)
    REQUIRE(d.skipped.size() == 1);
    CHECK(d.skipped[0].starts_with("1 texto "));
}

TEST_CASE("SVG: un rectángulo con esquinas redondeadas y una escala desigual", "[svg]")
{
    const auto round = read(R"svg(<svg width="30mm" height="20mm" viewBox="0 0 30 20" xmlns="http://www.w3.org/2000/svg">
  <rect x="0" y="0" width="30" height="20" rx="4"/>
</svg>)svg");
    CHECK(countOf<Line>(round) == 4);
    CHECK(countOf<Arc>(round) == 4);
    Sketch s;
    importDrawing(s, round);
    CHECK(findProfiles(s).size() == 1);

    // Escala desigual: el círculo pasa a ser una spline por sus puntos
    const auto stretched = read(R"svg(<svg width="100mm" height="100mm" viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg">
  <circle transform="scale(2 1)" cx="10" cy="10" r="5"/>
</svg>)svg");
    CHECK(countOf<Circle>(stretched) == 0);
    CHECK(countOf<BSpline>(stretched) == 1);
    const Bounds b = boundsOf(stretched);
    CHECK((b.maxX - b.minX) == Approx(20.0).margin(0.2));
    CHECK((b.maxY - b.minY) == Approx(10.0).margin(0.2));
}

// --- use, defs, symbol, estilos de visibilidad y robustez (T3) ---------------------------------------------------

TEST_CASE("SVG: «use» dibuja una copia de lo que hay en los defs, con x, y y transform, aunque vaya antes", "[svg][svg-use]")
{
    // 100 mm con viewBox de 100: 1 unidad = 1 mm; y_mm = 100 − y_svg
    const auto d = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="100mm" height="100mm" viewBox="0 0 100 100">
  <use href="#c" x="20" y="0"/>
  <use xlink:href="#c" transform="translate(0 30)"/>
  <defs><circle id="c" cx="10" cy="10" r="5"/></defs>
</svg>)svg");
    INFO(allWarnings(d));
    CHECK(d.skipped.empty());
    const auto circles = circlesOf(d);
    REQUIRE(circles.size() == 2);  // el de los defs no se dibuja por sí solo
    CHECK(circles[0].center.x == Approx(10.0));
    CHECK(circles[0].center.y == Approx(60.0));
    CHECK(circles[1].center.x == Approx(30.0));
    CHECK(circles[1].center.y == Approx(90.0));
    CHECK(circles[1].radius == Approx(5.0));
}

TEST_CASE("SVG: un «use» dentro de otro «use», con el transform del elemento referenciado", "[svg][svg-use]")
{
    const auto d = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <defs>
    <circle id="c" cx="10" cy="10" r="1" transform="translate(1 0)"/>
    <g id="pair" transform="translate(0 5)"><use href="#c"/><use href="#c" x="20"/></g>
  </defs>
  <use href="#pair" x="5" y="10"/>
  <use href="#pair" x="5" y="40"/>
</svg>)svg");
    INFO(allWarnings(d));
    CHECK(d.skipped.empty());
    const auto circles = circlesOf(d);
    REQUIRE(circles.size() == 4);
    // x = 5 + 0 + 10 + 1 = 16 (y 36 con el x = 20 del use interior); y = 10 + 5 + 10 = 25 → 75 mm, y 55 → 45 mm
    CHECK(circles[0].center.x == Approx(16.0));
    CHECK(circles[0].center.y == Approx(45.0));
    CHECK(circles[1].center.x == Approx(16.0));
    CHECK(circles[1].center.y == Approx(75.0));
    CHECK(circles[3].center.x == Approx(36.0));
}

TEST_CASE("SVG: un «symbol» con viewBox se escala al ancho y alto del «use» y no se dibuja solo", "[svg][svg-use]")
{
    const auto square = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <symbol id="s" viewBox="0 0 10 10"><rect width="10" height="10"/></symbol>
  <use href="#s" x="50" y="50" width="20" height="20"/>
</svg>)svg");
    INFO(allWarnings(square));
    CHECK(square.skipped.empty());
    REQUIRE(countOf<Line>(square) == 4);
    Bounds b = boundsOf(square);
    CHECK(b.minX == Approx(50.0));
    CHECK(b.maxX == Approx(70.0));
    CHECK(b.minY == Approx(30.0));
    CHECK(b.maxY == Approx(50.0));

    // Caja más ancha que el viewBox: por omisión «xMidYMid meet» (escala 2 y centrado en horizontal)
    const auto wide = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <symbol id="s" viewBox="0 0 10 10"><rect width="10" height="10"/></symbol>
  <use href="#s" width="40" height="20"/>
</svg>)svg");
    b = boundsOf(wide);
    CHECK(b.minX == Approx(10.0));
    CHECK(b.maxX == Approx(30.0));
    CHECK(b.minY == Approx(80.0));
    CHECK(b.maxY == Approx(100.0));

    // Un «svg» anidado con x, y, ancho, alto y viewBox es otra ventana igual
    const auto nested = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <svg x="10" y="10" width="20" height="20" viewBox="0 0 10 10"><rect width="10" height="10"/></svg>
</svg>)svg");
    b = boundsOf(nested);
    CHECK(b.minX == Approx(10.0));
    CHECK(b.maxX == Approx(30.0));
    CHECK(b.minY == Approx(70.0));
    CHECK(b.maxY == Approx(90.0));

    // Sin ancho ni alto en el «use» la escala del viewBox no se sabe: se dibuja sin escalar y se avisa
    const auto noSize = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <symbol id="s" viewBox="0 0 10 10"><rect width="10" height="10"/></symbol>
  <use href="#s"/>
</svg>)svg");
    CHECK(countOf<Line>(noSize) == 4);
    INFO(allWarnings(noSize));
    CHECK(warns(noSize, "viewBox"));
}

TEST_CASE("SVG: los «use» que no se pueden resolver se avisan", "[svg][svg-use]")
{
    const auto d = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <use href="#nada"/>
  <use href="otro.svg#a"/>
  <circle cx="5" cy="5" r="1"/>
</svg>)svg");
    INFO(allWarnings(d));
    CHECK(countOf<Circle>(d) == 1);
    CHECK(warns(d, "no existe"));
    CHECK(warns(d, "otro archivo"));
}

TEST_CASE("SVG: un «use» que se referencia a sí mismo no cuelga y se avisa", "[svg][svg-use]")
{
    // Directo: el grupo se usa dentro de sí mismo
    const auto direct = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <g id="a"><circle cx="5" cy="5" r="1"/><use href="#a" x="10"/></g>
</svg>)svg");
    INFO(allWarnings(direct));
    CHECK(countOf<Circle>(direct) == 1);
    CHECK(warns(direct, "se referencia a sí mismo"));

    // Indirecto: dos «use» que se apuntan el uno al otro, y un «use» que se apunta a sí mismo
    const auto indirect = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <use id="u1" href="#u2"/>
  <use id="u2" href="#u1"/>
  <use id="u3" href="#u3"/>
  <circle cx="5" cy="5" r="1"/>
</svg>)svg");
    INFO(allWarnings(indirect));
    CHECK(countOf<Circle>(indirect) == 1);
    CHECK(warns(indirect, "se referencia a sí mismo"));
}

TEST_CASE("SVG: una cadena de «use» que se multiplica (billion laughs) se corta y se avisa", "[svg][svg-use]")
{
    // 10 niveles de 10 copias: 10^9 círculos si nadie lo para
    std::string text = R"(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100"><defs><circle id="l0" cx="1" cy="1" r="1"/>)";
    for (int level = 1; level <= 9; ++level) {
        text += "<g id=\"l" + std::to_string(level) + "\">";
        for (int copy = 0; copy < 10; ++copy) {
            text += "<use href=\"#l" + std::to_string(level - 1) + "\" x=\"" + std::to_string(copy) + "\"/>";
        }
        text += "</g>";
    }
    text += R"(</defs><use href="#l9"/></svg>)";
    const auto start = std::chrono::steady_clock::now();
    const auto d = read(text);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    INFO(allWarnings(d));
    CHECK(seconds < 5.0);
    CHECK(d.geometry.size() <= 1000000);
    CHECK(!d.geometry.empty());
    CHECK(warns(d, "multiplica"));
}

TEST_CASE("SVG: display:none y visibility:hidden ocultan el elemento y sus hijos; el relleno no cambia la geometría", "[svg][svg-estilo]")
{
    const auto d = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <circle cx="10" cy="10" r="1" display="none"/>
  <circle cx="20" cy="10" r="1" style=" Display : NONE ; fill:red"/>
  <circle cx="30" cy="10" r="1" visibility="hidden"/>
  <circle cx="40" cy="10" r="1" style="fill:#000;VISIBILITY:hidden !important"/>
  <g style="display:none"><circle cx="50" cy="10" r="1"/></g>
  <g visibility="hidden"><circle cx="60" cy="10" r="1"/><circle cx="61" cy="10" r="1" visibility="visible"/></g>
  <circle cx="70" cy="10" r="1" style="fill:none;stroke:#000"/>
  <circle cx="80" cy="10" r="1" opacity="0" fill="none" style="stroke-opacity:0"/>
  <circle cx="90" cy="10" r="1" style="visibility:collapse"/>
  <circle cx="95" cy="10" r="1" style="displayx:none" display="inline"/>
  <g display="none"><use href="#v"/></g>
  <defs><circle id="v" cx="5" cy="50" r="1"/><circle id="h" cx="5" cy="60" r="1" style="display:none"/></defs>
  <use href="#h"/>
  <use href="#v" style="visibility:hidden"/>
</svg>)svg");
    const auto circles = circlesOf(d);
    std::vector<double> xs;
    for (const Circle& c : circles) {
        xs.push_back(c.center.x);
    }
    // Ocultos: 10, 20, 30, 40, 50, 60, 90 y las copias oculta o del oculto. Visibles: el hijo «visible» (61), los de
    // relleno o trazo invisible (70, 80) y el de una propiedad que solo se parece (95).
    CHECK(xs == std::vector<double>{61.0, 70.0, 80.0, 95.0});
}

TEST_CASE("SVG: el texto, las imágenes y los demás elementos sin soporte se cuentan en el aviso", "[svg][svg-estilo]")
{
    const auto d = read(R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100">
  <text x="1" y="5">uno<tspan>dos</tspan></text>
  <text x="1" y="9">tres</text>
  <image href="foto.png" width="10" height="10"/>
  <foreignObject width="10" height="10"><div xmlns="http://www.w3.org/1999/xhtml">html</div></foreignObject>
  <defs><text id="t">en los defs: no se dibuja ni se cuenta</text></defs>
  <circle cx="5" cy="5" r="1"/>
</svg>)svg");
    INFO(allWarnings(d));
    CHECK(countOf<Circle>(d) == 1);
    CHECK(warns(d, "2 textos"));
    CHECK(warns(d, "1 imagen"));
    CHECK(warns(d, "foreignObject"));
    CHECK(!warns(d, "tspan"));
    CHECK(!warns(d, "div"));
    CHECK(d.skipped.size() == 3);
}

TEST_CASE("SVG: un archivo vacío, roto o con números absurdos no lanza excepciones y lo dice", "[svg][svg-robustez]")
{
    SECTION("vacío o sin etiqueta svg")
    {
        for (const char* text : {"", "   \n", "hola, esto no es un SVG", "<?xml version=\"1.0\"?>"}) {
            DxfDrawing d;
            REQUIRE_NOTHROW(d = read(text));
            CHECK(d.geometry.empty());
            INFO(allWarnings(d));
            CHECK(warns(d, "no es un SVG"));
        }
    }
    SECTION("etiquetas sin cerrar o archivo cortado: lo leído se importa y se avisa")
    {
        for (const char* text : {R"(<svg width="10mm" height="10mm" viewBox="0 0 10 10"><g><rect width="10" height="10"/>)",
                                 R"(<svg width="10mm" height="10mm" viewBox="0 0 10 10"><rect width="10" height="10"/><rect x="1 width='3' height="3"/></svg>)",
                                 R"(<svg width="10mm" height="10mm" viewBox="0 0 10 10"><g><rect width="10" height="10"/></svg>)"}) {
            DxfDrawing d;
            REQUIRE_NOTHROW(d = read(text));
            INFO(text);
            INFO(allWarnings(d));
            CHECK(countOf<Line>(d) == 4);
            CHECK(warns(d, "incompleto"));
        }
    }
    SECTION("números absurdos: nada infinito ni enorme llega al sketch")
    {
        DxfDrawing d;
        REQUIRE_NOTHROW(d = read(R"svg(<svg width="100mm" height="100mm" viewBox="0 0 100 100">
  <circle cx="1e400" cy="5" r="2"/>
  <circle cx="5" cy="5" r="inf"/>
  <circle cx="nan" cy="5" r="2"/>
  <rect width="1e300" height="1e300"/>
  <path d="M0 0 L1e308 1e308 L-1e308 0"/>
  <g transform="scale(1e308)"><circle cx="5" cy="5" r="5"/></g>
  <circle cx="5" cy="5" r="1"/>
</svg>)svg"));
        INFO(allWarnings(d));
        CHECK(allFinite(d));
        const Bounds b = boundsOf(d);
        CHECK(b.maxX < 1e7);
        CHECK(b.maxY < 1e7);
        CHECK(countOf<Circle>(d) == 1);  // solo el último
        CHECK(warns(d, "coordenadas"));
    }
    SECTION("10 000 niveles de grupos: no se agota la pila y se avisa; 50 niveles se leen bien")
    {
        const auto nest = [](int levels) {
            std::string text = R"(<svg width="10mm" height="10mm" viewBox="0 0 10 10">)";
            for (int i = 0; i < levels; ++i) {
                text += "<g transform=\"translate(0 0)\">";
            }
            text += R"(<rect width="10" height="10"/>)";
            for (int i = 0; i < levels; ++i) {
                text += "</g>";
            }
            return text + "</svg>";
        };
        DxfDrawing deep;
        REQUIRE_NOTHROW(deep = read(nest(10000)));
        INFO(allWarnings(deep));
        CHECK(warns(deep, "niveles"));
        const auto shallow = read(nest(50));
        CHECK(countOf<Line>(shallow) == 4);
        CHECK(shallow.skipped.empty());
    }
    SECTION("UTF-16 con BOM se lee como UTF-8; una codificación que no se entiende se avisa")
    {
        const std::string utf8 = R"(<svg width="10mm" height="10mm" viewBox="0 0 10 10"><rect id="ñandú" width="10" height="10"/></svg>)";
        // Pasar a UTF-16LE: «ñ» y «ú» son de dos bytes en UTF-8 y de una unidad en UTF-16
        std::string utf16 = "\xFF\xFE";
        for (std::size_t i = 0; i < utf8.size(); ++i) {
            const auto c = static_cast<unsigned char>(utf8[i]);
            unsigned code = c;
            if (c >= 0xC0) {
                code = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(utf8[++i]) & 0x3Fu);
            }
            utf16 += char(code & 0xFF);
            utf16 += char(code >> 8);
        }
        DxfDrawing d;
        REQUIRE_NOTHROW(d = read(utf16));
        INFO(allWarnings(d));
        CHECK(countOf<Line>(d) == 4);
        CHECK(d.skipped.empty());

        // UTF-32: no se entiende; se dice en vez de devolver un dibujo vacío sin explicación
        std::string utf32 = std::string("\xFF\xFE\x00\x00", 4);
        for (const char c : utf8.substr(0, 40)) {
            utf32 += c;
            utf32 += std::string(3, '\0');
        }
        const auto bad = read(utf32);
        INFO(allWarnings(bad));
        CHECK(bad.geometry.empty());
        CHECK(warns(bad, "codificación"));
    }
}

TEST_CASE("SVG: tiempo de importación de un dibujo de 5000 elementos", "[.svg-rendimiento]")
{
    std::string text = R"(<svg xmlns="http://www.w3.org/2000/svg" width="500mm" height="500mm" viewBox="0 0 500 500">)";
    for (int i = 0; i < 1250; ++i) {
        const double x = (i % 50) * 10.0, y = (i / 50) * 10.0;
        text += "<g transform=\"translate(" + std::to_string(x) + " " + std::to_string(y) + ")\" style=\"fill:none;stroke:#000\">";
        text += R"(<path d="M0 0 C1 2 3 2 4 0 S7 -2 8 0 L8 4 Q4 6 0 4 Z"/>)";
        text += R"(<rect x="1" y="1" width="3" height="2" rx="0.5"/>)";
        text += R"(<circle cx="5" cy="5" r="1"/>)";
        text += R"(<polygon points="0,0 2,0 2,2 0,2"/>)";
        text += "</g>";
    }
    text += "</svg>";
    std::vector<double> ms;
    std::size_t count = 0;
    for (int run = 0; run < 7; ++run) {
        const auto start = std::chrono::steady_clock::now();
        const auto d = read(text);
        ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        count = d.geometry.size();
    }
    std::ranges::sort(ms);
    WARN("SVG de 5000 elementos (" << text.size() / 1024 << " KiB, " << count << " curvas): mediana " << ms[ms.size() / 2]
                                   << " ms, mínimo " << ms.front() << " ms");
    CHECK(count > 0);
}

// --- Vuelta 2: presupuesto de trabajo y de curvas, avisos exactos ------------------------------------------------

namespace {

std::string repeatText(const std::string& s, std::size_t n)
{
    std::string out;
    out.reserve(s.size() * n);
    for (std::size_t i = 0; i < n; ++i) {
        out += s;
    }
    return out;
}

const std::string kHead100 = R"(<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="100mm" height="100mm" viewBox="0 0 100 100">)";

// Un trazado de «commands» comandos que no dan curvas, copiado 10^5 veces con cinco niveles de 10 «use».
std::string expensivePathCopies(std::size_t commands)
{
    std::string t = kHead100 + "<defs><path id=\"l0\" d=\"M0 0" + repeatText(" L0 0", commands) + "\"/>";
    for (int level = 1; level <= 5; ++level) {
        t += "<g id=\"l" + std::to_string(level) + "\">" + repeatText("<use href=\"#l" + std::to_string(level - 1) + "\"/>", 10) + "</g>";
    }
    return t + R"(</defs><use href="#l5"/></svg>)";
}

double secondsOf(const std::string& text, DxfDrawing& out)
{
    const auto start = std::chrono::steady_clock::now();
    out = read(text);
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

} // namespace

TEST_CASE("SVG: un trazado caro copiado cien mil veces con «use» no cuelga la importación (presupuesto de trabajo)", "[svg][svg-use][svg-limites]")
{
    DxfDrawing d;
    // 3 000 comandos (unos 15 KB): antes de la corrección tardaba más de 10 s
    CHECK(secondsOf(expensivePathCopies(3000), d) < 2.0);
    INFO(allWarnings(d));
    CHECK(d.geometry.empty());

    // 100 000 comandos (unos 500 KB): antes 6 minutos
    const std::string big = expensivePathCopies(100000);
    CHECK(big.size() > 450000);
    CHECK(secondsOf(big, d) < 2.0);
    CHECK(d.geometry.empty());
}

TEST_CASE("SVG: un «use» con atributos enormes copiado muchas veces no cuelga la importación", "[svg][svg-use][svg-limites]")
{
    // style, transform y puntos de 200 KB en un grupo que se copia 10^5 veces
    const std::string junk = repeatText("fill:none;", 20000);
    std::string t = kHead100 + "<defs><g id=\"l0\" style=\"" + junk + "\" transform=\"" + repeatText("translate(0 0) ", 12000) +
                    "\"><polyline points=\"" + repeatText("0,0 ", 50000) + "\"/></g>";
    for (int level = 1; level <= 5; ++level) {
        t += "<g id=\"l" + std::to_string(level) + "\">" + repeatText("<use href=\"#l" + std::to_string(level - 1) + "\"/>", 10) + "</g>";
    }
    t += R"(</defs><use href="#l5"/></svg>)";
    DxfDrawing d;
    CHECK(secondsOf(t, d) < 2.0);
}

TEST_CASE("SVG: ningún SVG con «use» multiplicado tarda más de 2 s en llegar al aviso", "[svg][svg-use][svg-limites]")
{
    DxfDrawing d;
    // 10 niveles de 10 copias con un círculo: las curvas llegan al tope
    std::string t = kHead100 + R"(<defs><circle id="l0" cx="1" cy="1" r="1"/>)";
    for (int level = 1; level <= 10; ++level) {
        t += "<g id=\"l" + std::to_string(level) + "\">" + repeatText("<use href=\"#l" + std::to_string(level - 1) + "\"/>", 10) + "</g>";
    }
    t += R"(</defs><use href="#l10"/></svg>)";
    CHECK(secondsOf(t, d) < 2.0);
    CHECK(warns(d, "multiplica"));
    CHECK(!d.geometry.empty());
    // abanico ancho: 3 niveles de 1000 y tres «use» arriba
    t = kHead100 + R"(<defs><rect id="l0" width="1" height="1"/>)";
    for (int level = 1; level <= 3; ++level) {
        t += "<g id=\"l" + std::to_string(level) + "\">" + repeatText("<use href=\"#l" + std::to_string(level - 1) + "\"/>", 1000) + "</g>";
    }
    t += R"(</defs><use href="#l3"/><use href="#l3"/><use href="#l3"/></svg>)";
    CHECK(secondsOf(t, d) < 2.0);
    CHECK(warns(d, "multiplica"));
}

TEST_CASE("SVG: el tope de curvas es de un millón y se aplica durante la lectura del trazado", "[svg][svg-limites]")
{
    DxfDrawing d;
    // 300 000 segmentos: antes del cambio el tope era de 200 000 curvas
    CHECK(secondsOf(kHead100 + "<path d=\"M0 0" + repeatText(" l1 0", 300000) + "\"/></svg>", d) < 2.0);
    INFO(allWarnings(d));
    CHECK(d.geometry.size() == 300000);
    CHECK(d.skipped.empty());

    // 1,2 millones: se corta en el millón y se dice
    CHECK(secondsOf(kHead100 + "<path d=\"M0 0" + repeatText(" l1 0", 1200000) + "\"/></svg>", d) < 3.0);
    INFO(allWarnings(d));
    CHECK(d.geometry.size() == 1000000);
    CHECK(warns(d, "1 000 000 curvas"));
}

TEST_CASE("SVG: una transformación que anula el dibujo, un viewBox absurdo o un viewBox sin ancho se avisan", "[svg][svg-limites]")
{
    const auto zero = read(kHead100 + R"x(<g transform="scale(0)"><circle cx="5" cy="5" r="1"/><rect width="5" height="5"/></g></svg>)x");
    INFO(allWarnings(zero));
    CHECK(zero.geometry.empty());
    CHECK(warns(zero, "transformación"));

    const auto singular = read(kHead100 + R"x(<g transform="scale(0 1)"><rect width="5" height="5"/></g></svg>)x");
    CHECK(singular.geometry.empty());
    CHECK(warns(singular, "transformación"));

    const auto tiny = read(R"(<svg xmlns="http://www.w3.org/2000/svg" width="10mm" height="10mm" viewBox="0 0 1000000000 1000000000"><rect width="1000000000" height="1000000000"/></svg>)");
    INFO(allWarnings(tiny));
    CHECK(tiny.geometry.empty());
    CHECK(warns(tiny, "transformación"));

    for (const char* box : {"0 0 0 100", "0 0 -100 100", "0 0 100 0"}) {
        const auto d = read(std::string(R"(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox=")") + box +
                            R"("><circle cx="5" cy="5" r="1"/></svg>)");
        INFO(box);
        INFO(allWarnings(d));
        CHECK(warns(d, "viewBox"));
    }
}

TEST_CASE("SVG: los avisos de la raíz oculta, la profundidad y el ancho negativo dicen lo que pasó", "[svg][svg-limites]")
{
    const auto hidden = read(R"(<svg xmlns="http://www.w3.org/2000/svg" width="100mm" height="100mm" viewBox="0 0 100 100" style="display:none"><circle cx="5" cy="5" r="1"/></svg>)");
    INFO(allWarnings(hidden));
    CHECK(hidden.geometry.empty());
    CHECK(!warns(hidden, "no es un SVG"));
    CHECK(warns(hidden, "oculta"));

    // 5 000 «use» encadenados: pasa el corte de 200 niveles del dibujo, no el de 100 de las etiquetas
    std::string t = kHead100 + R"(<defs><circle id="u0" cx="5" cy="5" r="1"/>)";
    for (int i = 1; i <= 5000; ++i) {
        t += "<use id=\"u" + std::to_string(i) + "\" href=\"#u" + std::to_string(i - 1) + "\"/>";
    }
    t += R"(</defs><use href="#u5000"/></svg>)";
    const auto chain = read(t);
    INFO(allWarnings(chain));
    CHECK(warns(chain, "encadenados"));
    CHECK(!warns(chain, "más de 100 niveles"));

    // 150 grupos anidados: pasa de 100 niveles de etiquetas y se dice así
    const auto nested = read(kHead100 + repeatText("<g>", 150) + R"(<circle cx="5" cy="5" r="1"/>)" + repeatText("</g>", 150) + "</svg>");
    INFO(allWarnings(nested));
    CHECK(warns(nested, "más de 100 niveles"));

    const auto negative = read(kHead100 + R"(<symbol id="s" viewBox="0 0 10 10"><circle cx="5" cy="5" r="1"/></symbol><use href="#s" width="-10" height="10"/></svg>)");
    INFO(allWarnings(negative));
    CHECK(warns(negative, "negativ"));
    CHECK(!warns(negative, "sin ancho ni alto"));
}

TEST_CASE("SVG: un elemento con decenas de miles de atributos vacíos copiado cien mil veces por «use» no cuelga", "[svg][svg-use][svg-limites]")
{
    std::string t = kHead100 + "<defs><rect id=\"l0\" width=\"1\" height=\"1\" " + repeatText("=\"\" ", 20000) + "/>";
    for (int level = 1; level <= 5; ++level) {
        t += "<g id=\"l" + std::to_string(level) + "\">" + repeatText("<use href=\"#l" + std::to_string(level - 1) + "\"/>", 10) + "</g>";
    }
    t += R"(</defs><use href="#l5"/></svg>)";
    DxfDrawing d;
    CHECK(secondsOf(t, d) < 2.0);
    CHECK(d.geometry.size() == 400000);

    // Lo mismo con claves de un carácter (no vacías)
    std::string u = kHead100 + "<defs><rect id=\"l0\" width=\"1\" height=\"1\" " + repeatText("a=\"\" ", 20000) + "/>";
    for (int level = 1; level <= 5; ++level) {
        u += "<g id=\"l" + std::to_string(level) + "\">" + repeatText("<use href=\"#l" + std::to_string(level - 1) + "\"/>", 10) + "</g>";
    }
    u += R"(</defs><use href="#l5"/></svg>)";
    CHECK(secondsOf(u, d) < 2.0);
}
