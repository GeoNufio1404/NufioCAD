// MD8: los generadores crean sus piezas en un sitio libre, no encima de lo que ya hay en el diseño.
#include <nuf/document/Document.hpp>
#include <nuf/document/Features.hpp>
#include <nuf/document/Generators.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

using namespace nuf;
using document::Document;

namespace {

// Un «texto» de mentira (los generadores de letreros necesitan la fuente de la interfaz): cuadrados de 10 × 14.
std::vector<sketch::Geometry> squares(const std::string& text, double, const std::string&)
{
    std::vector<sketch::Geometry> out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const double x = double(i) * 12.0;
        out.push_back(sketch::Line{{x, 0.0}, {x + 10.0, 0.0}});
        out.push_back(sketch::Line{{x + 10.0, 0.0}, {x + 10.0, 14.0}});
        out.push_back(sketch::Line{{x + 10.0, 14.0}, {x, 14.0}});
        out.push_back(sketch::Line{{x, 14.0}, {x, 0.0}});
    }
    return out;
}

// Un cuerpo del usuario: caja de 60 × 60 × 60 con la esquina en el origen (el sitio donde los generadores crean sus piezas).
void addUserBox(Document& doc)
{
    auto box = std::make_unique<document::BoxFeature>();
    box->setName("Caja del usuario");
    box->base.origin = document::OriginPlane::XY;
    box->width = 60.0;
    box->depth = 60.0;
    box->height = 60.0;
    doc.addFeature(std::move(box));
}

geometry::Box unionBounds(const std::vector<const document::Body*>& bodies)
{
    geometry::Box all;
    for (const document::Body* body : bodies) {
        const geometry::Box b = body->shape.bounds();
        if (b.empty) {
            continue;
        }
        if (all.empty) {
            all = b;
            continue;
        }
        all.min = {std::min(all.min.x, b.min.x), std::min(all.min.y, b.min.y), std::min(all.min.z, b.min.z)};
        all.max = {std::max(all.max.x, b.max.x), std::max(all.max.y, b.max.y), std::max(all.max.z, b.max.z)};
    }
    return all;
}

bool overlapXY(const geometry::Box& a, const geometry::Box& b)
{
    return a.min.x < b.max.x && a.max.x > b.min.x && a.min.y < b.max.y && a.max.y > b.min.y;
}

// Todo lo que sale de una receta (para comparar dos recetas campo por campo).
std::string describe(const document::Recipe& recipe)
{
    std::string text;
    for (const document::Parameter& p : recipe.parameters) {
        text += "P " + p.name + "=" + p.expression + "\n";
    }
    for (const auto& feature : recipe.features) {
        text += "F " + feature->name() + " k" + std::to_string(int(feature->kind())) + "\n";
        for (const auto& [key, expression] : feature->expressions) {
            text += "  e " + key + "=" + expression + "\n";
        }
        for (const document::Feature::NumericField& field : feature->numericFields()) {
            text += "  n " + field.key + "=" + std::to_string(field.get()) + "\n";
        }
    }
    return text;
}

} // namespace

TEST_CASE("Los generadores se colocan en un sitio libre cuando el diseño ya tiene cuerpos", "[generator][placement]")
{
    document::setTextOutliner(squares);
    for (const document::Generator* generator : document::generators()) {
        DYNAMIC_SECTION(generator->id())
        {
            Document doc;
            addUserBox(doc);
            REQUIRE(doc.result().bodies.size() == 1);
            const std::string userKey = doc.result().bodies[0].key;
            const double volume = doc.result().bodies[0].shape.volume();
            REQUIRE(volume == Catch::Approx(216000.0));

            document::GeneratorValues values = generator->defaults();
            if (generator->id() == "letrero") {
                values.texts["texto"] = "OO";
            }
            document::setOccupied(values, doc.result().bodies);
            const document::Recipe recipe = generator->make(values, "");
            REQUIRE((recipe.placedX != 0.0 || recipe.placedY != 0.0));
            document::applyRecipe(doc, recipe);

            std::vector<const document::Body*> generated;
            for (const document::Body& body : doc.result().bodies) {
                if (body.key == userKey) {
                    // La pieza del usuario conserva su volumen exacto: ningún corte del generador la toca.
                    CHECK(body.shape.volume() == Catch::Approx(volume).margin(1e-6));
                } else {
                    generated.push_back(&body);
                }
            }
            REQUIRE(!generated.empty());
            const geometry::Box mine = doc.result().bodies[0].shape.bounds();
            const geometry::Box made = unionBounds(generated);
            REQUIRE(!made.empty);
            CHECK(!overlapXY(mine, made));
        }
    }
    document::setTextOutliner({});
}

TEST_CASE("Sin cuerpos previos o sin pisarse, la receta es la de siempre", "[generator][placement]")
{
    document::setTextOutliner(squares);
    for (const document::Generator* generator : document::generators()) {
        DYNAMIC_SECTION(generator->id())
        {
            document::GeneratorValues plain = generator->defaults();
            if (generator->id() == "letrero") {
                plain.texts["texto"] = "OO";
            }
            const std::string today = describe(generator->build(plain, ""));

            // Documento vacío: no se anota nada y la receta es idéntica (y sus respuestas codificadas, también).
            document::GeneratorValues empty = plain;
            document::setOccupied(empty, {});
            CHECK(document::encodeValues(empty) == document::encodeValues(plain));
            const document::Recipe same = generator->make(empty, "");
            CHECK(describe(same) == today);
            CHECK(same.placedX == 0.0);
            CHECK(same.placedY == 0.0);

            // Un cuerpo lejos de lo generado: no se pisan, todo queda como hoy.
            Document far;
            auto box = std::make_unique<document::BoxFeature>();
            box->base.origin = document::OriginPlane::XY;
            box->x = 5000.0;
            box->y = 5000.0;
            box->z = 5000.0;
            far.addFeature(std::move(box));
            document::GeneratorValues apart = plain;
            document::setOccupied(apart, far.result().bodies);
            const document::Recipe kept = generator->make(apart, "");
            CHECK(describe(kept) == today);
            CHECK(kept.placedX == 0.0);
            CHECK(kept.placedY == 0.0);
        }
    }
    document::setTextOutliner({});
}

TEST_CASE("La posición elegida va en las respuestas guardadas y sobrevive a guardar, abrir y reabrir", "[generator][placement]")
{
    const document::Generator* generator = document::findGenerator("caja-con-tapa");
    REQUIRE(generator != nullptr);
    Document doc;
    addUserBox(doc);
    document::GeneratorValues values = generator->defaults();
    document::setOccupied(values, doc.result().bodies);
    const document::Recipe first = generator->make(values, "");
    REQUIRE(first.placedX != 0.0);

    // Lo que se guarda en la operación (las respuestas codificadas) basta para reconstruir la misma colocación.
    const document::GeneratorValues reopened = document::decodeValues(document::encodeValues(values));
    const document::Recipe again = generator->make(reopened, "");
    CHECK(again.placedX == first.placedX);
    CHECK(again.placedY == first.placedY);
    CHECK(describe(again) == describe(first));

    // Aunque el documento ya tenga la pieza puesta (al reabrir, el cuerpo del usuario sigue ahí), no se mueve.
    document::applyRecipe(doc, first);
    const document::Recipe third = generator->make(document::decodeValues(document::encodeValues(values)), "");
    CHECK(describe(third) == describe(first));
}
