// MD6: la sección (varios cortes) se guarda en el archivo como dato de vista y se recupera al abrir; no cambia el modelo.

#include <nuf/document/Document.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/io/DocumentFile.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <filesystem>
#include <string>

using namespace nuf;
using namespace nuf::document;
using Catch::Matchers::WithinAbs;

namespace {

Document boxDocument()
{
    Document doc;
    doc.setName("Caja de sección");
    sketch::Sketch s;
    s.addLine({0, 0}, {40, 0});
    s.addLine({40, 0}, {40, 20});
    s.addLine({40, 20}, {0, 20});
    s.addLine({0, 20}, {0, 0});
    SketchAttachment at;
    at.origin = OriginPlane::XY;
    const FeatureId sk = doc.addFeature(std::make_unique<SketchFeature>(std::move(s), at));
    auto extrude = std::make_unique<ExtrudeFeature>();
    for (const sketch::Profile& p : sketch::findProfiles(static_cast<const SketchFeature*>(doc.findFeature(sk))->sketch())) {
        extrude->profiles.push_back(profileRef(sk, p));
    }
    extrude->spec.side1.distance = 10;
    extrude->operation = Operation::NewBody;
    doc.addFeature(std::move(extrude));
    return doc;
}

std::filesystem::path tempFile(const std::string& name)
{
    const auto path = std::filesystem::temp_directory_path() / ("nuf_seccion_" + name);
    std::filesystem::remove(path);
    return path;
}

struct Cleanup {
    std::filesystem::path path;
    ~Cleanup()
    {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }
};

io::ViewState viewWithTwoCuts()
{
    io::ViewState view;
    view.sectionActive = true;
    io::SectionCut a;
    a.kind = 0;
    a.offset = 5.25;
    a.flip = false;
    io::SectionCut b;
    b.kind = 3;  // una cara o un plano de construcción: el plano va guardado tal cual
    b.offset = 1.5;
    b.flip = true;
    b.hasCustom = true;
    b.origin = {10.0, 20.0, 30.0};
    b.normal = {0.0, 1.0, 0.0};
    view.sections = {a, b};
    return view;
}

} // namespace

TEST_CASE("Una sección de dos cortes se guarda y se recupera igual", "[io][section]")
{
    const Document original = boxDocument();
    const auto path = tempFile("dos.nuf");
    Cleanup cleanup{path};
    const io::ViewState view = viewWithTwoCuts();
    io::saveDocument(path, original, view);

    Document reopened;
    io::ViewState back;
    io::loadDocument(path, reopened, back);

    REQUIRE(back.sectionActive);
    REQUIRE(back.sections.size() == 2);
    REQUIRE(back.sections == view.sections);
    // Y los planos del mundo que salen de cada corte son los mismos que antes de guardar.
    for (std::size_t i = 0; i < 2; ++i) {
        const auto before = io::sectionPlaneOf(view.sections[i]);
        const auto after = io::sectionPlaneOf(back.sections[i]);
        REQUIRE(before.has_value());
        REQUIRE(after.has_value());
        for (int k = 0; k < 3; ++k) {
            REQUIRE_THAT(after->origin[k], WithinAbs(before->origin[k], 1e-12));
            REQUIRE_THAT(after->normal[k], WithinAbs(before->normal[k], 1e-12));
        }
    }
    // El primero es el plano XY a 5,25 quitando el lado de arriba (la normal por defecto mira hacia abajo).
    const auto xy = io::sectionPlaneOf(back.sections[0]);
    REQUIRE_THAT(xy->origin[2], WithinAbs(5.25, 1e-12));
    REQUIRE_THAT(xy->normal[2], WithinAbs(-1.0, 1e-12));
}

TEST_CASE("Una sección guardada sin activar se recupera sin activar", "[io][section]")
{
    const Document original = boxDocument();
    const auto path = tempFile("inactiva.nuf");
    Cleanup cleanup{path};
    io::ViewState view = viewWithTwoCuts();
    view.sectionActive = false;
    io::saveDocument(path, original, view);
    Document reopened;
    io::ViewState back;
    io::loadDocument(path, reopened, back);
    REQUIRE_FALSE(back.sectionActive);
    REQUIRE(back.sections == view.sections);
}

TEST_CASE("Un archivo sin sección se abre sin sección", "[io][section]")
{
    const Document original = boxDocument();
    const auto path = tempFile("sin.nuf");
    Cleanup cleanup{path};
    io::saveDocument(path, original, io::ViewState{});
    Document reopened;
    io::ViewState back;
    back.sectionActive = true;  // basura previa: abrir debe dejarla limpia
    io::loadDocument(path, reopened, back);
    REQUIRE_FALSE(back.sectionActive);
    REQUIRE(back.sections.empty());
}

TEST_CASE("La sección no cambia el modelo ni la huella de las operaciones", "[io][section]")
{
    const Document original = boxDocument();
    const auto plain = tempFile("plano.nuf");
    const auto cut = tempFile("cortado.nuf");
    Cleanup c1{plain};
    Cleanup c2{cut};
    io::saveDocument(plain, original, io::ViewState{});
    io::saveDocument(cut, original, viewWithTwoCuts());

    Document a;
    Document b;
    io::ViewState va;
    io::ViewState vb;
    io::loadDocument(plain, a, va);
    io::loadDocument(cut, b, vb);

    REQUIRE(a.featureCount() == b.featureCount());
    for (std::size_t i = 0; i < a.featureCount(); ++i) {
        REQUIRE(io::featureFingerprint(a.feature(i)) == io::featureFingerprint(b.feature(i)));
        REQUIRE(io::featureFingerprint(a.feature(i)) == io::featureFingerprint(original.feature(i)));
    }
    REQUIRE(a.result().bodies.size() == b.result().bodies.size());
    REQUIRE_THAT(b.result().bodies.front().shape.volume(), WithinAbs(a.result().bodies.front().shape.volume(), 1e-9));
    // La sección no entra en el historial: el documento no sabe nada de ella.
    REQUIRE(a.revision() == b.revision());
    // La sección sí cuenta como dato de vista distinto (para el aviso de cambios sin guardar de la ventana).
    REQUIRE_FALSE(va == vb);
}

TEST_CASE("Un archivo con una sección dañada se abre igual, sin sección", "[io][section]")
{
    // Lo que el lector no entiende de la sección no tumba el archivo: el diseño es lo que importa.
    io::ViewState bad;
    io::readSection("{\"active\":true,\"cuts\":[{\"kind\":\"x\"}]}", bad);
    REQUIRE(bad.sections.empty());
    REQUIRE_FALSE(bad.sectionActive);
    io::readSection("basura", bad);
    REQUIRE(bad.sections.empty());
    io::ViewState ok;
    io::readSection("{\"active\":true,\"cuts\":[{\"kind\":1,\"offset\":2.0,\"flip\":true}]}", ok);
    REQUIRE(ok.sectionActive);
    REQUIRE(ok.sections.size() == 1);
    REQUIRE(ok.sections.front().kind == 1);
}

TEST_CASE("Un corte con un plano degenerado o no finito se rechaza y el archivo se abre igual", "[io][section]")
{
    io::ViewState view;
    // Normal nula: gp_Dir lanzaría al activar la sección.
    io::readSection("{\"active\":true,\"cuts\":[{\"kind\":3,\"offset\":0.0,\"flip\":false,\"origin\":[0,0,0],\"normal\":[0,0,0]}]}", view);
    REQUIRE(view.sections.empty());
    REQUIRE_FALSE(view.sectionActive);
    // Normal casi nula.
    io::readSection("{\"active\":true,\"cuts\":[{\"kind\":3,\"offset\":0.0,\"origin\":[0,0,0],\"normal\":[1e-12,0,0]}]}", view);
    REQUIRE(view.sections.empty());
    // Origen no finito (1e999 se lee como infinito).
    io::readSection("{\"active\":true,\"cuts\":[{\"kind\":3,\"offset\":0.0,\"origin\":[1e999,0,0],\"normal\":[0,0,1]}]}", view);
    REQUIRE(view.sections.empty());
    // Un plano válido sí pasa.
    io::readSection("{\"active\":true,\"cuts\":[{\"kind\":3,\"offset\":0.0,\"origin\":[0,0,5],\"normal\":[0,0,1]}]}", view);
    REQUIRE(view.sections.size() == 1);
    // Defensa en profundidad: aunque llegara uno degenerado, no tiene plano (la ventana lo salta).
    io::SectionCut bad;
    bad.kind = 3;
    bad.hasCustom = true;
    bad.normal = {0.0, 0.0, 0.0};
    REQUIRE_FALSE(io::sectionPlaneOf(bad).has_value());
}
