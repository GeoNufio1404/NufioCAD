// MD3 / M1: al aceptar, el documento instala lo que la vista previa ya calculó (sin recalcular) solo si nada cambió.
// Sin ventana: la herramienta hace lo mismo que estos casos (guarda el resultado de la vista previa junto con la revisión
// del documento y la huella de la operación, y los entrega a la orden de agregar o editar).

#include <nuf/commands/CommandStack.hpp>
#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/document/Document.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/geometry/Shape.hpp>
#include <nuf/io/DocumentFile.hpp>
#include <nuf/sketch/Profiles.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>

using namespace nuf;
using namespace nuf::document;

namespace {

namespace fs = std::filesystem;

// Una placa de 20 x 10 x depth.
Document plate(double depth = 5.0)
{
    Document doc;
    sketch::Sketch s;
    s.addLine({0, 0}, {20, 0});
    s.addLine({20, 0}, {20, 10});
    s.addLine({20, 10}, {0, 10});
    s.addLine({0, 10}, {0, 0});
    SketchAttachment at;
    at.origin = OriginPlane::XY;
    const FeatureId sk = doc.addFeature(std::make_unique<SketchFeature>(std::move(s), at));
    auto extrusion = std::make_unique<ExtrudeFeature>();
    extrusion->profiles.push_back(profileRef(sk, sketch::findProfiles(static_cast<const SketchFeature*>(doc.findFeature(sk))->sketch()).front()));
    extrusion->spec.side1.distance = depth;
    doc.addFeature(std::move(extrusion));
    return doc;
}

std::vector<geometry::ElementRef> verticalEdges(const Document& doc)
{
    const geometry::Shape& body = doc.result().bodies.front().shape;
    std::vector<geometry::ElementRef> refs;
    for (int i = 0; i < body.edgeCount(); ++i) {
        const auto line = body.edgeLine(i);
        if (line && std::abs(line->second.z) > 0.9) {
            refs.push_back(body.edgeRef(i));
        }
    }
    return refs;
}

std::unique_ptr<FilletFeature> fillet(const Document& doc, double radius)
{
    auto f = std::make_unique<FilletFeature>();
    f->size = radius;
    f->edges = verticalEdges(doc);
    return f;
}

// Lo que hace la herramienta: la vista previa sobre el estado de antes de «index», con la revisión de ahora.
Precomputed previewOf(const Document& doc, const Feature& feature, std::size_t index)
{
    Preview p = preview(doc, feature, index);
    // Por omisión se acepta la misma operación; «accepting» pone la huella de otra.
    return {doc.revision(), index, io::featureFingerprint(feature), io::featureFingerprint(feature), std::move(p.state), std::move(p.status)};
}

// Lo que hace Aceptar: la huella de lo que realmente se acepta.
Precomputed accepting(Precomputed pre, const Feature& accepted)
{
    pre.acceptedFingerprint = io::featureFingerprint(accepted);
    return pre;
}

// Todo lo observable del resultado: cuerpos, caras con su nombre, volumen y estados.
std::string describe(const Document& doc)
{
    std::string out;
    for (std::size_t i = 0; i < doc.featureCount(); ++i) {
        const Feature& f = doc.feature(i);
        const FeatureStatus& st = doc.status(f.id());
        out += "op " + std::to_string(f.id()) + " " + f.name() + " s" + std::to_string(int(st.health)) + " " + st.message + "\n";
    }
    for (const Body& body : doc.result().bodies) {
        char volume[64];
        std::snprintf(volume, sizeof volume, "%.9g", body.shape.volume());
        out += "cuerpo " + body.key + " " + body.name + " v=" + volume + " caras=" + std::to_string(body.shape.faceCount()) + "\n";
        for (int i = 0; i < body.shape.faceCount(); ++i) {
            out += "  " + body.shape.faceName(i) + "\n";
        }
    }
    return out;
}

// Los parámetros de las operaciones, como los guarda el archivo (para comparar dos documentos).
std::string saved(const Document& doc, const char* name)
{
    const fs::path path = fs::temp_directory_path() / (std::string("nuf_accept_") + name + ".nuf");
    io::saveDocument(path, doc, {});
    std::string dump = io::dumpDocument(path);
    std::error_code ignored;
    fs::remove(path, ignored);
    return dump;
}

} // namespace

TEST_CASE("Aceptar tras la vista previa no recalcula y deja el mismo resultado que recalcular", "[accept][m1]")
{
    Document reused = plate();
    Document recomputed = plate();
    const FeatureId id = reused.reserveId();
    REQUIRE(recomputed.reserveId() == id);
    auto feature = fillet(reused, 2.0);
    feature->setId(id);

    const Precomputed pre = previewOf(reused, *feature, reused.marker());
    REQUIRE(pre.status.health == Health::Ok);

    const std::uint64_t before = computationCount();
    reused.addFeature(feature->clone(), pre);
    CHECK(computationCount() == before);  // no se calculó nada: se instaló lo de la vista previa

    recomputed.addFeature(feature->clone());
    CHECK(computationCount() == before + 1);  // el camino de siempre sí calcula

    CHECK(reused.status(id).health == Health::Ok);
    CHECK(describe(reused) == describe(recomputed));
    CHECK(saved(reused, "a") == saved(recomputed, "a"));
    REQUIRE(reused.result().bodies.front().shape.isValid());
}

TEST_CASE("Aceptar una edición reutiliza lo de la vista previa y recalcula solo lo que viene después", "[accept][m1]")
{
    Document reused = plate();
    const FeatureId id = reused.addFeature(fillet(reused, 1.0));
    reused.addFeature(fillet(reused, 1.0));  // una operación posterior que depende del resultado
    Document recomputed = plate();
    recomputed.addFeature(fillet(recomputed, 1.0));
    recomputed.addFeature(fillet(recomputed, 1.0));

    const std::size_t index = *reused.indexOf(id);
    auto edited = reused.feature(index).clone();
    static_cast<FilletFeature&>(*edited).size = 2.0;
    const Precomputed pre = previewOf(reused, *edited, index);

    const std::uint64_t before = computationCount();
    reused.replaceFeature(id, edited->clone(), pre);
    CHECK(computationCount() == before + 1);  // solo la operación de después (la editada no se recalculó)
    recomputed.replaceFeature(id, edited->clone());
    CHECK(computationCount() == before + 3);

    CHECK(describe(reused) == describe(recomputed));
    CHECK(saved(reused, "b") == saved(recomputed, "b"));
}

TEST_CASE("Si el documento cambió entre la vista previa y Aceptar se recalcula y vale el resultado nuevo", "[accept][m1]")
{
    SECTION("se editó otra operación (cambia el volumen de lo que hay debajo)")
    {
        Document doc = plate(5.0);
        const FeatureId id = doc.reserveId();
        auto feature = fillet(doc, 1.0);
        feature->setId(id);
        const Precomputed stale = previewOf(doc, *feature, doc.marker());
        // La placa pasa de 5 a 8 de alto.
        auto thicker = doc.feature(1).clone();
        static_cast<ExtrudeFeature&>(*thicker).spec.side1.distance = 8.0;
        doc.replaceFeature(doc.feature(1).id(), std::move(thicker));
        REQUIRE(doc.revision() != stale.revision);

        Document reference = plate(8.0);
        REQUIRE(reference.reserveId() == id);
        reference.addFeature(feature->clone());

        const std::uint64_t before = computationCount();
        doc.addFeature(feature->clone(), stale);
        CHECK(computationCount() == before + 1);
        CHECK(describe(doc) == describe(reference));
        // Y no es el de la vista previa (la de 5 de alto).
        Document old = plate(5.0);
        REQUIRE(old.reserveId() == id);
        old.addFeature(feature->clone());
        CHECK(describe(doc) != describe(old));
    }
    SECTION("cambió un parámetro del documento")
    {
        Document doc = plate();
        doc.setParameters({{"r", "1"}});
        const FeatureId id = doc.reserveId();
        auto feature = fillet(doc, 1.0);
        feature->setId(id);
        feature->expressions["size"] = "r";
        const Precomputed stale = previewOf(doc, *feature, doc.marker());
        doc.setParameters({{"r", "2"}});

        Document reference = plate();
        reference.setParameters({{"r", "2"}});
        REQUIRE(reference.reserveId() == id);
        reference.addFeature(feature->clone());

        const std::uint64_t before = computationCount();
        doc.addFeature(feature->clone(), stale);
        CHECK(computationCount() == before + 1);
        CHECK(describe(doc) == describe(reference));
    }
    SECTION("se deshizo algo (aunque el documento vuelva a parecer el de antes, la revisión es otra)")
    {
        Document doc = plate();
        commands::CommandStack stack(doc);
        stack.push(std::make_unique<commands::AddFeature>(fillet(doc, 3.0)));
        const FeatureId id = doc.reserveId();
        auto feature = fillet(doc, 1.0);
        feature->setId(id);
        const Precomputed stale = previewOf(doc, *feature, doc.marker());
        stack.undo();
        stack.redo();

        Document reference = plate();
        reference.addFeature(fillet(reference, 3.0));
        REQUIRE(reference.reserveId() == id);
        reference.addFeature(feature->clone());

        const std::uint64_t before = computationCount();
        doc.addFeature(feature->clone(), stale);
        CHECK(computationCount() == before + 1);
        CHECK(describe(doc) == describe(reference));
    }
    SECTION("el marcador se movió")
    {
        Document doc = plate();
        const FeatureId id = doc.reserveId();
        auto feature = fillet(doc, 1.0);
        feature->setId(id);
        const Precomputed stale = previewOf(doc, *feature, doc.marker());
        doc.setMarker(1);  // solo el sketch
        const std::uint64_t before = computationCount();
        doc.insertFeature(feature->clone(), 2, stale);  // por detrás del marcador: no se calcula, y menos con lo viejo
        CHECK(computationCount() == before);
        CHECK(doc.status(id).health == Health::RolledBack);
    }
}

TEST_CASE("Si la operación aceptada no es idéntica a la previsualizada se recalcula", "[accept][m1]")
{
    Document doc = plate();
    const FeatureId id = doc.reserveId();
    auto previewed = fillet(doc, 1.0);
    previewed->setId(id);
    const Precomputed pre = previewOf(doc, *previewed, doc.marker());

    auto expected = [&](const Feature& accepted) {
        Document reference = plate();
        REQUIRE(reference.reserveId() == id);
        reference.addFeature(accepted.clone());
        return describe(reference);
    };

    SECTION("otro valor numérico")
    {
        auto accepted = fillet(doc, 2.0);
        accepted->setId(id);
        const std::uint64_t before = computationCount();
        doc.addFeature(accepted->clone(), accepting(pre, *accepted));
        CHECK(computationCount() == before + 1);
        CHECK(describe(doc) == expected(*accepted));
    }
    SECTION("un valor que difiere en el último bit")
    {
        auto accepted = fillet(doc, std::nextafter(1.0, 2.0));
        accepted->setId(id);
        const std::uint64_t before = computationCount();
        doc.addFeature(accepted->clone(), accepting(pre, *accepted));
        CHECK(computationCount() == before + 1);
        CHECK(describe(doc) == expected(*accepted));
    }
    SECTION("el mismo valor pero ligado a un parámetro")
    {
        doc.setParameters({{"r", "1"}});
        const Precomputed fresh = previewOf(doc, *previewed, doc.marker());  // con la revisión de ahora
        auto accepted = fillet(doc, 1.0);
        accepted->setId(id);
        accepted->expressions["size"] = "r";  // el valor es el mismo; la operación no
        const std::uint64_t before = computationCount();
        doc.addFeature(accepted->clone(), accepting(fresh, *accepted));
        CHECK(computationCount() == before + 1);
        CHECK(doc.status(id).health == Health::Ok);
        CHECK(doc.feature(*doc.indexOf(id)).expressions.at("size") == "r");
    }
    SECTION("la misma operación suprimida")
    {
        auto accepted = fillet(doc, 1.0);
        accepted->setId(id);
        accepted->setSuppressed(true);
        const std::uint64_t before = computationCount();
        doc.addFeature(accepted->clone(), accepting(pre, *accepted));
        CHECK(computationCount() == before);  // suprimida: no se calcula nada
        CHECK(doc.status(id).health == Health::Suppressed);
        CHECK(doc.result().bodies.front().shape.volume() == Catch::Approx(1000.0));
    }
    SECTION("otro lugar del historial")
    {
        doc.setMarker(doc.featureCount());
        const std::uint64_t before = computationCount();
        doc.insertFeature(previewed->clone(), 1, pre);  // la vista previa fue para el final
        CHECK(computationCount() == before + 2);        // ella y la extrusión que ahora va detrás
    }
    SECTION("otra operación con el mismo id (otro tipo)")
    {
        auto other = std::make_unique<ChamferFeature>();
        other->size = 1.0;
        other->edges = verticalEdges(doc);
        other->setId(id);
        const std::uint64_t before = computationCount();
        doc.addFeature(other->clone(), accepting(pre, *other));
        CHECK(computationCount() == before + 1);
        CHECK(doc.status(id).health == Health::Ok);
        CHECK(doc.result().bodies.front().shape.volume() == Catch::Approx(1000.0 - 4 * 0.5 * 5.0).epsilon(1e-6));  // chaflán de 1: 0,5 de área por arista
    }
}

TEST_CASE("Una vista previa con error (tiene mensaje) se recalcula y queda igual", "[accept][m1]")
{
    Document reused = plate();
    Document recomputed = plate();
    const FeatureId id = reused.reserveId();
    REQUIRE(recomputed.reserveId() == id);
    auto feature = fillet(reused, 50.0);  // un radio imposible
    feature->setId(id);
    const Precomputed pre = previewOf(reused, *feature, reused.marker());
    REQUIRE(pre.status.health == Health::Error);
    const std::uint64_t before = computationCount();
    reused.addFeature(feature->clone(), pre);
    CHECK(computationCount() == before + 1);  // con mensaje no se reutiliza (el texto puede nombrar la operación)
    recomputed.addFeature(feature->clone());
    CHECK(describe(reused) == describe(recomputed));
}

TEST_CASE("Deshacer y rehacer tras aceptar con lo de la vista previa dejan el documento igual que recalculando", "[accept][m1]")
{
    Document a = plate();
    Document b = plate();
    commands::CommandStack stackA(a);
    commands::CommandStack stackB(b);
    const std::string empty = describe(a);

    SECTION("agregar")
    {
        const FeatureId id = a.reserveId();
        REQUIRE(b.reserveId() == id);
        auto feature = fillet(a, 2.0);
        feature->setId(id);
        stackA.push(std::make_unique<commands::AddFeature>(feature->clone(), std::nullopt, previewOf(a, *feature, a.marker())));
        stackB.push(std::make_unique<commands::AddFeature>(feature->clone()));
        const std::string added = describe(b);
        CHECK(describe(a) == added);
        CHECK(saved(a, "c1") == saved(b, "c1"));

        const std::uint64_t before = computationCount();
        stackA.undo();
        stackB.undo();
        CHECK(describe(a) == empty);
        CHECK(describe(a) == describe(b));
        CHECK(saved(a, "c2") == saved(b, "c2"));

        stackA.redo();
        stackB.redo();
        CHECK(computationCount() > before);  // deshacer y rehacer sí calculan (la vista previa era de un solo uso)
        CHECK(describe(a) == added);
        CHECK(describe(a) == describe(b));
        CHECK(saved(a, "c3") == saved(b, "c3"));
    }
    SECTION("editar")
    {
        const FeatureId id = a.addFeature(fillet(a, 1.0));
        REQUIRE(b.addFeature(fillet(b, 1.0)) == id);
        const std::string original = describe(b);
        auto edited = a.feature(*a.indexOf(id)).clone();
        static_cast<FilletFeature&>(*edited).size = 2.0;
        stackA.push(std::make_unique<commands::EditFeature>(id, edited->clone(), std::string{}, previewOf(a, *edited, *a.indexOf(id))));
        stackB.push(std::make_unique<commands::EditFeature>(id, edited->clone()));
        const std::string changed = describe(b);
        CHECK(changed != original);
        CHECK(describe(a) == changed);

        stackA.undo();
        stackB.undo();
        CHECK(describe(a) == original);
        stackA.redo();
        stackB.redo();
        CHECK(describe(a) == changed);
        CHECK(saved(a, "c4") == saved(b, "c4"));
    }
}

TEST_CASE("Con el cálculo en segundo plano: se reutiliza si el documento está quieto y no si aún calcula", "[accept][m1]")
{
    std::mutex lock;
    std::deque<std::function<void()>> queue;
    const auto drain = [&] {
        for (;;) {
            std::function<void()> next;
            {
                const std::lock_guard guard(lock);
                if (queue.empty()) {
                    return;
                }
                next = std::move(queue.front());
                queue.pop_front();
            }
            next();
        }
    };
    Document doc = plate();
    doc.enableBackgroundCompute([&](std::function<void()> work) {
        const std::lock_guard guard(lock);
        queue.push_back(std::move(work));
    });
    Document reference = plate();

    SECTION("quieto: lo de la vista previa ocupa su lugar y no hay cálculo en segundo plano")
    {
        const FeatureId id = doc.reserveId();
        REQUIRE(reference.reserveId() == id);
        auto feature = fillet(doc, 2.0);
        feature->setId(id);
        const Precomputed pre = previewOf(doc, *feature, doc.marker());
        const std::uint64_t before = computationCount();
        doc.addFeature(feature->clone(), pre);
        doc.waitForCompute();
        drain();
        CHECK(computationCount() == before);
        reference.addFeature(feature->clone());
        CHECK(describe(doc) == describe(reference));
    }
    SECTION("quieto, con una operación detrás: solo esa se calcula en segundo plano")
    {
        const FeatureId id = doc.addFeature(fillet(doc, 1.0));
        doc.addFeature(std::make_unique<BoxFeature>());
        doc.waitForCompute();
        drain();
        REQUIRE(reference.addFeature(fillet(reference, 1.0)) == id);
        reference.addFeature(std::make_unique<BoxFeature>());
        const std::size_t index = *doc.indexOf(id);
        auto edited = doc.feature(index).clone();
        static_cast<FilletFeature&>(*edited).size = 2.0;
        const Precomputed pre = previewOf(doc, *edited, index);
        const std::uint64_t before = computationCount();
        doc.replaceFeature(id, edited->clone(), pre);
        doc.waitForCompute();
        drain();
        CHECK(computationCount() == before + 1);  // la caja de después; la operación editada no se recalculó
        reference.replaceFeature(id, edited->clone());
        CHECK(describe(doc) == describe(reference));
    }
    SECTION("todavía calculando: no se reutiliza")
    {
        doc.addFeature(fillet(doc, 1.0));  // arranca un cálculo que no se recoge todavía
        REQUIRE(doc.computing());
        const FeatureId id = doc.reserveId();
        auto feature = fillet(doc, 2.0);
        feature->setId(id);
        const Precomputed pre = previewOf(doc, *feature, doc.marker());
        const std::uint64_t before = computationCount();
        doc.addFeature(feature->clone(), pre);
        doc.waitForCompute();
        drain();
        CHECK(computationCount() >= before + 1);
        reference.addFeature(fillet(reference, 1.0));
        REQUIRE(reference.reserveId() == id);
        reference.addFeature(feature->clone());
        CHECK(describe(doc) == describe(reference));
    }
}

TEST_CASE("Cualquier edición del documento cambia la revisión", "[accept][m1]")
{
    Document doc = plate();
    std::uint64_t last = doc.revision();
    const auto bumped = [&](const char* what) {
        INFO(what);
        CHECK(doc.revision() > last);
        last = doc.revision();
    };
    doc.setName("otro");
    bumped("setName");
    const FeatureId id = doc.addFeature(fillet(doc, 1.0));
    bumped("addFeature");
    doc.replaceFeature(id, fillet(doc, 2.0));
    bumped("replaceFeature");
    doc.setSuppressed(id, true);
    bumped("setSuppressed");
    doc.setSuppressed(id, false);
    doc.setMarker(1);
    bumped("setMarker");
    doc.setMarker(3);
    doc.setParameters({{"a", "1"}});
    bumped("setParameters");
    doc.restoreParameters({{"a", "2"}}, doc.expressionSnapshot());
    bumped("restoreParameters");
    doc.setBodyInfo({{doc.result().bodies.front().key, {"Placa", "", "", false}}});
    bumped("setBodyInfo");
    doc.moveFeature(id, 2);
    bumped("moveFeature");
    doc.removeFeature(id);
    bumped("removeFeature");
    doc.restore("nuevo", {}, 0, 1);
    bumped("restore");
    // Y el cálculo en segundo plano que termina.
    std::mutex lock;
    std::deque<std::function<void()>> queue;
    doc.enableBackgroundCompute([&](std::function<void()> work) {
        const std::lock_guard guard(lock);
        queue.push_back(std::move(work));
    });
    doc.addFeature(std::make_unique<BoxFeature>());
    bumped("addFeature en segundo plano");
    doc.waitForCompute();
    bumped("el cálculo en segundo plano que termina");
}

// Medida (a mano: `nuf_tests "[.accept-time]"`): lo que cuesta Aceptar con una operación pesada.
TEST_CASE("Tiempo de Aceptar con y sin lo de la vista previa", "[.accept-time]")
{
    using Clock = std::chrono::steady_clock;
    const auto ms = [](Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); };
    Document doc;
    const FeatureId id = doc.reserveId();
    auto thread = std::make_unique<ThreadFeature>();
    thread->base.origin = OriginPlane::XY;
    thread->spec.diameter = 12.0;
    thread->spec.pitch = 1.0;
    thread->spec.length = 30.0;
    thread->setId(id);
    const auto t0 = Clock::now();
    const Precomputed pre = previewOf(doc, *thread, doc.marker());
    const auto t1 = Clock::now();
    Document fast;
    REQUIRE(fast.reserveId() == id);
    fast.addFeature(thread->clone(), pre);
    const auto t2 = Clock::now();
    Document slow;
    REQUIRE(slow.reserveId() == id);
    slow.addFeature(thread->clone());
    const auto t3 = Clock::now();
    std::printf("\nrosca M12x1 de 30 mm: vista previa %.1f ms | Aceptar con lo de la vista previa %.1f ms | Aceptar recalculando %.1f ms\n",
                ms(t1 - t0), ms(t2 - t1), ms(t3 - t2));
    CHECK(describe(fast) == describe(slow));

    // Un engranaje helicoidal de 60 dientes.
    Document gdoc;
    const FeatureId gid = gdoc.reserveId();
    auto gear = std::make_unique<GearFeature>();
    gear->base.origin = OriginPlane::XY;
    gear->setId(gid);
    for (auto& field : gear->numericFields()) {
        if (field.key == "teeth") {
            field.set(60.0);
        } else if (field.key == "helix") {
            field.set(20.0);
        } else if (field.key == "thickness") {
            field.set(15.0);
        }
    }
    const auto g0 = Clock::now();
    const Precomputed gpre = previewOf(gdoc, *gear, gdoc.marker());
    const auto g1 = Clock::now();
    Document gfast;
    REQUIRE(gfast.reserveId() == gid);
    gfast.addFeature(gear->clone(), gpre);
    const auto g2 = Clock::now();
    Document gslow;
    REQUIRE(gslow.reserveId() == gid);
    gslow.addFeature(gear->clone());
    const auto g3 = Clock::now();
    std::printf("engranaje helicoidal 60 dientes: vista previa %.1f ms | Aceptar con lo de la vista previa %.1f ms | Aceptar recalculando %.1f ms\n",
                ms(g1 - g0), ms(g2 - g1), ms(g3 - g2));
    CHECK(describe(gfast) == describe(gslow));
}

// --- Vuelta 2 (H1/H3): la huella es la operación serializada entera ------------------------------------------------

namespace {

// Una extrusión de la placa (el mismo perfil), con la operación y el ahuecamiento dados.
std::unique_ptr<ExtrudeFeature> extrusionOf(const Document& doc, FeatureId id, Operation op, double taper)
{
    auto f = std::unique_ptr<ExtrudeFeature>(static_cast<ExtrudeFeature*>(doc.feature(1).clone().release()));
    f->setId(id);
    f->setName({});
    f->operation = op;
    f->spec.side1.distance = 2.0;
    f->spec.side1.taper = taper;
    return f;
}

} // namespace

TEST_CASE("Aceptar con otra operación o con otro ahusado instala el resultado de lo aceptado, no el de la vista previa", "[accept][m1]")
{
    Document doc = plate();
    const FeatureId id = doc.reserveId();
    Document reference = plate();
    REQUIRE(reference.reserveId() == id);

    const auto run = [&](const ExtrudeFeature& previewed, const ExtrudeFeature& accepted, double expectedVolume) {
        const Precomputed pre = previewOf(doc, previewed, doc.marker());
        const std::uint64_t before = computationCount();
        doc.addFeature(accepted.clone(), accepting(pre, accepted));
        CHECK(computationCount() == before + 1);  // no se reutilizó
        reference.addFeature(accepted.clone());
        CHECK(describe(doc) == describe(reference));
        CHECK(doc.result().bodies.front().shape.volume() == Catch::Approx(expectedVolume).epsilon(1e-3));
    };

    SECTION("Unir previsualizado, Cortar aceptado (el mismo número)")
    {
        const auto join = extrusionOf(doc, id, Operation::Join, 0.0);
        const auto cut = extrusionOf(doc, id, Operation::Cut, 0.0);
        run(*join, *cut, 600.0);
    }
    SECTION("ahusado 0 previsualizado, 0,2 aceptado")
    {
        const auto straight = extrusionOf(doc, id, Operation::Join, 0.0);
        const auto tapered = extrusionOf(doc, id, Operation::Join, 0.2);
        run(*straight, *tapered, 1024.76);  // y no los 1000 de la vista previa sin ahusado
    }
}

TEST_CASE("Si la vista previa dejó un aviso, Aceptar recalcula (el aviso puede nombrar la operación)", "[accept][m1]")
{
    Document doc = plate();
    const FeatureId id = doc.reserveId();
    auto twice = extrusionOf(doc, id, Operation::Join, 0.0);
    twice->profiles.push_back(twice->profiles.front());  // el mismo perfil dos veces
    const Precomputed pre = previewOf(doc, *twice, doc.marker());
    REQUIRE(pre.status.health == Health::Warning);
    REQUIRE_FALSE(pre.status.message.empty());

    Document reference = plate();
    REQUIRE(reference.reserveId() == id);
    reference.addFeature(twice->clone());

    const std::uint64_t before = computationCount();
    doc.addFeature(twice->clone(), pre);
    CHECK(computationCount() == before + 1);
    CHECK(describe(doc) == describe(reference));  // incluido el texto del aviso
}

namespace {

using Mutation = std::pair<std::string, std::function<void(Feature&)>>;

template <typename T>
Mutation change(std::string label, std::function<void(T&)> mutate)
{
    return {std::move(label), [mutate = std::move(mutate)](Feature& f) { mutate(static_cast<T&>(f)); }};
}

struct KindCase {
    FeatureKind kind;
    std::function<std::unique_ptr<Feature>()> make;
    std::vector<Mutation> mutations;
};

geometry::ElementRef ref(const char* name) { return {name, 0}; }

std::vector<KindCase> allKinds()
{
    std::vector<KindCase> all;
    all.push_back({FeatureKind::Sketch, [] {
                       sketch::Sketch s;
                       s.addLine({0, 0}, {10, 0});
                       return std::make_unique<SketchFeature>(std::move(s), SketchAttachment{});
                   },
                   {change<SketchFeature>("figura", [](SketchFeature& f) {
                        sketch::Sketch s = f.sketch();
                        s.addLine({0, 0}, {0, 5});
                        f.setSketch(std::move(s));
                    }),
                    change<SketchFeature>("plano", [](SketchFeature& f) {
                        SketchAttachment a = f.attachment();
                        a.origin = OriginPlane::XZ;
                        f.setAttachment(a);
                    }),
                    change<SketchFeature>("cara", [](SketchFeature& f) {
                        SketchAttachment a = f.attachment();
                        a.origin.reset();
                        a.face = ref("f1:cara");
                        f.setAttachment(a);
                    })}});
    all.push_back({FeatureKind::Extrude, [] { return std::make_unique<ExtrudeFeature>(); },
                   {change<ExtrudeFeature>("distancia", [](ExtrudeFeature& f) { f.spec.side1.distance = 3; }),
                    change<ExtrudeFeature>("ahusado", [](ExtrudeFeature& f) { f.spec.side1.taper = 0.2; }),
                    change<ExtrudeFeature>("operación", [](ExtrudeFeature& f) { f.operation = Operation::Cut; }),
                    change<ExtrudeFeature>("dirección", [](ExtrudeFeature& f) { f.spec.direction = geometry::ExtrudeDirection::Symmetric; }),
                    change<ExtrudeFeature>("perfil", [](ExtrudeFeature& f) { f.profiles.push_back(ProfileRef{7, {1, 2}, false, {}, 0, {}}); }),
                    change<ExtrudeFeature>("cara", [](ExtrudeFeature& f) { f.face = ref("f1:cara"); })}});
    all.push_back({FeatureKind::Revolve, [] { return std::make_unique<RevolveFeature>(); },
                   {change<RevolveFeature>("ángulo", [](RevolveFeature& f) { f.spec.angle1 = 1.0; }),
                    change<RevolveFeature>("operación", [](RevolveFeature& f) { f.operation = Operation::Join; }),
                    change<RevolveFeature>("eje", [](RevolveFeature& f) { f.axis.kind = AxisRef::Kind::OriginX; }),
                    change<RevolveFeature>("arista del eje", [](RevolveFeature& f) { f.axis.edge = ref("f1:arista"); }),
                    change<RevolveFeature>("perfil", [](RevolveFeature& f) { f.profiles.push_back(ProfileRef{7, {1}, false, {}, 0, {}}); })}});
    all.push_back({FeatureKind::Fillet, [] { return std::make_unique<FilletFeature>(); },
                   {change<FilletFeature>("radio", [](FilletFeature& f) { f.size = 2.5; }),
                    change<FilletFeature>("variable", [](FilletFeature& f) { f.variable = true; }),
                    change<FilletFeature>("arista", [](FilletFeature& f) { f.edges.push_back(ref("f1:arista")); })}});
    all.push_back({FeatureKind::Chamfer, [] { return std::make_unique<ChamferFeature>(); },
                   {change<ChamferFeature>("distancia", [](ChamferFeature& f) { f.size = 2.5; }),
                    change<ChamferFeature>("estilo", [](ChamferFeature& f) { f.style = geometry::ChamferStyle::TwoDistances; }),
                    change<ChamferFeature>("arista", [](ChamferFeature& f) { f.edges.push_back(ref("f1:arista")); })}});
    all.push_back({FeatureKind::Shell, [] { return std::make_unique<ShellFeature>(); },
                   {change<ShellFeature>("espesor", [](ShellFeature& f) { f.thickness = 2.0; }),
                    change<ShellFeature>("hacia fuera", [](ShellFeature& f) { f.outward = true; }),
                    change<ShellFeature>("cara", [](ShellFeature& f) { f.faces.push_back(ref("f1:cara")); })}});
    all.push_back({FeatureKind::Hole, [] { auto f = std::make_unique<HoleFeature>(); f->onFace = true; return f; },
                   {change<HoleFeature>("diámetro", [](HoleFeature& f) { f.spec.diameter = 6.0; }),
                    change<HoleFeature>("pasante", [](HoleFeature& f) { f.spec.throughAll = true; }),
                    change<HoleFeature>("sketch", [](HoleFeature& f) { f.sketch = 4; }),
                    change<HoleFeature>("posición", [](HoleFeature& f) { f.x = 3.0; }),
                    change<HoleFeature>("cara", [](HoleFeature& f) { f.base.origin.reset(); f.base.face = ref("f1:cara"); })}});
    all.push_back({FeatureKind::Mirror, [] { return std::make_unique<MirrorFeature>(); },
                   {change<MirrorFeature>("cuerpo", [](MirrorFeature& f) { f.body = "f3"; }),
                    change<MirrorFeature>("operación", [](MirrorFeature& f) { f.operation = Operation::NewBody; }),
                    change<MirrorFeature>("otros cuerpos", [](MirrorFeature& f) { f.alsoBodies.push_back("f4"); }),
                    change<MirrorFeature>("plano", [](MirrorFeature& f) { f.plane.origin = OriginPlane::XZ; })}});
    all.push_back({FeatureKind::Pattern, [] { auto f = std::make_unique<PatternFeature>(); f->layout = PatternLayout::Path; return f; },
                   {change<PatternFeature>("separación", [](PatternFeature& f) { f.spacing = 12.0; }),
                    change<PatternFeature>("disposición", [](PatternFeature& f) { f.layout = PatternLayout::Circular; }),
                    change<PatternFeature>("cuerpo", [](PatternFeature& f) { f.body = "f3"; }),
                    change<PatternFeature>("cantidad", [](PatternFeature& f) { f.count = 5; }),
                    change<PatternFeature>("seguir", [](PatternFeature& f) { f.followPath = true; })}});
    all.push_back({FeatureKind::ConstructionPlane, [] { return std::make_unique<ConstructionPlaneFeature>(); },
                   {change<ConstructionPlaneFeature>("desfase", [](ConstructionPlaneFeature& f) { f.offset = 11.0; }),
                    change<ConstructionPlaneFeature>("eje del giro", [](ConstructionPlaneFeature& f) { f.angleAxis = 1; }),
                    change<ConstructionPlaneFeature>("base", [](ConstructionPlaneFeature& f) { f.base.origin = OriginPlane::YZ; })}});
    all.push_back({FeatureKind::ConstructionAxis, [] { return std::make_unique<ConstructionAxisFeature>(); },
                   {change<ConstructionAxisFeature>("segundo plano", [](ConstructionAxisFeature& f) { f.useSecond = false; }),
                    change<ConstructionAxisFeature>("primero", [](ConstructionAxisFeature& f) { f.first.origin = OriginPlane::XZ; }),
                    change<ConstructionAxisFeature>("cara", [](ConstructionAxisFeature& f) { f.second.origin.reset(); f.second.face = ref("f1:cara"); })}});
    all.push_back({FeatureKind::Gear, [] { return std::make_unique<GearFeature>(); },
                   {change<GearFeature>("módulo", [](GearFeature& f) { f.spec.module = 3.0; }),
                    change<GearFeature>("dientes", [](GearFeature& f) { f.spec.teeth = 30; }),
                    change<GearFeature>("operación", [](GearFeature& f) { f.operation = Operation::Join; }),
                    change<GearFeature>("posición", [](GearFeature& f) { f.x = 4.0; }),
                    change<GearFeature>("cara", [](GearFeature& f) { f.base.origin.reset(); f.base.face = ref("f1:cara"); })}});
    all.push_back({FeatureKind::Thread, [] { return std::make_unique<ThreadFeature>(); },
                   {change<ThreadFeature>("diámetro", [](ThreadFeature& f) { f.spec.diameter = 10.0; }),
                    change<ThreadFeature>("a izquierdas", [](ThreadFeature& f) { f.spec.leftHanded = true; }),
                    change<ThreadFeature>("operación", [](ThreadFeature& f) { f.operation = Operation::Cut; }),
                    change<ThreadFeature>("cara cilíndrica", [](ThreadFeature& f) { f.onCylinder = true; f.cylinderFace = ref("f1:cara"); })}});
    all.push_back({FeatureKind::Sweep, [] { return std::make_unique<SweepFeature>(); },
                   {change<SweepFeature>("escala", [](SweepFeature& f) { f.spec.endScale = 0.5; }),
                    change<SweepFeature>("seguir", [](SweepFeature& f) { f.spec.followPath = false; }),
                    change<SweepFeature>("operación", [](SweepFeature& f) { f.operation = Operation::Join; }),
                    change<SweepFeature>("trayectoria", [](SweepFeature& f) { f.pathSketch = 3; f.path.push_back(2); }),
                    change<SweepFeature>("perfil", [](SweepFeature& f) { f.profiles.push_back(ProfileRef{7, {1}, false, {}, 0, {}}); })}});
    all.push_back({FeatureKind::Loft, [] { return std::make_unique<LoftFeature>(); },
                   {change<LoftFeature>("reglado", [](LoftFeature& f) { f.ruled = true; }),
                    change<LoftFeature>("operación", [](LoftFeature& f) { f.operation = Operation::Join; }),
                    change<LoftFeature>("perfil", [](LoftFeature& f) { f.profiles.push_back(ProfileRef{7, {1}, false, {}, 0, {}}); })}});
    all.push_back({FeatureKind::Move, [] { return std::make_unique<MoveFeature>(); },
                   {change<MoveFeature>("desplazamiento", [](MoveFeature& f) { f.translation.x = 5.0; }),
                    change<MoveFeature>("copiar", [](MoveFeature& f) { f.copy = true; }),
                    change<MoveFeature>("cuerpo", [](MoveFeature& f) { f.body = "f3"; }),
                    change<MoveFeature>("otros", [](MoveFeature& f) { f.alsoMove.push_back("f4"); }),
                    change<MoveFeature>("giro", [](MoveFeature& f) { f.rotation.z = 0.5; })}});
    all.push_back({FeatureKind::Combine, [] { return std::make_unique<CombineFeature>(); },
                   {change<CombineFeature>("operación", [](CombineFeature& f) { f.operation = Operation::Cut; }),
                    change<CombineFeature>("conservar", [](CombineFeature& f) { f.keepTools = true; }),
                    change<CombineFeature>("destino", [](CombineFeature& f) { f.target = "f3"; }),
                    change<CombineFeature>("herramientas", [](CombineFeature& f) { f.tools.push_back("f4"); })}});
    all.push_back({FeatureKind::Joint, [] { return std::make_unique<JointFeature>(); },
                   {change<JointFeature>("separación", [](JointFeature& f) { f.offset = 2.0; }),
                    change<JointFeature>("tipo", [](JointFeature& f) { f.type = JointType::Revolute; }),
                    change<JointFeature>("cara fija", [](JointFeature& f) { f.fixedFace = ref("f1:cara"); }),
                    change<JointFeature>("invertir", [](JointFeature& f) { f.flip = true; }),
                    change<JointFeature>("límite", [](JointFeature& f) { f.limitAngle = true; })}});
    all.push_back({FeatureKind::Box, [] { return std::make_unique<BoxFeature>(); },
                   {change<BoxFeature>("ancho", [](BoxFeature& f) { f.width = 12.0; }),
                    change<BoxFeature>("centrada", [](BoxFeature& f) { f.centered = true; }),
                    change<BoxFeature>("operación", [](BoxFeature& f) { f.operation = Operation::Cut; }),
                    change<BoxFeature>("cara", [](BoxFeature& f) { f.base.origin.reset(); f.base.face = ref("f1:cara"); })}});
    all.push_back({FeatureKind::Cylinder, [] { return std::make_unique<CylinderFeature>(); },
                   {change<CylinderFeature>("diámetro", [](CylinderFeature& f) { f.diameter = 12.0; }),
                    change<CylinderFeature>("simétrico", [](CylinderFeature& f) { f.symmetric = true; }),
                    change<CylinderFeature>("operación", [](CylinderFeature& f) { f.operation = Operation::Cut; }),
                    change<CylinderFeature>("cara", [](CylinderFeature& f) { f.base.origin.reset(); f.base.face = ref("f1:cara"); })}});
    all.push_back({FeatureKind::Split, [] { auto f = std::make_unique<SplitFeature>(); f->byFace = true; return f; },
                   {change<SplitFeature>("desfase", [](SplitFeature& f) { f.offset = 3.0; }),
                    change<SplitFeature>("por cara", [](SplitFeature& f) { f.byFace = false; }),
                    change<SplitFeature>("cuerpo", [](SplitFeature& f) { f.body = "f3"; }),
                    change<SplitFeature>("cara cortadora", [](SplitFeature& f) { f.toolFace = ref("f1:cara"); })}});
    all.push_back({FeatureKind::Align, [] { return std::make_unique<AlignFeature>(); },
                   {change<AlignFeature>("ángulo", [](AlignFeature& f) { f.angle = 0.5; }),
                    change<AlignFeature>("invertir", [](AlignFeature& f) { f.flip = true; }),
                    change<AlignFeature>("cara que se mueve", [](AlignFeature& f) { f.moving.ref = ref("f1:cara"); }),
                    change<AlignFeature>("arista de destino", [](AlignFeature& f) { f.target.edge = true; })}});
    all.push_back({FeatureKind::MotionLink, [] { return std::make_unique<MotionLinkFeature>(); },
                   {change<MotionLinkFeature>("posición", [](MotionLinkFeature& f) { f.position = 0.5; }),
                    change<MotionLinkFeature>("miembro", [](MotionLinkFeature& f) { f.members.push_back({4, 2.0}); })}});
    all.push_back({FeatureKind::Import, [] {
                       auto f = std::make_unique<ImportFeature>();
                       f->brep = std::make_shared<const std::string>("brep-uno");
                       return f;
                   },
                   {change<ImportFeature>("origen", [](ImportFeature& f) { f.source = "otro.step"; }),
                    change<ImportFeature>("sólido", [](ImportFeature& f) { f.brep = std::make_shared<const std::string>("brep-dos"); })}});
    return all;
}

} // namespace

TEST_CASE("La huella de cada tipo de operación cambia con cualquier campo que se guarda", "[accept][m1]")
{
    const std::vector<KindCase> all = allKinds();
    // Ningún tipo se queda sin probar (si se añade uno al enum, esta prueba lo pide).
    for (int k = 0; k <= int(FeatureKind::MotionLink); ++k) {
        CAPTURE(k);
        CHECK(std::ranges::any_of(all, [&](const KindCase& c) { return int(c.kind) == k; }));
    }
    for (const KindCase& c : all) {
        const std::unique_ptr<Feature> base = c.make();
        REQUIRE(base->kind() == c.kind);
        base->setId(5);
        const std::string print = io::featureFingerprint(*base);
        CHECK(io::featureFingerprint(*base->clone()) == print);  // estable
        for (const auto& [label, mutate] : c.mutations) {
            INFO("tipo " << int(c.kind) << ", campo: " << label);
            const std::unique_ptr<Feature> changed = base->clone();
            mutate(*changed);
            CHECK(io::featureFingerprint(*changed) != print);
        }
        // Lo que no es de los parámetros también cuenta: id, supresión, expresión.
        const std::unique_ptr<Feature> other = base->clone();
        other->setId(6);
        CHECK(io::featureFingerprint(*other) != print);
        const std::unique_ptr<Feature> suppressed = base->clone();
        suppressed->setSuppressed(true);
        CHECK(io::featureFingerprint(*suppressed) != print);
        const std::unique_ptr<Feature> bound = base->clone();
        bound->expressions["x"] = "a+1";
        CHECK(io::featureFingerprint(*bound) != print);
    }
}
