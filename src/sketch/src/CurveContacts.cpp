#include "CurveContacts.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>

namespace nuf::sketch::detail {

namespace {

constexpr double kTwoPi = 2.0 * std::numbers::pi;

double distance(Vec2 a, Vec2 b) { return std::hypot(b.x - a.x, b.y - a.y); }

// Un tramo cada 4° como máximo, al menos 8 (arcos de círculo y de elipse).
int arcSegments(double sweep) { return std::max(8, int(std::ceil(sweep / (4.0 * std::numbers::pi / 180.0)))); }

bool periodic(const Geometry& g)
{
    return std::holds_alternative<Circle>(g) || std::holds_alternative<Ellipse>(g);
}

// Una curva con su muestreo: punto, derivada y polilínea por el parámetro.
struct Curve {
    const Geometry& geometry;
    Sampling range;
    bool closed;
    std::vector<Vec2> points;  // polilínea (points[i] en el parámetro de la muestra i)

    explicit Curve(const Geometry& g) : geometry(g), range(sampling(g)), closed(periodic(g))
    {
        points.reserve(std::size_t(range.segments) + 1);
        for (int i = 0; i <= range.segments; ++i) {
            points.push_back(evaluate(g, param(double(i))));
        }
    }
    double step() const { return (range.to - range.from) / range.segments; }
    double param(double position) const { return range.from + (range.to - range.from) * position / range.segments; }
    double position(double t) const
    {
        double p = (t - range.from) / step();
        if (closed) {
            p = std::fmod(p, double(range.segments));
            if (p < 0.0) {
                p += range.segments;
            }
        }
        return p;
    }
    // Las abiertas no pasan de sus extremos; las cerradas dan la vuelta.
    double clamp(double t) const { return closed ? t : std::clamp(t, range.from, range.to); }
    Vec2 at(double t) const { return evaluate(geometry, clamp(t)); }
    Vec2 derivative(double t) const
    {
        const double h = 1e-7 * (range.to - range.from);
        const double a = clamp(t - h);
        const double b = clamp(t + h);
        const Vec2 p = evaluate(geometry, a);
        const Vec2 q = evaluate(geometry, b);
        return {(q.x - p.x) / (b - a), (q.y - p.y) / (b - a)};
    }
    // Lo más que la curva se aparta de su polilínea (flecha de los tramos).
    double deviation() const
    {
        double worst = 0.0;
        for (int i = 0; i < range.segments; ++i) {
            const Vec2 mid = evaluate(geometry, param(i + 0.5));
            const Vec2 a = points[std::size_t(i)];
            const Vec2 b = points[std::size_t(i) + 1];
            worst = std::max(worst, distance(mid, {(a.x + b.x) / 2.0, (a.y + b.y) / 2.0}));
        }
        // Una flecha de un tramo es la de su punto medio salvo en curvas muy
        // retorcidas: margen holgado.
        return 2.0 * worst;
    }
};

// Parámetros de los puntos más cercanos de los segmentos pq y rs (s y t en [0, 1]).
void closestOnSegments(Vec2 p, Vec2 q, Vec2 r, Vec2 s, double& sOut, double& tOut)
{
    const Vec2 d1{q.x - p.x, q.y - p.y};
    const Vec2 d2{s.x - r.x, s.y - r.y};
    const Vec2 w{p.x - r.x, p.y - r.y};
    const double a = d1.x * d1.x + d1.y * d1.y;
    const double e = d2.x * d2.x + d2.y * d2.y;
    const double f = d2.x * w.x + d2.y * w.y;
    double sp = 0.0;
    double tp = 0.0;
    if (a <= 1e-300 && e <= 1e-300) {
        sOut = tOut = 0.0;
        return;
    }
    if (a <= 1e-300) {
        tp = std::clamp(f / e, 0.0, 1.0);
    } else {
        const double c = d1.x * w.x + d1.y * w.y;
        if (e <= 1e-300) {
            sp = std::clamp(-c / a, 0.0, 1.0);
        } else {
            const double b = d1.x * d2.x + d1.y * d2.y;
            const double denom = a * e - b * b;
            sp = denom > 1e-300 ? std::clamp((b * f - c * e) / denom, 0.0, 1.0) : 0.0;
            tp = (b * sp + f) / e;
            if (tp < 0.0) {
                tp = 0.0;
                sp = std::clamp(-c / a, 0.0, 1.0);
            } else if (tp > 1.0) {
                tp = 1.0;
                sp = std::clamp((b - c) / a, 0.0, 1.0);
            }
        }
    }
    sOut = sp;
    tOut = tp;
}

double segmentDistance(Vec2 p, Vec2 q, Vec2 r, Vec2 s)
{
    double a = 0.0;
    double b = 0.0;
    closestOnSegments(p, q, r, s, a, b);
    return distance({p.x + a * (q.x - p.x), p.y + a * (q.y - p.y)}, {r.x + b * (s.x - r.x), r.y + b * (s.y - r.y)});
}

struct Root {
    double t = 0.0;  // parámetro en la primera curva
    double u = 0.0;  // y en la segunda
    double gap = 0.0;  // distancia entre los dos puntos
};

// Punto común más cercano a (t, u): minimiza |A(t) − B(u)| (Levenberg-
// Marquardt). En un cruce converge al cruce exacto (cuadrático); en una
// tangencia, al punto de contacto (más despacio, por eso las iteraciones).
Root refine(const Curve& a, const Curve& b, double t, double u)
{
    const auto residual = [&](double tt, double uu) {
        const Vec2 p = a.at(tt);
        const Vec2 q = b.at(uu);
        return Vec2{p.x - q.x, p.y - q.y};
    };
    Vec2 f = residual(t, u);
    double cost = f.x * f.x + f.y * f.y;
    double lambda = 1e-6;
    for (int it = 0; it < 100 && cost > 0.0; ++it) {
        const Vec2 ja = a.derivative(t);
        const Vec2 jbRaw = b.derivative(u);
        const Vec2 jb{-jbRaw.x, -jbRaw.y};
        const double m00 = ja.x * ja.x + ja.y * ja.y;
        const double m01 = ja.x * jb.x + ja.y * jb.y;
        const double m11 = jb.x * jb.x + jb.y * jb.y;
        const double g0 = ja.x * f.x + ja.y * f.y;
        const double g1 = jb.x * f.x + jb.y * f.y;
        bool improved = false;
        double dt = 0.0;
        double du = 0.0;
        while (lambda < 1e12) {
            const double a00 = m00 * (1.0 + lambda) + 1e-300;
            const double a11 = m11 * (1.0 + lambda) + 1e-300;
            const double det = a00 * a11 - m01 * m01;
            if (det <= 0.0) {
                lambda *= 10.0;
                continue;
            }
            dt = (-g0 * a11 + g1 * m01) / det;
            du = (-g1 * a00 + g0 * m01) / det;
            const double nt = a.clamp(t + dt);
            const double nu = b.clamp(u + du);
            const Vec2 nf = residual(nt, nu);
            const double ncost = nf.x * nf.x + nf.y * nf.y;
            if (ncost < cost) {
                dt = nt - t;
                du = nu - u;
                t = nt;
                u = nu;
                f = nf;
                cost = ncost;
                lambda = std::max(lambda / 10.0, 1e-12);
                improved = true;
                break;
            }
            lambda *= 10.0;
        }
        if (!improved) {
            break;
        }
        if (std::abs(dt) <= 1e-15 * (a.range.to - a.range.from) && std::abs(du) <= 1e-15 * (b.range.to - b.range.from)) {
            break;
        }
    }
    return {t, u, std::sqrt(cost)};
}

// Distancia de p a la curva, buscando cerca del parámetro u0 (Gauss-Newton).
double distanceTo(const Curve& c, Vec2 p, double u0)
{
    double u = u0;
    for (int it = 0; it < 50; ++it) {
        const Vec2 q = c.at(u);
        const Vec2 d = c.derivative(u);
        const double dd = d.x * d.x + d.y * d.y;
        if (dd <= 1e-300) {
            break;
        }
        const double step = -((q.x - p.x) * d.x + (q.y - p.y) * d.y) / dd;
        const double next = c.clamp(u + step);
        if (std::abs(next - u) <= 1e-15 * (c.range.to - c.range.from)) {
            u = next;
            break;
        }
        u = next;
    }
    return distance(c.at(u), p);
}

// Parámetro intermedio entre t0 y t1 (por el camino corto en las cerradas).
double between(const Curve& c, double t0, double t1, double w)
{
    double d = t1 - t0;
    if (c.closed) {
        const double period = c.range.to - c.range.from;
        d = std::fmod(d, period);
        if (d > period / 2.0) {
            d -= period;
        } else if (d < -period / 2.0) {
            d += period;
        }
    }
    return t0 + w * d;
}

} // namespace

Sampling sampling(const Geometry& geometry)
{
    if (std::holds_alternative<Line>(geometry)) {
        return {0.0, 1.0, 1};
    }
    if (std::holds_alternative<Circle>(geometry)) {
        return {0.0, kTwoPi, 90};
    }
    if (const auto* a = std::get_if<Arc>(&geometry)) {
        double end = a->endAngle;
        while (end <= a->startAngle) {
            end += kTwoPi;
        }
        return {a->startAngle, end, arcSegments(end - a->startAngle)};
    }
    if (std::holds_alternative<Ellipse>(geometry)) {
        return {0.0, kTwoPi, 120};
    }
    if (const auto* ea = std::get_if<EllipseArc>(&geometry)) {
        double end = ea->endParam;
        while (end <= ea->startParam) {
            end += kTwoPi;
        }
        return {ea->startParam, end, arcSegments(end - ea->startParam)};
    }
    if (const auto* b = std::get_if<BSpline>(&geometry)) {
        return {0.0, 1.0, std::max(32, 16 * int(b->poles.size()))};
    }
    return {0.0, 0.0, 0};
}

Vec2 evaluate(const Geometry& geometry, double t)
{
    if (const auto* l = std::get_if<Line>(&geometry)) {
        return {l->start.x + t * (l->end.x - l->start.x), l->start.y + t * (l->end.y - l->start.y)};
    }
    if (const auto* c = std::get_if<Circle>(&geometry)) {
        return {c->center.x + c->radius * std::cos(t), c->center.y + c->radius * std::sin(t)};
    }
    if (const auto* a = std::get_if<Arc>(&geometry)) {
        return {a->center.x + a->radius * std::cos(t), a->center.y + a->radius * std::sin(t)};
    }
    if (const auto* e = std::get_if<Ellipse>(&geometry)) {
        return e->pointAt(t);
    }
    if (const auto* ea = std::get_if<EllipseArc>(&geometry)) {
        return ea->ellipse.pointAt(t);
    }
    if (const auto* b = std::get_if<BSpline>(&geometry)) {
        return b->pointAt(t);
    }
    if (const auto* p = std::get_if<Point>(&geometry)) {
        return p->position;
    }
    return {};
}

std::vector<Contact> contacts(const Geometry& first, const Geometry& second, double tolerance)
{
    const Curve a(first);
    const Curve b(second);
    if (a.range.segments <= 0 || b.range.segments <= 0) {
        return {};
    }

    // Semillas: parejas de tramos de las polilíneas que quedan a menos de lo
    // que las curvas se apartan de ellas (más la tolerancia). Ahí puede haber
    // un cruce o un contacto aunque las polilíneas no se corten (dos curvas
    // tangentes: sus polilíneas quedan por dentro y no se tocan).
    const double margin = a.deviation() + b.deviation() + tolerance;
    struct Box {
        double x0, y0, x1, y1;
    };
    const auto boxOf = [&](Vec2 p, Vec2 q) {
        return Box{std::min(p.x, q.x) - margin, std::min(p.y, q.y) - margin, std::max(p.x, q.x) + margin,
                   std::max(p.y, q.y) + margin};
    };
    std::vector<Box> boxesB;
    boxesB.reserve(b.points.size());
    for (std::size_t j = 0; j + 1 < b.points.size(); ++j) {
        boxesB.push_back(boxOf(b.points[j], b.points[j + 1]));
    }

    std::vector<Root> roots;
    for (std::size_t i = 0; i + 1 < a.points.size(); ++i) {
        const Vec2 p = a.points[i];
        const Vec2 q = a.points[i + 1];
        const Box box = boxOf(p, q);
        for (std::size_t j = 0; j < boxesB.size(); ++j) {
            const Box& other = boxesB[j];
            if (box.x1 < other.x0 || other.x1 < box.x0 || box.y1 < other.y0 || other.y1 < box.y0) {
                continue;
            }
            const Vec2 r = b.points[j];
            const Vec2 s = b.points[j + 1];
            if (segmentDistance(p, q, r, s) > margin) {
                continue;
            }
            // Varias semillas por pareja: en un mismo tramo puede haber dos
            // puntos comunes (una recta que corta la punta de un círculo).
            double sp = 0.0;
            double tp = 0.0;
            closestOnSegments(p, q, r, s, sp, tp);
            std::vector<std::pair<double, double>> seeds{{double(i) + sp, double(j) + tp}};
            double s0 = 0.0;
            double t0 = 0.0;
            closestOnSegments(p, p, r, s, s0, t0);
            seeds.emplace_back(double(i), double(j) + t0);
            closestOnSegments(q, q, r, s, s0, t0);
            seeds.emplace_back(double(i) + 1.0, double(j) + t0);
            closestOnSegments(p, q, r, r, s0, t0);
            seeds.emplace_back(double(i) + s0, double(j));
            closestOnSegments(p, q, s, s, s0, t0);
            seeds.emplace_back(double(i) + s0, double(j) + 1.0);
            for (const auto& [pa, pb] : seeds) {
                const Root root = refine(a, b, a.param(pa), b.param(pb));
                const Vec2 at = a.at(root.t);
                if (root.gap <= tolerance && std::ranges::none_of(roots, [&](const Root& known) {
                        return distance(a.at(known.t), at) <= tolerance;
                    })) {
                    roots.push_back(root);
                }
            }
        }
    }

    // Un mismo contacto: a menos de la tolerancia, o con las curvas juntas
    // (≤ tolerancia) entre los dos (la región entre ellas sería más fina).
    const auto same = [&](const Root& x, const Root& y) {
        if (distance(a.at(x.t), a.at(y.t)) <= tolerance) {
            return true;
        }
        for (const double w : {0.25, 0.5, 0.75}) {
            const Vec2 m = a.at(between(a, x.t, y.t, w));
            if (distanceTo(b, m, between(b, x.u, y.u, w)) > tolerance) {
                return false;
            }
        }
        return true;
    };
    std::vector<int> group(roots.size());
    std::iota(group.begin(), group.end(), 0);
    const auto find = [&](int k) {
        while (group[std::size_t(k)] != k) {
            k = group[std::size_t(k)] = group[std::size_t(group[std::size_t(k)])];
        }
        return k;
    };
    for (std::size_t x = 0; x < roots.size(); ++x) {
        for (std::size_t y = x + 1; y < roots.size(); ++y) {
            if (find(int(x)) != find(int(y)) && same(roots[x], roots[y])) {
                group[std::size_t(find(int(y)))] = find(int(x));
            }
        }
    }
    // De cada grupo, el punto donde las curvas están más juntas.
    std::vector<int> best(roots.size(), -1);
    for (std::size_t k = 0; k < roots.size(); ++k) {
        const int g = find(int(k));
        if (best[std::size_t(g)] < 0 || roots[k].gap < roots[std::size_t(best[std::size_t(g)])].gap) {
            best[std::size_t(g)] = int(k);
        }
    }
    std::vector<Contact> result;
    for (std::size_t k = 0; k < roots.size(); ++k) {
        if (find(int(k)) != int(k)) {
            continue;
        }
        const Root& r = roots[std::size_t(best[k])];
        result.push_back({a.at(r.t), b.at(r.u), a.position(r.t), b.position(r.u)});
    }
    return result;
}

} // namespace nuf::sketch::detail
