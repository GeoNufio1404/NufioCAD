#include <nuf/geometry/Cancel.hpp>
#include <nuf/geometry/Exchange.hpp>
#include <nuf/geometry/Modeling.hpp>
#include <nuf/geometry/Printability.hpp>
#include <nuf/sketch/Profiles.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

using namespace nuf;
using namespace nuf::geometry;
using Catch::Matchers::WithinRel;

namespace {

Shape extrudedRectangle(double w, double h, double depth)
{
    sketch::Sketch s;
    s.addLine({0, 0}, {w, 0});
    s.addLine({w, 0}, {w, h});
    s.addLine({w, h}, {0, h});
    s.addLine({0, h}, {0, 0});
    SketchRegion region{&s, sketch::Plane::xy(), sketch::findProfiles(s)};
    ExtrudeSpec spec;
    spec.side1.distance = depth;
    return extrude("f1", region, spec);
}

// Cilindro: sus caras curvas obligan a mallar de verdad.
Shape cylinder(double radius, double depth)
{
    sketch::Sketch s;
    s.addCircle({0, 0}, radius);
    SketchRegion region{&s, sketch::Plane::xy(), sketch::findProfiles(s)};
    ExtrudeSpec spec;
    spec.side1.distance = depth;
    return extrude("f1", region, spec);
}

std::filesystem::path tempFile(const std::string& name)
{
    // Con acentos a propósito: las rutas deben ir en UTF-8 en Windows.
    const auto path = std::filesystem::temp_directory_path() / (std::u8string(u8"nuf_exportación_") + std::u8string(name.begin(), name.end()));
    std::filesystem::remove(path);
    return path;
}

std::string readAll(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

float floatAt(const std::string& data, std::size_t offset)
{
    float value = 0.0f;
    std::memcpy(&value, data.data() + offset, sizeof(float));
    return value;
}

// Volumen con signo de un STL binario.
double stlVolume(const std::string& data, std::uint32_t& count)
{
    std::memcpy(&count, data.data() + 80, sizeof(count));
    double volume = 0.0;
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::size_t base = 84 + std::size_t(i) * 50 + 12;  // salta la normal
        double p[3][3];
        for (int v = 0; v < 3; ++v) {
            for (int k = 0; k < 3; ++k) {
                p[v][k] = floatAt(data, base + std::size_t(v * 3 + k) * 4);
            }
        }
        const double cx = p[1][1] * p[2][2] - p[1][2] * p[2][1];
        const double cy = p[1][2] * p[2][0] - p[1][0] * p[2][2];
        const double cz = p[1][0] * p[2][1] - p[1][1] * p[2][0];
        volume += (p[0][0] * cx + p[0][1] * cy + p[0][2] * cz) / 6.0;
    }
    return volume;
}

} // namespace

TEST_CASE("La malla encierra el volumen del sólido", "[exchange]")
{
    const Shape box = extrudedRectangle(10, 20, 30);
    REQUIRE_THAT(meshVolume({box}, MeshQuality::medium()), WithinRel(6000.0, 1e-6));

    // Con curvas, más fina = más cerca del volumen real (π r² h).
    const Shape tube = cylinder(10.0, 20.0);
    const double exact = 3.14159265358979 * 100.0 * 20.0;
    const double coarse = meshVolume({tube}, MeshQuality::low());
    const double fine = meshVolume({tube}, MeshQuality::high());
    REQUIRE(std::abs(fine - exact) < std::abs(coarse - exact));
    REQUIRE_THAT(fine, WithinRel(exact, 5e-3));
    REQUIRE(countTriangles({tube}, MeshQuality::high()) > countTriangles({tube}, MeshQuality::low()));
}

TEST_CASE("Mallar para exportar no altera el cuerpo", "[exchange]")
{
    const Shape tube = cylinder(10.0, 20.0);
    const double before = tube.volume();
    const auto n1 = countTriangles({tube}, MeshQuality::low());
    const auto n2 = countTriangles({tube}, MeshQuality::low());
    REQUIRE(n1 == n2);  // no acumula ni reutiliza una malla anterior
    REQUIRE_THAT(tube.volume(), WithinRel(before, 1e-12));
}

TEST_CASE("STL binario: caja con 12 triángulos y volumen exacto", "[exchange]")
{
    const auto path = tempFile("caja.stl");
    writeStl(path, {extrudedRectangle(10, 20, 30)}, MeshQuality::medium());
    const std::string data = readAll(path);
    std::filesystem::remove(path);

    std::uint32_t count = 0;
    REQUIRE(data.size() > 84);
    const double volume = stlVolume(data, count);
    REQUIRE(count == 12);
    REQUIRE(data.size() == 84 + std::size_t(count) * 50);
    REQUIRE_THAT(volume, WithinRel(6000.0, 1e-5));  // positivo: normales hacia fuera
}

TEST_CASE("STL con varios cuerpos los junta todos", "[exchange]")
{
    const auto path = tempFile("dos.stl");
    writeStl(path, {extrudedRectangle(10, 10, 10), extrudedRectangle(5, 5, 5)}, MeshQuality::medium());
    const std::string data = readAll(path);
    std::filesystem::remove(path);
    std::uint32_t count = 0;
    REQUIRE_THAT(stlVolume(data, count), WithinRel(1125.0, 1e-5));
    REQUIRE(count == 24);
}

TEST_CASE("OBJ: vértices, normales y caras coherentes", "[exchange]")
{
    const auto path = tempFile("caja.obj");
    writeObj(path, {extrudedRectangle(10, 20, 30)}, MeshQuality::medium());
    const std::string text = readAll(path);
    std::filesystem::remove(path);

    std::istringstream lines(text);
    std::string line;
    int vertices = 0, normals = 0, faces = 0;
    while (std::getline(lines, line)) {
        vertices += line.starts_with("v ") ? 1 : 0;
        normals += line.starts_with("vn ") ? 1 : 0;
        faces += line.starts_with("f ") ? 1 : 0;
    }
    REQUIRE(faces == 12);
    REQUIRE(vertices == 36);
    REQUIRE(normals == 12);
}

TEST_CASE("STEP: el archivo tiene un sólido y se puede abrir en otros programas", "[exchange]")
{
    const auto path = tempFile("caja.step");
    writeStep(path, {extrudedRectangle(10, 20, 30)});
    const std::string text = readAll(path);
    std::filesystem::remove(path);
    REQUIRE(text.starts_with("ISO-10303-21;"));
    REQUIRE(text.find("MANIFOLD_SOLID_BREP") != std::string::npos);
    REQUIRE(text.find("END-ISO-10303-21;") != std::string::npos);
}

TEST_CASE("Exportar sin cuerpos o a una ruta imposible da error claro", "[exchange]")
{
    REQUIRE_THROWS_AS(writeStl(tempFile("nada.stl"), {}, MeshQuality::medium()), GeometryError);
    REQUIRE_THROWS_AS(writeStep(tempFile("nada.step"), {Shape()}), GeometryError);
    const auto missing = std::filesystem::temp_directory_path() / "no_existe_carpeta_nuf" / "x.stl";
    REQUIRE_THROWS_AS(writeStl(missing, {extrudedRectangle(1, 1, 1)}, MeshQuality::medium()), GeometryError);
}

TEST_CASE("Importar un STEP da el mismo sólido, con caras nombradas y estables", "[exchange][import]")
{
    const auto path = tempFile("importar.step");
    writeStep(path, {extrudedRectangle(20, 10, 5)});
    const StepImport imported = readStep(path);
    std::filesystem::remove(path);

    REQUIRE(imported.solids == 1);
    REQUIRE_FALSE(imported.brep.empty());
    const std::vector<Shape> shapes = shapesFromBrep(imported.brep, "f7");
    REQUIRE(shapes.size() == 1);
    REQUIRE(shapes[0].isValid());
    REQUIRE(shapes[0].faceCount() == 6);
    REQUIRE_THAT(shapes[0].volume(), WithinRel(1000.0, 1e-6));
    for (int i = 0; i < shapes[0].faceCount(); ++i) {
        REQUIRE(shapes[0].faceName(i).starts_with("f7:?"));
    }
    // Los mismos datos dan siempre los mismos nombres y el mismo orden.
    const std::vector<Shape> again = shapesFromBrep(imported.brep, "f7");
    for (int i = 0; i < shapes[0].faceCount(); ++i) {
        REQUIRE(again[0].faceName(i) == shapes[0].faceName(i));
        REQUIRE(again[0].faceCenter(i).x == shapes[0].faceCenter(i).x);
    }
}

TEST_CASE("Un STEP con varios sólidos da un cuerpo por sólido, sin nombres repetidos", "[exchange][import]")
{
    const auto path = tempFile("varios.step");
    writeStep(path, {extrudedRectangle(20, 10, 5), cylinder(3, 8)});
    const StepImport imported = readStep(path);
    std::filesystem::remove(path);

    REQUIRE(imported.solids == 2);
    const std::vector<Shape> shapes = shapesFromBrep(imported.brep, "f4");
    REQUIRE(shapes.size() == 2);
    for (const Shape& shape : shapes) {
        REQUIRE(shape.isValid());
    }
    REQUIRE(shapes[0].faceName(0).starts_with("f4:c1:?"));
    REQUIRE(shapes[1].faceName(0).starts_with("f4:c2:?"));
    // Entre los dos no hay ni un nombre en común.
    for (int i = 0; i < shapes[0].faceCount(); ++i) {
        REQUIRE_FALSE(shapes[1].findFace(shapes[0].faceRef(i)));
    }
}

TEST_CASE("Importar un archivo que no sirve da un error claro", "[exchange][import]")
{
    const auto garbage = tempFile("basura.step");
    {
        std::ofstream out(garbage, std::ios::binary);
        out << "esto no es un STEP";
    }
    REQUIRE_THROWS_AS(readStep(garbage), GeometryError);
    std::filesystem::remove(garbage);

    const auto missing = std::filesystem::temp_directory_path() / "no_existe_carpeta_nuf" / "x.step";
    REQUIRE_THROWS_AS(readStep(missing), GeometryError);
    REQUIRE_THROWS_AS(shapesFromBrep("datos dañados", "f1"), GeometryError);
    REQUIRE_THROWS_AS(shapesFromBrep("", "f1"), GeometryError);
}

// Genera un STEP de muestra para probar a mano «Importar STEP»; no se ejecuta
// con el resto: NUF_SAMPLE_STEP=ruta nuf_tests "[sample]"
TEST_CASE("Escribir un STEP de muestra", "[.][sample]")
{
    const char* target = std::getenv("NUF_SAMPLE_STEP");
    REQUIRE(target != nullptr);
    writeStep(std::filesystem::path(target), {extrudedRectangle(40, 25, 12)});
}

TEST_CASE("3MF: un ZIP con un objeto por cuerpo, nombres, materiales y volumen fiel", "[exchange][3mf]")
{
    const auto path = tempFile("dos.3mf");
    writeThreeMf(path, {{extrudedRectangle(10, 20, 30), "Caja <1>", std::nullopt}, {cylinder(5, 8), "Tapa", 0x112233}}, MeshQuality::medium());
    const std::string bytes = readAll(path);
    std::filesystem::remove(path);

    // Cabecera de ZIP, tres archivos y el directorio central al final
    REQUIRE(bytes.size() > 100);
    REQUIRE(bytes.compare(0, 4, std::string("PK\x03\x04", 4)) == 0);
    REQUIRE(bytes.find("PK\x05\x06") != std::string::npos);
    REQUIRE(bytes.find("[Content_Types].xml") != std::string::npos);
    REQUIRE(bytes.find("_rels/.rels") != std::string::npos);
    REQUIRE(bytes.find("3D/3dmodel.model") != std::string::npos);
    const std::size_t model = bytes.find("<?xml", bytes.find("3D/3dmodel.model"));
    REQUIRE(model != std::string::npos);
    const std::string xml = bytes.substr(model);
    REQUIRE(xml.find("name=\"Caja &lt;1&gt;\"") != std::string::npos);  // el nombre va escapado
    REQUIRE(xml.find("displaycolor=\"#112233FF\"") != std::string::npos);
    REQUIRE(xml.find("Filamento 1") != std::string::npos);
    REQUIRE(xml.find("<item objectid=\"3\"/>") != std::string::npos);

    // El volumen de cada objeto, calculado de sus vértices y triángulos
    const auto number = [&](const std::string& tag, const std::string& attr, std::size_t& at) {
        const std::size_t open = xml.find(tag, at);
        REQUIRE(open != std::string::npos);
        const std::size_t quote = xml.find(attr + "=\"", open) + attr.size() + 2;
        at = open + 1;
        return std::string(xml.substr(quote, xml.find('"', quote) - quote));
    };
    std::vector<double> volumes;
    std::size_t objectAt = 0;
    for (int k = 0; k < 2; ++k) {
        const std::size_t begin = xml.find("<object ", objectAt);
        const std::size_t end = xml.find("</object>", begin);
        REQUIRE(begin != std::string::npos);
        objectAt = end;
        std::vector<std::array<double, 3>> v;
        double volume = 0.0;
        std::size_t at = begin;
        while (true) {
            const std::size_t next = xml.find("<vertex ", at);
            if (next == std::string::npos || next > end) {
                break;
            }
            std::size_t a = next;
            const double x = std::stod(number("<vertex ", "x", a));
            a = next;
            const double y = std::stod(number("<vertex ", "y", a));
            a = next;
            const double z = std::stod(number("<vertex ", "z", a));
            v.push_back({x, y, z});
            at = next + 1;
        }
        at = begin;
        while (true) {
            const std::size_t next = xml.find("<triangle ", at);
            if (next == std::string::npos || next > end) {
                break;
            }
            std::size_t a = next;
            const auto i = std::stoul(number("<triangle ", "v1", a));
            a = next;
            const auto j = std::stoul(number("<triangle ", "v2", a));
            a = next;
            const auto l = std::stoul(number("<triangle ", "v3", a));
            REQUIRE(i < v.size());
            REQUIRE(j < v.size());
            REQUIRE(l < v.size());
            const auto& p = v[i];
            const auto& q = v[j];
            const auto& r = v[l];
            volume += (p[0] * (q[1] * r[2] - q[2] * r[1]) - p[1] * (q[0] * r[2] - q[2] * r[0]) + p[2] * (q[0] * r[1] - q[1] * r[0])) / 6.0;
            at = next + 1;
        }
        volumes.push_back(volume);
    }
    REQUIRE_THAT(volumes[0], WithinRel(10.0 * 20.0 * 30.0, 1e-6));
    REQUIRE_THAT(volumes[1], WithinRel(3.14159265358979 * 25.0 * 8.0, 0.01));
    REQUIRE_THROWS_AS(writeThreeMf(tempFile("nada.3mf"), {}, MeshQuality::medium()), GeometryError);
}

namespace {

// El XML del 3MF que se escribe con esas piezas.
std::string threeMfXml(const std::vector<ThreeMfPart>& parts)
{
    const auto path = tempFile("colores.3mf");
    writeThreeMf(path, parts, MeshQuality::low());
    const std::string bytes = readAll(path);
    std::filesystem::remove(path);
    return bytes.substr(bytes.find("<?xml", bytes.find("3D/3dmodel.model")));
}

// Los colores de los materiales, en el orden en que salen.
std::vector<std::string> materialColors(const std::string& xml)
{
    std::vector<std::string> colors;
    for (std::size_t at = xml.find("displaycolor=\""); at != std::string::npos; at = xml.find("displaycolor=\"", at + 1)) {
        colors.push_back(xml.substr(at + 14, 9));
    }
    return colors;
}

} // namespace

TEST_CASE("3MF: sin elegir color cada cuerpo lleva el de la paleta de siempre", "[exchange][3mf][filamento]")
{
    const Shape box = extrudedRectangle(10, 10, 10);
    std::vector<ThreeMfPart> parts;
    for (int i = 0; i < 9; ++i) {
        parts.push_back({box, "Cuerpo " + std::to_string(i + 1), std::nullopt});
    }
    const std::vector<std::string> expected = {"#E0592AFF", "#2F80EDFF", "#27AE60FF", "#F2C94CFF", "#9B51E0FF",
                                               "#EB5757FF", "#56CCF2FF", "#4F4F4FFF", "#E0592AFF"};
    CHECK(materialColors(threeMfXml(parts)) == expected);
    // El diálogo ofrece esos mismos colores como valor inicial de cada botón.
    CHECK(defaultFilamentColor(0) == 0xE0592AU);
    CHECK(defaultFilamentColor(7) == 0x4F4F4FU);
    CHECK(defaultFilamentColor(8) == 0xE0592AU);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        char color[16];
        std::snprintf(color, sizeof color, "#%06XFF", defaultFilamentColor(i));
        CHECK(materialColors(threeMfXml(parts))[i] == color);
    }
}

TEST_CASE("3MF: los colores elegidos van a su filamento y los demás conservan la paleta", "[exchange][3mf][filamento]")
{
    const Shape box = extrudedRectangle(10, 10, 10);
    const std::vector<ThreeMfPart> parts = {{box, "A", 0x102030}, {box, "B", std::nullopt}, {box, "C", 0xFEDCBA}};
    const std::string xml = threeMfXml(parts);
    CHECK(materialColors(xml) == std::vector<std::string>{"#102030FF", "#2F80EDFF", "#FEDCBAFF"});
    // Cada objeto apunta a su material por el índice.
    CHECK(xml.find("pindex=\"2\" name=\"C\"") != std::string::npos);
}

TEST_CASE("3MF: el negro puro es un color elegido y dos cuerpos con el mismo nombre llevan cada uno el suyo", "[exchange][3mf][filamento]")
{
    const Shape box = extrudedRectangle(10, 10, 10);
    const std::vector<ThreeMfPart> parts = {{box, "Pieza", 0x000000}, {box, "Pieza", 0xFF0000}, {box, "Pieza", std::nullopt}};
    // El negro sale negro (no la paleta); el rojo, rojo; el que no eligió, la paleta de su lugar (el tercero).
    CHECK(materialColors(threeMfXml(parts)) == std::vector<std::string>{"#000000FF", "#FF0000FF", "#27AE60FF"});
}

TEST_CASE("Voladizos: el informe dice qué caras son", "[exchange][overhang]")
{
    const Shape base = extrudedRectangle(10, 10, 10);
    const Shape lifted = placeBody("w", extrudedRectangle(30, 10, 10), sketch::Plane::xy(),
                                   sketch::Plane::fromPointAndNormal({0, 0, 10}, {0, 0, 1}));
    const Shape both = boolean(BooleanOp::Fuse, base, lifted);
    const OverhangReport step = analyzeOverhang(both, MeshQuality::low(), 45.0);
    REQUIRE_FALSE(step.faces.empty());
    for (const int face : step.faces) {
        const auto plane = both.facePlane(face);
        REQUIRE(plane.has_value());
        CHECK(plane->normal.z < -0.99);  // el techo de la placa: mira hacia abajo
    }
    CHECK(analyzeOverhang(extrudedRectangle(10, 20, 30), MeshQuality::low(), 45.0).faces.empty());

    // Y la revisión para imprimir lo pasa al aviso, con el nombre del cuerpo.
    const auto issues = checkPrintable({{"Placa", both}}, {});
    const PrintIssue* overhang = nullptr;
    for (const PrintIssue& issue : issues) {
        if (issue.text.find("voladizo") != std::string::npos) {
            overhang = &issue;
        }
    }
    REQUIRE(overhang != nullptr);
    CHECK(overhang->body == "Placa");
    CHECK(overhang->faces == step.faces);
}

namespace {

// Una placa de 5 mm con perSide × perSide agujeros cuadrados de 1 mm separados por tabiques de «web» mm: 4 caras por agujero.
Shape perforatedPlate(int perSide, double web)
{
    const double pitch = 1.0 + web;
    const double size = perSide * pitch + web;
    sketch::Sketch s;
    const auto square = [&](double x, double y, double side) {
        s.addLine({x, y}, {x + side, y});
        s.addLine({x + side, y}, {x + side, y + side});
        s.addLine({x + side, y + side}, {x, y + side});
        s.addLine({x, y + side}, {x, y});
    };
    square(0, 0, size);
    for (int i = 0; i < perSide; ++i) {
        for (int j = 0; j < perSide; ++j) {
            square(web + i * pitch, web + j * pitch, 1.0);
        }
    }
    std::vector<sketch::Profile> profiles = sketch::findProfiles(s);
    std::erase_if(profiles, [&](const sketch::Profile& p) { return p.holes.empty(); });  // la placa, no los agujeros sueltos
    SketchRegion region{&s, sketch::Plane::xy(), profiles};
    ExtrudeSpec spec;
    spec.side1.distance = 5.0;
    return extrude("f1", region, spec);
}

bool hasWallIssue(const std::vector<PrintIssue>& issues)
{
    return std::ranges::any_of(issues, [](const PrintIssue& i) { return i.text.find("Pared de") != std::string::npos; });
}

} // namespace

TEST_CASE("La revisión de paredes también mira las mallas de miles de caras", "[exchange][print]")
{
    // Tabiques de 0,3 mm (más finos que la boquilla de 0,4) en una placa de unas 1600 caras: antes se saltaba la revisión.
    const Shape big = perforatedPlate(20, 0.3);
    REQUIRE(big.faceCount() > 1500);
    const auto issues = checkPrintable({{"Placa", big}}, {});
    CHECK(hasWallIssue(issues));
    for (const PrintIssue& issue : issues) {
        CHECK(issue.text.find("demasiadas caras") == std::string::npos);
    }
    // Con tabiques de 1 mm no hay nada que avisar.
    CHECK_FALSE(hasWallIssue(checkPrintable({{"Placa", perforatedPlate(20, 1.0)}}, {})));
}

// Medida del coste de la revisión de impresión según las caras. Dos formas: la «placa» con miles de agujeros (una cara con
// cientos de contornos: lo que tarda es BRepCheck, ver el informe) y las «cajas» sueltas (6 caras cada una, sin contornos
// grandes). NUF_MEDIDA_TIPO=placa|cajas y NUF_MEDIDA_LADO=n para una sola medida: nuf_tests "[.medida-impresion]"
TEST_CASE("Medida: coste de la revisión para imprimir", "[.][medida-impresion]")
{
    const char* kindEnv = std::getenv("NUF_MEDIDA_TIPO");
    const std::string kind = kindEnv ? kindEnv : "cajas";
    std::vector<int> sizes = kind == "placa" ? std::vector<int>{20, 35, 70} : std::vector<int>{16, 28, 57};
    if (const char* only = std::getenv("NUF_MEDIDA_LADO")) {
        sizes = {std::atoi(only)};
    }
    const auto since = [](std::chrono::steady_clock::time_point t) {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
    };
    for (const int side : sizes) {
        Shape shape;
        if (kind == "placa") {
            shape = perforatedPlate(side, 0.3);
        } else {
            // side × side cajas de 0,3 × 1 × 1 mm, separadas (un sketch de rectángulos sueltos, extruidos a la vez): 6 caras cada una.
            sketch::Sketch s;
            for (int i = 0; i < side; ++i) {
                for (int j = 0; j < side; ++j) {
                    const double x = i * 2.0, y = j * 2.0;
                    s.addLine({x, y}, {x + 0.3, y});
                    s.addLine({x + 0.3, y}, {x + 0.3, y + 1.0});
                    s.addLine({x + 0.3, y + 1.0}, {x, y + 1.0});
                    s.addLine({x, y + 1.0}, {x, y});
                }
            }
            SketchRegion region{&s, sketch::Plane::xy(), sketch::findProfiles(s)};
            ExtrudeSpec spec;
            spec.side1.distance = 1.0;
            shape = extrude("f1", region, spec);
        }
        auto start = std::chrono::steady_clock::now();
        const auto issues = checkPrintable({{"Pieza", shape}}, {});
        const double total = since(start);
        start = std::chrono::steady_clock::now();
        const bool valid = shape.isValid();
        const double validMs = since(start);
        start = std::chrono::steady_clock::now();
        (void)analyzeOverhang(shape, MeshQuality::low(), 45.0);
        const double overhangMs = since(start);
        std::printf("MEDIDA %s caras=%d aviso_paredes=%d valido=%d total=%.1f ms isValid=%.1f ms voladizos=%.1f ms resto(paredes y demas)=%.1f ms\n",
                    kind.c_str(), shape.faceCount(), int(hasWallIssue(issues)), int(valid), total, validMs, overhangMs, total - validMs - overhangMs);
    }
}

TEST_CASE("Revisión de la malla: una caja y un cilindro salen cerrados, bien orientados y fieles", "[exchange][mesh]")
{
    for (const Shape& shape : {extrudedRectangle(10, 20, 30), cylinder(5, 8)}) {
        const MeshReport report = analyzeMesh(shape, MeshQuality::medium());
        CHECK(report.triangles >= 12);
        CHECK(report.openEdges == 0);
        CHECK(report.nonManifoldEdges == 0);
        CHECK(report.flippedEdges == 0);
        CHECK(report.degenerateTriangles == 0);
        CHECK(report.volumeDeviation() < 0.01);
    }
    // Con calidad baja el cilindro se aparta más del volumen del sólido que con calidad alta
    const Shape round = cylinder(5, 8);
    CHECK(analyzeMesh(round, MeshQuality::low()).volumeDeviation() > analyzeMesh(round, MeshQuality::high()).volumeDeviation());
    CHECK(analyzeMesh(Shape{}, MeshQuality::medium()).triangles == 0);
}

TEST_CASE("Voladizos: una caja apoyada no tiene; un escalón en voladizo sí", "[exchange][overhang]")
{
    // Una caja apoyada en la cama: su cara de abajo está en la Z mínima, no es voladizo
    const OverhangReport box = analyzeOverhang(extrudedRectangle(10, 20, 30), MeshQuality::medium(), 45.0);
    CHECK(box.overhangArea == 0.0);
    CHECK(box.totalArea == Catch::Approx(2.0 * (10 * 20 + 10 * 30 + 20 * 30)).epsilon(1e-6));
    // Dos cajas, la de arriba más ancha: su cara de abajo (el techo) mira hacia abajo sin apoyarse
    const Shape base = extrudedRectangle(10, 10, 10);
    const Shape wide = extrudedRectangle(30, 10, 10);
    const auto planeUp = sketch::Plane::fromPointAndNormal({0, 0, 10}, {0, 0, 1});
    const Shape lifted = placeBody("w", wide, sketch::Plane::xy(), planeUp);
    const Shape both = boolean(BooleanOp::Fuse, base, lifted);
    const OverhangReport step = analyzeOverhang(both, MeshQuality::medium(), 45.0);
    CHECK(step.overhangArea == Catch::Approx(20.0 * 10.0).epsilon(1e-6));  // la parte de la placa que sobresale de la base
}

namespace {

// Los 12 triángulos de una caja de 10 × 20 × 30 (con las caras hacia fuera).
std::vector<std::array<std::array<double, 3>, 3>> boxTriangles()
{
    const double w = 10.0, d = 20.0, h = 30.0;
    const std::array<double, 3> p[8] = {{0, 0, 0}, {w, 0, 0}, {w, d, 0}, {0, d, 0}, {0, 0, h}, {w, 0, h}, {w, d, h}, {0, d, h}};
    const int quads[6][4] = {{0, 3, 2, 1}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};
    std::vector<std::array<std::array<double, 3>, 3>> triangles;
    for (const auto& q : quads) {
        triangles.push_back({p[q[0]], p[q[1]], p[q[2]]});
        triangles.push_back({p[q[0]], p[q[2]], p[q[3]]});
    }
    return triangles;
}

std::filesystem::path writeAsciiStl(const std::vector<std::array<std::array<double, 3>, 3>>& triangles, const char* name)
{
    const auto path = std::filesystem::temp_directory_path() / name;
    std::ofstream out(path);
    out << "solid caja\n";
    for (const auto& t : triangles) {
        out << "facet normal 0 0 0\nouter loop\n";
        for (const auto& v : t) {
            out << "vertex " << v[0] << ' ' << v[1] << ' ' << v[2] << "\n";
        }
        out << "endloop\nendfacet\n";
    }
    out << "endsolid caja\n";
    return path;
}

} // namespace

TEST_CASE("Una malla STL o OBJ hermética se importa como sólido", "[exchange][mesh]")
{
    const auto triangles = boxTriangles();
    // STL de texto
    const auto ascii = writeAsciiStl(triangles, "nuf_malla_texto.stl");
    const StepImport fromText = readMesh(ascii);
    std::filesystem::remove(ascii);
    REQUIRE(fromText.solids == 1);
    const std::vector<Shape> shapes = shapesFromBrep(fromText.brep, "f9");
    REQUIRE(shapes.size() == 1);
    CHECK(shapes[0].isValid());
    CHECK(shapes[0].volume() == Catch::Approx(10.0 * 20.0 * 30.0).epsilon(1e-6));

    // STL binario: el mismo sólido
    const auto binary = std::filesystem::temp_directory_path() / "nuf_malla_binaria.stl";
    {
        std::ofstream out(binary, std::ios::binary);
        const char header[80] = {};
        out.write(header, 80);
        const std::uint32_t count = std::uint32_t(triangles.size());
        out.write(reinterpret_cast<const char*>(&count), 4);
        for (const auto& t : triangles) {
            const float normal[3] = {0, 0, 0};
            out.write(reinterpret_cast<const char*>(normal), 12);
            for (const auto& v : t) {
                const float f[3] = {float(v[0]), float(v[1]), float(v[2])};
                out.write(reinterpret_cast<const char*>(f), 12);
            }
            const std::uint16_t attribute = 0;
            out.write(reinterpret_cast<const char*>(&attribute), 2);
        }
    }
    const StepImport fromBinary = readMesh(binary);
    std::filesystem::remove(binary);
    REQUIRE(fromBinary.solids == 1);
    CHECK(shapesFromBrep(fromBinary.brep, "f9")[0].volume() == Catch::Approx(6000.0).epsilon(1e-6));

    // OBJ con caras de cuatro vértices (se abren en triángulos) e índices con «/»
    const auto obj = std::filesystem::temp_directory_path() / "nuf_malla.obj";
    {
        std::ofstream out(obj);
        out << "v 0 0 0\nv 10 0 0\nv 10 20 0\nv 0 20 0\nv 0 0 30\nv 10 0 30\nv 10 20 30\nv 0 20 30\n";
        out << "f 1//1 4//1 3//1 2//1\nf 5/1 6/1 7/1 8/1\nf 1 2 6 5\nf 2 3 7 6\nf 3 4 8 7\nf 4 1 5 8\n";
    }
    const StepImport fromObj = readMesh(obj);
    std::filesystem::remove(obj);
    REQUIRE(fromObj.solids == 1);
    CHECK(shapesFromBrep(fromObj.brep, "f9")[0].volume() == Catch::Approx(6000.0).epsilon(1e-6));
    // Avisa de las unidades
    CHECK_FALSE(fromObj.warnings.empty());
}

TEST_CASE("Una malla con huecos o sin triángulos no se importa y lo explica", "[exchange][mesh]")
{
    auto triangles = boxTriangles();
    triangles.pop_back();  // falta un triángulo de la tapa: queda un hueco
    const auto open = writeAsciiStl(triangles, "nuf_malla_abierta.stl");
    try {
        readMesh(open);
        FAIL("debía rechazar la malla abierta");
    } catch (const GeometryError& e) {
        CHECK(std::string(e.what()).find("hermética") != std::string::npos);
    }
    std::filesystem::remove(open);

    const auto empty = writeAsciiStl({}, "nuf_malla_vacia.stl");
    CHECK_THROWS_AS(readMesh(empty), GeometryError);
    std::filesystem::remove(empty);
    CHECK_THROWS_AS(readMesh(std::filesystem::temp_directory_path() / "nuf_no_existe.stl"), GeometryError);
}

TEST_CASE("Una exportación cancelada se para y no deja el archivo a medias", "[exchange][cancel]")
{
    const std::vector<Shape> shapes{extrudedRectangle(20, 10, 5)};
    const MeshQuality quality;
    const auto path = std::filesystem::temp_directory_path() / "nufiocad_cancelada.stl";
    std::filesystem::remove(path);

    std::atomic<bool> flag{true};
    {
        CancelScope scope(flag);
        CHECK_THROWS_AS(countTriangles(shapes, quality), GeometryError);
        CHECK_THROWS_AS(writeStl(path, shapes, quality), GeometryError);
    }
    CHECK_FALSE(std::filesystem::exists(path));

    // Sin cancelar, el mismo trabajo se completa.
    CHECK(countTriangles(shapes, quality) > 0);
    writeStl(path, shapes, quality);
    CHECK(std::filesystem::exists(path));
    std::filesystem::remove(path);
}
