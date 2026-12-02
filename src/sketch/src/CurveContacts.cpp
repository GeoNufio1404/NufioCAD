#include "CurveContacts.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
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

// Parámetro del punto de la curva más cercano a p, buscando cerca de u0
// (Gauss-Newton).
double footOn(const Curve& c, Vec2 p, double u0)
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
    return u;
}

double distanceTo(const Curve& c, Vec2 p, double u0) { return distance(c.at(footOn(c, p, u0)), p); }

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

// Seno del ángulo entre las dos curvas en t (de la primera) y en el punto de
// la segunda más cercano (u, que se devuelve).
double crossing(const Curve& a, const Curve& b, double t, double& u)
{
    u = footOn(b, a.at(t), u);
    const Vec2 da = derivatives(a.geometry, a.clamp(t)).first;
    const Vec2 db = derivatives(b.geometry, b.clamp(u)).first;
    const double la = std::hypot(da.x, da.y);
    const double lb = std::hypot(db.x, db.y);
    return la > 0.0 && lb > 0.0 ? (da.x * db.y - da.y * db.x) / (la * lb) : 0.0;
}

// Entre los dos puntos más alejados del grupo, donde las curvas van
// paralelas (el centro de un solape mínimo o el punto de una tangencia).
Root parallelBetween(const Curve& a, const Curve& b, const std::vector<Root>& roots,
                     const std::vector<std::size_t>& group)
{
    // El grupo va en orden a lo largo de la primera curva: con muchos puntos
    // (curvas encimadas en un tramo) bastan el primero y el último.
    std::size_t x = group.front();
    std::size_t y = group.back();
    double widest = group.size() > 64 ? 1e300 : -1.0;
    for (const std::size_t i : group) {
        if (widest > 1e299) {
            break;
        }
        for (const std::size_t j : group) {
            const double d = distance(a.at(roots[i].t), a.at(roots[j].t));
            if (d > widest) {
                widest = d;
                x = i;
                y = j;
            }
        }
    }
    const Root& from = roots[x];
    const Root& to = roots[y];
    constexpr int kSamples = 32;
    std::vector<double> sines(kSamples + 1);
    std::vector<double> us(kSamples + 1);
    int best = 0;
    for (int k = 0; k <= kSamples; ++k) {
        const double w = double(k) / kSamples;
        us[std::size_t(k)] = between(b, from.u, to.u, w);
        sines[std::size_t(k)] = crossing(a, b, between(a, from.t, to.t, w), us[std::size_t(k)]);
        if (std::abs(sines[std::size_t(k)]) < std::abs(sines[std::size_t(best)])) {
            best = k;
        }
    }
    // Sin cambio de signo no van paralelas en ningún punto: es un cruce
    // cerrado (el tramo a ≤ tolerancia a sus lados) y el contacto es el cruce,
    // el punto del grupo donde las curvas están más juntas.
    if (std::ranges::all_of(sines, [&](double s) { return (s > 0.0) == (sines.front() > 0.0); })) {
        return roots[*std::ranges::min_element(group, {}, [&](std::size_t i) { return roots[i].gap; })];
    }
    // Afina por bisección donde el seno cambia de signo junto a la muestra.
    double lo = double(best) / kSamples;
    double hi = lo;
    double uLo = us[std::size_t(best)];
    double sLo = sines[std::size_t(best)];
    if (best > 0 && (sines[std::size_t(best) - 1] > 0.0) != (sLo > 0.0)) {
        hi = lo;
        lo = double(best - 1) / kSamples;
        uLo = us[std::size_t(best) - 1];
        sLo = sines[std::size_t(best) - 1];
    } else if (best < kSamples && (sines[std::size_t(best) + 1] > 0.0) != (sLo > 0.0)) {
        hi = double(best + 1) / kSamples;
    }
    double u = uLo;
    for (int it = 0; it < 50 && hi > lo; ++it) {
        const double mid = (lo + hi) / 2.0;
        double um = u;
        const double sm = crossing(a, b, between(a, from.t, to.t, mid), um);
        if ((sm > 0.0) == (sLo > 0.0)) {
            lo = mid;
            u = um;
            sLo = sm;
        } else {
            hi = mid;
        }
    }
    const double w = (lo + hi) / 2.0;
    const double t = between(a, from.t, to.t, w);
    double uw = u;
    crossing(a, b, t, uw);
    return {t, uw, distance(a.at(t), b.at(uw))};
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

    // Semillas por subdivisión: una pareja de trozos (de parámetro) de las dos
    // curvas se descarta si sus cuerdas quedan más lejos que lo que las curvas
    // se apartan de ellas (flecha) más la tolerancia; si no, se parte el trozo
    // más curvo en dos, hasta que los dos son rectos a la tolerancia. Solo
    // ahí se afina un punto común sobre las curvas exactas. Así dos curvas que
    // van casi juntas (a más de la tolerancia) se descartan en pocos niveles
    // en vez de afinar en cada pareja de tramos, y un trozo junto a un punto
    // ya encontrado no se vuelve a afinar.
    struct Piece {
        double t0, t1;  // parámetros
        Vec2 p0, p1;    // extremos
        double sag;     // cuánto se aparta la curva de la cuerda (con margen)
    };
    // «coarse»: solo el punto medio (la flecha de los tramos de las polilíneas,
    // del primer nivel, que son muchos y casi todos se descartan por su caja).
    const auto pieceOf = [](const Curve& c, double t0, double t1, Vec2 p0, Vec2 p1, bool coarse = false) {
        double worst = 0.0;
        for (const double w : {0.25, 0.5, 0.75}) {
            if (coarse && w != 0.5) {
                continue;
            }
            const Vec2 m = c.at(t0 + w * (t1 - t0));
            const Vec2 onChord{p0.x + w * (p1.x - p0.x), p0.y + w * (p1.y - p0.y)};
            worst = std::max(worst, distance(m, onChord));
        }
        return Piece{t0, t1, p0, p1, 2.0 * worst};
    };
    std::vector<Root> roots;
    // Cada punto ya encontrado, con el radio de la zona que no hace falta
    // volver a afinar.
    std::vector<std::pair<Vec2, double>> found;
    // Tope de trabajo por pareja de curvas: solo se alcanza con curvas
    // encimadas a lo largo de un tramo (en las que no hay cruces que buscar).
    constexpr int kMaxLeaves = 4096;
    int leaves = 0;
    const std::function<void(const Piece&, const Piece&, int)> explore = [&](const Piece& pa, const Piece& pb,
                                                                            int depth) {
        if (leaves >= kMaxLeaves || segmentDistance(pa.p0, pa.p1, pb.p0, pb.p1) > pa.sag + pb.sag + tolerance) {
            return;
        }
        // Una recta (sin flecha, no se parte nunca por curvada) mucho más larga
        // que el trozo de la otra curva se parte por su longitud: si no, el
        // alcance del punto que se encuentra (un cuarto de los trozos) cubriría
        // toda la recta y taparía los demás cruces (una recta que atraviesa un
        // círculo pequeño lo cortaría solo por un lado).
        const double lengthA = distance(pa.p0, pa.p1);
        const double lengthB = distance(pb.p0, pb.p1);
        const bool flat = pa.sag <= tolerance && pb.sag <= tolerance;
        const bool unbalanced = flat && depth < 40 && (lengthA > 1.5 * lengthB + tolerance || lengthB > 1.5 * lengthA + tolerance);
        // Un cruce limpio: las cuerdas se cortan formando un ángulo ancho y las
        // dos curvas se apartan de ellas mucho menos que lo que miden, así que
        // hay un solo punto común y se afina ya desde ahí (sin partir hasta que
        // los trozos sean rectos a la tolerancia).
        bool transversal = false;
        if (!flat && lengthA > 0.0 && lengthB > 0.0) {
            const double sine = std::abs((pa.p1.x - pa.p0.x) * (pb.p1.y - pb.p0.y) - (pa.p1.y - pa.p0.y) * (pb.p1.x - pb.p0.x))
                                / (lengthA * lengthB);
            transversal = sine >= 0.25 && std::max(pa.sag, pb.sag) <= 0.1 * std::min(lengthA, lengthB) * sine
                          && segmentDistance(pa.p0, pa.p1, pb.p0, pb.p1) <= 1e-9 * (lengthA + lengthB);
        }
        if ((flat && !unbalanced) || transversal || depth >= 40) {
            ++leaves;
            double sp = 0.0;
            double tp = 0.0;
            closestOnSegments(pa.p0, pa.p1, pb.p0, pb.p1, sp, tp);
            const Vec2 near{pa.p0.x + sp * (pa.p1.x - pa.p0.x), pa.p0.y + sp * (pa.p1.y - pa.p0.y)};
            if (std::ranges::any_of(found, [&](const auto& f) { return distance(f.first, near) <= f.second; })) {
                return;
            }
            const Root root = refine(a, b, pa.t0 + sp * (pa.t1 - pa.t0), pb.t0 + tp * (pb.t1 - pb.t0));
            const Vec2 at = a.at(root.t);
            if (root.gap <= tolerance
                && std::ranges::none_of(found, [&](const auto& f) { return distance(f.first, at) <= f.second; })) {
                // Un cuarto del trozo más corto: dos cruces distintos más
                // cercanos no existen sin que la región entre ellos sea más
                // fina que la tolerancia (y entonces son el mismo contacto).
                // Con el más largo, una recta cubriría los demás cruces.
                const double reach = 0.25 * std::min(lengthA, lengthB) + tolerance;
                found.emplace_back(at, reach);
                const auto keep = [&](const Root& r) {
                    const Vec2 p = a.at(r.t);
                    if (std::ranges::none_of(roots, [&](const Root& known) { return distance(a.at(known.t), p) <= tolerance; })) {
                        roots.push_back(r);
                    }
                };
                keep(root);
                // Si las curvas siguen juntas (≤ tolerancia) a los lados del
                // punto (una tangencia, un solape o un cruce muy cerrado), es
                // el mismo contacto: se recorre ese tramo a pasos que se doblan
                // (hasta 8 hojas) o se parten, se guardan sus extremos (con
                // ellos, el contacto queda donde las curvas van paralelas) y
                // sus hojas ya no se afinan una a una. Más allá, mientras
                // sigan a menos de 4 tolerancias, una hoja (las que se afinan
                // están a menos de 3) volvería a caer en este tramo: también
                // se salta.
                const double leaf = std::max(std::abs(pa.t1 - pa.t0), 1e-12);
                // «sameSide»: sin atravesar a la otra curva. Un cruce (la recta
                // que corta la punta de un círculo en dos puntos muy juntos) no
                // es una tangencia: el tramo que sigue después del cruce tiene
                // su propio punto y no se salta.
                const auto walk = [&](double dir, double limit, double finest, bool sameSide, double& t, double& u,
                                      Vec2& last) {
                    double step = leaf;
                    double side = 0.0;
                    for (int guard = 0; step >= finest && guard < 256; ++guard) {
                        double next = t + dir * step;
                        if (!a.closed) {
                            next = std::clamp(next, a.range.from, a.range.to);
                        } else if (std::abs(next - root.t) >= 0.5 * (a.range.to - a.range.from)) {
                            break;
                        }
                        if (next == t) {
                            break;
                        }
                        const Vec2 p = a.at(next);
                        const double v = footOn(b, p, u);
                        const Vec2 q = b.at(v);
                        bool crosses = false;
                        if (sameSide && distance(p, q) > 0.01 * tolerance) {
                            const Vec2 db = b.derivative(v);
                            const double s = db.x * (p.y - q.y) - db.y * (p.x - q.x);
                            crosses = side != 0.0 && (s > 0.0) != (side > 0.0);
                            if (side == 0.0) {
                                side = s;
                            }
                        }
                        if (distance(p, q) <= limit && !crosses) {
                            if (sameSide) {
                                // Solo el tramo recorrido (de «last» a «p»), no
                                // más allá: ahí puede haber un cruce.
                                found.emplace_back(Vec2{0.5 * (p.x + last.x), 0.5 * (p.y + last.y)},
                                                   0.5 * distance(p, last) + tolerance);
                            } else {
                                found.emplace_back(p, 0.5 * distance(p, last) + reach);
                            }
                            last = p;
                            t = next;
                            u = v;
                            step = std::min(2.0 * step, 8.0 * leaf);
                        } else {
                            step *= 0.5;
                        }
                    }
                };
                for (const double dir : {-1.0, 1.0}) {
                    if (transversal) {
                        break;
                    }
                    double t = root.t;
                    double u = root.u;
                    Vec2 last = at;
                    walk(dir, tolerance, leaf / 64.0, false, t, u, last);
                    if (t != root.t) {
                        keep(Root{t, u, distance(a.at(t), b.at(u))});
                    }
                    walk(dir, 4.0 * tolerance, 0.5 * leaf, true, t, u, last);
                }
            }
            return;
        }
        const auto split = [&](const Curve& c, const Piece& p, auto&& visit) {
            const double tm = (p.t0 + p.t1) / 2.0;
            const Vec2 pm = c.at(tm);
            visit(pieceOf(c, p.t0, tm, p.p0, pm));
            visit(pieceOf(c, tm, p.t1, pm, p.p1));
        };
        if (unbalanced ? lengthA >= lengthB : pa.sag >= pb.sag) {
            split(a, pa, [&](const Piece& half) { explore(half, pb, depth + 1); });
        } else {
            split(b, pb, [&](const Piece& half) { explore(pa, half, depth + 1); });
        }
    };
    // Primer nivel: los tramos de las polilíneas (con su caja, para descartar
    // rápido las parejas lejanas).
    std::vector<Piece> piecesB;
    piecesB.reserve(b.points.size());
    for (std::size_t j = 0; j + 1 < b.points.size(); ++j) {
        piecesB.push_back(pieceOf(b, b.param(double(j)), b.param(double(j) + 1.0), b.points[j], b.points[j + 1], true));
    }
    for (std::size_t i = 0; i + 1 < a.points.size(); ++i) {
        const Piece pa = pieceOf(a, a.param(double(i)), a.param(double(i) + 1.0), a.points[i], a.points[i + 1], true);
        for (const Piece& pb : piecesB) {
            const double reach = pa.sag + pb.sag + tolerance;
            if (std::min(pa.p0.x, pa.p1.x) - reach > std::max(pb.p0.x, pb.p1.x)
                || std::min(pb.p0.x, pb.p1.x) - reach > std::max(pa.p0.x, pa.p1.x)
                || std::min(pa.p0.y, pa.p1.y) - reach > std::max(pb.p0.y, pb.p1.y)
                || std::min(pb.p0.y, pb.p1.y) - reach > std::max(pa.p0.y, pa.p1.y)) {
                continue;
            }
            explore(pa, pb, 0);
        }
    }

    // Un mismo contacto: a menos de la tolerancia, o con las curvas juntas
    // (≤ tolerancia) entre los dos (la región entre ellas sería más fina).
    // Solo se comparan puntos seguidos a lo largo de la primera curva: si las
    // curvas van juntas entre dos, también lo hacen con los de en medio.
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
    std::ranges::sort(roots, {}, [&](const Root& r) { return a.position(r.t); });
    std::vector<std::vector<std::size_t>> members;
    for (std::size_t k = 0; k < roots.size(); ++k) {
        if (members.empty() || !same(roots[members.back().back()], roots[k])) {
            members.emplace_back();
        }
        members.back().push_back(k);
    }
    if (a.closed && members.size() > 1 && same(roots[members.back().back()], roots[members.front().front()])) {
        members.front().insert(members.front().begin(), members.back().begin(), members.back().end());
        members.pop_back();
    }
    // De cada grupo, un punto: el único, o (si son varios: un solape o una
    // tangencia que el afinado dio en dos puntos) donde las curvas van
    // paralelas entre los dos más alejados.
    std::vector<Contact> result;
    for (const auto& member : members) {
        Root r = roots[member.front()];
        if (member.size() > 1) {
            r = parallelBetween(a, b, roots, member);
        }
        result.push_back({a.at(r.t), b.at(r.u), a.position(r.t), b.position(r.u)});
    }
    return result;
}

bool liesOn(const Geometry& inner, const Geometry& outer, double tolerance)
{
    const Curve a(inner);
    const Curve b(outer);
    if (a.range.segments <= 0 || b.range.segments <= 0) {
        return false;
    }
    // Cada muestra de «inner» (las de su polilínea y los puntos medios) a
    // menos de la tolerancia de «outer»: se busca el tramo más cercano de la
    // polilínea de «outer» y se afina sobre la curva. Las muestras van en
    // orden, así que primero se mira junto al tramo de la anterior y solo si
    // ahí no está se recorre toda la polilínea.
    const std::size_t count = b.points.size() - 1;
    std::size_t previous = 0;
    const auto onOuter = [&](Vec2 p) {
        const auto nearest = [&](std::size_t from, std::size_t to) {  // tramos [from, to)
            double best = 1e300;
            double bestPosition = 0.0;
            for (std::size_t k = from; k < to; ++k) {
                const std::size_t j = k % count;
                double s = 0.0;
                double t = 0.0;
                closestOnSegments(p, p, b.points[j], b.points[j + 1], s, t);
                const Vec2 q{b.points[j].x + t * (b.points[j + 1].x - b.points[j].x),
                             b.points[j].y + t * (b.points[j + 1].y - b.points[j].y)};
                const double d = distance(p, q);
                if (d < best) {
                    best = d;
                    bestPosition = double(j) + t;
                }
            }
            return bestPosition;
        };
        const std::size_t window = 4;
        const double local = nearest(previous + count - window, previous + count + window + 1);
        if (distanceTo(b, p, b.param(local)) <= tolerance) {
            previous = std::min(count - 1, std::size_t(local));
            return true;
        }
        const double global = nearest(0, count);
        previous = std::min(count - 1, std::size_t(global));
        return distanceTo(b, p, b.param(global)) <= tolerance;
    };
    for (int i = 0; i <= a.range.segments; ++i) {
        if (!onOuter(a.points[std::size_t(i)])) {
            return false;
        }
        if (i < a.range.segments && !onOuter(a.at(a.param(i + 0.5)))) {
            return false;
        }
    }
    return true;
}

Derivatives derivatives(const Geometry& geometry, double t)
{
    if (const auto* l = std::get_if<Line>(&geometry)) {
        return {{l->end.x - l->start.x, l->end.y - l->start.y}, {0.0, 0.0}};
    }
    const auto round = [&](double radius) {
        return Derivatives{{-radius * std::sin(t), radius * std::cos(t)}, {-radius * std::cos(t), -radius * std::sin(t)}};
    };
    if (const auto* c = std::get_if<Circle>(&geometry)) {
        return round(c->radius);
    }
    if (const auto* a = std::get_if<Arc>(&geometry)) {
        return round(a->radius);
    }
    const auto elliptic = [&](const Ellipse& e) {
        const double c = std::cos(e.rotation);
        const double s = std::sin(e.rotation);
        const auto rotate = [&](double x, double y) { return Vec2{x * c - y * s, x * s + y * c}; };
        return Derivatives{rotate(-e.majorRadius * std::sin(t), e.minorRadius * std::cos(t)),
                           rotate(-e.majorRadius * std::cos(t), -e.minorRadius * std::sin(t))};
    };
    if (const auto* e = std::get_if<Ellipse>(&geometry)) {
        return elliptic(*e);
    }
    if (const auto* ea = std::get_if<EllipseArc>(&geometry)) {
        return elliptic(ea->ellipse);
    }
    if (std::holds_alternative<BSpline>(geometry)) {
        // Diferencias con tres puntos dentro de [0, 1] (centradas, o hacia
        // dentro en los extremos).
        constexpr double h = 1e-4;
        const double t0 = std::clamp(t - h, 0.0, 1.0 - 2.0 * h);
        const Vec2 p0 = evaluate(geometry, t0);
        const Vec2 p1 = evaluate(geometry, t0 + h);
        const Vec2 p2 = evaluate(geometry, t0 + 2.0 * h);
        const double w = (t - (t0 + h)) / h;  // -1, 0 o 1: dónde cae t entre los tres
        const Vec2 second{(p0.x - 2.0 * p1.x + p2.x) / (h * h), (p0.y - 2.0 * p1.y + p2.y) / (h * h)};
        const Vec2 central{(p2.x - p0.x) / (2.0 * h), (p2.y - p0.y) / (2.0 * h)};
        return {{central.x + w * h * second.x, central.y + w * h * second.y}, second};
    }
    return {};
}

double areaIntegral(const Geometry& geometry, double t0, double t1, int pieces)
{
    static constexpr double kNodes[5] = {-0.9061798459386640, -0.5384693101056831, 0.0, 0.5384693101056831,
                                         0.9061798459386640};
    static constexpr double kWeights[5] = {0.2369268850561891, 0.4786286704993665, 0.5688888888888889,
                                           0.4786286704993665, 0.2369268850561891};
    if (const auto* l = std::get_if<Line>(&geometry)) {
        // Exacta (la misma suma que el área de un polígono), con los extremos
        // tal cual si es la recta entera.
        const auto at = [&](double t) { return t == 0.0 ? l->start : t == 1.0 ? l->end : evaluate(geometry, t); };
        const Vec2 p = at(t0);
        const Vec2 q = at(t1);
        return 0.5 * (p.x * q.y - q.x * p.y);
    }
    pieces = std::max(1, pieces);
    const double h = (t1 - t0) / pieces;
    double sum = 0.0;
    for (int k = 0; k < pieces; ++k) {
        const double mid = t0 + (k + 0.5) * h;
        for (int n = 0; n < 5; ++n) {
            const double t = mid + kNodes[n] * h / 2.0;
            const Vec2 p = evaluate(geometry, t);
            const Vec2 d = derivatives(geometry, t).first;
            sum += kWeights[n] * (p.x * d.y - p.y * d.x);
        }
    }
    return 0.5 * sum * h / 2.0;
}

double curvature(const Derivatives& d)
{
    const double speed = std::hypot(d.first.x, d.first.y);
    if (speed <= 1e-300) {
        return 0.0;
    }
    return (d.first.x * d.second.y - d.first.y * d.second.x) / (speed * speed * speed);
}

} // namespace nuf::sketch::detail
