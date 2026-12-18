// Lectura de transformaciones, longitudes y trazados («path») del SVG.
#include "SvgSupport.hpp"

namespace nuf::sketch::svg {

std::string_view trimView(std::string_view s)
{
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) {
        s.remove_prefix(1);
    }
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
        s.remove_suffix(1);
    }
    return s;
}

std::vector<double> allNumbers(std::string_view text)
{
    Numbers reader(text);
    std::vector<double> out;
    while (const auto v = reader.number()) {
        out.push_back(*v);
    }
    return out;
}

// «translate(10 20) rotate(30)» → una matriz.
Matrix parseTransform(std::string_view text)
{
    Matrix result;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t open = text.find('(', pos);
        if (open == std::string_view::npos) {
            break;
        }
        const std::size_t close = text.find(')', open);
        if (close == std::string_view::npos) {
            break;
        }
        const std::string name(trimView(text.substr(pos, open - pos)));
        const std::vector<double> v = allNumbers(text.substr(open + 1, close - open - 1));
        const auto at = [&](std::size_t i, double fallback) { return i < v.size() ? v[i] : fallback; };
        Matrix m;
        if (name == "translate") {
            m.e = at(0, 0);
            m.f = at(1, 0);
        } else if (name == "scale") {
            m.a = at(0, 1);
            m.d = at(1, at(0, 1));
        } else if (name == "rotate") {
            const double r = at(0, 0) * kPi / 180.0;
            m.a = std::cos(r);
            m.b = std::sin(r);
            m.c = -std::sin(r);
            m.d = std::cos(r);
            if (v.size() >= 3) {
                // Girar alrededor de (cx, cy).
                Matrix toOrigin;
                toOrigin.e = -v[1];
                toOrigin.f = -v[2];
                Matrix back;
                back.e = v[1];
                back.f = v[2];
                m = back * m * toOrigin;
            }
        } else if (name == "skewX") {
            m.c = std::tan(at(0, 0) * kPi / 180.0);
        } else if (name == "skewY") {
            m.b = std::tan(at(0, 0) * kPi / 180.0);
        } else if (name == "matrix" && v.size() >= 6) {
            m = {v[0], v[1], v[2], v[3], v[4], v[5]};
        }
        result = result * m;
        pos = close + 1;
    }
    return result;
}

// Longitud con unidad → milímetros (sin unidad: píxeles de 96 por pulgada).
std::optional<double> lengthMm(std::string_view text)
{
    const std::string_view view = trimView(text);
    double value = 0.0;
    const auto [end, error] = std::from_chars(view.data(), view.data() + view.size(), value);
    if (error != std::errc() || end == view.data()) {
        return std::nullopt;
    }
    const std::string unit(trimView(std::string_view(end, std::size_t(view.data() + view.size() - end))));
    if (unit == "%") {
        return std::nullopt;
    }
    double factor = 25.4 / 96.0;
    if (unit == "mm") {
        factor = 1.0;
    } else if (unit == "cm") {
        factor = 10.0;
    } else if (unit == "in") {
        factor = 25.4;
    } else if (unit == "pt") {
        factor = 25.4 / 72.0;
    } else if (unit == "pc") {
        factor = 25.4 / 6.0;
    }
    return value * factor;
}

// Pasa una curva por una matriz. Si es una semejanza (giro, escala uniforme y, a lo sumo, un espejo) las curvas conservan
// su tipo; si no (escala desigual o inclinación), se convierten en splines que pasan por sus puntos. false si la matriz es
// singular o casi (la curva se pierde y quien llama lo cuenta para avisar).
bool addCurve(std::vector<Geometry>& out, const Geometry& g, const Matrix& m)
{
    const double det = m.determinant();
    if (std::abs(det) < 1e-14) {
        return false;
    }
    const double s = std::sqrt(std::abs(det));
    const bool similarity = std::abs(m.a * m.a + m.b * m.b - s * s) < 1e-9 * s * s && std::abs(m.c * m.c + m.d * m.d - s * s) < 1e-9 * s * s &&
                            std::abs(m.a * m.c + m.b * m.d) < 1e-9 * s * s;
    const double mirror = det < 0.0 ? -1.0 : 1.0;
    const double theta = std::atan2(m.b, m.a);
    const auto wrap = [](double angle) {
        while (angle < 0.0) {
            angle += 2.0 * kPi;
        }
        while (angle >= 2.0 * kPi) {
            angle -= 2.0 * kPi;
        }
        return angle;
    };
    if (std::holds_alternative<Line>(g)) {
        const Line& l = std::get<Line>(g);
        out.push_back(Line{m.apply(l.start), m.apply(l.end)});
        return true;
    }
    if (std::holds_alternative<Point>(g)) {
        out.push_back(Point{m.apply(std::get<Point>(g).position)});
        return true;
    }
    if (std::holds_alternative<BSpline>(g)) {
        BSpline b = std::get<BSpline>(g);
        for (Vec2& pole : b.poles) {
            pole = m.apply(pole);
        }
        out.push_back(std::move(b));
        return true;
    }
    if (similarity) {
        if (const auto* c = std::get_if<Circle>(&g)) {
            out.push_back(Circle{m.apply(c->center), c->radius * s});
        } else if (const auto* a = std::get_if<Arc>(&g)) {
            Arc r{m.apply(a->center), a->radius * s, 0.0, 0.0};
            if (mirror > 0) {
                r.startAngle = wrap(theta + a->startAngle);
                r.endAngle = wrap(theta + a->endAngle);
            } else {
                r.startAngle = wrap(theta - a->endAngle);
                r.endAngle = wrap(theta - a->startAngle);
            }
            out.push_back(r);
        } else if (const auto* e = std::get_if<Ellipse>(&g)) {
            out.push_back(Ellipse{m.apply(e->center), e->majorRadius * s, e->minorRadius * s, theta + mirror * e->rotation});
        } else if (const auto* ea = std::get_if<EllipseArc>(&g)) {
            EllipseArc r;
            r.ellipse = Ellipse{m.apply(ea->ellipse.center), ea->ellipse.majorRadius * s, ea->ellipse.minorRadius * s,
                                theta + mirror * ea->ellipse.rotation};
            if (mirror > 0) {
                r.startParam = ea->startParam;
                r.endParam = ea->endParam;
            } else {
                r.startParam = -ea->endParam;
                r.endParam = -ea->startParam;
            }
            out.push_back(r);
        }
        return true;
    }
    // Sin semejanza: una spline por los puntos de la curva ya transformados (o la elipse entera cerrada).
    std::vector<Vec2> points = polyline(g);
    for (Vec2& p : points) {
        p = m.apply(p);
    }
    if (points.size() >= 3) {
        out.push_back(interpolatingSpline(points));
    }
    return true;
}

// --- Trazados (path) ---------------------------------------------------------------------------------------

struct Pen {
    Vec2 at;
    Vec2 start;
    std::optional<Vec2> lastCubicControl;
    std::optional<Vec2> lastQuadControl;
};

void bezier(std::vector<Geometry>& out, const std::vector<Vec2>& poles, int degree)
{
    BSpline spline;
    spline.poles = poles;
    spline.weights.assign(poles.size(), 1.0);
    spline.degree = degree;
    out.push_back(std::move(spline));
}

bool nearly(Vec2 a, Vec2 b)
{
    return std::hypot(a.x - b.x, a.y - b.y) < 1e-9;
}

// Arco SVG con extremo (apéndice F.6 de la especificación): centro, radios y ángulos; arco circular o de elipse.
void svgArc(std::vector<Geometry>& out, Vec2 from, Vec2 to, double rx, double ry, double phiDeg, bool large, bool sweep)
{
    if (nearly(from, to)) {
        return;
    }
    rx = std::abs(rx);
    ry = std::abs(ry);
    if (rx < 1e-12 || ry < 1e-12) {
        out.push_back(Line{from, to});
        return;
    }
    const double phi = phiDeg * kPi / 180.0;
    const double cp = std::cos(phi), sp = std::sin(phi);
    const double dx = (from.x - to.x) / 2.0, dy = (from.y - to.y) / 2.0;
    const double x1 = cp * dx + sp * dy;
    const double y1 = -sp * dx + cp * dy;
    const double lambda = x1 * x1 / (rx * rx) + y1 * y1 / (ry * ry);
    if (lambda > 1.0) {
        rx *= std::sqrt(lambda);
        ry *= std::sqrt(lambda);
    }
    const double num = rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1;
    const double den = rx * rx * y1 * y1 + ry * ry * x1 * x1;
    double coef = den > 0.0 ? std::sqrt(std::max(0.0, num / den)) : 0.0;
    if (large == sweep) {
        coef = -coef;
    }
    const double cxp = coef * rx * y1 / ry;
    const double cyp = -coef * ry * x1 / rx;
    const Vec2 center{cp * cxp - sp * cyp + (from.x + to.x) / 2.0, sp * cxp + cp * cyp + (from.y + to.y) / 2.0};
    const auto angle = [](double ux, double uy, double vx, double vy) {
        const double dot = ux * vx + uy * vy;
        const double len = std::hypot(ux, uy) * std::hypot(vx, vy);
        double a = std::acos(std::clamp(dot / len, -1.0, 1.0));
        if (ux * vy - uy * vx < 0.0) {
            a = -a;
        }
        return a;
    };
    const double theta1 = angle(1.0, 0.0, (x1 - cxp) / rx, (y1 - cyp) / ry);
    double delta = angle((x1 - cxp) / rx, (y1 - cyp) / ry, (-x1 - cxp) / rx, (-y1 - cyp) / ry);
    if (!sweep && delta > 0.0) {
        delta -= 2.0 * kPi;
    } else if (sweep && delta < 0.0) {
        delta += 2.0 * kPi;
    }
    const double begin = delta >= 0.0 ? theta1 : theta1 + delta;
    const double end = begin + std::abs(delta);
    if (std::abs(rx - ry) < 1e-9 * std::max(rx, ry)) {
        // Circular: el giro del eje no importa; los ángulos van medidos desde el eje X real.
        out.push_back(Arc{center, rx, begin + phi, end + phi});
        return;
    }
    Ellipse ellipse{center, rx, ry, phi};
    double startParam = begin, endParam = end;
    if (ry > rx) {
        ellipse = Ellipse{center, ry, rx, phi + kPi / 2.0};
        startParam -= kPi / 2.0;
        endParam -= kPi / 2.0;
    }
    out.push_back(EllipseArc{ellipse, startParam, endParam});
}

// Un trazado entero: cada subtrazado sale como curvas sueltas (la importación une los extremos que coinciden). Se detiene
// cuando «out» llega a «room» curvas (el tope se aplica aquí, mientras se lee, no después). true si quedó trazado sin leer.
bool parsePath(std::vector<Geometry>& out, std::string_view text, std::size_t room)
{
    Numbers reader(text);
    Pen pen;
    char command = 0;
    bool first = true;
    while (!reader.atEnd()) {
        if (out.size() >= room) {
            return true;
        }
        if (const auto letter = reader.peekLetter()) {
            command = reader.take();
            if (command == 'Z' || command == 'z') {
                if (!nearly(pen.at, pen.start)) {
                    out.push_back(Line{pen.at, pen.start});
                }
                pen.at = pen.start;
                pen.lastCubicControl.reset();
                pen.lastQuadControl.reset();
                continue;
            }
        } else if (command == 0) {
            return false;
        }
        const bool relative = std::islower(static_cast<unsigned char>(command)) != 0;
        const char upper = char(std::toupper(static_cast<unsigned char>(command)));
        const auto read = [&](std::size_t count) -> std::optional<std::array<double, 6>> {
            std::array<double, 6> v{};
            for (std::size_t i = 0; i < count; ++i) {
                const auto n = reader.number();
                if (!n) {
                    return std::nullopt;
                }
                v[i] = *n;
            }
            return v;
        };
        const Vec2 origin = relative ? pen.at : Vec2{0, 0};
        const auto point = [&](double x, double y) { return Vec2{origin.x + x, origin.y + y}; };
        bool cubic = false, quad = false;
        switch (upper) {
        case 'M': {
            const auto v = read(2);
            if (!v) {
                return false;
            }
            // El primer M siempre es absoluto; los pares siguientes son líneas.
            pen.at = first ? Vec2{(*v)[0], (*v)[1]} : point((*v)[0], (*v)[1]);
            pen.start = pen.at;
            command = relative ? 'l' : 'L';
            first = false;
            break;
        }
        case 'L': {
            const auto v = read(2);
            if (!v) {
                return false;
            }
            const Vec2 to = point((*v)[0], (*v)[1]);
            if (!nearly(pen.at, to)) {
                out.push_back(Line{pen.at, to});
            }
            pen.at = to;
            break;
        }
        case 'H':
        case 'V': {
            const auto v = read(1);
            if (!v) {
                return false;
            }
            const Vec2 to = upper == 'H' ? Vec2{relative ? pen.at.x + (*v)[0] : (*v)[0], pen.at.y}
                                         : Vec2{pen.at.x, relative ? pen.at.y + (*v)[0] : (*v)[0]};
            if (!nearly(pen.at, to)) {
                out.push_back(Line{pen.at, to});
            }
            pen.at = to;
            break;
        }
        case 'C':
        case 'S': {
            Vec2 c1;
            if (upper == 'C') {
                const auto v = read(6);
                if (!v) {
                    return false;
                }
                c1 = point((*v)[0], (*v)[1]);
                const Vec2 c2 = point((*v)[2], (*v)[3]);
                const Vec2 to = point((*v)[4], (*v)[5]);
                bezier(out, {pen.at, c1, c2, to}, 3);
                pen.lastCubicControl = c2;
                pen.at = to;
            } else {
                const auto v = read(4);
                if (!v) {
                    return false;
                }
                c1 = pen.lastCubicControl ? Vec2{2 * pen.at.x - pen.lastCubicControl->x, 2 * pen.at.y - pen.lastCubicControl->y} : pen.at;
                const Vec2 c2 = point((*v)[0], (*v)[1]);
                const Vec2 to = point((*v)[2], (*v)[3]);
                bezier(out, {pen.at, c1, c2, to}, 3);
                pen.lastCubicControl = c2;
                pen.at = to;
            }
            cubic = true;
            break;
        }
        case 'Q':
        case 'T': {
            Vec2 control;
            Vec2 to;
            if (upper == 'Q') {
                const auto v = read(4);
                if (!v) {
                    return false;
                }
                control = point((*v)[0], (*v)[1]);
                to = point((*v)[2], (*v)[3]);
            } else {
                const auto v = read(2);
                if (!v) {
                    return false;
                }
                control = pen.lastQuadControl ? Vec2{2 * pen.at.x - pen.lastQuadControl->x, 2 * pen.at.y - pen.lastQuadControl->y} : pen.at;
                to = point((*v)[0], (*v)[1]);
            }
            bezier(out, {pen.at, control, to}, 2);
            pen.lastQuadControl = control;
            pen.at = to;
            quad = true;
            break;
        }
        case 'A': {
            const auto rx = reader.number();
            const auto ry = reader.number();
            const auto rotation = reader.number();
            const auto large = reader.flag();
            const auto sweep = reader.flag();
            const auto x = reader.number();
            const auto y = reader.number();
            if (!rx || !ry || !rotation || !large || !sweep || !x || !y) {
                return false;
            }
            const Vec2 to = point(*x, *y);
            svgArc(out, pen.at, to, *rx, *ry, *rotation, *large, *sweep);
            pen.at = to;
            break;
        }
        default:
            return false;  // comando desconocido: se deja lo leído hasta aquí
        }
        if (!cubic) {
            pen.lastCubicControl.reset();
        }
        if (!quad) {
            pen.lastQuadControl.reset();
        }
    }
    return false;
}

} // namespace nuf::sketch::svg
