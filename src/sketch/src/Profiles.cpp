#include <nuf/sketch/Profiles.hpp>

#include "CurveContacts.hpp"
#include "Curves2d.hpp"

#include <algorithm>
#include <functional>
#include <limits>
#include <type_traits>
#include <variant>
#include <cmath>
#include <map>
#include <numbers>
#include <optional>
#include <unordered_map>

namespace nuf::sketch {

namespace {

constexpr double kMinArea = 1e-9;

double distance(Vec2 a, Vec2 b) { return std::hypot(b.x - a.x, b.y - a.y); }

double signedArea(const std::vector<Vec2>& polygon)
{
    double twice = 0.0;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2& a = polygon[i];
        const Vec2& b = polygon[(i + 1) % polygon.size()];
        twice += a.x * b.y - b.x * a.y;
    }
    return 0.5 * twice;
}

bool inside(const std::vector<Vec2>& polygon, Vec2 p)
{
    bool in = false;
    for (std::size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        const Vec2& a = polygon[i];
        const Vec2& b = polygon[j];
        if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) {
            in = !in;
        }
    }
    return in;
}

// Trozo de una curva (de t0 a t1 en su parámetro), recorrido al revés si
// «reversed».
struct CurvePiece {
    const Geometry* geometry = nullptr;
    double t0 = 0.0;
    double t1 = 0.0;
    bool reversed = false;
    bool whole = false;  // una curva cerrada entera: sus extremos no son una esquina
};

double segmentDistance(Vec2 p, Vec2 a, Vec2 b)
{
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double len2 = dx * dx + dy * dy;
    const double t = len2 > 0.0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.0, 1.0) : 0.0;
    return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}

// ¿Está p dentro del contorno antihorario «pieces» (con su polígono
// aproximado «polygon»)? Lejos del contorno basta el polígono; cerca (a menos
// de lo que el polígono se aparta de las curvas) decide el lado de p respecto
// al punto más cercano del contorno exacto: una elipse a 1e-4 de un círculo
// quedaba fuera del polígono del círculo, cuyas cuerdas van hasta 6e-3 por
// dentro, y no era su agujero.
bool contains(const std::vector<CurvePiece>& pieces, const std::vector<Vec2>& polygon, Vec2 p)
{
    double x0 = 1e300;
    double y0 = 1e300;
    double x1 = -1e300;
    double y1 = -1e300;
    double near = 1e300;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2 a = polygon[i];
        x0 = std::min(x0, a.x);
        y0 = std::min(y0, a.y);
        x1 = std::max(x1, a.x);
        y1 = std::max(y1, a.y);
        near = std::min(near, segmentDistance(p, a, polygon[(i + 1) % polygon.size()]));
    }
    const bool approx = inside(polygon, p);
    // Las cuerdas de las polilíneas (4° por tramo) se apartan de la curva menos
    // de 1e-3 de su tamaño.
    if (near > 1e-3 * std::hypot(x1 - x0, y1 - y0) + 1e-9 || pieces.empty()) {
        return approx;
    }
    double best = 1e300;
    double bestT = 0.0;
    const CurvePiece* bestPiece = nullptr;
    bool atEnd = false;
    for (const CurvePiece& piece : pieces) {
        const double lo = std::min(piece.t0, piece.t1);
        const double hi = std::max(piece.t0, piece.t1);
        constexpr int kSamples = 32;
        double t = lo;
        double d = 1e300;
        for (int k = 0; k <= kSamples; ++k) {
            const double tk = lo + (hi - lo) * k / kSamples;
            const double dk = distance(detail::evaluate(*piece.geometry, tk), p);
            if (dk < d) {
                d = dk;
                t = tk;
            }
        }
        // Newton sobre el cuadrado de la distancia, sin salir del trozo.
        const double maxStep = (hi - lo) / kSamples;
        for (int it = 0; it < 30; ++it) {
            const Vec2 q = detail::evaluate(*piece.geometry, t);
            const detail::Derivatives der = detail::derivatives(*piece.geometry, t);
            const Vec2 r{q.x - p.x, q.y - p.y};
            const double g = r.x * der.first.x + r.y * der.first.y;
            const double h = der.first.x * der.first.x + der.first.y * der.first.y + r.x * der.second.x + r.y * der.second.y;
            if (h <= 0.0) {
                break;
            }
            const double next = std::clamp(t - std::clamp(g / h, -maxStep, maxStep), lo, hi);
            if (std::abs(next - t) <= 1e-15 * (hi - lo)) {
                break;
            }
            t = next;
        }
        d = distance(detail::evaluate(*piece.geometry, t), p);
        if (d < best) {
            best = d;
            bestT = t;
            bestPiece = &piece;
            atEnd = !piece.whole
                    && (std::abs(t - lo) <= 1e-12 * (hi - lo) || std::abs(t - hi) <= 1e-12 * (hi - lo));
        }
    }
    if (!bestPiece || atEnd) {
        return approx;  // lo más cercano es una esquina: el polígono la tiene exacta
    }
    Vec2 tangent = detail::derivatives(*bestPiece->geometry, bestT).first;
    if (bestPiece->reversed) {
        tangent = {-tangent.x, -tangent.y};
    }
    const Vec2 foot = detail::evaluate(*bestPiece->geometry, bestT);
    return tangent.x * (p.y - foot.y) - tangent.y * (p.x - foot.x) > 0.0;
}

// Posición de p a lo largo de la polilínea: índice del tramo + fracción.
double positionOn(const std::vector<Vec2>& points, Vec2 p)
{
    double best = 0.0;
    double bestDistance = 1e300;
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        const Vec2 a = points[i];
        const Vec2 b = points[i + 1];
        const double len2 = (b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y);
        double t = len2 > 0.0 ? ((p.x - a.x) * (b.x - a.x) + (p.y - a.y) * (b.y - a.y)) / len2 : 0.0;
        t = std::clamp(t, 0.0, 1.0);
        const double d = distance({a.x + t * (b.x - a.x), a.y + t * (b.y - a.y)}, p);
        if (d < bestDistance) {
            bestDistance = d;
            best = double(i) + t;
        }
    }
    return best;
}

// Cómo sale un tramo de un vértice: dirección y curvatura con signo en ese
// sentido (positiva = gira a la izquierda).
struct Leaving {
    double angle = 0.0;
    double curvature = 0.0;
};

// Cómo sale el tramo de su inicio (atStart, parámetro t) o de su fin (hacia
// dentro del tramo), con la tangente exacta de la curva: con la cuerda de la
// polilínea dos curvas tangentes en el vértice (una elipse que toca un
// círculo) salían en direcciones distintas y en el orden equivocado.
Leaving leaving(const Geometry& geometry, double t, const std::vector<Vec2>& points, bool atStart)
{
    const detail::Derivatives d = detail::derivatives(geometry, t);
    // Recorrida al revés, la tangente y la curvatura cambian de signo.
    const double sign = atStart ? 1.0 : -1.0;
    if (std::hypot(d.first.x, d.first.y) > 1e-300) {
        return {std::atan2(sign * d.first.y, sign * d.first.x), sign * detail::curvature(d)};
    }
    const Vec2 p = atStart ? points.front() : points.back();
    const Vec2 q = atStart ? points[1] : points[points.size() - 2];
    return {std::atan2(q.y - p.y, q.x - p.x), 0.0};
}

// Línea o arco del grafo.
struct Edge {
    EntityId entity = 0;
    int from = 0;  // vértice del inicio
    int to = 0;    // vértice del fin
    // Cómo sale la curva de su inicio y de su fin.
    Leaving atStart;
    Leaving atEnd;
    double area = 0.0;  // ½ ∫ (x dy − y dx) de inicio a fin (sobre la curva exacta)
    const Geometry* geometry = nullptr;
    double tStart = 0.0;  // parámetros de la curva en el inicio y el fin
    double tEnd = 0.0;
    std::vector<Vec2> points;  // de inicio a fin
    std::optional<Trim> trim;  // si es solo un tramo de la curva
    bool alive = true;
};

// Arista orientada: la curva recorrida en un sentido.
struct HalfEdge {
    int edge = 0;
    bool reversed = false;
    int from = 0;
    int to = 0;
    double angle = 0.0;  // dirección de salida desde «from», en [-1e-6, 2π - 1e-6)
    // Desempatan curvas tangentes en el vértice: la curvatura (la que gira
    // más a la derecha va antes) y, si es la misma, la dirección hacia un
    // punto más adentro de la curva.
    double curvature = 0.0;
    double farAngle = 0.0;
};

double normalized(double angle)
{
    constexpr double kTwoPi = 2.0 * std::numbers::pi;
    angle = std::fmod(angle, kTwoPi);
    return angle < 0.0 ? angle + kTwoPi : angle;
}

// Ángulo para ordenar: las direcciones justo por debajo de 2π pasan a ser
// (casi) 0, para que dos tangentes que salen a 0 y a 2π - ε empaten.
double sortAngle(double angle)
{
    const double a = normalized(angle);
    return a > 2.0 * std::numbers::pi - 1e-6 ? a - 2.0 * std::numbers::pi : a;
}

// Diferencia a - b en (-π, π].
double angleDifference(double a, double b)
{
    const double d = normalized(a - b);
    return d > std::numbers::pi ? d - 2.0 * std::numbers::pi : d;
}

struct Cycle {
    std::vector<int> halfEdges;
    std::vector<Vec2> polygon;
    double area = 0.0;  // con signo: positiva = antihoraria = cara acotada
    int component = 0;
};

Loop toLoop(const Cycle& cycle, const std::vector<HalfEdge>& halfEdges, const std::vector<Edge>& edges,
            bool reverse)
{
    Loop loop;
    loop.polygon = cycle.polygon;
    loop.area = std::abs(cycle.area);
    for (int h : cycle.halfEdges) {
        const Edge& e = edges[halfEdges[h].edge];
        loop.edges.push_back({e.entity, halfEdges[h].reversed, e.trim});
    }
    if (reverse) {
        std::ranges::reverse(loop.edges);
        for (ProfileEdge& e : loop.edges) {
            e.reversed = !e.reversed;
        }
        std::ranges::reverse(loop.polygon);
    }
    return loop;
}

} // namespace

namespace {

// Busca los perfiles en fases; cada método de aquí es una etapa y deja su resultado en los miembros.
class ProfileFinder {
public:
    ProfileFinder(const Sketch& sketchIn, double toleranceIn)
        : sketch(sketchIn), tolerance(toleranceIn), cell(std::max(toleranceIn, 1e-12) * 2.0)
    {
    }

    std::vector<Profile> run()
    {
        collectSources();
        dropCoveredCurves();
        findContacts();
        cutIntoEdges();
        dropRepeatedLines();
        pruneLooseEdges();
        linkComponents();
        orderHalfEdges();
        traceCycles();
        buildRegions();
        return assignHoles();
    }

private:
    // Curvas que cuentan (sin construcción, referencias ni puntos).
        struct Source {
            const Entity* entity;
            std::vector<Vec2> points;  // polilínea; cerrada: el último repite el primero
            bool closed;
            std::vector<double> cuts;  // posiciones (en la polilínea) donde se parte
        };

        struct Region {
            Loop loop;
            int component;
            std::vector<CurvePiece> pieces;  // el contorno sobre las curvas exactas (antihorario)
        };

    const Sketch& sketch;
    double tolerance;
    // Rejilla de celdas del doble de la tolerancia: un vértice cercano solo puede estar en la celda de p o en las ocho
    // vecinas (antes se recorrían todos los vértices, y con miles de líneas era cuadrático).
    double cell;
    std::vector<Vec2> vertices;
    std::unordered_map<long long, std::vector<int>> vertexCells;
    std::vector<Source> sources;
    std::vector<std::vector<std::pair<double, Vec2>>> splits;  // cortes por curva
    std::vector<Edge> edges;
    std::vector<const Entity*> closedCurves;  // círculos y elipses sin cruces: contornos por sí solos
    std::vector<int> parent;  // union-find sobre vértices
    std::vector<HalfEdge> halfEdges;
    std::map<int, std::vector<int>> outgoing;  // vértice → medias aristas, antihorario
    std::vector<Cycle> cycles;
    std::vector<Region> faces;
    std::map<int, Loop> boundaries;

    static long long cellKey(long long cx, long long cy) { return cx * 1000003LL + cy; }

    int vertexAt(Vec2 p)
    {
            const long long cx = (long long)std::floor(p.x / cell);
            const long long cy = (long long)std::floor(p.y / cell);
            for (long long dx = -1; dx <= 1; ++dx) {
                for (long long dy = -1; dy <= 1; ++dy) {
                    const auto it = vertexCells.find(cellKey(cx + dx, cy + dy));
                    if (it == vertexCells.end()) {
                        continue;
                    }
                    for (const int i : it->second) {
                        if (distance(vertices[std::size_t(i)], p) <= tolerance) {
                            return i;
                        }
                    }
                }
            }
            vertices.push_back(p);
            vertexCells[cellKey(cx, cy)].push_back(int(vertices.size() - 1));
            return int(vertices.size() - 1);
    }

    static std::optional<Vec2> nearEndpoint(const Source& src, Vec2 p, double tol)
    {
            if (src.closed) {
                return std::nullopt;
            }
            double length = 0.0;
            for (std::size_t k = 0; k + 1 < src.points.size(); ++k) {
                length += distance(src.points[k], src.points[k + 1]);
            }
            const double near = std::max(tol, 0.02 * length);
            for (const Vec2& end : {src.points.front(), src.points.back()}) {
                if (distance(end, p) <= near) {
                    return end;
                }
            }
            return std::nullopt;
    }

    void collectSources()
    {
        for (const Entity& e : sketch.entities()) {
            if (e.reference || e.construction || std::holds_alternative<Point>(e.geometry)) {
                continue;
            }
            std::vector<Vec2> points = polyline(e.geometry);
            const bool closed = isClosedCurve(e.geometry);
            if (points.size() < 2 || (!closed && distance(points.front(), points.back()) <= tolerance)) {
                continue;  // degenerada o cerrada sobre sí misma
            }
            sources.push_back({&e, std::move(points), closed, {}});
        }
    }

    void dropCoveredCurves()
    {
        // Curvas encimadas: una curva que queda entera sobre otra (duplicada al
        // copiar y pegar en el sitio, o redibujada encima) no cambia las
        // regiones, que dependen solo de los puntos que cubren las curvas; se
        // quita. Sin esto la copia y la original se tocan en todos sus puntos
        // (ninguna región, y una búsqueda de contactos que no acaba). Las rectas
        // encimadas ya se tratan aparte (tramos repetidos, más abajo).
        {
            struct Extent {
                double x0, y0, x1, y1;
            };
            std::vector<Extent> extents;
            extents.reserve(sources.size());
            for (const Source& src : sources) {
                Extent x{1e300, 1e300, -1e300, -1e300};
                for (const Vec2& p : src.points) {
                    x = {std::min(x.x0, p.x), std::min(x.y0, p.y), std::max(x.x1, p.x), std::max(x.y1, p.y)};
                }
                extents.push_back(x);
            }
            std::vector<bool> drop(sources.size(), false);
            for (std::size_t i = 0; i < sources.size(); ++i) {
                if (drop[i] || std::holds_alternative<Line>(sources[i].entity->geometry)) {
                    continue;
                }
                const Extent& host = extents[i];
                const double slack = 0.02 * std::max(host.x1 - host.x0, host.y1 - host.y0) + tolerance;
                for (std::size_t j = 0; j < sources.size(); ++j) {
                    const Extent& x = extents[j];
                    if (j == i || drop[j] || std::holds_alternative<Line>(sources[j].entity->geometry)
                        || x.x0 < host.x0 - slack || x.y0 < host.y0 - slack || x.x1 > host.x1 + slack
                        || x.y1 > host.y1 + slack) {
                        continue;
                    }
                    if (detail::liesOn(sources[j].entity->geometry, sources[i].entity->geometry, tolerance)) {
                        drop[j] = true;
                    }
                }
            }
            std::size_t kept = 0;
            for (std::size_t i = 0; i < sources.size(); ++i) {
                if (!drop[i]) {
                    sources[kept++] = std::move(sources[i]);
                }
            }
            sources.resize(kept);
        }
    }

    void findContacts()
    {
        // Puntos comunes entre curvas. Política de tolerancia:
        // - Dos curvas tienen un punto común donde están a ≤ «tolerance» (el
        //   mismo valor que une vértices), tanto si se cruzan como si solo se
        //   tocan (tangencia exacta o casi exacta: una separación o un solape
        //   menor que la tolerancia cuenta como contacto).
        // - Dos puntos comunes entre los que las curvas no se separan más de
        //   «tolerance» son uno solo: la región entre ellas sería más fina que la
        //   tolerancia y no se podría construir.
        // - El punto se afina sobre las curvas exactas (no sobre sus polilíneas):
        //   el tramo de cada curva empieza y acaba sobre ella, como exige el
        //   modelador al recortar la arista. Antes se cortaban las polilíneas y el
        //   corte de una elipse o spline caía fuera de la curva (hasta 0,03 mm):
        //   ninguna región con esos tramos formaba una cara.
        // Entre dos rectas el cruce es exacto y analítico.
    splits.resize(sources.size());
        // Caja de cada curva (algo holgada: la polilínea de un círculo queda por
        // dentro de la curva): dos curvas con las cajas separadas no se cruzan, y
        // no hace falta calcular su intersección.
        struct Box {
            double x0, y0, x1, y1;
        };
        std::vector<Box> boxes;
        boxes.reserve(sources.size());
        for (const Source& src : sources) {
            Box box{1e300, 1e300, -1e300, -1e300};
            for (const Vec2& p : src.points) {
                box.x0 = std::min(box.x0, p.x);
                box.y0 = std::min(box.y0, p.y);
                box.x1 = std::max(box.x1, p.x);
                box.y1 = std::max(box.y1, p.y);
            }
            const double margin = 0.05 * std::max(box.x1 - box.x0, box.y1 - box.y0) + 2.0 * tolerance + 1e-9;
            boxes.push_back({box.x0 - margin, box.y0 - margin, box.x1 + margin, box.y1 + margin});
        }
        for (std::size_t i = 0; i < sources.size(); ++i) {
            for (std::size_t j = i + 1; j < sources.size(); ++j) {
                if (boxes[i].x1 < boxes[j].x0 || boxes[j].x1 < boxes[i].x0 || boxes[i].y1 < boxes[j].y0
                    || boxes[j].y1 < boxes[i].y0) {
                    continue;
                }
                const auto* lineA = std::get_if<Line>(&sources[i].entity->geometry);
                const auto* lineB = std::get_if<Line>(&sources[j].entity->geometry);
                std::vector<Vec2> crossings;  // entre dos rectas (el punto es de las dos)
                if (lineA && lineB) {
                    crossings = detail::intersections(detail::curveOf(*sources[i].entity),
                                                      detail::curveOf(*sources[j].entity));
                } else {
                    // Cruces y contactos sobre las curvas exactas (ver la política
                    // de tolerancia arriba). Cada curva se parte en su propio
                    // punto: el tramo empieza y acaba sobre la curva.
                    const bool simple = detail::isSimpleCurve(*sources[i].entity) && detail::isSimpleCurve(*sources[j].entity);
                    for (const detail::Contact& c :
                         detail::contacts(sources[i].entity->geometry, sources[j].entity->geometry, tolerance)) {
                        // Junto a una unión de las dos curvas no es un cruce (dos
                        // tramos vecinos de una letra se «tocan» ahí).
                        if (!simple && nearEndpoint(sources[i], c.onFirst, tolerance)
                            && nearEndpoint(sources[j], c.onSecond, tolerance)) {
                            continue;
                        }
                        splits[i].emplace_back(c.first, c.onFirst);
                        splits[j].emplace_back(c.second, c.onSecond);
                    }
                }
                // Rectas encimadas (misma recta y tramo en común): ninguna cruza a
                // la otra, pero cada extremo que cae dentro de la otra la parte.
                if (lineA && lineB) {
                    const auto strictlyInside = [&](const Line& host, Vec2 p) {
                        const Vec2 d{host.end.x - host.start.x, host.end.y - host.start.y};
                        const double length = std::hypot(d.x, d.y);
                        if (length <= tolerance) {
                            return false;
                        }
                        const double along = ((p.x - host.start.x) * d.x + (p.y - host.start.y) * d.y) / length;
                        const double across = ((p.x - host.start.x) * d.y - (p.y - host.start.y) * d.x) / length;
                        return std::abs(across) <= tolerance && along > tolerance && along < length - tolerance;
                    };
                    for (Vec2 p : {lineB->start, lineB->end}) {
                        if (strictlyInside(*lineA, p)) {
                            crossings.push_back(p);
                        }
                    }
                    for (Vec2 p : {lineA->start, lineA->end}) {
                        if (strictlyInside(*lineB, p)) {
                            crossings.push_back(p);
                        }
                    }
                }
                for (const Vec2& p : crossings) {
                    splits[i].emplace_back(positionOn(sources[i].points, p), p);
                    splits[j].emplace_back(positionOn(sources[j].points, p), p);
                }
            }
        }
    }

    void cutIntoEdges()
    {
        for (std::size_t i = 0; i < sources.size(); ++i) {
            const Source& src = sources[i];
            const Entity& e = *src.entity;
            auto& cuts = splits[i];
            std::ranges::sort(cuts, [](const auto& a, const auto& b) { return a.first < b.first; });
            // Sin repetir (un cruce en un extremo o dos curvas por el mismo punto).
            std::vector<std::pair<double, Vec2>> unique;
            for (const auto& c : cuts) {
                if (unique.empty() || distance(unique.back().second, c.second) > tolerance) {
                    unique.push_back(c);
                }
            }
            if (src.closed && unique.size() >= 2 && distance(unique.front().second, unique.back().second) <= tolerance) {
                unique.pop_back();
            }
            if (src.closed && unique.empty()) {
                closedCurves.push_back(&e);  // sin contactos: contorno por sí sola
                continue;
            }
            // Un solo contacto (dos círculos tangentes): la curva entera es una
            // vuelta entera que sale y vuelve a ese vértice, para que el grafo vea
            // que las dos figuras se tocan y la región entre ellas se cierre ahí.

            // Parámetro de la curva en una posición de su polilínea.
            const detail::Sampling sampling = detail::sampling(e.geometry);
            const auto parameterAt = [&](double position) {
                return sampling.from + (sampling.to - sampling.from) * position / sampling.segments;
            };
            // Tramos: entre cortes consecutivos (y los extremos, si es abierta).
            std::vector<std::pair<double, Vec2>> marks;
            const double last = double(src.points.size() - 1);
            if (!src.closed) {
                marks.emplace_back(0.0, src.points.front());
            }
            for (const auto& c : unique) {
                if (src.closed || (distance(c.second, src.points.front()) > tolerance
                                   && distance(c.second, src.points.back()) > tolerance)) {
                    marks.push_back(c);
                }
            }
            if (src.closed) {
                marks.emplace_back(marks.front().first + last, marks.front().second);  // vuelta completa
            } else {
                marks.emplace_back(last, src.points.back());
            }
            const bool whole = marks.size() == 2 && !src.closed;
            for (std::size_t k = 0; k + 1 < marks.size(); ++k) {
                const auto [t0, p0] = marks[k];
                const auto [t1, p1] = marks[k + 1];
                if (distance(p0, p1) <= tolerance && t1 - t0 < 1.0) {
                    continue;  // tramo nulo
                }
                Edge edge;
                edge.entity = e.id;
                edge.from = vertexAt(p0);
                edge.to = vertexAt(p1);
                edge.points.push_back(p0);
                for (double t = std::floor(t0) + 1.0; t < t1 - 1e-9; t += 1.0) {
                    edge.points.push_back(src.points[std::size_t(std::fmod(t, last))]);
                }
                edge.points.push_back(p1);
                edge.atStart = leaving(e.geometry, parameterAt(t0), edge.points, true);
                edge.atEnd = leaving(e.geometry, parameterAt(t1), edge.points, false);
                edge.geometry = &e.geometry;
                edge.tStart = parameterAt(t0);
                edge.tEnd = parameterAt(t1);
                edge.area = detail::areaIntegral(e.geometry, parameterAt(t0), parameterAt(t1),
                                                 int(std::ceil(t1 - t0 - 1e-9)));
                if (!whole) {
                    edge.trim = Trim{p0, p1};
                }
                edges.push_back(std::move(edge));
            }
        }
    }

    void dropRepeatedLines()
    {
        // Tramos de recta repetidos (dos rectas encimadas dan el mismo tramo
        // entre los mismos vértices): se queda uno solo. Solo rectas: un tramo
        // corto de curva también puede tener una polilínea de dos puntos (la lente
        // fina entre dos círculos que casi se tocan) y no repite al de la otra.
        {
            std::map<std::pair<int, int>, bool> seen;  // pareja de vértices (ordenada) ya vista
            for (Edge& e : edges) {
                if (!e.alive || e.geometry == nullptr || !std::holds_alternative<Line>(*e.geometry)) {
                    continue;
                }
                const std::pair<int, int> key{std::min(e.from, e.to), std::max(e.from, e.to)};
                if (!seen.emplace(key, true).second) {
                    e.alive = false;
                }
            }
        }
    }

    void pruneLooseEdges()
    {
        // Quita las aristas sueltas (con un extremo que no se une a nada): no
        // pueden cerrar ninguna región.
        std::vector<int> degree(vertices.size(), 0);
        for (const Edge& e : edges) {
            if (e.alive) {
                ++degree[e.from];
                ++degree[e.to];
            }
        }
        for (bool changed = true; changed;) {
            changed = false;
            for (Edge& e : edges) {
                if (e.alive && (degree[e.from] < 2 || degree[e.to] < 2)) {
                    e.alive = false;
                    --degree[e.from];
                    --degree[e.to];
                    changed = true;
                }
            }
        }
    }

    int find(int v)
    {
            while (parent[v] != v) {
                v = parent[v] = parent[parent[v]];
            }
            return v;
    }

    void linkComponents()
    {
    parent.resize(vertices.size());
        for (std::size_t i = 0; i < parent.size(); ++i) {
            parent[i] = int(i);
        }
        for (const Edge& e : edges) {
            if (e.alive) {
                parent[find(e.from)] = find(e.to);
            }
        }
    }

    static int twin(int h)
    {
    return h ^ 1;
    }

    int next(int h)
    {
            const std::vector<int>& list = outgoing[halfEdges[h].to];
            const auto it = std::ranges::find(list, twin(h));
            const std::size_t i = std::size_t(it - list.begin());
            return list[(i + list.size() - 1) % list.size()];
    }

    void orderHalfEdges()
    {
        for (std::size_t i = 0; i < edges.size(); ++i) {
            const Edge& e = edges[i];
            if (!e.alive) {
                continue;
            }
            const auto towards = [](Vec2 from, Vec2 to) { return std::atan2(to.y - from.y, to.x - from.x); };
            // Un punto a un cuarto del recorrido desde cada extremo.
            const Vec2 nearStart = e.points[std::max<std::size_t>(1, e.points.size() / 4)];
            const Vec2 nearEnd = e.points[std::min(e.points.size() - 2, e.points.size() - 1 - e.points.size() / 4)];
            halfEdges.push_back({int(i), false, e.from, e.to, sortAngle(e.atStart.angle), e.atStart.curvature,
                                 towards(e.points.front(), nearStart)});
            halfEdges.push_back({int(i), true, e.to, e.from, sortAngle(e.atEnd.angle), e.atEnd.curvature,
                                 towards(e.points.back(), nearEnd)});
        }
        for (std::size_t h = 0; h < halfEdges.size(); ++h) {
            outgoing[halfEdges[h].from].push_back(int(h));
        }
        for (auto& [vertex, list] : outgoing) {
            std::ranges::sort(list, [&](int a, int b) {
                const HalfEdge& p = halfEdges[a];
                const HalfEdge& q = halfEdges[b];
                if (std::abs(p.angle - q.angle) > 1e-6) {
                    return p.angle < q.angle;
                }
                // Tangentes: primero la que gira hacia la derecha (horario), la
                // de menor curvatura; con la misma, la que se aparta a la derecha.
                if (std::abs(p.curvature - q.curvature) > 1e-9 * (1.0 + std::abs(p.curvature) + std::abs(q.curvature))) {
                    return p.curvature < q.curvature;
                }
                return angleDifference(p.farAngle, q.farAngle) < 0.0;
            });
        }
    }

    void traceCycles()
    {
        std::vector<bool> used(halfEdges.size(), false);
        for (std::size_t start = 0; start < halfEdges.size(); ++start) {
            if (used[start]) {
                continue;
            }
            Cycle cycle;
            int h = int(start);
            while (!used[h]) {
                used[h] = true;
                cycle.halfEdges.push_back(h);
                const Edge& e = edges[halfEdges[h].edge];
                std::vector<Vec2> pts = e.points;
                if (halfEdges[h].reversed) {
                    std::ranges::reverse(pts);
                }
                cycle.polygon.insert(cycle.polygon.end(), pts.begin(), pts.end() - 1);
                h = next(h);
            }
            // Área con signo sobre las curvas exactas (no la del polígono).
            cycle.area = 0.0;
            for (const int k : cycle.halfEdges) {
                const double a = edges[std::size_t(halfEdges[std::size_t(k)].edge)].area;
                cycle.area += halfEdges[std::size_t(k)].reversed ? -a : a;
            }
            cycle.component = find(halfEdges[start].from);
            if (std::abs(cycle.area) > kMinArea) {
                cycles.push_back(std::move(cycle));
            }
        }
    }

    void buildRegions()
    {
        for (const Cycle& cycle : cycles) {
            if (cycle.area > 0.0) {
                std::vector<CurvePiece> pieces;
                for (const int h : cycle.halfEdges) {
                    const Edge& e = edges[std::size_t(halfEdges[std::size_t(h)].edge)];
                    pieces.push_back({e.geometry, e.tStart, e.tEnd, halfEdges[std::size_t(h)].reversed});
                }
                faces.push_back({toLoop(cycle, halfEdges, edges, false), cycle.component, std::move(pieces)});
            } else {
                boundaries[cycle.component] = toLoop(cycle, halfEdges, edges, true);
            }
        }
        int nextComponent = int(vertices.size());
        for (const Entity* e : closedCurves) {
            Loop loop;
            loop.edges = {{e->id, false, std::nullopt}};
            loop.polygon = polyline(e->geometry);
            loop.polygon.pop_back();
            loop.area = std::abs(signedArea(loop.polygon));
            if (const auto* c = std::get_if<Circle>(&e->geometry)) {
                loop.area = std::numbers::pi * c->radius * c->radius;
            } else if (const auto* el = std::get_if<Ellipse>(&e->geometry)) {
                loop.area = std::numbers::pi * el->majorRadius * el->minorRadius;
            }
            boundaries[nextComponent] = loop;
            const detail::Sampling range = detail::sampling(e->geometry);
            std::vector<CurvePiece> pieces{{&e->geometry, range.from, range.to, signedArea(loop.polygon) < 0.0, true}};
            faces.push_back({std::move(loop), nextComponent, std::move(pieces)});
            ++nextComponent;
        }
    }

    std::vector<Profile> assignHoles()
    {
        std::vector<Profile> profiles;
        for (const Region& face : faces) {
            Profile profile;
            profile.outer = face.loop;
            profile.area = face.loop.area;
            profiles.push_back(std::move(profile));
        }
        for (const auto& [component, boundary] : boundaries) {
            // La cara más pequeña (de otra componente) que contiene este contorno.
            std::optional<std::size_t> container;
            for (std::size_t i = 0; i < faces.size(); ++i) {
                if (faces[i].component == component || faces[i].loop.area <= boundary.area
                    || !contains(faces[i].pieces, faces[i].loop.polygon, boundary.polygon.front())) {
                    continue;
                }
                if (!container || faces[i].loop.area < faces[*container].loop.area) {
                    container = i;
                }
            }
            if (container) {
                profiles[*container].holes.push_back(boundary);
                profiles[*container].area -= boundary.area;
            }
        }
        return profiles;
    }
};

} // namespace

std::vector<Profile> findProfiles(const Sketch& sketch, double tolerance)
{
    return ProfileFinder(sketch, tolerance).run();
}

namespace {

// Momento de área de un polígono (área con signo y suma de los centroides ponderados).
struct Moments {
    double area = 0.0;
    double mx = 0.0;
    double my = 0.0;
};

Moments momentsOf(const std::vector<Vec2>& polygon)
{
    Moments m;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2& a = polygon[i];
        const Vec2& b = polygon[(i + 1) % polygon.size()];
        const double cross = a.x * b.y - b.x * a.y;
        m.area += 0.5 * cross;
        m.mx += (a.x + b.x) * cross / 6.0;
        m.my += (a.y + b.y) * cross / 6.0;
    }
    return m;
}

double boundaryDistance(const Profile& profile, Vec2 p)
{
    double best = std::numeric_limits<double>::infinity();
    const auto scan = [&](const std::vector<Vec2>& polygon) {
        for (std::size_t i = 0; i < polygon.size(); ++i) {
            best = std::min(best, segmentDistance(p, polygon[i], polygon[(i + 1) % polygon.size()]));
        }
    };
    scan(profile.outer.polygon);
    for (const Loop& hole : profile.holes) {
        scan(hole.polygon);
    }
    return best;
}

} // namespace

bool profileContains(const Profile& profile, Vec2 point)
{
    if (profile.outer.polygon.size() < 3 || !inside(profile.outer.polygon, point)) {
        return false;
    }
    return std::ranges::none_of(profile.holes, [&](const Loop& hole) {
        return hole.polygon.size() >= 3 && inside(hole.polygon, point);
    });
}

Vec2 profileCentroid(const Profile& profile)
{
    Moments total = momentsOf(profile.outer.polygon);
    const double sign = total.area < 0.0 ? -1.0 : 1.0;
    total.area *= sign;
    total.mx *= sign;
    total.my *= sign;
    for (const Loop& hole : profile.holes) {
        const Moments h = momentsOf(hole.polygon);
        const double s = h.area < 0.0 ? -1.0 : 1.0;
        total.area -= s * h.area;
        total.mx -= s * h.mx;
        total.my -= s * h.my;
    }
    if (std::abs(total.area) < 1e-12) {
        return profile.outer.polygon.empty() ? Vec2{} : profile.outer.polygon.front();
    }
    return {total.mx / total.area, total.my / total.area};
}

Vec2 interiorPoint(const Profile& profile)
{
    const std::vector<Vec2>& poly = profile.outer.polygon;
    if (poly.size() < 3) {
        return poly.empty() ? Vec2{} : poly.front();
    }
    double minX = poly.front().x, maxX = minX, minY = poly.front().y, maxY = minY;
    for (const Vec2& v : poly) {
        minX = std::min(minX, v.x);
        maxX = std::max(maxX, v.x);
        minY = std::min(minY, v.y);
        maxY = std::max(maxY, v.y);
    }
    // Siembra: líneas horizontales que cruzan el contorno; el punto medio de cada tramo interior es candidato.
    constexpr int kRows = 33;
    std::optional<Vec2> best;
    double bestDistance = -1.0;
    const auto consider = [&](Vec2 p) {
        if (!profileContains(profile, p)) {
            return;
        }
        const double d = boundaryDistance(profile, p);
        if (d > bestDistance) {
            bestDistance = d;
            best = p;
        }
    };
    std::vector<double> xs;
    for (int row = 0; row < kRows; ++row) {
        const double y = minY + (maxY - minY) * (row + 0.5) / kRows;
        xs.clear();
        for (std::size_t i = 0; i < poly.size(); ++i) {
            const Vec2& a = poly[i];
            const Vec2& b = poly[(i + 1) % poly.size()];
            if ((a.y > y) != (b.y > y)) {
                xs.push_back(a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y));
            }
        }
        // Los agujeros parten el tramo: se añaden sus cruces para tener tramos exteriores a ellos.
        for (const Loop& hole : profile.holes) {
            for (std::size_t i = 0; i < hole.polygon.size(); ++i) {
                const Vec2& a = hole.polygon[i];
                const Vec2& b = hole.polygon[(i + 1) % hole.polygon.size()];
                if ((a.y > y) != (b.y > y)) {
                    xs.push_back(a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y));
                }
            }
        }
        std::ranges::sort(xs);
        for (std::size_t i = 0; i + 1 < xs.size(); ++i) {
            consider({0.5 * (xs[i] + xs[i + 1]), y});
        }
    }
    if (!best) {
        return profileCentroid(profile);
    }
    // Afinado: se busca alrededor del mejor con un paso cada vez menor.
    double step = (maxY - minY + maxX - minX) / (2.0 * kRows);
    for (int round = 0; round < 12; ++round) {
        const Vec2 center = *best;
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                consider({center.x + dx * step, center.y + dy * step});
            }
        }
        step *= 0.6;
    }
    return *best;
}

std::size_t geometryFingerprint(const Sketch& sketch)
{
    std::size_t seed = sketch.entities().size();
    const auto mix = [&](std::size_t value) {
        seed ^= value + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
    };
    const auto number = [&](double v) { mix(std::hash<double>{}(v)); };
    const auto point = [&](const Vec2& p) {
        number(p.x);
        number(p.y);
    };
    const auto ellipse = [&](const Ellipse& e) {
        point(e.center);
        number(e.majorRadius);
        number(e.minorRadius);
        number(e.rotation);
    };
    for (const Entity& e : sketch.entities()) {
        mix(e.id);
        mix(e.construction ? 1 : 0);
        mix(e.geometry.index());
        std::visit(
            [&](const auto& g) {
                using T = std::decay_t<decltype(g)>;
                if constexpr (std::is_same_v<T, Point>) {
                    point(g.position);
                } else if constexpr (std::is_same_v<T, Line>) {
                    point(g.start);
                    point(g.end);
                } else if constexpr (std::is_same_v<T, Circle>) {
                    point(g.center);
                    number(g.radius);
                } else if constexpr (std::is_same_v<T, Arc>) {
                    point(g.center);
                    number(g.radius);
                    number(g.startAngle);
                    number(g.endAngle);
                } else if constexpr (std::is_same_v<T, Ellipse>) {
                    ellipse(g);
                } else if constexpr (std::is_same_v<T, EllipseArc>) {
                    ellipse(g.ellipse);
                    number(g.startParam);
                    number(g.endParam);
                } else if constexpr (std::is_same_v<T, BSpline>) {
                    for (const Vec2& pole : g.poles) {
                        point(pole);
                    }
                    for (double w : g.weights) {
                        number(w);
                    }
                    mix(std::size_t(g.degree));
                }
            },
            e.geometry);
    }
    return seed;
}

} // namespace nuf::sketch
