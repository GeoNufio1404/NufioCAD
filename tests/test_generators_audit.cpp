// Revisión de todos los generadores con todas sus opciones: ninguna operación puede quedar con error NI con advertencia
// (un «No corta ningún cuerpo» es una pieza mal construida aunque el programa siga), y los cuerpos que salen tienen que
// ser sólidos válidos. Las pruebas ocultas «[.audit]» y «[.audit3]» además miden tiempos y prueban medidas distintas.

#include <nuf/commands/AddRecipe.hpp>
#include <nuf/commands/ReplaceRecipe.hpp>
#include <nuf/document/Document.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/document/Generators.hpp>
#include <nuf/geometry/Modeling.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

using namespace nuf;

namespace {

struct Case {
    const document::Generator* generator = nullptr;
    std::string label;
    document::GeneratorValues values;
};

// Un «texto» de mentira: cada letra es un cuadrado con un hueco (no hay fuentes en las pruebas).
std::vector<sketch::Geometry> squareLetters(const std::string& text, double height, const std::string&)
{
    std::vector<sketch::Geometry> out;
    const double w = height * 0.7;
    const auto rectangle = [&](double x0, double y0, double x1, double y1) {
        out.push_back(sketch::Line{{x0, y0}, {x1, y0}});
        out.push_back(sketch::Line{{x1, y0}, {x1, y1}});
        out.push_back(sketch::Line{{x1, y1}, {x0, y1}});
        out.push_back(sketch::Line{{x0, y1}, {x0, y0}});
    };
    for (std::size_t i = 0; i < text.size(); ++i) {
        const double x = double(i) * 1.2 * w;
        rectangle(x, 0.0, x + w, height);
        rectangle(x + 0.3 * w, 0.3 * w, x + 0.7 * w, height - 0.3 * w);
    }
    return out;
}

// ¿Se muestra la pregunta con esas respuestas? (en cadena: la que la muestra también tiene que verse)
bool shown(const std::vector<document::GeneratorField>& fields, const document::GeneratorField& field,
           const document::GeneratorValues& values)
{
    if (field.showKey.empty()) {
        return true;
    }
    for (const document::GeneratorField& other : fields) {
        if (other.key == field.showKey) {
            return int(values.at(field.showKey)) == field.showIndex && shown(fields, other, values);
        }
    }
    return true;
}

// Los valores de fábrica y, por cada pregunta de opciones, cada opción; las opciones que abren otras preguntas («forma»,
// «cierre»…) se combinan con todas las de las que abren.
std::vector<Case> choiceCases(const document::Generator& generator)
{
    const std::vector<document::GeneratorField> fields = generator.fields();
    std::vector<Case> bases{{&generator, generator.id(), generator.defaults()}};
    std::vector<Case> cases = bases;
    for (const document::GeneratorField& field : fields) {
        if (field.kind != document::GeneratorField::Kind::Choice) {
            continue;
        }
        const bool opens = std::ranges::any_of(fields, [&](const document::GeneratorField& f) { return f.showKey == field.key; });
        std::vector<Case> grown;
        for (const Case& base : bases) {
            if (!shown(fields, field, base.values)) {
                continue;
            }
            for (std::size_t i = 0; i < field.choices.size(); ++i) {
                if (base.values.at(field.key) == double(i)) {
                    continue;
                }
                Case next = base;
                next.values[field.key] = double(i);
                // La espina de pescado necesita hélice (la interfaz la pone sola al elegirla).
                if (field.key == "espina" && i == 1) {
                    next.values["helice"] = 20.0;
                }
                next.label += " · " + field.key + "=" + field.choices[i];
                cases.push_back(next);
                grown.push_back(std::move(next));
            }
        }
        if (opens && bases.size() < 12) {
            bases.insert(bases.end(), grown.begin(), grown.end());
        }
    }
    return cases;
}

// Cada medida, más pequeña y más grande que la de fábrica (dentro de sus límites). Cada pregunta se prueba en el primer
// caso de opciones en que se ve, y en todos los de las preguntas «forma» y «cierre».
std::vector<Case> sizeCases(const document::Generator& generator)
{
    const std::vector<document::GeneratorField> fields = generator.fields();
    std::vector<Case> cases;
    std::vector<std::string> done;
    for (const Case& base : choiceCases(generator)) {
        std::string family;
        for (const char* key : {"forma", "cierre", "tipo", "modo"}) {
            if (const auto it = base.values.find(key); it != base.values.end()) {
                family += std::string(key) + std::to_string(int(it->second));
            }
        }
        for (const document::GeneratorField& field : fields) {
            using K = document::GeneratorField::Kind;
            if ((field.kind != K::Length && field.kind != K::Count && field.kind != K::Angle) || !shown(fields, field, base.values)) {
                continue;
            }
            if (std::ranges::find(done, family + field.key) != done.end()) {
                continue;
            }
            done.push_back(family + field.key);
            for (const double factor : {0.6, 1.6}) {
                double value = std::clamp(field.value * factor, field.min, field.max);
                if (field.kind == K::Count) {
                    value = std::round(value);
                }
                if (value == field.value) {
                    continue;
                }
                Case next = base;
                next.values[field.key] = value;
                char text[32];
                std::snprintf(text, sizeof text, "%.2f", value);
                next.label += " · " + field.key + "=" + text;
                cases.push_back(std::move(next));
            }
        }
    }
    return cases;
}

// Los problemas de un caso (vacío: bien). Un mensaje claro del propio generador («la bisagra es demasiado larga…») no es
// un problema: es lo que debe hacer con medidas imposibles; se devuelve aparte.
std::vector<std::string> problemsOf(const Case& c, document::Document& doc, std::string* refused = nullptr)
{
    std::vector<std::string> problems;
    try {
        document::applyRecipe(doc, c.generator->make(c.values, ""));
    } catch (const std::exception& e) {
        if (refused != nullptr) {
            *refused = e.what();
        } else {
            problems.push_back(std::string("no se pudo: ") + e.what());
        }
        return problems;
    }
    for (std::size_t i = 0; i < doc.featureCount(); ++i) {
        const auto& status = doc.status(doc.feature(i).id());
        if (status.health != document::Health::Ok) {
            problems.push_back(doc.feature(i).name() + ": " + status.message);
        }
    }
    for (const document::Body& body : doc.result().bodies) {
        if (!body.shape.isValid()) {
            problems.push_back(body.name + ": sólido no válido");
        }
        if (c.generator->id() != "letrero" && body.shape.solidCount() != 1) {
            problems.push_back(body.name + ": " + std::to_string(body.shape.solidCount()) + " trozos sueltos");
        }
        if (body.shape.volume() <= 0.0) {
            problems.push_back(body.name + ": volumen " + std::to_string(body.shape.volume()));
        }
    }
    if (doc.result().bodies.empty()) {
        problems.push_back("no sale ningún cuerpo");
    }
    return problems;
}

double msSince(std::chrono::steady_clock::time_point from)
{
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
}

} // namespace

TEST_CASE("Todos los generadores, con cada opción, salen sin errores ni advertencias y con cuerpos válidos", "[generator]")
{
    document::setTextOutliner(squareLetters);
    for (const document::Generator* generator : document::generators()) {
        for (const Case& c : choiceCases(*generator)) {
            document::Document doc;
            std::string all;
            for (const std::string& problem : problemsOf(c, doc)) {
                all += problem + "; ";
            }
            INFO(c.label);
            CHECK(all == "");
        }
    }
    document::setTextOutliner({});
}

TEST_CASE("Reabrir cualquier generador sin tocarlo no avisa de cambios a mano (sin falsos positivos)", "[generator][reopen]")
{
    document::setTextOutliner(squareLetters);
    for (const document::Generator* generator : document::generators()) {
        for (const Case& c : choiceCases(*generator)) {
            document::Recipe recipe = c.generator->make(c.values, "");
            recipe.origin = {c.generator->id(), "", document::encodeValues(c.values), 0};
            document::Document doc;
            commands::AddRecipe add(std::move(recipe), c.generator->title());
            add.execute(doc);
            const document::FeatureId lead = doc.feature(0).origin.lead;
            INFO(c.label);
            CHECK(commands::ReplaceRecipe::handEdited(doc, lead).empty());
        }
    }
    document::setTextOutliner({});
}

TEST_CASE("Una herramienta metida entera dentro del cuerpo también lo corta o se une a él", "[geometry][document]")
{
    const auto cylinder = [](double diameter, double z, double height, document::Operation operation) {
        auto f = std::make_unique<document::CylinderFeature>();
        f->base.origin = document::OriginPlane::XY;
        f->diameter = diameter;
        f->z = z;
        f->height = height;
        f->operation = operation;
        return f;
    };
    document::Document doc;
    doc.addFeature(cylinder(40.0, 0.0, 30.0, document::Operation::NewBody));
    const auto id = doc.addFeature(cylinder(20.0, 5.0, 20.0, document::Operation::Cut));
    INFO(doc.status(id).message);
    CHECK(doc.status(id).health == document::Health::Ok);
    REQUIRE(doc.result().bodies.size() == 1);
    const double pi = std::numbers::pi;
    CHECK(doc.result().bodies.front().shape.volume() == Catch::Approx(pi * (400.0 * 30.0 - 100.0 * 20.0)).epsilon(1e-6));
    // Unir algo que ya está dentro no crea un cuerpo aparte.
    document::Document joined;
    joined.addFeature(cylinder(40.0, 0.0, 30.0, document::Operation::NewBody));
    joined.addFeature(cylinder(10.0, 5.0, 5.0, document::Operation::Join));
    CHECK(joined.result().bodies.size() == 1);
    // Y lo que está fuera (aunque las cajas se crucen) sigue sin tocarse.
    document::Document apart;
    apart.addFeature(cylinder(40.0, 0.0, 30.0, document::Operation::NewBody));
    auto corner = cylinder(6.0, 0.0, 30.0, document::Operation::Cut);
    corner->x = 18.0;
    corner->y = 18.0;
    const auto miss = apart.addFeature(std::move(corner));
    CHECK(apart.status(miss).health == document::Health::Warning);
}

TEST_CASE("El bote de rosca sale hueco, con el cuello bien unido al cuerpo", "[generator][jar]")
{
    const document::Generator* generator = document::findGenerator("bote-con-tapa");
    REQUIRE(generator != nullptr);
    for (const double wall : {1.2, 2.4, 4.0}) {
        document::GeneratorValues values = generator->defaults();
        values["pared"] = wall;
        document::Document doc;
        document::applyRecipe(doc, generator->make(values, ""));
        REQUIRE(doc.result().bodies.size() == 2);
        const geometry::Shape& jar = doc.result().bodies[0].shape;
        INFO("pared " << wall);
        CHECK(jar.isValid());
        CHECK(jar.solidCount() == 1);
        // Vacío: el agua que cabe es casi todo el cilindro interior (el de 60 × 40 con esa pared, menos hombro y redondeo).
        const double pi = std::numbers::pi;
        const double inner = pi * std::pow(30.0 - wall, 2) * (40.0 - 2.0);
        const double solid = pi * 900.0 * 50.0;
        CHECK(jar.volume() < solid - 0.85 * inner);
        // El hombro: a la altura en que acaba el cuerpo, un corte horizontal fino tiene un anillo de al menos media pared.
        const sketch::Plane slice = sketch::Plane::fromPointAndNormal({0.0, 0.0, 39.9}, {0.0, 0.0, 1.0});
        const geometry::Shape disc = geometry::cylinder("d", slice, 100.0, 0.05);
        const double area = geometry::boolean(geometry::BooleanOp::Common, jar, disc).volume() / 0.05;
        CHECK(area > pi * (std::pow(30.0, 2) - std::pow(30.0 - wall, 2)));
    }
}

TEST_CASE("Auditoría: tiempos y salud de todos los generadores", "[.audit]")
{
    document::setTextOutliner(squareLetters);
    using Clock = std::chrono::steady_clock;
    for (const document::Generator* generator : document::generators()) {
        for (const Case& c : choiceCases(*generator)) {
            document::Document doc;
            const auto start = Clock::now();
            const std::vector<std::string> problems = problemsOf(c, doc);
            std::printf("%8.0f ms  %2zu ops  %s\n", msSince(start), doc.featureCount(), c.label.c_str());
            for (const std::string& problem : problems) {
                std::printf("            MAL  %s\n", problem.c_str());
            }
            for (std::size_t i = 0; i < doc.featureCount(); ++i) {
                const auto one = Clock::now();
                (void)document::preview(doc, doc.feature(i), i);
                if (const double t = msSince(one); t > 150.0) {
                    std::printf("            %7.0f ms  %s\n", t, doc.feature(i).name().c_str());
                }
            }
            std::fflush(stdout);
        }
    }
    document::setTextOutliner({});
}

TEST_CASE("Auditoría: medidas más pequeñas y más grandes en todos los generadores", "[.audit3]")
{
    document::setTextOutliner(squareLetters);
    for (const document::Generator* generator : document::generators()) {
        std::size_t count = 0;
        std::size_t refusedCount = 0;
        for (const Case& c : sizeCases(*generator)) {
            document::Document doc;
            std::string refused;
            const std::vector<std::string> problems = problemsOf(c, doc, &refused);
            ++count;
            if (!refused.empty()) {
                ++refusedCount;
                std::printf("AVISA  %s -> %s\n", c.label.c_str(), refused.c_str());
            }
            for (const std::string& problem : problems) {
                std::printf("MAL    %s -> %s\n", c.label.c_str(), problem.c_str());
            }
            std::fflush(stdout);
        }
        std::printf("== %s: %zu casos, %zu avisos claros\n", generator->id().c_str(), count, refusedCount);
    }
    document::setTextOutliner({});
}

TEST_CASE("Cada medida de cada generador tiene su flecha, sobre la pieza", "[generator]")
{
    document::setTextOutliner(squareLetters);
    // Sin flecha a propósito: holguras de décimas entre dientes (no se verían), y los ángulos y cantidades.
    const std::vector<std::string> exempt = {"juego", "adelgazar"};
    for (const document::Generator* generator : document::generators()) {
        const auto arrows = generator->arrows();
        for (const document::GeneratorField& f : generator->fields()) {
            INFO(generator->id() << " · " << f.key);
            if (f.kind == document::GeneratorField::Kind::Length && std::ranges::find(exempt, f.key) == exempt.end()) {
                CHECK(arrows.count(f.key) == 1);
            }
        }
        // Las que dan un punto del diseño: en cada caso de opciones en que se ve la pregunta, la flecha empieza o acaba
        // cerca de algún cuerpo (a menos de 3 mm de su caja).
        for (const Case& c : choiceCases(*generator)) {
            document::Document doc;
            if (!problemsOf(c, doc).empty()) {
                continue;  // lo cuenta la otra prueba
            }
            for (const document::GeneratorField& f : generator->fields()) {
                const auto it = arrows.find(f.key);
                if (it == arrows.end() || it->second.body != document::Generator::kWorld || !shown(generator->fields(), f, c.values)) {
                    continue;
                }
                const std::array<double, 3> p = it->second.at(c.values);
                double best = 1e300;
                for (const document::Body& body : doc.result().bodies) {
                    const geometry::Box b = body.shape.bounds();
                    const double dx = std::max({b.min.x - p[0], 0.0, p[0] - b.max.x});
                    const double dy = std::max({b.min.y - p[1], 0.0, p[1] - b.max.y});
                    const double dz = std::max({b.min.z - p[2], 0.0, p[2] - b.max.z});
                    best = std::min(best, std::sqrt(dx * dx + dy * dy + dz * dz));
                }
                INFO(c.label << " · " << f.key << " en (" << p[0] << ", " << p[1] << ", " << p[2] << ")");
                CHECK(best < 3.0);
            }
        }
    }
    document::setTextOutliner({});
}

TEST_CASE("El bote avisa con palabras de las medidas con las que no puede funcionar", "[generator][jar]")
{
    const document::Generator* generator = document::findGenerator("bote-con-tapa");
    REQUIRE(generator != nullptr);
    const auto refuses = [&](std::vector<std::pair<const char*, double>> changes) {
        document::GeneratorValues values = generator->defaults();
        for (const auto& [key, value] : changes) {
            values[key] = value;
        }
        try {
            (void)generator->make(values, "");
        } catch (const std::exception& e) {
            return std::string(e.what()).size() > 20;
        }
        return false;
    };
    CHECK_FALSE(refuses({}));
    CHECK_FALSE(refuses({{"cierre", 1.0}}));
    CHECK_FALSE(refuses({{"forma", 1.0}}));
    CHECK(refuses({{"pared", 20.0}, {"diametro", 40.0}}));
    CHECK(refuses({{"alto", 15.0}, {"rosca_alto", 14.0}}));
    CHECK(refuses({{"cierre", 1.0}, {"cuello", 6.0}}));
    CHECK(refuses({{"cierre", 1.0}, {"diametro", 20.0}}));
    CHECK(refuses({{"cierre", 1.0}, {"pin_baja", 3.0}, {"pin_diametro", 8.0}}));
    CHECK(refuses({{"forma", 1.0}, {"ranura", 2.4}}));
    // El sufijo libre también lanza (arma la receta): por eso la interfaz lo busca en el hilo de trabajo.
}

TEST_CASE("La grada de la bayoneta acaba en el fondo del carril: no abre la pared de la tapa", "[generator][jar]")
{
    const document::Generator* generator = document::findGenerator("bote-con-tapa");
    REQUIRE(generator != nullptr);
    struct Sizes {
        double pin, wall, gap, diameter, out;
    };
    for (const Sizes& s : {Sizes{4.0, 2.4, 0.3, 60.0, 2.5}, Sizes{2.5, 1.2, 0.3, 60.0, 2.5}, Sizes{6.0, 2.4, 0.3, 80.0, 3.0},
                           Sizes{4.0, 1.2, 0.2, 60.0, 2.5}, Sizes{4.0, 1.6, 0.5, 40.0, 2.5}, Sizes{8.0, 2.0, 0.3, 100.0, 4.0}}) {
        document::GeneratorValues values = generator->defaults();
        values["cierre"] = 1.0;
        values["pin_diametro"] = s.pin;
        values["pared"] = s.wall;
        values["holgura"] = s.gap;
        values["diametro"] = s.diameter;
        values["pin_sale"] = s.out;
        values["pin_baja"] = 8.0;
        values["cuello"] = 20.0;
        INFO("pin " << s.pin << ", pared " << s.wall << ", holgura " << s.gap << ", bote " << s.diameter);
        document::Document doc;
        document::applyRecipe(doc, generator->make(values, ""));
        for (std::size_t i = 0; i < doc.featureCount(); ++i) {
            INFO(doc.feature(i).name() << ": " << doc.status(doc.feature(i).id()).message);
            CHECK(doc.status(doc.feature(i).id()).health == document::Health::Ok);
        }
        REQUIRE(doc.result().bodies.size() == 2);
        const geometry::Shape& lid = doc.result().bodies[1].shape;
        CHECK(lid.isValid());
        CHECK(lid.solidCount() == 1);
        const double guide = s.diameter / 2.0 + s.out + s.gap;          // el fondo del carril
        const double cap = s.diameter / 2.0 + s.out + s.wall;           // por fuera de la tapa
        const double lidX = s.diameter + s.wall + 12.0;
        // Nada asoma por fuera de la tapa (los topes).
        CHECK(lid.bounds().max.y == Catch::Approx(cap).margin(0.01));
        // La pared, entre el fondo del carril y la cara de fuera, está entera salvo las cuatro entradas, a lo alto de la guía.
        const double groove = s.pin + 2.0 * s.gap;
        const double z0 = 2.4 + 8.0 - groove / 2.0;
        const double height = groove + s.gap + 1.5;
        sketch::Plane at = sketch::Plane::xy();
        at.origin = {lidX, 0.0, z0 + 0.01};
        sketch::Plane low = sketch::Plane::xy();
        low.origin = {lidX, 0.0, z0 - 1.0};
        const double h = height - 0.02;
        geometry::Shape ring = geometry::boolean(geometry::BooleanOp::Cut, geometry::cylinder("a", at, 2.0 * (cap - 0.01), h),
                                                 geometry::cylinder("b", low, 2.0 * (guide + 0.01), h + 10.0));
        const double whole = ring.volume();
        const double kept = geometry::boolean(geometry::BooleanOp::Common, lid, ring).volume();
        // Cada entrada quita una tira de ancho «groove» (exacta: integral entre los dos círculos).
        const auto strip = [&](double r) { return r * r * std::asin(groove / 2.0 / r) + groove / 2.0 * std::sqrt(r * r - groove * groove / 4.0); };
        const double entries = 4.0 * (strip(cap - 0.01) - strip(guide + 0.01)) * h;
        CHECK(kept == Catch::Approx(whole - entries).epsilon(2e-3));
    }
}

TEST_CASE("Un cilindro con diámetro interior es un tubo, se guarda y avisa si no cabe", "[document]")
{
    document::Document doc;
    auto f = std::make_unique<document::CylinderFeature>();
    f->base.origin = document::OriginPlane::XY;
    f->diameter = 20.0;
    f->innerDiameter = 12.0;
    f->height = 10.0;
    const auto id = doc.addFeature(std::move(f));
    REQUIRE(doc.status(id).health == document::Health::Ok);
    const double pi = std::numbers::pi;
    CHECK(doc.result().bodies.front().shape.volume() == Catch::Approx(pi * (100.0 - 36.0) * 10.0).epsilon(1e-9));
    document::Document bad;
    auto g = std::make_unique<document::CylinderFeature>();
    g->base.origin = document::OriginPlane::XY;
    g->innerDiameter = 12.0;  // mayor que el diámetro (10)
    const auto gid = bad.addFeature(std::move(g));
    CHECK(bad.status(gid).health == document::Health::Error);
}

TEST_CASE("Auditoría: medidas sin flecha", "[.audit4]")
{
    for (const document::Generator* generator : document::generators()) {
        const auto arrows = generator->arrows();
        std::printf("== %s\n", generator->id().c_str());
        for (const document::GeneratorField& f : generator->fields()) {
            using K = document::GeneratorField::Kind;
            if (f.kind != K::Choice && f.kind != K::Text && f.kind != K::Font && arrows.count(f.key) == 0) {
                std::printf("   %-18s %d  %-40s %s\n", f.key.c_str(), int(f.kind), f.label.c_str(), f.showKey.c_str());
            }
        }
    }
}

// --- PK2: interlineado del letrero en %, clip con holgura y chaflán, flechas del par de engranajes ---

namespace {

// Lo que mide de alto el texto de un letrero «solo letras» de dos líneas (cuadrados de 20 mm de alto): 20 más lo que hay de una
// línea base a la siguiente.
double twoLineHeight(const document::GeneratorValues& values)
{
    const document::Generator* generator = document::findGenerator("letrero");
    document::Document doc;
    document::applyRecipe(doc, generator->make(values, ""));
    REQUIRE(doc.result().bodies.size() == 1);
    const geometry::Box box = doc.result().bodies[0].shape.bounds();
    return box.max.y - box.min.y;
}

} // namespace

TEST_CASE("El interlineado del letrero es un porcentaje del tamaño del texto, y los diseños viejos (en mm) no cambian", "[generator][pk2]")
{
    document::setTextOutliner(squareLetters);
    const document::Generator* generator = document::findGenerator("letrero");
    REQUIRE(generator != nullptr);
    document::GeneratorValues values = generator->defaults();
    values["modo"] = 2.0;  // solo letras
    values["altura_texto"] = 20.0;
    values.texts["texto"] = "OO\nO";
    // La pregunta nueva existe, es una cantidad (%) y vale 100 de fábrica.
    const auto fields = generator->fields();
    const auto field = std::ranges::find(fields, std::string("interlinea_pct"), &document::GeneratorField::key);
    REQUIRE(field != fields.end());
    CHECK(field->value == 100.0);
    CHECK(std::ranges::none_of(fields, [](const document::GeneratorField& f) { return f.key == "interlinea"; }));
    // 100 % = una línea normal (1,2 veces el tamaño): de base a base 24 mm → 20 + 24 de alto.
    CHECK(twoLineHeight(values) == Catch::Approx(44.0).margin(1e-6));
    values["interlinea_pct"] = 150.0;  // 36 mm de base a base
    CHECK(twoLineHeight(values) == Catch::Approx(56.0).margin(1e-6));
    values["interlinea_pct"] = 50.0;  // 12 mm
    CHECK(twoLineHeight(values) == Catch::Approx(32.0).margin(1e-6));
    // Un diseño viejo guardó el espacio extra en mm (20·1,1 + mm): sigue dando lo mismo.
    document::GeneratorValues old = values;
    old.erase("interlinea_pct");
    old["interlinea"] = 10.0;
    CHECK(twoLineHeight(old) == Catch::Approx(20.0 + 22.0 + 10.0).margin(1e-6));
    old["interlinea"] = 2.0;
    CHECK(twoLineHeight(old) == Catch::Approx(44.0).margin(1e-6));
    old.erase("interlinea");  // anterior aún: 2 mm
    CHECK(twoLineHeight(old) == Catch::Approx(44.0).margin(1e-6));
    document::setTextOutliner({});
}

TEST_CASE("Los clips de la caja con tapa tienen holgura propia y un chaflán de entrada", "[generator][box][pk2]")
{
    const document::Generator* generator = document::findGenerator("caja-con-tapa");
    REQUIRE(generator != nullptr);
    const auto build = [&](const document::GeneratorValues& values) {
        auto doc = std::make_unique<document::Document>();
        document::applyRecipe(*doc, generator->make(values, ""));
        for (std::size_t i = 0; i < doc->featureCount(); ++i) {
            INFO(doc->feature(i).name());
            REQUIRE(doc->status(doc->feature(i).id()).health != document::Health::Error);
        }
        REQUIRE(doc->result().bodies.size() == 2);
        for (const document::Body& body : doc->result().bodies) {
            REQUIRE(body.shape.isValid());
            REQUIRE(body.shape.solidCount() == 1);
        }
        return doc;
    };
    // Con la bisagra la tapa queda cerrada sobre la caja: el gancho cuelga junto a la pared (a X = 50 de la pared de 100 de ancho)
    // y su cara de abajo está a Z = 40,2 − 8 = 32,2.
    document::GeneratorValues values = generator->defaults();
    values["clips"] = 1.0;
    values["bisagra"] = 1.0;
    const auto fields = generator->fields();
    const auto find = [&](const char* key) { return std::ranges::find(fields, std::string(key), &document::GeneratorField::key); };
    REQUIRE(find("clip_holgura") != fields.end());
    REQUIRE(find("clip_chaflan") != fields.end());
    CHECK(find("clip_holgura")->value == 0.2);
    // Cuánto material de la tapa hay en una losa fina pegada a la pared, a la altura del gancho.
    const auto lidInSlab = [&](const document::Document& doc, double x0, double x1, double z0, double z1) {
        sketch::Plane plane = sketch::Plane::xy();
        plane.origin = {(x0 + x1) / 2.0, 0.0, z0};
        const geometry::Shape slab = geometry::box("sonda", plane, x1 - x0, 4.0, z1 - z0, true, 0.0);
        return std::abs(geometry::boolean(geometry::BooleanOp::Common, doc.result().bodies[1].shape, slab).volume());
    };
    const auto base = build(values);
    const double volume0 = base->result().bodies[1].shape.volume();
    // De fábrica (0,2): hay hueco justo hasta 50,2 y material pasado.
    CHECK(lidInSlab(*base, 50.0, 50.18, 32.4, 33.5) == Catch::Approx(0.0).margin(1e-6));
    CHECK(lidInSlab(*base, 50.22, 50.4, 32.4, 33.5) > 0.1);
    // Un diseño anterior (sin las preguntas nuevas) sigue saliendo igual.
    document::GeneratorValues old = values;
    old.erase("clip_holgura");
    old.erase("clip_chaflan");
    CHECK(build(old)->result().bodies[1].shape.volume() == Catch::Approx(volume0).epsilon(1e-9));
    // Con 0,5 de holgura: el aire llega hasta 50,5 y el gancho es 0,3 más delgado en cada uno de los dos clips (10 de ancho, 1,5 de alto).
    values["clip_holgura"] = 0.5;
    const auto wide = build(values);
    CHECK(lidInSlab(*wide, 50.0, 50.48, 32.4, 33.5) == Catch::Approx(0.0).margin(1e-6));
    CHECK(lidInSlab(*wide, 50.52, 50.7, 32.4, 33.5) > 0.1);
    // PK11: el gancho desmontable es una cuña de seis escalones (grueso = 1,3 + x de su cara más cercana a la pared); con 0,2 su
    // sección mide 4,05 mm² y con 0,5 mide 3,6375: 0,4125 mm² menos en 10 mm de ancho y en cada uno de los dos clips = 8,25 mm³.
    CHECK(volume0 - wide->result().bodies[1].shape.volume() == Catch::Approx(2.0 * 10.0 * 0.4125).epsilon(0.02));
    // Chaflán de entrada de 0,6 en el gancho (arista de abajo del lado de la pared): quita ~ ½·0,6² por cada milímetro de ancho.
    values["clip_holgura"] = 0.2;
    values["clip_chaflan"] = 0.6;
    const auto chamfered = build(values);
    CHECK(volume0 - chamfered->result().bodies[1].shape.volume() == Catch::Approx(2.0 * 10.0 * 0.5 * 0.6 * 0.6).epsilon(0.05));
    CHECK(lidInSlab(*base, 50.2, 50.35, 32.2, 32.3) > 0.05);  // la losa mide 0,15 × 4 × 0,1 = 0,06 mm³
    CHECK(lidInSlab(*chamfered, 50.2, 50.35, 32.2, 32.3) == Catch::Approx(0.0).margin(1e-6));
    // La caja no cambia con ninguna de las dos.
    CHECK(chamfered->result().bodies[0].shape.volume() == Catch::Approx(base->result().bodies[0].shape.volume()).epsilon(1e-9));
    // Y también con la tapa aparte (sin bisagra): sólido válido.
    values["bisagra"] = 0.0;
    build(values);
}

TEST_CASE("El par de engranajes señala con flechas el juego y los ángulos de presión y de hélice", "[generator][gear][pk2]")
{
    const document::Generator* generator = document::findGenerator("par-engranajes");
    REQUIRE(generator != nullptr);
    const auto arrows = generator->arrows();
    REQUIRE(arrows.count("juego") == 1);
    const auto arcs = generator->arcs();
    REQUIRE(arcs.count("presion") == 1);
    REQUIRE(arcs.count("helice") == 1);
    const document::GeneratorValues values = generator->defaults();
    // La flecha del juego empieza donde acabaría la distancia entre ejes sin juego (módulo 2, 12 y 24 dientes → 36), a lo largo de X.
    const auto& gap = arrows.at("juego");
    CHECK(gap.axis == 'x');
    CHECK(gap.body == document::Generator::kWorld);
    CHECK(gap.at(values)[0] == Catch::Approx(36.0));
    // Los arcos nacen en el punto primitivo de la rueda 1 (radio 12): el de presión gira alrededor de Z, el de hélice alrededor de X.
    const auto& pressure = arcs.at("presion");
    CHECK(pressure.axis == 'z');
    CHECK(pressure.center(values)[0] == Catch::Approx(12.0));
    const auto& helix = arcs.at("helice");
    CHECK(helix.axis == 'x');
    CHECK(helix.center(values)[0] == Catch::Approx(12.0));
}

// --- PK11: clips de la caja con tapa más resistentes y fáciles de quitar; auditoría de resistencia ---

namespace {

// El tipo de clip, la tapa cerrada (con bisagra) o aparte. Mide con losas finas dónde hay material de la tapa. Las coordenadas
// van pegadas a la pared de la derecha (X = 50) y a la raíz del brazo: «x» hacia fuera de la pared y «s» a lo largo del brazo desde
// la cara de la tapa (la tapa cerrada tiene el brazo colgando: Z = 40,2 − s).
struct ClipProbe {
    std::unique_ptr<document::Document> doc;
    double wall = 50.0;
    double root = 40.2;

    // Material de la tapa (en mm³) en la losa x0..x1 (desde la pared) × s0..s1 (desde la raíz), con 4 mm de fondo en el centro del clip.
    double lid(double x0, double x1, double s0, double s1) const
    {
        sketch::Plane plane = sketch::Plane::xy();
        plane.origin = {wall + (x0 + x1) / 2.0, 0.0, root - s1};
        const geometry::Shape slab = geometry::box("sonda", plane, x1 - x0, 4.0, s1 - s0, true, 0.0);
        return std::abs(geometry::boolean(geometry::BooleanOp::Common, doc->result().bodies[1].shape, slab).volume());
    }
};

ClipProbe buildClip(const document::GeneratorValues& values)
{
    const document::Generator* generator = document::findGenerator("caja-con-tapa");
    ClipProbe probe;
    probe.doc = std::make_unique<document::Document>();
    document::applyRecipe(*probe.doc, generator->make(values, ""));
    for (std::size_t i = 0; i < probe.doc->featureCount(); ++i) {
        INFO(probe.doc->feature(i).name());
        REQUIRE(probe.doc->status(probe.doc->feature(i).id()).health == document::Health::Ok);
    }
    REQUIRE(probe.doc->result().bodies.size() == 2);
    for (const document::Body& body : probe.doc->result().bodies) {
        REQUIRE(body.shape.isValid());
        REQUIRE(body.shape.solidCount() == 1);
    }
    return probe;
}

} // namespace

TEST_CASE("Los clips de la caja con tapa: raíz redondeada, brazo en cuña, gancho en rampa y pestaña para quitarlos", "[generator][box][pk11]")
{
    const document::Generator* generator = document::findGenerator("caja-con-tapa");
    REQUIRE(generator != nullptr);
    const auto fields = generator->fields();
    const auto find = [&](const char* key) { return std::ranges::find(fields, std::string(key), &document::GeneratorField::key); };
    // La pregunta nueva: clips desmontables (con cuña) por omisión, o fijos.
    REQUIRE(find("clip_tipo") != fields.end());
    CHECK(find("clip_tipo")->value == 0.0);
    CHECK(find("clip_tipo")->choices.size() == 2);
    CHECK(find("clip_largo")->min >= 6.0);

    document::GeneratorValues values = generator->defaults();
    values["clips"] = 1.0;
    values["bisagra"] = 1.0;
    const ClipProbe removable = buildClip(values);

    // Con la tapa cerrada la caja y la tapa no se tocan (los clips no chocan con la pared, el resalte ni el borde).
    {
        const auto& bodies = removable.doc->result().bodies;
        CHECK(std::abs(geometry::boolean(geometry::BooleanOp::Common, bodies[0].shape, bodies[1].shape).volume()) < 1e-6);
    }

    // 1. Redondeo en la raíz: el brazo sale de la tapa a 2 mm de la pared; el rincón entre su cara de dentro y la tapa lleva un
    // radio de 0,8 (centro a 1,2 de la pared y 0,8 de la tapa). Cerca de la esquina hay material; en el arco, no.
    CHECK(removable.lid(1.85, 1.95, 0.05, 0.15) > 1e-4);
    CHECK(removable.lid(1.45, 1.55, 0.45, 0.55) == Catch::Approx(0.0).margin(1e-9));

    // 2. Brazo en cuña: más grueso en la raíz que en la punta (la cara de fuera baja de 3,7 a 3,1 desde la pared).
    CHECK(removable.lid(3.6, 3.68, 0.1, 0.5) > 1e-3);
    CHECK(removable.lid(3.75, 3.85, 0.1, 0.5) == Catch::Approx(0.0).margin(1e-9));
    CHECK(removable.lid(3.2, 3.28, 4.1, 4.5) > 1e-3);
    CHECK(removable.lid(3.34, 3.45, 4.1, 4.5) == Catch::Approx(0.0).margin(1e-9));

    // 3. La cara de retención del gancho va a 45°: a 1,05 de la pared el gancho empieza en s = 5,9 y a 0,3 en s = 6,5.
    CHECK(removable.lid(1.0, 1.1, 6.0, 6.3) > 1e-3);
    CHECK(removable.lid(1.0, 1.1, 5.5, 5.8) == Catch::Approx(0.0).margin(1e-9));
    CHECK(removable.lid(0.3, 0.4, 6.0, 6.4) == Catch::Approx(0.0).margin(1e-9));

    // 4. La pestaña (cuña) para quitarlo: sale hacia fuera en la punta del brazo, por donde el dedo tira.
    CHECK(removable.lid(4.7, 4.8, 7.55, 7.9) > 1e-4);

    // Fijos: el gancho tiene la cara de retención recta (90°) y no hay pestaña.
    values["clip_tipo"] = 1.0;
    const ClipProbe fixed = buildClip(values);
    CHECK(fixed.lid(0.3, 0.4, 5.75, 5.95) > 1e-3);
    CHECK(fixed.lid(0.3, 0.4, 5.4, 5.6) == Catch::Approx(0.0).margin(1e-9));
    CHECK(fixed.lid(4.7, 4.8, 7.55, 7.9) == Catch::Approx(0.0).margin(1e-9));
    // Los fijos también llevan el redondeo de la raíz y el brazo en cuña.
    CHECK(fixed.lid(1.45, 1.55, 0.45, 0.55) == Catch::Approx(0.0).margin(1e-9));
    CHECK(fixed.lid(3.75, 3.85, 0.1, 0.5) == Catch::Approx(0.0).margin(1e-9));
    {
        const auto& bodies = fixed.doc->result().bodies;
        CHECK(std::abs(geometry::boolean(geometry::BooleanOp::Common, bodies[0].shape, bodies[1].shape).volume()) < 1e-6);
    }

    // Con la tapa aparte (sin bisagra), los dos tipos salen válidos y la caja no cambia entre un tipo y otro.
    values["bisagra"] = 0.0;
    const ClipProbe apartFixed = buildClip(values);
    values["clip_tipo"] = 0.0;
    const ClipProbe apartRemovable = buildClip(values);
    CHECK(apartFixed.doc->result().bodies[0].shape.volume() == Catch::Approx(apartRemovable.doc->result().bodies[0].shape.volume()).epsilon(1e-9));
}

TEST_CASE("Auditoría de resistencia: pedir paredes que se romperían da un mensaje claro", "[generator][box][jar][sign][pk11]")
{
    document::setTextOutliner(squareLetters);
    const auto message = [](const char* id, const document::GeneratorValues& values) {
        try {
            (void)document::findGenerator(id)->make(values, "");
        } catch (const std::exception& e) {
            return std::string(e.what());
        }
        return std::string();
    };
    const document::Generator* box = document::findGenerator("caja-con-tapa");
    // Postes de tornillo con menos de 1,2 mm de pared alrededor del agujero.
    document::GeneratorValues posts = box->defaults();
    posts["cierre"] = 1.0;
    posts["poste"] = 5.0;
    posts["tornillo"] = 3.5;
    CHECK(message("caja-con-tapa", posts).find("poste") != std::string::npos);
    posts["poste"] = 8.0;
    posts["tornillo"] = 2.5;
    CHECK(message("caja-con-tapa", posts).empty());
    // Nudillos de la bisagra con el pasador demasiado grueso.
    document::GeneratorValues hinge = box->defaults();
    hinge["bisagra"] = 1.0;
    hinge["bisagra_diametro"] = 5.0;
    hinge["bisagra_pasador"] = 3.5;
    CHECK(message("caja-con-tapa", hinge).find("pasador") != std::string::npos);
    hinge["bisagra_pasador"] = 1.75;
    CHECK(message("caja-con-tapa", hinge).empty());
    // Llavero con la anilla casi sin pared alrededor del agujero.
    document::GeneratorValues keychain = document::findGenerator("letrero")->defaults();
    keychain["tipo"] = 1.0;
    keychain.texts["texto"] = "O";
    keychain["anilla"] = 8.0;
    keychain["agujero"] = 6.5;
    CHECK(message("letrero", keychain).find("anilla") != std::string::npos);
    keychain["agujero"] = 5.0;
    CHECK(message("letrero", keychain).empty());
    // Bote rectangular: la guía de la tapa no puede dejar menos de 0,8 mm de pared (lo que dice su ayuda).
    document::GeneratorValues jar = document::findGenerator("bote-con-tapa")->defaults();
    jar["forma"] = 1.0;
    jar["pared"] = 2.0;
    jar["ranura"] = 1.4;
    CHECK(message("bote-con-tapa", jar).find("guía") != std::string::npos);
    jar["ranura"] = 1.1;
    CHECK(message("bote-con-tapa", jar).empty());
    document::setTextOutliner({});
}
