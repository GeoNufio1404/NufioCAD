// Comparación del árbol del navegador (MD4, M8): solo lo que cambió se da de alta, de baja, se actualiza o se mueve.

#include <catch2/catch_test_macros.hpp>

#include "NavigatorDiff.hpp"

#include <chrono>
#include <iostream>

using namespace nuf::app::navdiff;

namespace {

constexpr int kFolder = 100;
constexpr int kBody = 2;
constexpr int kSketch = 3;

Node leaf(int kind, const std::string& key, const std::string& text, bool checked = true)
{
    Node n;
    n.kind = kind;
    n.key = key;
    n.text = text;
    n.checkable = true;
    n.checked = checked;
    return n;
}

Node folder(const std::string& name, std::vector<Node> children)
{
    Node n;
    n.kind = kFolder;
    n.key = name;
    n.text = name;
    n.children = std::move(children);
    return n;
}

Node root(std::vector<Node> children)
{
    Node n;
    n.kind = -1;
    n.text = "Diseño";
    n.children = std::move(children);
    return n;
}

Node model(std::vector<Node> bodies, std::vector<Node> sketches)
{
    return root({folder("Cuerpos", std::move(bodies)), folder("Sketches", std::move(sketches))});
}

using Path = std::vector<std::pair<int, std::string>>;

} // namespace

TEST_CASE("navegador: dos árboles iguales no dan ningún cambio", "[navigator]")
{
    const Node a = model({leaf(kBody, "b1", "Cuerpo 1"), leaf(kBody, "b2", "Cuerpo 2")}, {leaf(kSketch, "1", "Sketch 1")});
    REQUIRE(diff(a, a).empty());
}

TEST_CASE("navegador: añadir un cuerpo es una sola alta y no toca lo demás", "[navigator]")
{
    const Node before = model({leaf(kBody, "b1", "Cuerpo 1")}, {leaf(kSketch, "1", "Sketch 1")});
    const Node after = model({leaf(kBody, "b1", "Cuerpo 1"), leaf(kBody, "b2", "Cuerpo 2")}, {leaf(kSketch, "1", "Sketch 1")});
    const auto changes = diff(before, after);
    REQUIRE(changes.size() == 1);
    REQUIRE(changes[0].op == Op::Add);
    REQUIRE(changes[0].path == Path{{kFolder, "Cuerpos"}, {kBody, "b2"}});
}

TEST_CASE("navegador: borrar un sketch es una sola baja", "[navigator]")
{
    const Node before = model({}, {leaf(kSketch, "1", "Sketch 1"), leaf(kSketch, "2", "Sketch 2")});
    const Node after = model({}, {leaf(kSketch, "1", "Sketch 1")});
    const auto changes = diff(before, after);
    REQUIRE(changes.size() == 1);
    REQUIRE(changes[0].op == Op::Remove);
    REQUIRE(changes[0].path == Path{{kFolder, "Sketches"}, {kSketch, "2"}});
}

TEST_CASE("navegador: renombrar, suprimir (aviso) y error son actualizaciones del mismo elemento", "[navigator]")
{
    const Node before = model({leaf(kBody, "b1", "Cuerpo 1")}, {leaf(kSketch, "1", "Sketch 1"), leaf(kSketch, "2", "Sketch 2")});
    Node after = before;
    after.children[0].children[0].text = "Pieza";  // renombrar
    after.children[1].children[0].checked = false;  // oculto
    after.children[1].children[1].warning = true;   // error o aviso
    after.children[1].children[1].tooltip = "no se pudo";
    const auto changes = diff(before, after);
    REQUIRE(changes.size() == 3);
    for (const Change& c : changes) {
        REQUIRE(c.op == Op::Update);
    }
    REQUIRE(changes[0].path == Path{{kFolder, "Cuerpos"}, {kBody, "b1"}});
    REQUIRE(changes[1].path == Path{{kFolder, "Sketches"}, {kSketch, "1"}});
    REQUIRE(changes[2].path == Path{{kFolder, "Sketches"}, {kSketch, "2"}});
}

TEST_CASE("navegador: reordenar mueve solo lo mínimo", "[navigator]")
{
    const Node before = model({leaf(kBody, "a", "A"), leaf(kBody, "b", "B"), leaf(kBody, "c", "C"), leaf(kBody, "d", "D")}, {});
    // «d» pasa al principio: solo se mueve «d»; los otros tres siguen en su orden relativo.
    const Node after = model({leaf(kBody, "d", "D"), leaf(kBody, "a", "A"), leaf(kBody, "b", "B"), leaf(kBody, "c", "C")}, {});
    const auto changes = diff(before, after);
    REQUIRE(changes.size() == 1);
    REQUIRE(changes[0].op == Op::Move);
    REQUIRE(changes[0].path == Path{{kFolder, "Cuerpos"}, {kBody, "d"}});
}

TEST_CASE("navegador: cambio de varias cosas a la vez (alta, baja y actualización)", "[navigator]")
{
    const Node before = model({leaf(kBody, "a", "A"), leaf(kBody, "b", "B")}, {});
    const Node after = model({leaf(kBody, "b", "B2"), leaf(kBody, "c", "C")}, {});
    const auto changes = diff(before, after);
    REQUIRE(changes.size() == 3);
    REQUIRE(changes[0] == Change{Op::Remove, {{kFolder, "Cuerpos"}, {kBody, "a"}}});
    REQUIRE(changes[1] == Change{Op::Update, {{kFolder, "Cuerpos"}, {kBody, "b"}}});
    REQUIRE(changes[2] == Change{Op::Add, {{kFolder, "Cuerpos"}, {kBody, "c"}}});
}

TEST_CASE("navegador: un cuerpo que pasa a un componente se da de baja y de alta, y la carpeta vacía se va", "[navigator]")
{
    const Node before = root({folder("Cuerpos", {leaf(kBody, "b1", "Cuerpo 1")})});
    const Node after = root({folder("Pieza", {leaf(kBody, "b1", "Cuerpo 1")})});
    const auto changes = diff(before, after);
    REQUIRE(changes.size() == 2);
    REQUIRE(changes[0].op == Op::Remove);
    REQUIRE(changes[0].path == Path{{kFolder, "Cuerpos"}});
    REQUIRE(changes[1].op == Op::Add);
    REQUIRE(changes[1].path == Path{{kFolder, "Pieza"}});
}

TEST_CASE("navegador: la raíz que cambia de nombre es una actualización de la raíz", "[navigator]")
{
    Node before = model({}, {});
    Node after = before;
    after.text = "Otro diseño";
    const auto changes = diff(before, after);
    REQUIRE(changes.size() == 1);
    REQUIRE(changes[0].op == Op::Update);
    REQUIRE(changes[0].path.empty());
}

TEST_CASE("navegador: el plan de hijos con repetidos no pierde ni inventa elementos", "[navigator]")
{
    const std::vector<Node> before{leaf(kBody, "x", "X"), leaf(kBody, "x", "X")};
    const std::vector<Node> after{leaf(kBody, "x", "X")};
    const ChildPlan plan = planChildren(before, after);
    REQUIRE(plan.oldOf.size() == 1);
    REQUIRE(plan.oldOf[0] == 0);
    REQUIRE(plan.removed == std::vector<std::size_t>{1});
}

TEST_CASE("navegador: 200 operaciones, medir la comparación", "[navigator][.nav-bench]")
{
    std::vector<Node> sketches;
    std::vector<Node> bodies;
    for (int i = 0; i < 200; ++i) {
        sketches.push_back(leaf(kSketch, std::to_string(i), "Sketch " + std::to_string(i)));
        bodies.push_back(leaf(kBody, "b" + std::to_string(i), "Cuerpo " + std::to_string(i)));
    }
    const Node before = model(bodies, sketches);
    Node after = before;
    after.children[1].children.push_back(leaf(kSketch, "200", "Sketch 200"));
    const auto t0 = std::chrono::steady_clock::now();
    std::size_t total = 0;
    for (int i = 0; i < 1000; ++i) {
        total += diff(before, after).size();
    }
    const auto us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "comparación del navegador con 200+200 elementos: " << us / 1000.0 << " us por refresco\n";
    REQUIRE(total == 1000);
}
