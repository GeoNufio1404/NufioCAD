#pragma once

// Ayudantes internos de la edición de bocetos (recortar, partir, extender): los comparten Edit.cpp y EditCurves.cpp.
// No es API pública.

#include <nuf/sketch/Edit.hpp>

#include <nuf/sketch/Pick.hpp>
#include <nuf/sketch/Solver.hpp>
#include <nuf/sketch/Tools.hpp>

#include "Curves2d.hpp"

#include <algorithm>
#include <cmath>
#include <deque>
#include <functional>
#include <map>
#include <numbers>
#include <set>

namespace nuf::sketch::editing {

using namespace detail;

inline constexpr double kPi = std::numbers::pi;
inline constexpr double kTwoPi = 2.0 * kPi;
inline constexpr double kEps = 1e-9;      // parámetros
inline constexpr double kOnCurve = 1e-7;  // distancias (mm)

inline Vec2 add(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 sub(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 mul(double k, Vec2 v) { return {k * v.x, k * v.y}; }
inline double dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline double cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }
inline double dist(Vec2 a, Vec2 b) { return std::hypot(b.x - a.x, b.y - a.y); }
inline Vec2 unit(Vec2 v)
{
    const double len = std::hypot(v.x, v.y);
    return len > 0.0 ? mul(1.0 / len, v) : Vec2{1.0, 0.0};
}
inline Vec2 lerp(Vec2 a, Vec2 b, double t) { return add(a, mul(t, sub(b, a))); }

inline double ccw(double from, double to)
{
    const double d = std::fmod(to - from, kTwoPi);
    return d < 0.0 ? d + kTwoPi : d;
}

inline double sweepOf(const Arc& a)
{
    double s = a.endAngle - a.startAngle;
    while (s <= 0.0) {
        s += kTwoPi;
    }
    return s;
}

inline bool isSplittable(const Entity& e)
{
    return !e.reference
           && (std::holds_alternative<Line>(e.geometry) || std::holds_alternative<Arc>(e.geometry)
               || std::holds_alternative<Circle>(e.geometry));
}

// Parámetro de p sobre la curva: t ∈ [0, 1] en una línea; desplazamiento
// angular desde el inicio en un arco; ángulo absoluto en [0, 2π) en un círculo.
inline double paramOf(const Entity& e, Vec2 p)
{
    if (const auto* l = std::get_if<Line>(&e.geometry)) {
        const Vec2 d = sub(l->end, l->start);
        return dot(sub(p, l->start), d) / dot(d, d);
    }
    if (const auto* a = std::get_if<Arc>(&e.geometry)) {
        return ccw(a->startAngle, std::atan2(p.y - a->center.y, p.x - a->center.x));
    }
    const auto& c = std::get<Circle>(e.geometry);
    return ccw(0.0, std::atan2(p.y - c.center.y, p.x - c.center.x));
}

// Extremo final del rango de parámetros (1 en líneas, barrido en arcos).
inline double paramEnd(const Entity& e)
{
    if (std::holds_alternative<Line>(e.geometry)) {
        return 1.0;
    }
    if (const auto* a = std::get_if<Arc>(&e.geometry)) {
        return sweepOf(*a);
    }
    return kTwoPi;
}

// Elipses, arcos de elipse y splines: no tienen intersección exacta con rectas y circunferencias, así que se cortan
// sobre su polilínea (muy fina). El punto queda en la curva de verdad gracias a la restricción «punto sobre objeto».
inline bool isPolylineCurve(const Entity& o)
{
    return !o.reference
           && (std::holds_alternative<Ellipse>(o.geometry) || std::holds_alternative<EllipseArc>(o.geometry)
               || std::holds_alternative<BSpline>(o.geometry));
}

inline std::vector<Vec2> polylineIntersections(const Curve& probe, const Entity& o)
{
    std::vector<Vec2> hits;
    const std::vector<Vec2> points = polyline(o.geometry);
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        Curve segment;
        segment.isLine = true;
        segment.a = points[i];
        segment.b = points[i + 1];
        for (const Vec2& p : intersections(probe, segment)) {
            hits.push_back(p);
        }
    }
    return hits;
}

// Un corte: dónde y qué lo produce (un punto apoyado o el cruce con otra curva).
struct Cut {
    double param = 0.0;
    EntityId cutter = 0;
    Ref point;
};

inline std::vector<Cut> findCuts(const Sketch& sketch, const Entity& e)
{
    const bool closed = std::holds_alternative<Circle>(e.geometry);
    const double end = paramEnd(e);
    std::vector<Cut> cuts;
    const auto add = [&](double t, EntityId cutter, Ref point) {
        if (!closed && (t <= kEps || t >= end - kEps)) {
            return;  // en los extremos no se corta
        }
        cuts.push_back({t, cutter, point});
    };
    for (const Entity& o : sketch.entities()) {
        if (o.id == e.id || o.reference) {
            continue;
        }
        // Puntos de otras entidades apoyados en la curva.
        for (Part part : {Part::Whole, Part::Start, Part::End, Part::Center}) {
            const auto p = sketch.point({o.id, part});
            if (p && distanceToCurve(e, *p) < kOnCurve) {
                add(paramOf(e, *p), 0, {o.id, part});
            }
        }
        if (isSimpleCurve(o)) {
            for (const Vec2& p : intersections(curveOf(e), curveOf(o))) {
                add(paramOf(e, p), o.id, {});
            }
        } else if (isPolylineCurve(o)) {
            for (const Vec2& p : polylineIntersections(curveOf(e), o)) {
                add(paramOf(e, p), o.id, {});
            }
        }
    }
    // Ordenados y sin repetir (un punto apoyado gana al cruce en el mismo sitio).
    std::ranges::sort(cuts, [](const Cut& a, const Cut& b) {
        return a.param < b.param || (std::abs(a.param - b.param) <= kEps && !a.point.empty() && b.point.empty());
    });
    std::vector<Cut> unique;
    for (const Cut& c : cuts) {
        if (unique.empty() || c.param - unique.back().param > kEps) {
            unique.push_back(c);
        }
    }
    return unique;
}

// Une el extremo nuevo de un tramo con lo que produjo el corte.
inline void attachCut(Sketch& sketch, Ref endpoint, const Cut& cut)
{
    const Constraint c = !cut.point.empty() ? Constraint::coincident(endpoint, cut.point)
                                            : Constraint::pointOnObject(endpoint, cut.cutter);
    if (sketch.canAdd(c)) {
        sketch.addConstraint(c);
    }
}

// Restricciones que dejan de tener sentido si cambia la longitud de la curva
// (cotas de longitud, igualdad de longitudes, punto medio).
inline bool dependsOnLength(const Sketch& sketch, const Constraint& c, EntityId id)
{
    const Entity* e = sketch.entity(id);
    const bool line = e && std::holds_alternative<Line>(e->geometry);
    if (!line) {
        return false;
    }
    const bool onWhole = c.first == Ref::of(id) || c.second == Ref::of(id);
    switch (c.type) {
    case ConstraintType::Distance:
    case ConstraintType::DistanceX:
    case ConstraintType::DistanceY:
        return c.first == Ref::of(id) && c.second.empty();
    case ConstraintType::Equal:
    case ConstraintType::Midpoint:
        return onWhole;
    default:
        return false;
    }
}

inline void removeWhere(Sketch& sketch, auto&& predicate)
{
    std::vector<ConstraintId> doomed;
    for (const Constraint& c : sketch.constraints()) {
        if (predicate(c)) {
            doomed.push_back(c.id);
        }
    }
    for (ConstraintId id : doomed) {
        sketch.removeConstraint(id);
    }
}

inline bool refersTo(const Constraint& c, Ref r)
{
    return c.first == r || c.second == r || c.third == r;
}

// Divide la curva en los parámetros dados (interiores, ordenados). La
// entidad original pasa a ser el primer tramo; devuelve todos los tramos.
// joined: los tramos siguen unidos (partir); si no, se dejan sueltos para que
// quien llama quite alguno (recortar).
inline std::vector<EntityId> split(Sketch& sketch, EntityId id, const std::vector<double>& params, bool joined)
{
    const Entity original = *sketch.entity(id);
    std::vector<Geometry> pieces;
    std::vector<std::pair<double, double>> ranges;  // rango de parámetros de cada tramo

    if (const auto* l = std::get_if<Line>(&original.geometry)) {
        std::vector<double> t{0.0};
        t.insert(t.end(), params.begin(), params.end());
        t.push_back(1.0);
        for (std::size_t i = 0; i + 1 < t.size(); ++i) {
            pieces.push_back(Line{lerp(l->start, l->end, t[i]), lerp(l->start, l->end, t[i + 1])});
            ranges.push_back({t[i], t[i + 1]});
        }
    } else if (const auto* a = std::get_if<Arc>(&original.geometry)) {
        std::vector<double> t{0.0};
        t.insert(t.end(), params.begin(), params.end());
        t.push_back(sweepOf(*a));
        for (std::size_t i = 0; i + 1 < t.size(); ++i) {
            pieces.push_back(Arc{a->center, a->radius, a->startAngle + t[i], a->startAngle + t[i + 1]});
            ranges.push_back({t[i], t[i + 1]});
        }
    } else {
        const auto& c = std::get<Circle>(original.geometry);
        for (std::size_t i = 0; i < params.size(); ++i) {
            const double from = params[i];
            const double to = i + 1 < params.size() ? params[i + 1] : params.front() + kTwoPi;
            pieces.push_back(Arc{c.center, c.radius, from, to});
            ranges.push_back({from, to});
        }
    }

    std::vector<EntityId> ids{id};
    sketch.entity(id)->geometry = pieces.front();
    for (std::size_t i = 1; i < pieces.size(); ++i) {
        ids.push_back(sketch.addGeometry(pieces[i], original.construction));
        sketch.entity(ids.back())->locked = original.locked;
    }

    // Tramo que contiene un parámetro (para los puntos apoyados en la curva).
    const auto pieceAt = [&](double t) {
        for (std::size_t i = 0; i < ranges.size(); ++i) {
            const auto [from, to] = ranges[i];
            const double u = (t < from - kEps) ? t + kTwoPi : t;  // círculo: vuelta
            if (u >= from - kEps && u <= to + kEps) {
                return ids[i];
            }
        }
        return ids.front();
    };

    // Reparto de las restricciones de la curva original.
    removeWhere(sketch, [&](const Constraint& c) { return dependsOnLength(sketch, c, id); });
    for (const Constraint& c : std::vector<Constraint>(sketch.constraints())) {
        Constraint* k = sketch.constraint(c.id);
        for (Ref* r : {&k->first, &k->second, &k->third}) {
            if (r->entity == id && r->part == Part::End) {
                r->entity = ids.back();  // el final es el del último tramo
            }
        }
        if (k->type == ConstraintType::PointOnObject && k->second == Ref::of(id)) {
            if (const auto p = sketch.point(k->first)) {
                k->second.entity = pieceAt(paramOf(original, *p));
            }
        }
    }

    // Uniones entre tramos, sin restricciones redundantes.
    const bool isLine = std::holds_alternative<Line>(original.geometry);
    const bool isCircle = std::holds_alternative<Circle>(original.geometry);
    for (std::size_t i = 1; i < ids.size(); ++i) {
        if (joined) {
            sketch.addConstraint(Constraint::coincident(Ref::end(ids[i - 1]), Ref::start(ids[i])));
            if (isLine) {
                sketch.addConstraint(Constraint::parallel(ids.front(), ids[i]));  // unidos + paralelos = alineados
            } else if (isCircle) {
                sketch.addConstraint(Constraint::equal(ids.front(), ids[i]));
            } else {
                sketch.addConstraint(Constraint::concentric(ids.front(), ids[i]));
            }
        }
    }
    if (joined && isCircle) {
        sketch.addConstraint(Constraint::coincident(Ref::end(ids.back()), Ref::start(ids.front())));
    }
    return ids;
}

// Une dos tramos sueltos de la misma curva para que sigan alineados.
inline void keepAligned(Sketch& sketch, EntityId a, EntityId b)
{
    if (std::holds_alternative<Line>(sketch.entity(a)->geometry)) {
        sketch.addConstraint(Constraint::collinear(a, b));
    } else {
        sketch.addConstraint(Constraint::concentric(a, b));
        sketch.addConstraint(Constraint::equal(a, b));
    }
}

// Acorta una línea o un arco por un extremo hasta el parámetro t.
inline void cutEnd(Sketch& sketch, EntityId id, Part which, double t)
{
    Entity& e = *sketch.entity(id);
    const Entity before = e;
    if (auto* l = std::get_if<Line>(&e.geometry)) {
        const Vec2 p = lerp(l->start, l->end, t);
        (which == Part::Start ? l->start : l->end) = p;
    } else if (auto* a = std::get_if<Arc>(&e.geometry)) {
        if (which == Part::Start) {
            a->startAngle += t;
        } else {
            a->endAngle = a->startAngle + t;
        }
    }
    // Lo que se apoyaba en el extremo que se va o en el tramo eliminado.
    removeWhere(sketch, [&](const Constraint& c) {
        if (refersTo(c, {id, which}) || dependsOnLength(sketch, c, id)) {
            return true;
        }
        if (c.type == ConstraintType::PointOnObject && c.second == Ref::of(id)) {
            const auto p = sketch.point(c.first);
            if (!p) {
                return false;
            }
            const double u = paramOf(before, *p);
            return which == Part::Start ? u < t - kEps : u > t + kEps;
        }
        return false;
    });
}


// Definidos en EditCurves.cpp (elipses y splines).
const Ellipse* ellipseOf(const Entity& e);
bool trimEllipse(Sketch& sketch, EntityId id, Vec2 click);
bool trimSpline(Sketch& sketch, EntityId id, Vec2 click);
bool extendSpline(Sketch& sketch, EntityId id, Vec2 click);
bool extendEllipseArc(Sketch& sketch, EntityId id, Vec2 click);

} // namespace nuf::sketch::editing
