#include <nuf/sketch/Svg.hpp>

#include <nuf/sketch/Tools.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cmath>
#include <map>
#include <iterator>
#include <limits>
#include <numbers>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace nuf::sketch {

namespace {

constexpr double kPi = std::numbers::pi;

// Matriz 2×3: x' = a·x + c·y + e, y' = b·x + d·y + f.
struct Matrix {
    double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;

    Vec2 apply(Vec2 p) const { return {a * p.x + c * p.y + e, b * p.x + d * p.y + f}; }
    // this ∘ other: primero other y después this.
    Matrix operator*(const Matrix& o) const
    {
        return {a * o.a + c * o.b, b * o.a + d * o.b, a * o.c + c * o.d, b * o.c + d * o.d, a * o.e + c * o.f + e, b * o.e + d * o.f + f};
    }
    double determinant() const { return a * d - b * c; }
};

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

// Lector de números de una cadena (separados por espacios o comas, con signo y exponente; «1.5.5» son dos números).
class Numbers {
public:
    explicit Numbers(std::string_view text)
        : text_(text)
    {
    }

    void skipSeparators()
    {
        while (pos_ < text_.size() && (std::isspace(static_cast<unsigned char>(text_[pos_])) || text_[pos_] == ',')) {
            ++pos_;
        }
    }
    bool atEnd()
    {
        skipSeparators();
        return pos_ >= text_.size();
    }
    // Siguiente carácter si es una letra (un comando), sin consumirlo.
    std::optional<char> peekLetter()
    {
        skipSeparators();
        if (pos_ < text_.size() && std::isalpha(static_cast<unsigned char>(text_[pos_]))) {
            return text_[pos_];
        }
        return std::nullopt;
    }
    char take() { return text_[pos_++]; }
    std::optional<double> number()
    {
        skipSeparators();
        if (pos_ >= text_.size()) {
            return std::nullopt;
        }
        // from_chars no admite un «+» delante.
        std::size_t start = pos_;
        if (text_[start] == '+') {
            ++start;
        }
        double value = 0.0;
        const auto [end, error] = std::from_chars(text_.data() + start, text_.data() + text_.size(), value);
        if (error == std::errc::result_out_of_range && end != text_.data() + start) {
            // «1e400»: no cabe en un double. Se lee como infinito (no como 0) para que el importador lo marque como no válido.
            const std::string_view matched = text_.substr(start, std::size_t(end - text_.data()) - start);
            const std::size_t e = matched.find_first_of("eE");
            if (e != std::string_view::npos && e + 1 < matched.size() && matched[e + 1] == '-') {
                value = 0.0;  // «1e-400»: demasiado pequeño, es cero
            } else {
                value = text_[start] == '-' ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity();
            }
        } else if (error != std::errc() || end == text_.data() + start) {
            return std::nullopt;
        }
        pos_ = std::size_t(end - text_.data());
        return value;
    }
    // Una bandera de arco: un solo «0» o «1», pegada o no a lo siguiente.
    std::optional<bool> flag()
    {
        skipSeparators();
        if (pos_ < text_.size() && (text_[pos_] == '0' || text_[pos_] == '1')) {
            return text_[pos_++] == '1';
        }
        return std::nullopt;
    }

private:
    std::string_view text_;
    std::size_t pos_ = 0;
};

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
std::optional<double> lengthMm(const std::string& text)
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
// su tipo; si no (escala desigual o inclinación), se convierten en splines que pasan por sus puntos.
void addCurve(std::vector<Geometry>& out, const Geometry& g, const Matrix& m)
{
    const double det = m.determinant();
    if (std::abs(det) < 1e-14) {
        return;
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
        return;
    }
    if (std::holds_alternative<Point>(g)) {
        out.push_back(Point{m.apply(std::get<Point>(g).position)});
        return;
    }
    if (std::holds_alternative<BSpline>(g)) {
        BSpline b = std::get<BSpline>(g);
        for (Vec2& pole : b.poles) {
            pole = m.apply(pole);
        }
        out.push_back(std::move(b));
        return;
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
        return;
    }
    // Sin semejanza: una spline por los puntos de la curva ya transformados (o la elipse entera cerrada).
    std::vector<Vec2> points = polyline(g);
    for (Vec2& p : points) {
        p = m.apply(p);
    }
    if (points.size() >= 3) {
        out.push_back(interpolatingSpline(points));
    }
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

// Un trazado entero: cada subtrazado sale como curvas sueltas (la importación une los extremos que coinciden).
void parsePath(std::vector<Geometry>& out, std::string_view text)
{
    Numbers reader(text);
    Pen pen;
    char command = 0;
    bool first = true;
    while (!reader.atEnd()) {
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
            return;
        }
        const bool relative = std::islower(static_cast<unsigned char>(command)) != 0;
        const char upper = char(std::toupper(static_cast<unsigned char>(command)));
        const auto read = [&](std::size_t count) -> std::optional<std::vector<double>> {
            std::vector<double> v;
            for (std::size_t i = 0; i < count; ++i) {
                const auto n = reader.number();
                if (!n) {
                    return std::nullopt;
                }
                v.push_back(*n);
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
                return;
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
                return;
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
                return;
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
                    return;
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
                    return;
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
                    return;
                }
                control = point((*v)[0], (*v)[1]);
                to = point((*v)[2], (*v)[3]);
            } else {
                const auto v = read(2);
                if (!v) {
                    return;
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
                return;
            }
            const Vec2 to = point(*x, *y);
            svgArc(out, pen.at, to, *rx, *ry, *rotation, *large, *sweep);
            pen.at = to;
            break;
        }
        default:
            return;  // comando desconocido: se deja lo leído hasta aquí
        }
        if (!cubic) {
            pen.lastCubicControl.reset();
        }
        if (!quad) {
            pen.lastQuadControl.reset();
        }
    }
}

// --- Lectura del XML -----------------------------------------------------------------------------------

// Límites contra archivos dañados o hechos para colgar el programa: anidación, copias hechas con «use» y curvas.
constexpr std::size_t kMaxNesting = 100;         // niveles de etiquetas que se leen
constexpr int kMaxRenderDepth = 200;              // niveles al dibujar, contando los «use» encadenados
constexpr int kMaxUseCopies = 50000;              // elementos dibujados a través de «use»
constexpr std::size_t kMaxCurves = 200000;        // curvas en todo el dibujo
constexpr double kMaxCoordinate = 1e7;            // mm (10 km): más lejos es un número absurdo

struct Tag {
    std::string name;
    std::map<std::string, std::string> attributes;
    bool closing = false;
    bool selfClosing = false;
};

std::optional<Tag> parseTag(std::string_view body)
{
    Tag tag;
    std::size_t i = 0;
    if (!body.empty() && body.front() == '/') {
        tag.closing = true;
        ++i;
    }
    if (!body.empty() && body.back() == '/') {
        tag.selfClosing = true;
        body.remove_suffix(1);
    }
    const std::size_t nameStart = i;
    while (i < body.size() && !std::isspace(static_cast<unsigned char>(body[i]))) {
        ++i;
    }
    tag.name = std::string(body.substr(nameStart, i - nameStart));
    // Sin el prefijo de espacio de nombres («svg:path» → «path»).
    if (const auto colon = tag.name.find(':'); colon != std::string::npos) {
        tag.name = tag.name.substr(colon + 1);
    }
    while (i < body.size()) {
        while (i < body.size() && std::isspace(static_cast<unsigned char>(body[i]))) {
            ++i;
        }
        const std::size_t keyStart = i;
        while (i < body.size() && body[i] != '=' && !std::isspace(static_cast<unsigned char>(body[i]))) {
            ++i;
        }
        const std::string key(body.substr(keyStart, i - keyStart));
        while (i < body.size() && (std::isspace(static_cast<unsigned char>(body[i])) || body[i] == '=')) {
            ++i;
        }
        if (i >= body.size() || (body[i] != '"' && body[i] != '\'')) {
            if (key.empty()) {
                break;
            }
            continue;
        }
        const char quote = body[i++];
        const std::size_t valueStart = i;
        while (i < body.size() && body[i] != quote) {
            ++i;
        }
        tag.attributes[key] = std::string(body.substr(valueStart, i - valueStart));
        ++i;
    }
    return tag;
}

// Un elemento del documento con sus hijos (índices en Document::nodes).
struct Node {
    std::string name;
    std::map<std::string, std::string> attributes;
    std::vector<int> children;
};

struct Document {
    std::vector<Node> nodes;                 // nodes[0] es el documento (sin nombre); sus hijos, los elementos de arriba
    std::map<std::string, int, std::less<>> ids;
    bool incomplete = false;                 // etiquetas sin cerrar, mal cerradas o archivo cortado
    int tooDeep = 0;                         // elementos omitidos por estar anidados demasiado
};

// Lee las etiquetas en un árbol, sin recursión (la anidación del archivo no gasta pila).
Document parseDocument(const std::string& text)
{
    Document doc;
    doc.nodes.reserve(text.size() / 40 + 1);  // evita copiar los mapas de atributos al crecer el vector
    doc.nodes.emplace_back();
    struct Open {
        std::string name;
        int node;  // −1 si se omite por anidar demasiado
    };
    std::vector<Open> open;
    std::map<std::string, int, std::less<>> openCount;  // cuántas hay abiertas de cada nombre: cierres sueltos en O(log n)

    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t lt = text.find('<', pos);
        if (lt == std::string::npos) {
            break;
        }
        if (text.compare(lt, 4, "<!--") == 0) {
            const std::size_t end = text.find("-->", lt);
            pos = end == std::string::npos ? text.size() : end + 3;
            continue;
        }
        if (text.compare(lt, 9, "<![CDATA[") == 0) {
            const std::size_t end = text.find("]]>", lt);
            pos = end == std::string::npos ? text.size() : end + 3;
            continue;
        }
        if (text.compare(lt, 2, "<?") == 0 || text.compare(lt, 2, "<!") == 0) {
            const std::size_t end = text.find('>', lt);
            pos = end == std::string::npos ? text.size() : end + 1;
            continue;
        }
        // El final de la etiqueta: el primer «>» fuera de comillas.
        std::size_t gt = lt + 1;
        char quote = 0;
        while (gt < text.size() && (quote != 0 || text[gt] != '>')) {
            if (quote != 0 && text[gt] == quote) {
                quote = 0;
            } else if (quote == 0 && (text[gt] == '"' || text[gt] == '\'')) {
                quote = text[gt];
            }
            ++gt;
        }
        if (gt >= text.size()) {
            doc.incomplete = true;  // el archivo se corta dentro de una etiqueta
            break;
        }
        auto parsed = parseTag(std::string_view(text).substr(lt + 1, gt - lt - 1));
        pos = gt + 1;
        if (!parsed || parsed->name.empty()) {
            continue;
        }
        if (parsed->closing) {
            const auto count = openCount.find(parsed->name);
            if (count == openCount.end() || count->second == 0) {
                doc.incomplete = true;  // cierre sin apertura
                continue;
            }
            // Se cierra hasta la etiqueta del mismo nombre; si había otras abiertas por medio, estaban mal cerradas.
            while (!open.empty()) {
                const bool match = open.back().name == parsed->name;
                --openCount[open.back().name];
                open.pop_back();
                if (match) {
                    break;
                }
                doc.incomplete = true;
            }
            continue;
        }
        const int parent = open.empty() ? 0 : open.back().node;
        int index = -1;
        if (parent < 0 || open.size() >= kMaxNesting) {
            ++doc.tooDeep;
        } else {
            index = int(doc.nodes.size());
            Node node;
            node.name = std::move(parsed->name);
            node.attributes = std::move(parsed->attributes);
            if (const auto id = node.attributes.find("id"); id != node.attributes.end()) {
                doc.ids.emplace(id->second, index);  // si se repite, vale el primero
            }
            doc.nodes.push_back(std::move(node));
            doc.nodes[std::size_t(parent)].children.push_back(index);
        }
        if (!parsed->selfClosing) {
            const std::string& name = index >= 0 ? doc.nodes[std::size_t(index)].name : parsed->name;
            ++openCount[name];
            open.push_back({name, index});
        }
    }
    if (!open.empty()) {
        doc.incomplete = true;
    }
    return doc;
}

double attribute(const Node& node, const char* name, double fallback = 0.0)
{
    const auto it = node.attributes.find(name);
    if (it == node.attributes.end()) {
        return fallback;
    }
    const auto v = allNumbers(it->second);
    return v.empty() ? fallback : v.front();
}

// Una longitud en unidades de usuario (sin «%», que depende de la ventana y no se sabe aquí).
std::optional<double> userLength(const Node& node, const char* name)
{
    const auto it = node.attributes.find(name);
    if (it == node.attributes.end() || it->second.find('%') != std::string::npos) {
        return std::nullopt;
    }
    const auto v = allNumbers(it->second);
    if (v.empty() || !(v.front() > 0.0)) {
        return std::nullopt;
    }
    return v.front();
}

std::string lowerTrim(std::string_view s)
{
    s = trimView(s);
    std::string out(s);
    for (char& c : out) {
        c = char(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

// display y visibility de un elemento: del atributo o de style="clave: valor; …" (que manda), sin «!important».
struct Visibility {
    std::string display;
    std::string visibility;
};

bool equalsNoCase(std::string_view a, std::string_view b)
{
    return a.size() == b.size() && std::ranges::equal(a, b, [](char x, char y) { return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y)); });
}

Visibility visibilityOf(const Node& node)
{
    Visibility v;
    // Camino rápido: casi ningún elemento trae estos tres atributos, y esto se llama una vez por elemento.
    const auto display = node.attributes.find("display");
    const auto visibility = node.attributes.find("visibility");
    const auto style = node.attributes.find("style");
    if (display != node.attributes.end()) {
        v.display = lowerTrim(display->second);
    }
    if (visibility != node.attributes.end()) {
        v.visibility = lowerTrim(visibility->second);
    }
    if (style == node.attributes.end()) {
        return v;
    }
    std::string_view rest = style->second;
    while (!rest.empty()) {
        const std::size_t semicolon = rest.find(';');
        const std::string_view pair = rest.substr(0, semicolon);
        rest = semicolon == std::string_view::npos ? std::string_view() : rest.substr(semicolon + 1);
        const std::size_t colon = pair.find(':');
        if (colon == std::string_view::npos) {
            continue;
        }
        const std::string_view key = trimView(pair.substr(0, colon));
        const bool isDisplay = equalsNoCase(key, "display");
        if (!isDisplay && !equalsNoCase(key, "visibility")) {
            continue;  // fill, stroke, opacity…: no cambian la geometría y no se copian
        }
        std::string value = lowerTrim(pair.substr(colon + 1));
        if (const auto bang = value.find('!'); bang != std::string::npos) {
            value = lowerTrim(std::string_view(value).substr(0, bang));
        }
        (isDisplay ? v.display : v.visibility) = value;
    }
    return v;
}

// La matriz de una ventana con viewBox (SVG 1.1, 7.8): escala y alineación según preserveAspectRatio. nullopt si no
// hay viewBox válido.
std::optional<Matrix> viewBoxMatrix(const Node& node, double width, double height)
{
    const auto it = node.attributes.find("viewBox");
    if (it == node.attributes.end()) {
        return std::nullopt;
    }
    const auto v = allNumbers(it->second);
    if (v.size() != 4 || !(v[2] > 0.0) || !(v[3] > 0.0)) {
        return std::nullopt;
    }
    std::string align = "xmidymid";
    bool slice = false;
    if (const auto par = node.attributes.find("preserveAspectRatio"); par != node.attributes.end()) {
        std::istringstream words(lowerTrim(par->second));
        std::string word;
        bool first = true;
        while (words >> word) {
            if (word == "defer") {
                continue;
            }
            if (first) {
                align = word;
                first = false;
            } else {
                slice = word == "slice";
            }
        }
    }
    Matrix m;
    const double sx = width / v[2], sy = height / v[3];
    if (align == "none") {
        m.a = sx;
        m.d = sy;
        m.e = -v[0] * sx;
        m.f = -v[1] * sy;
        return m;
    }
    const double s = slice ? std::max(sx, sy) : std::min(sx, sy);
    m.a = s;
    m.d = s;
    m.e = -v[0] * s;
    m.f = -v[1] * s;
    if (align.starts_with("xmid")) {
        m.e += (width - v[2] * s) / 2.0;
    } else if (align.starts_with("xmax")) {
        m.e += width - v[2] * s;
    }
    if (align.ends_with("ymid")) {
        m.f += (height - v[3] * s) / 2.0;
    } else if (align.ends_with("ymax")) {
        m.f += height - v[3] * s;
    }
    return m;
}

Matrix translation(double x, double y)
{
    Matrix m;
    m.e = x;
    m.f = y;
    return m;
}

// Las curvas de una forma básica (path, rect, circle, ellipse, line, polyline, polygon) en sus propias coordenadas.
void shapesOf(const Node& node, std::vector<Geometry>& shapes)
{
    const std::string& name = node.name;
    if (name == "path") {
        if (const auto d = node.attributes.find("d"); d != node.attributes.end()) {
            parsePath(shapes, d->second);
        }
    } else if (name == "rect") {
        const double x = attribute(node, "x"), y = attribute(node, "y"), w = attribute(node, "width"), h = attribute(node, "height");
        double rx = attribute(node, "rx", -1.0), ry = attribute(node, "ry", -1.0);
        if (rx < 0 && ry >= 0) {
            rx = ry;
        }
        if (ry < 0 && rx >= 0) {
            ry = rx;
        }
        if (!(w > 0 && h > 0)) {
            return;
        }
        rx = std::clamp(rx, 0.0, w / 2.0);
        ry = std::clamp(ry, 0.0, h / 2.0);
        if (rx > 0 && ry > 0) {
            // Los lados y, en cada esquina, un cuarto de elipse (arcos de SVG con giro positivo).
            if (w - 2 * rx > 1e-12) {
                shapes.push_back(Line{{x + rx, y}, {x + w - rx, y}});
            }
            svgArc(shapes, {x + w - rx, y}, {x + w, y + ry}, rx, ry, 0, false, true);
            if (h - 2 * ry > 1e-12) {
                shapes.push_back(Line{{x + w, y + ry}, {x + w, y + h - ry}});
            }
            svgArc(shapes, {x + w, y + h - ry}, {x + w - rx, y + h}, rx, ry, 0, false, true);
            if (w - 2 * rx > 1e-12) {
                shapes.push_back(Line{{x + w - rx, y + h}, {x + rx, y + h}});
            }
            svgArc(shapes, {x + rx, y + h}, {x, y + h - ry}, rx, ry, 0, false, true);
            if (h - 2 * ry > 1e-12) {
                shapes.push_back(Line{{x, y + h - ry}, {x, y + ry}});
            }
            svgArc(shapes, {x, y + ry}, {x + rx, y}, rx, ry, 0, false, true);
        } else {
            shapes.push_back(Line{{x, y}, {x + w, y}});
            shapes.push_back(Line{{x + w, y}, {x + w, y + h}});
            shapes.push_back(Line{{x + w, y + h}, {x, y + h}});
            shapes.push_back(Line{{x, y + h}, {x, y}});
        }
    } else if (name == "circle") {
        const double r = attribute(node, "r");
        if (r > 0) {
            shapes.push_back(Circle{{attribute(node, "cx"), attribute(node, "cy")}, r});
        }
    } else if (name == "ellipse") {
        const double rx = attribute(node, "rx"), ry = attribute(node, "ry");
        if (rx > 0 && ry > 0) {
            const Vec2 c{attribute(node, "cx"), attribute(node, "cy")};
            if (std::abs(rx - ry) < 1e-12) {
                shapes.push_back(Circle{c, rx});
            } else if (rx > ry) {
                shapes.push_back(Ellipse{c, rx, ry, 0.0});
            } else {
                shapes.push_back(Ellipse{c, ry, rx, kPi / 2.0});
            }
        }
    } else if (name == "line") {
        const Vec2 a{attribute(node, "x1"), attribute(node, "y1")}, b{attribute(node, "x2"), attribute(node, "y2")};
        if (!nearly(a, b)) {
            shapes.push_back(Line{a, b});
        }
    } else if (name == "polyline" || name == "polygon") {
        if (const auto it = node.attributes.find("points"); it != node.attributes.end()) {
            const auto v = allNumbers(it->second);
            std::vector<Vec2> points;
            for (std::size_t i = 0; i + 1 < v.size(); i += 2) {
                points.push_back({v[i], v[i + 1]});
            }
            for (std::size_t i = 0; i + 1 < points.size(); ++i) {
                if (!nearly(points[i], points[i + 1])) {
                    shapes.push_back(Line{points[i], points[i + 1]});
                }
            }
            if (name == "polygon" && points.size() > 2 && !nearly(points.back(), points.front())) {
                shapes.push_back(Line{points.back(), points.front()});
            }
        }
    }
}

// Lo que no se dibuja nunca por sí solo (los «symbol» y lo de los «defs» se dibujan solo a través de «use»).
const std::set<std::string, std::less<>> kNotRendered = {"defs",   "clipPath", "mask",  "symbol",         "pattern",        "marker",
                                                         "metadata", "style",  "title", "desc",           "script",         "linearGradient",
                                                         "radialGradient", "filter", "font", "font-face", "cursor"};
// Lo que se dibujaría pero no se importa: se cuenta para el aviso (sin entrar en sus hijos, p. ej. los tspan).
const std::set<std::string, std::less<>> kUnsupported = {"text", "image", "foreignObject", "video", "audio", "iframe", "canvas"};

// Recorre el árbol y junta las curvas con su matriz (en unidades de usuario, con el volteo de la raíz), siguiendo los
// «use», y cuenta lo que no se pudo dibujar.
class Renderer {
public:
    explicit Renderer(const Document& doc)
        : doc_(doc)
    {
        root_.d = -1.0;
    }

    void run()
    {
        for (const int child : doc_.nodes.front().children) {
            visit(child, root_, true, 0);
        }
    }

    std::vector<std::pair<Geometry, Matrix>> pending;  // curvas con su matriz, antes de saber la altura del documento
    bool haveRoot = false;
    bool haveHeight = false;
    double unitScale = 25.4 / 96.0;
    double viewX = 0.0, viewY = 0.0, viewH = 0.0;
    std::map<std::string, std::set<int>> unsupported;  // tipo → elementos (sin contar dos veces las copias)
    int cycles = 0;
    std::set<std::string> cycleIds;
    int missing = 0;
    int external = 0;
    int viewBoxWithoutSize = 0;
    int tooDeep = 0;
    bool exploded = false;
    bool tooManyCurves = false;

private:
    void visit(int index, const Matrix& parent, bool visible, int depth)
    {
        const Node& node = doc_.nodes[std::size_t(index)];
        if (kNotRendered.contains(node.name)) {
            return;
        }
        if (depth > kMaxRenderDepth) {
            ++tooDeep;
            return;
        }
        if (useLevel_ > 0 && ++useCopies_ > kMaxUseCopies) {
            exploded = true;
            return;
        }
        if (pending.size() >= kMaxCurves) {
            tooManyCurves = true;
            return;
        }
        const Visibility style = visibilityOf(node);
        if (style.display == "none") {
            return;  // ni él ni sus hijos
        }
        if (style.visibility == "hidden" || style.visibility == "collapse") {
            visible = false;  // se hereda, pero un hijo puede volver a «visible»
        } else if (style.visibility == "visible") {
            visible = true;
        }
        Matrix current = parent;
        if (const auto t = node.attributes.find("transform"); t != node.attributes.end()) {
            current = current * parseTransform(t->second);
        }
        if (node.name == "svg") {
            if (!haveRoot) {
                setUpRoot(node);
            } else {
                // Un svg anidado es una ventana nueva: x, y y su viewBox al ancho y alto.
                current = current * translation(attribute(node, "x"), attribute(node, "y"));
                current = current * viewport(node, userLength(node, "width"), userLength(node, "height"));
            }
        } else if (node.name == "use") {
            visitUse(index, current, visible, depth);
            return;
        } else if (kUnsupported.contains(node.name)) {
            if (visible) {
                unsupported[node.name].insert(index);
            }
            return;
        }
        if (visible) {
            shapes_.clear();
            shapesOf(node, shapes_);
            for (Geometry& g : shapes_) {
                if (pending.size() >= kMaxCurves) {
                    tooManyCurves = true;
                    break;
                }
                pending.emplace_back(std::move(g), current);
            }
        }
        path_.push_back(index);
        for (const int child : node.children) {
            visit(child, current, visible, depth + 1);
        }
        path_.pop_back();
    }

    // «use»: una copia del elemento referenciado, movida x, y (la matriz ya trae el transform del propio use).
    void visitUse(int index, const Matrix& current, bool visible, int depth)
    {
        const Node& use = doc_.nodes[std::size_t(index)];
        auto href = use.attributes.find("href");
        if (href == use.attributes.end()) {
            href = use.attributes.find("xlink:href");
        }
        if (href == use.attributes.end()) {
            ++missing;
            return;
        }
        const std::string_view target = trimView(href->second);
        if (target.empty() || target.front() != '#') {
            ++external;
            return;
        }
        const auto found = doc_.ids.find(target.substr(1));
        if (found == doc_.ids.end()) {
            ++missing;
            return;
        }
        const int referenced = found->second;
        if (referenced == index || std::ranges::find(path_, referenced) != path_.end()) {
            ++cycles;
            if (cycleIds.size() < 3) {
                cycleIds.insert(std::string(target));
            }
            return;
        }
        const Matrix moved = current * translation(attribute(use, "x"), attribute(use, "y"));
        const Node& node = doc_.nodes[std::size_t(referenced)];
        path_.push_back(index);
        ++useLevel_;
        if (node.name == "symbol") {
            // Un symbol es una ventana: su viewBox se ajusta al ancho y alto del use (o del propio symbol).
            const Visibility style = visibilityOf(node);
            if (style.display != "none") {
                const bool symbolVisible = style.visibility == "hidden" || style.visibility == "collapse" ? false
                                           : style.visibility == "visible"                                 ? true
                                                                                                           : visible;
                auto width = userLength(use, "width");
                auto height = userLength(use, "height");
                if (!width || !height) {
                    width = width ? width : userLength(node, "width");
                    height = height ? height : userLength(node, "height");
                }
                const Matrix inside = moved * viewport(node, width, height);
                path_.push_back(referenced);
                for (const int child : node.children) {
                    visit(child, inside, symbolVisible, depth + 2);
                }
                path_.pop_back();
            }
        } else {
            visit(referenced, moved, visible, depth + 1);
        }
        --useLevel_;
        path_.pop_back();
    }

    // La matriz del viewBox de un symbol o svg anidado; sin ancho y alto no se sabe la escala: se dibuja sin escalar.
    Matrix viewport(const Node& node, std::optional<double> width, std::optional<double> height)
    {
        if (node.attributes.find("viewBox") == node.attributes.end()) {
            return {};
        }
        if (!width || !height) {
            ++viewBoxWithoutSize;
            return {};
        }
        return viewBoxMatrix(node, *width, *height).value_or(Matrix{});
    }

    void setUpRoot(const Node& node)
    {
        haveRoot = true;
        double vx = 0, vy = 0, vw = 0, vh = 0;
        bool viewBox = false;
        if (const auto it = node.attributes.find("viewBox"); it != node.attributes.end()) {
            const auto v = allNumbers(it->second);
            if (v.size() == 4 && v[2] > 0 && v[3] > 0) {
                vx = v[0];
                vy = v[1];
                vw = v[2];
                vh = v[3];
                viewBox = true;
            }
        }
        // Ancho y alto del documento en mm (0 = no vienen o no tienen unidad que se pueda convertir).
        double widthMm = 0.0;
        double heightMm = 0.0;
        if (const auto it = node.attributes.find("width"); it != node.attributes.end()) {
            widthMm = lengthMm(it->second).value_or(0.0);
        }
        if (const auto it = node.attributes.find("height"); it != node.attributes.end()) {
            heightMm = lengthMm(it->second).value_or(0.0);
        }
        if (viewBox) {
            unitScale = widthMm > 0.0 ? widthMm / vw : heightMm > 0.0 ? heightMm / vh : 25.4 / 96.0;
            viewX = vx;
            viewY = vy;
            viewH = vh;
            haveHeight = true;
        } else if (heightMm > 0.0) {
            unitScale = 25.4 / 96.0;
            viewH = heightMm / unitScale;
            haveHeight = true;
        }
    }

    const Document& doc_;
    Matrix root_;
    std::vector<int> path_;              // elementos y «use» por los que se va (para ver los ciclos)
    std::vector<Geometry> shapes_;       // reutilizado entre elementos
    int useLevel_ = 0;
    int useCopies_ = 0;
};

// El mayor valor absoluto de las coordenadas y radios de una curva; infinito si alguno no es finito.
double extent(const Geometry& g)
{
    double result = 0.0;
    const auto take = [&result](double v) {
        result = std::isfinite(v) ? std::max(result, std::abs(v)) : std::numeric_limits<double>::infinity();
    };
    const auto takePoint = [&take](Vec2 p) {
        take(p.x);
        take(p.y);
    };
    if (const auto* p = std::get_if<Point>(&g)) {
        takePoint(p->position);
    } else if (const auto* l = std::get_if<Line>(&g)) {
        takePoint(l->start);
        takePoint(l->end);
    } else if (const auto* c = std::get_if<Circle>(&g)) {
        takePoint(c->center);
        take(c->radius);
    } else if (const auto* a = std::get_if<Arc>(&g)) {
        takePoint(a->center);
        take(a->radius);
        take(a->startAngle);
        take(a->endAngle);
    } else if (const auto* e = std::get_if<Ellipse>(&g)) {
        takePoint(e->center);
        take(e->majorRadius);
        take(e->rotation);
    } else if (const auto* ea = std::get_if<EllipseArc>(&g)) {
        takePoint(ea->ellipse.center);
        take(ea->ellipse.majorRadius);
        take(ea->ellipse.rotation);
        take(ea->startParam);
        take(ea->endParam);
    } else if (const auto* b = std::get_if<BSpline>(&g)) {
        for (const Vec2& pole : b->poles) {
            takePoint(pole);
        }
    }
    return result;
}

bool finite(const Matrix& m)
{
    return std::isfinite(m.a) && std::isfinite(m.b) && std::isfinite(m.c) && std::isfinite(m.d) && std::isfinite(m.e) && std::isfinite(m.f);
}

// El texto en UTF-8: sin la marca de UTF-8 y con UTF-16 (con marca o empezando por «<») convertido. nullopt si es otra
// codificación con bytes nulos (UTF-32…), que no se entiende.
std::optional<std::string> toUtf8(std::string raw)
{
    const auto starts = [&raw](std::string_view prefix) { return raw.size() >= prefix.size() && std::string_view(raw).substr(0, prefix.size()) == prefix; };
    if (starts(std::string_view("\xFF\xFE\0\0", 4)) || starts(std::string_view("\0\0\xFE\xFF", 4))) {
        return std::nullopt;
    }
    if (starts("\xEF\xBB\xBF")) {
        raw.erase(0, 3);
    }
    bool little = false, big = false;
    std::size_t start = 0;
    if (starts("\xFF\xFE")) {
        little = true;
        start = 2;
    } else if (starts("\xFE\xFF")) {
        big = true;
        start = 2;
    } else if (starts(std::string_view("<\0", 2))) {
        little = true;
    } else if (starts(std::string_view("\0<", 2))) {
        big = true;
    }
    if (little || big) {
        std::string out;
        out.reserve(raw.size() / 2);
        const auto unit = [&](std::size_t i) {
            const auto lo = static_cast<unsigned char>(raw[little ? i : i + 1]);
            const auto hi = static_cast<unsigned char>(raw[little ? i + 1 : i]);
            return (unsigned(hi) << 8) | lo;
        };
        for (std::size_t i = start; i + 1 < raw.size(); i += 2) {
            unsigned code = unit(i);
            if (code >= 0xD800 && code < 0xDC00 && i + 3 < raw.size()) {
                const unsigned low = unit(i + 2);
                if (low >= 0xDC00 && low < 0xE000) {
                    code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                    i += 2;
                }
            }
            if (code < 0x80) {
                out += char(code);
            } else if (code < 0x800) {
                out += char(0xC0 | (code >> 6));
                out += char(0x80 | (code & 0x3F));
            } else if (code < 0x10000) {
                out += char(0xE0 | (code >> 12));
                out += char(0x80 | ((code >> 6) & 0x3F));
                out += char(0x80 | (code & 0x3F));
            } else {
                out += char(0xF0 | (code >> 18));
                out += char(0x80 | ((code >> 12) & 0x3F));
                out += char(0x80 | ((code >> 6) & 0x3F));
                out += char(0x80 | (code & 0x3F));
            }
        }
        raw = std::move(out);
    }
    if (raw.find('\0') != std::string::npos) {
        return std::nullopt;
    }
    return raw;
}

std::string plural(std::size_t n, const char* one, const char* many)
{
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

// Los avisos que se ven tras «se omitieron:» en el mensaje de la importación.
std::vector<std::string> notesOf(const Renderer& r, const Document& doc, int invalid)
{
    std::vector<std::string> notes;
    for (const auto& [name, nodes] : r.unsupported) {
        if (name == "text") {
            notes.push_back(plural(nodes.size(), "texto", "textos") + " (conviértelos en trazados antes de exportar)");
        } else if (name == "image") {
            notes.push_back(plural(nodes.size(), "imagen", "imágenes"));
        } else {
            notes.push_back(plural(nodes.size(), "elemento", "elementos") + " «" + name + "»");
        }
    }
    if (r.cycles > 0) {
        std::string ids;
        for (const std::string& id : r.cycleIds) {
            ids += (ids.empty() ? "" : ", ") + id;
        }
        notes.push_back("el SVG se referencia a sí mismo (" + ids + "): " + plural(std::size_t(r.cycles), "«use» sin dibujar", "«use» sin dibujar"));
    }
    if (r.exploded) {
        notes.push_back("el SVG multiplica sus «use» en más de 50 000 copias: solo se dibujaron las primeras");
    }
    if (r.missing > 0) {
        notes.push_back(plural(std::size_t(r.missing), "«use» apunta", "«use» apuntan") + " a un id que no existe");
    }
    if (r.external > 0) {
        notes.push_back(plural(std::size_t(r.external), "«use» apunta", "«use» apuntan") + " a otro archivo (no se importa)");
    }
    if (r.viewBoxWithoutSize > 0) {
        notes.push_back(plural(std::size_t(r.viewBoxWithoutSize), "symbol o svg", "symbol o svg") +
                        " con viewBox pero sin ancho ni alto: se dibujaron sin escalar");
    }
    if (doc.tooDeep > 0 || r.tooDeep > 0) {
        notes.push_back("el SVG anida los elementos en más de 100 niveles: " +
                        plural(std::size_t(doc.tooDeep + r.tooDeep), "elemento sin importar", "elementos sin importar"));
    }
    if (r.tooManyCurves) {
        notes.push_back("el dibujo pasa de 200 000 curvas: solo se importaron las primeras");
    }
    if (invalid > 0) {
        notes.push_back(plural(std::size_t(invalid), "curva", "curvas") + " con coordenadas no válidas o a más de 10 km");
    }
    if (doc.incomplete) {
        notes.push_back("el SVG está incompleto o tiene etiquetas mal cerradas: se importó lo que se pudo leer");
    }
    if (!r.haveRoot) {
        notes.push_back("el archivo no es un SVG (no tiene la etiqueta «svg»)");
    }
    return notes;
}

DxfDrawing readSvgText(std::string raw)
{
    DxfDrawing drawing;
    const std::optional<std::string> text = toUtf8(std::move(raw));
    if (!text) {
        drawing.skipped.push_back("la codificación del archivo no se entiende: guárdalo como UTF-8");
        return drawing;
    }
    const Document doc = parseDocument(*text);
    Renderer renderer(doc);
    renderer.run();

    // La altura del documento en unidades de usuario fija dónde queda el eje Y invertido: la base del viewBox es y = 0.
    // Matriz final = (escala de unidades) · (voltear Y respecto a la base del viewBox) · (matriz del elemento sin el volteo).
    Matrix finish;
    finish.a = renderer.unitScale;
    finish.d = renderer.unitScale;
    int invalid = 0;
    std::vector<Geometry> converted;
    for (const auto& [g, m] : renderer.pending) {
        // «m» ya lleva el volteo de la raíz (d = −1) por la multiplicación; se le pone el desplazamiento del viewBox.
        Matrix full = m;
        full.f += renderer.viewH + renderer.viewY;  // y' = −y + (viewY + viewH), a la base del viewBox
        full.e -= renderer.viewX;
        full = finish * full;
        // Números absurdos (infinitos, «nan», 1e300…): la curva no llega al sketch y se avisa.
        if (!finite(full) || !std::isfinite(extent(g))) {
            ++invalid;
            continue;
        }
        converted.clear();
        addCurve(converted, g, full);
        for (Geometry& out : converted) {
            if (extent(out) <= kMaxCoordinate) {
                drawing.geometry.push_back(std::move(out));
            } else {
                ++invalid;
            }
        }
    }
    // Sin alto en el documento no se sabe dónde está la base: el dibujo se sube hasta que su parte más baja quede en Y = 0.
    if (!renderer.haveHeight && !drawing.geometry.empty()) {
        double low = 1e300;
        for (const Geometry& g : drawing.geometry) {
            for (const Vec2& p : polyline(g)) {
                low = std::min(low, p.y);
            }
        }
        if (low < 1e299 && std::abs(low) > 1e-12) {
            for (Geometry& g : drawing.geometry) {
                const auto move = [&](Vec2& p) { p.y -= low; };
                if (auto* p = std::get_if<Point>(&g)) move(p->position);
                else if (auto* l = std::get_if<Line>(&g)) { move(l->start); move(l->end); }
                else if (auto* c = std::get_if<Circle>(&g)) move(c->center);
                else if (auto* a = std::get_if<Arc>(&g)) move(a->center);
                else if (auto* e = std::get_if<Ellipse>(&g)) move(e->center);
                else if (auto* ea = std::get_if<EllipseArc>(&g)) move(ea->ellipse.center);
                else if (auto* b = std::get_if<BSpline>(&g)) for (Vec2& pole : b->poles) move(pole);
            }
        }
    }
    drawing.skipped = notesOf(renderer, doc, invalid);
    return drawing;
}

} // namespace

DxfDrawing readSvg(std::istream& in)
{
    // Todo o nada: si algo falla a medias (memoria, un archivo dañado que se nos escapó) no sale un dibujo parcial ni una
    // excepción hacia la interfaz, sino un dibujo vacío que lo dice.
    try {
        return readSvgText(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    } catch (const std::exception&) {
        DxfDrawing failed;
        failed.skipped.push_back("no se pudo leer el SVG (archivo dañado o memoria insuficiente): no se importó nada");
        return failed;
    }
}

} // namespace nuf::sketch
