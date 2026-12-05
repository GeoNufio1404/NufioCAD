#pragma once

// Comparación pura (sin Qt) del árbol del navegador (MD4, M8): dado el árbol que ya está en pantalla y el que se quiere, dice qué
// elementos hay que dar de alta, de baja, actualizar o mover. Así el navegador no se rehace entero en cada cambio del documento
// (se perdía lo desplegado, la selección y el desplazamiento) y la comparación se prueba sin abrir ventanas.

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace nuf::app::navdiff {

// Un elemento del árbol. Su identidad entre dos refrescos es (kind, key); lo demás es lo que se muestra.
struct Node {
    int kind = 0;
    std::string key;
    std::string text;
    std::string tooltip;
    bool checkable = false;
    bool checked = false;
    bool locked = false;   // candado: el cuerpo está fijo
    bool warning = false;  // texto de aviso o error
    bool bold = false;
    std::vector<Node> children;
};

// ¿Se ve igual? (sin mirar los hijos ni la identidad)
inline bool sameLook(const Node& a, const Node& b)
{
    return a.text == b.text && a.tooltip == b.tooltip && a.checkable == b.checkable && a.checked == b.checked &&
           a.locked == b.locked && a.warning == b.warning && a.bold == b.bold;
}

// Cómo pasar de unos hijos a otros bajo el mismo padre.
struct ChildPlan {
    std::vector<std::ptrdiff_t> oldOf;  // por cada hijo nuevo, el índice del viejo que se conserva (-1: alta)
    std::vector<std::size_t> removed;   // índices viejos que ya no están (de mayor a menor, listos para borrar)
    std::vector<bool> moved;            // por cada hijo nuevo conservado: cambió de lugar respecto a los demás conservados
};

inline ChildPlan planChildren(const std::vector<Node>& before, const std::vector<Node>& after)
{
    ChildPlan plan;
    std::map<std::pair<int, std::string>, std::size_t> oldIndex;
    for (std::size_t i = 0; i < before.size(); ++i) {
        oldIndex.emplace(std::make_pair(before[i].kind, before[i].key), i);  // con repetidos vale el primero
    }
    std::vector<bool> kept(before.size(), false);
    plan.oldOf.assign(after.size(), -1);
    for (std::size_t i = 0; i < after.size(); ++i) {
        const auto it = oldIndex.find({after[i].kind, after[i].key});
        if (it != oldIndex.end() && !kept[it->second]) {
            kept[it->second] = true;
            plan.oldOf[i] = static_cast<std::ptrdiff_t>(it->second);
        }
    }
    for (std::size_t i = before.size(); i-- > 0;) {
        if (!kept[i]) {
            plan.removed.push_back(i);
        }
    }
    // Los conservados que no están en la subsecuencia creciente más larga (por índice viejo) son los que hay que mover.
    std::vector<std::size_t> positions;  // posiciones nuevas con un viejo conservado
    for (std::size_t i = 0; i < after.size(); ++i) {
        if (plan.oldOf[i] >= 0) {
            positions.push_back(i);
        }
    }
    const std::size_t n = positions.size();
    std::vector<std::size_t> length(n, 1);
    std::vector<std::ptrdiff_t> previous(n, -1);
    std::size_t best = 0;
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            if (plan.oldOf[positions[j]] < plan.oldOf[positions[i]] && length[j] + 1 > length[i]) {
                length[i] = length[j] + 1;
                previous[i] = static_cast<std::ptrdiff_t>(j);
            }
        }
        if (length[i] > length[best]) {
            best = i;
        }
    }
    plan.moved.assign(after.size(), false);
    std::vector<bool> stays(n, false);
    if (n > 0) {
        for (std::ptrdiff_t k = static_cast<std::ptrdiff_t>(best); k >= 0; k = previous[static_cast<std::size_t>(k)]) {
            stays[static_cast<std::size_t>(k)] = true;
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        plan.moved[positions[i]] = !stays[i];
    }
    return plan;
}

enum class Op { Add, Remove, Update, Move };

// Un cambio, con el camino de identidades desde la raíz (la raíz misma tiene el camino vacío).
struct Change {
    Op op = Op::Update;
    std::vector<std::pair<int, std::string>> path;  // padres y, al final, el propio elemento
    bool operator==(const Change&) const = default;
};

namespace detail {
inline void collect(const Node& before, const Node& after, std::vector<std::pair<int, std::string>>& path,
                    std::vector<Change>& out)
{
    const ChildPlan plan = planChildren(before.children, after.children);
    for (const std::size_t i : plan.removed) {
        auto at = path;
        at.emplace_back(before.children[i].kind, before.children[i].key);
        out.push_back({Op::Remove, std::move(at)});
    }
    for (std::size_t i = 0; i < after.children.size(); ++i) {
        const Node& now = after.children[i];
        path.emplace_back(now.kind, now.key);
        if (plan.oldOf[i] < 0) {
            out.push_back({Op::Add, path});
        } else {
            const Node& was = before.children[static_cast<std::size_t>(plan.oldOf[i])];
            if (plan.moved[i]) {
                out.push_back({Op::Move, path});
            }
            if (!sameLook(was, now)) {
                out.push_back({Op::Update, path});
            }
            collect(was, now, path, out);
        }
        path.pop_back();
    }
}
} // namespace detail

// Todos los cambios entre dos árboles (un alta lleva consigo su subárbol: no se repite hijo por hijo). Si la raíz cambia de
// aspecto, sale un Update con el camino vacío.
inline std::vector<Change> diff(const Node& before, const Node& after)
{
    std::vector<Change> out;
    if (!sameLook(before, after)) {
        out.push_back({Op::Update, {}});
    }
    std::vector<std::pair<int, std::string>> path;
    detail::collect(before, after, path, out);
    return out;
}

} // namespace nuf::app::navdiff
