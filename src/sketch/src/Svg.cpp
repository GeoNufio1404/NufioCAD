#include <nuf/sketch/Svg.hpp>

#include <nuf/sketch/Tools.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <map>
#include <iterator>
#include <limits>
#include <numbers>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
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

// --- Lectura del XML -----------------------------------------------------------------------------------

// Límites contra archivos dañados o hechos para colgar el programa. Son de TRABAJO (no solo de elementos): visitas por «use»,
// curvas y bytes de trazados. Lo que no pasa por esos contadores se acota por otro lado: lo que cuesta un elemento «ligero»
// (hasta 256 bytes contando 8 por atributo) es pequeño por construcción, y uno «pesado» se analiza una sola vez.
constexpr std::size_t kMaxNesting = 100;          // niveles de etiquetas que se leen
constexpr int kMaxRenderDepth = 200;               // niveles al dibujar, contando los «use» encadenados
constexpr std::size_t kMaxUseVisits = 1000000;     // elementos visitados a través de «use» (cada copia cuenta)
constexpr std::size_t kMaxCurves = 1000000;        // curvas en todo el dibujo (se aplica mientras se lee cada trazado)
constexpr std::size_t kMaxParsedBytes = std::size_t(128) << 20;  // bytes de trazados y puntos analizados (cada análisis cuenta)
constexpr std::size_t kHeavyAttributeBytes = 256;  // un elemento con más atributos que esto se analiza una sola vez
constexpr double kMaxCoordinate = 1e7;             // mm (10 km): más lejos es un número absurdo

// Una etiqueta o un atributo se guardan como posiciones en el texto del archivo (sin copiar cadenas): el árbol de un SVG de
// un millón de elementos cabe en unas decenas de MB.
struct Attr {
    std::uint32_t keyOff = 0, keyLen = 0, valueOff = 0, valueLen = 0;
};

// Un elemento del documento con sus hijos (índices en Document::nodes, en una lista enlazada para no tener un vector por nodo).
struct Node {
    std::uint32_t nameOff = 0, nameLen = 0;
    std::uint32_t attrBegin = 0, attrCount = 0;
    std::uint32_t attrBytes = 0;  // lo que miden las claves y los valores, más 8 por atributo (para decidir si es «pesado»)
    int firstChild = -1, lastChild = -1, nextSibling = -1;
};

struct Document {
    std::string_view text;
    std::vector<Node> nodes;  // nodes[0] es el documento (sin nombre); sus hijos, los elementos de arriba
    std::vector<Attr> attrs;
    bool incomplete = false;  // etiquetas sin cerrar, mal cerradas o archivo cortado
    int tooDeep = 0;          // elementos omitidos por estar anidados demasiado
};

// Un elemento con acceso a su nombre y a sus atributos por vista.
struct Element {
    const Document& doc;
    const Node& node;

    std::string_view name() const { return doc.text.substr(node.nameOff, node.nameLen); }
    // El valor del atributo (si se repite, vale el último).
    std::optional<std::string_view> attr(std::string_view key) const
    {
        for (std::size_t i = node.attrCount; i-- > 0;) {
            const Attr& a = doc.attrs[node.attrBegin + i];
            if (a.keyLen == key.size() && doc.text.compare(a.keyOff, a.keyLen, key) == 0) {
                return doc.text.substr(a.valueOff, a.valueLen);
            }
        }
        return std::nullopt;
    }
};

struct TagHead {
    std::uint32_t nameOff = 0, nameLen = 0;
    std::uint32_t attrBegin = 0, attrCount = 0, attrBytes = 0;
    bool closing = false;
    bool selfClosing = false;
};

// El contenido de una etiqueta (entre «<» y «>»), que empieza en text[from] y acaba antes de text[to]. Los atributos se
// añaden a «attrs».
void parseTag(std::string_view text, std::size_t from, std::size_t to, std::vector<Attr>& attrs, TagHead& tag)
{
    std::size_t i = from;
    if (i < to && text[i] == '/') {
        tag.closing = true;
        ++i;
    }
    if (to > from && text[to - 1] == '/') {
        tag.selfClosing = true;
        --to;
    }
    const std::size_t nameStart = i;
    while (i < to && !std::isspace(static_cast<unsigned char>(text[i]))) {
        ++i;
    }
    tag.nameOff = std::uint32_t(nameStart);
    tag.nameLen = std::uint32_t(i - nameStart);
    // Sin el prefijo de espacio de nombres («svg:path» → «path»).
    if (const auto colon = text.substr(nameStart, i - nameStart).find(':'); colon != std::string_view::npos) {
        tag.nameOff += std::uint32_t(colon + 1);
        tag.nameLen -= std::uint32_t(colon + 1);
    }
    tag.attrBegin = std::uint32_t(attrs.size());
    if (tag.closing) {
        return;  // en un cierre no importan los atributos
    }
    while (i < to) {
        while (i < to && std::isspace(static_cast<unsigned char>(text[i]))) {
            ++i;
        }
        const std::size_t keyStart = i;
        while (i < to && text[i] != '=' && !std::isspace(static_cast<unsigned char>(text[i]))) {
            ++i;
        }
        const std::size_t keyEnd = i;
        while (i < to && (std::isspace(static_cast<unsigned char>(text[i])) || text[i] == '=')) {
            ++i;
        }
        if (i >= to || (text[i] != '"' && text[i] != '\'')) {
            if (keyEnd == keyStart) {
                break;
            }
            continue;
        }
        const char quote = text[i++];
        const std::size_t valueStart = i;
        while (i < to && text[i] != quote) {
            ++i;
        }
        if (keyEnd > keyStart) {  // un «=""» suelto, sin nombre, no es un atributo: no se guarda
            attrs.push_back({std::uint32_t(keyStart), std::uint32_t(keyEnd - keyStart), std::uint32_t(valueStart), std::uint32_t(i - valueStart)});
            // Cada atributo cuenta como mínimo 8 bytes: buscar en miles de atributos cuesta aunque midan poco.
            tag.attrBytes += std::uint32_t(keyEnd - keyStart) + std::uint32_t(i - valueStart) + 8;
            ++tag.attrCount;
        }
        ++i;
    }
}

// Lee las etiquetas en un árbol, sin recursión (la anidación del archivo no gasta pila). «text» tiene que vivir más que el
// documento y medir menos de 4 GiB.
Document parseDocument(std::string_view text)
{
    Document doc;
    doc.text = text;
    doc.nodes.emplace_back();
    struct Open {
        std::string_view name;
        int node;  // −1 si se omite por anidar demasiado
    };
    std::vector<Open> open;
    std::map<std::string_view, int> openCount;  // cuántas hay abiertas de cada nombre: cierres sueltos en O(log n)

    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t lt = text.find('<', pos);
        if (lt == std::string_view::npos) {
            break;
        }
        if (text.compare(lt, 4, "<!--") == 0) {
            const std::size_t end = text.find("-->", lt);
            pos = end == std::string_view::npos ? text.size() : end + 3;
            continue;
        }
        if (text.compare(lt, 9, "<![CDATA[") == 0) {
            const std::size_t end = text.find("]]>", lt);
            pos = end == std::string_view::npos ? text.size() : end + 3;
            continue;
        }
        if (text.compare(lt, 2, "<?") == 0 || text.compare(lt, 2, "<!") == 0) {
            const std::size_t end = text.find('>', lt);
            pos = end == std::string_view::npos ? text.size() : end + 1;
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
        TagHead tag;
        parseTag(text, lt + 1, gt, doc.attrs, tag);
        pos = gt + 1;
        const std::string_view name = text.substr(tag.nameOff, tag.nameLen);
        if (name.empty()) {
            doc.attrs.resize(tag.attrBegin);
            continue;
        }
        if (tag.closing) {
            const auto count = openCount.find(name);
            if (count == openCount.end() || count->second == 0) {
                doc.incomplete = true;  // cierre sin apertura
                continue;
            }
            // Se cierra hasta la etiqueta del mismo nombre; si había otras abiertas por medio, estaban mal cerradas.
            while (!open.empty()) {
                const bool match = open.back().name == name;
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
            doc.attrs.resize(tag.attrBegin);
        } else {
            index = int(doc.nodes.size());
            Node node;
            node.nameOff = tag.nameOff;
            node.nameLen = tag.nameLen;
            node.attrBegin = tag.attrBegin;
            node.attrCount = tag.attrCount;
            node.attrBytes = tag.attrBytes;
            doc.nodes.push_back(node);
            Node& up = doc.nodes[std::size_t(parent)];
            if (up.lastChild < 0) {
                up.firstChild = index;
            } else {
                doc.nodes[std::size_t(up.lastChild)].nextSibling = index;
            }
            doc.nodes[std::size_t(parent)].lastChild = index;
        }
        if (!tag.selfClosing) {
            ++openCount[name];
            open.push_back({name, index});
        }
    }
    if (!open.empty()) {
        doc.incomplete = true;
    }
    return doc;
}

// El primer número de un atributo (los demás no se leen: un valor enorme no cuesta más que uno corto).
double attribute(const Element& el, std::string_view name, double fallback = 0.0)
{
    const auto value = el.attr(name);
    if (!value) {
        return fallback;
    }
    Numbers reader(*value);
    return reader.number().value_or(fallback);
}

// Una longitud en unidades de usuario (sin «%», que depende de la ventana y no se sabe aquí). «bad» se pone en verdadero si
// el atributo existe pero es cero o negativo (la especificación no lo dibuja o lo considera un error).
std::optional<double> userLength(const Element& el, std::string_view name, bool& bad)
{
    const auto value = el.attr(name);
    if (!value || value->find('%') != std::string_view::npos) {
        return std::nullopt;
    }
    Numbers reader(*value);
    const auto v = reader.number();
    if (!v) {
        return std::nullopt;
    }
    if (!(*v > 0.0)) {
        bad = true;
        return std::nullopt;
    }
    return *v;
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

bool equalsNoCase(std::string_view a, std::string_view b)
{
    return a.size() == b.size() && std::ranges::equal(a, b, [](char x, char y) { return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y)); });
}

// display y visibility de un elemento: del atributo o de style="clave: valor; …" (que manda), sin «!important».
struct Visibility {
    bool displayNone = false;
    enum class Mode { Inherit, Visible, Hidden } visibility = Mode::Inherit;
};

void takeDisplay(Visibility& v, std::string_view value)
{
    v.displayNone = equalsNoCase(trimView(value), "none");
}

void takeVisibility(Visibility& v, std::string_view value)
{
    value = trimView(value);
    if (equalsNoCase(value, "hidden") || equalsNoCase(value, "collapse")) {
        v.visibility = Visibility::Mode::Hidden;
    } else if (equalsNoCase(value, "visible")) {
        v.visibility = Visibility::Mode::Visible;
    } else {
        v.visibility = Visibility::Mode::Inherit;
    }
}

// Sin copiar ninguna cadena: todo se lee por vista.
Visibility visibilityOf(const Element& el)
{
    Visibility v;
    if (const auto display = el.attr("display")) {
        takeDisplay(v, *display);
    }
    if (const auto visibility = el.attr("visibility")) {
        takeVisibility(v, *visibility);
    }
    const auto style = el.attr("style");
    if (!style) {
        return v;
    }
    std::string_view rest = *style;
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
        std::string_view value = pair.substr(colon + 1);
        if (const auto bang = value.find('!'); bang != std::string_view::npos) {
            value = value.substr(0, bang);
        }
        (isDisplay ? takeDisplay : takeVisibility)(v, value);
    }
    return v;
}

// El viewBox de un symbol o svg anidado, ya leído.
struct ViewBox {
    double x = 0, y = 0, w = 0, h = 0;
    bool none = false;   // preserveAspectRatio="none"
    bool slice = false;
    int alignX = 1;      // 0 = min, 1 = mid, 2 = max
    int alignY = 1;
};

// nullopt si no hay viewBox. «valid» dice si tiene cuatro números y un ancho y alto positivos (si no, se ignora y se avisa).
std::optional<ViewBox> parseViewBox(const Element& el, bool& valid)
{
    const auto it = el.attr("viewBox");
    valid = true;
    if (!it) {
        return std::nullopt;
    }
    Numbers reader(*it);
    double v[4] = {0, 0, 0, 0};
    int count = 0;
    while (count < 5) {
        const auto n = reader.number();
        if (!n) {
            break;
        }
        if (count < 4) {
            v[count] = *n;
        }
        ++count;
    }
    if (count != 4 || !(v[2] > 0.0) || !(v[3] > 0.0)) {
        valid = false;
        return std::nullopt;
    }
    ViewBox box{v[0], v[1], v[2], v[3]};
    if (const auto par = el.attr("preserveAspectRatio")) {
        // Las dos primeras palabras (menos «defer»); lo demás no importa.
        std::string_view rest = *par;
        int words = 0;
        while (words < 2) {
            rest = trimView(rest);
            if (rest.empty()) {
                break;
            }
            const std::size_t end = rest.find_first_of(" \t\r\n");
            const std::string_view word = rest.substr(0, end);
            rest = end == std::string_view::npos ? std::string_view() : rest.substr(end);
            if (equalsNoCase(word, "defer")) {
                continue;
            }
            if (words == 0) {
                const std::string align = lowerTrim(word);
                box.none = align == "none";
                if (!box.none && align.size() == 8) {
                    const auto level = [](std::string_view s) { return s == "min" ? 0 : s == "max" ? 2 : 1; };
                    box.alignX = level(std::string_view(align).substr(1, 3));
                    box.alignY = level(std::string_view(align).substr(5, 3));
                }
            } else {
                box.slice = equalsNoCase(word, "slice");
            }
            ++words;
        }
    }
    return box;
}

// La matriz de una ventana con viewBox (SVG 1.1, 7.8): escala y alineación según preserveAspectRatio.
Matrix viewBoxMatrix(const ViewBox& box, double width, double height)
{
    Matrix m;
    const double sx = width / box.w, sy = height / box.h;
    if (box.none) {
        m.a = sx;
        m.d = sy;
        m.e = -box.x * sx;
        m.f = -box.y * sy;
        return m;
    }
    const double s = box.slice ? std::max(sx, sy) : std::min(sx, sy);
    m.a = s;
    m.d = s;
    m.e = -box.x * s + box.alignX * (width - box.w * s) / 2.0;
    m.f = -box.y * s + box.alignY * (height - box.h * s) / 2.0;
    return m;
}

Matrix translation(double x, double y)
{
    Matrix m;
    m.e = x;
    m.f = y;
    return m;
}

// Un trazado o una lista de puntos: de ellos se lee como mucho «room» curvas. true si quedó algo sin leer por el tope.
bool pointsToLines(std::vector<Geometry>& shapes, std::string_view text, bool close, std::size_t room)
{
    Numbers reader(text);
    std::optional<Vec2> first, previous;
    std::size_t made = 0, points = 0;
    while (true) {
        const auto x = reader.number();
        const auto y = x ? reader.number() : std::nullopt;
        if (!x || !y) {
            break;
        }
        const Vec2 p{*x, *y};
        ++points;
        if (previous && !nearly(*previous, p)) {
            if (made >= room) {
                return true;
            }
            shapes.push_back(Line{*previous, p});
            ++made;
        }
        if (!first) {
            first = p;
        }
        previous = p;
    }
    if (close && points > 2 && !nearly(*previous, *first)) {
        if (made >= room) {
            return true;
        }
        shapes.push_back(Line{*previous, *first});
    }
    return false;
}

// Las curvas de una forma básica (path, rect, circle, ellipse, line, polyline, polygon) en sus propias coordenadas. Como
// mucho «room» curvas de trazados y listas de puntos; true si el tope cortó la lectura.
bool shapesOf(const Element& el, std::vector<Geometry>& shapes, std::size_t room, std::size_t maxData)
{
    const std::string_view name = el.name();
    if (name == "path") {
        if (const auto d = el.attr("d")) {
            return parsePath(shapes, d->substr(0, maxData), room);
        }
    } else if (name == "rect") {
        const double x = attribute(el, "x"), y = attribute(el, "y"), w = attribute(el, "width"), h = attribute(el, "height");
        double rx = attribute(el, "rx", -1.0), ry = attribute(el, "ry", -1.0);
        if (rx < 0 && ry >= 0) {
            rx = ry;
        }
        if (ry < 0 && rx >= 0) {
            ry = rx;
        }
        if (!(w > 0 && h > 0)) {
            return false;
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
        const double r = attribute(el, "r");
        if (r > 0) {
            shapes.push_back(Circle{{attribute(el, "cx"), attribute(el, "cy")}, r});
        }
    } else if (name == "ellipse") {
        const double rx = attribute(el, "rx"), ry = attribute(el, "ry");
        if (rx > 0 && ry > 0) {
            const Vec2 c{attribute(el, "cx"), attribute(el, "cy")};
            if (std::abs(rx - ry) < 1e-12) {
                shapes.push_back(Circle{c, rx});
            } else if (rx > ry) {
                shapes.push_back(Ellipse{c, rx, ry, 0.0});
            } else {
                shapes.push_back(Ellipse{c, ry, rx, kPi / 2.0});
            }
        }
    } else if (name == "line") {
        const Vec2 a{attribute(el, "x1"), attribute(el, "y1")}, b{attribute(el, "x2"), attribute(el, "y2")};
        if (!nearly(a, b)) {
            shapes.push_back(Line{a, b});
        }
    } else if (name == "polyline" || name == "polygon") {
        if (const auto points = el.attr("points")) {
            return pointsToLines(shapes, points->substr(0, maxData), name == "polygon", room);
        }
    }
    return false;
}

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

// Lo que no se dibuja nunca por sí solo (los «symbol» y lo de los «defs» se dibujan solo a través de «use»).
const std::set<std::string, std::less<>> kNotRendered = {"defs",   "clipPath", "mask",  "symbol",         "pattern",        "marker",
                                                         "metadata", "style",  "title", "desc",           "script",         "linearGradient",
                                                         "radialGradient", "filter", "font", "font-face", "cursor"};
// Lo que se dibujaría pero no se importa: se cuenta para el aviso (sin entrar en sus hijos, p. ej. los tspan).
const std::set<std::string, std::less<>> kUnsupported = {"text", "image", "foreignObject", "video", "audio", "iframe", "canvas"};

// Lo que se sabe de un elemento sin depender de dónde se dibuje. Se calcula una vez por visita; los elementos «pesados»
// (con atributos largos) que se copian con «use» lo guardan para no volver a analizarlos en cada copia.
struct Info {
    Visibility style;
    Matrix transform;
    // use
    int target = 0;  // índice del elemento referenciado, o uno de los kUse… de abajo
    double x = 0, y = 0;
    // use, svg y symbol
    std::optional<double> width, height;
    bool badSize = false;
    // svg y symbol
    std::optional<ViewBox> viewBox;
    bool badViewBox = false;
    // las curvas del elemento (solo en los que se guardan)
    std::vector<Geometry> shapes;
    bool shapesDone = false;
    bool shapesCut = false;
};
constexpr int kUseNoHref = -1;
constexpr int kUseExternal = -2;
constexpr int kUseMissing = -3;

// Recorre el árbol, junta las curvas ya pasadas por la matriz final (en milímetros, con el volteo de la raíz), siguiendo los
// «use», y cuenta lo que no se pudo dibujar.
class Renderer {
public:
    explicit Renderer(const Document& doc)
        : doc_(doc)
    {
        root_.d = -1.0;
        // Casi siempre sale por lo menos una curva por elemento: evita crecer el vector por duplicación (y su copia).
        geometry.reserve(std::min(kMaxCurves, doc.nodes.size()));
    }

    void run()
    {
        for (int child = doc_.nodes.front().firstChild; child >= 0; child = doc_.nodes[std::size_t(child)].nextSibling) {
            visit(child, root_, true, 0);
        }
        flushPending();
    }

    std::vector<Geometry> geometry;  // el resultado
    int invalid = 0;                 // curvas con números absurdos o a más de 10 km
    int collapsed = 0;               // curvas que una matriz singular o casi singular dejó sin forma
    bool haveRoot = false;
    bool rootHidden = false;
    bool haveHeight = false;
    double unitScale = 25.4 / 96.0;
    double viewX = 0.0, viewY = 0.0, viewH = 0.0;
    std::map<std::string, std::set<int>> unsupported;  // tipo → elementos (sin contar dos veces las copias)
    int cycles = 0;
    std::set<std::string> cycleIds;
    int missing = 0;
    int external = 0;
    int viewBoxWithoutSize = 0;
    std::set<int> badViewBoxes;  // elementos con un viewBox que no se puede usar
    std::set<int> badSizes;      // «use» con ancho o alto cero o negativo
    int tooDeep = 0;
    bool exploded = false;
    bool tooManyCurves = false;
    bool tooMuchWork = false;

private:
    // --- Lo que se sabe de cada elemento ---

    void ensureIds()
    {
        if (idsBuilt_) {
            return;
        }
        idsBuilt_ = true;
        for (std::size_t i = 1; i < doc_.nodes.size(); ++i) {
            if (const auto id = Element{doc_, doc_.nodes[i]}.attr("id")) {
                ids_.emplace(*id, int(i));  // si se repite, vale el primero
            }
        }
    }

    Info compute(const Element& el)
    {
        Info info;
        info.style = visibilityOf(el);
        if (const auto t = el.attr("transform")) {
            info.transform = parseTransform(*t);
        }
        const std::string_view name = el.name();
        if (name == "use") {
            info.x = attribute(el, "x");
            info.y = attribute(el, "y");
            info.width = userLength(el, "width", info.badSize);
            info.height = userLength(el, "height", info.badSize);
            auto href = el.attr("href");
            if (!href) {
                href = el.attr("xlink:href");
            }
            if (!href) {
                info.target = kUseNoHref;
            } else {
                const std::string_view target = trimView(*href);
                if (target.empty() || target.front() != '#') {
                    info.target = kUseExternal;
                } else {
                    ensureIds();
                    const auto found = ids_.find(target.substr(1));
                    info.target = found == ids_.end() ? kUseMissing : found->second;
                }
            }
        } else if (name == "svg" || name == "symbol") {
            info.width = userLength(el, "width", info.badSize);
            info.height = userLength(el, "height", info.badSize);
            bool valid = true;
            info.viewBox = parseViewBox(el, valid);
            info.badViewBox = !valid;
        }
        return info;
    }

    // La información del elemento: guardada si es de los pesados y se visita a través de «use»; si no, en «scratch».
    Info& infoOf(int index, const Element& el, Info& scratch)
    {
        if (useLevel_ == 0 || el.node.attrBytes <= kHeavyAttributeBytes) {
            scratch = compute(el);
            return scratch;
        }
        const auto found = cache_.find(index);
        if (found != cache_.end()) {
            return found->second;
        }
        return cache_.emplace(index, compute(el)).first->second;
    }

    // --- Salida ---

    // Una curva con la matriz que lleva el volteo de la raíz y el elemento. Antes de conocer la raíz (un SVG con formas fuera
    // de la etiqueta «svg») espera en «pending».
    void emit(const Geometry& g, const Matrix& m)
    {
        if (!haveRoot) {
            pending_.emplace_back(g, m);
            return;
        }
        convert(g, m);
    }

    void flushPending()
    {
        std::vector<std::pair<Geometry, Matrix>> waiting;
        waiting.swap(pending_);
        for (const auto& [g, m] : waiting) {
            convert(g, m);
        }
    }

    // La altura del documento en unidades de usuario fija dónde queda el eje Y invertido: la base del viewBox es y = 0.
    // Matriz final = (escala de unidades) · (voltear Y respecto a la base del viewBox) · (matriz del elemento sin el volteo).
    void convert(const Geometry& g, const Matrix& m)
    {
        // «m» ya lleva el volteo de la raíz (d = −1) por la multiplicación; se le pone el desplazamiento del viewBox.
        Matrix full = m;
        full.f += viewH + viewY;  // y' = −y + (viewY + viewH), a la base del viewBox
        full.e -= viewX;
        Matrix finish;
        finish.a = unitScale;
        finish.d = unitScale;
        full = finish * full;
        // Números absurdos (infinitos, «nan», 1e300…): la curva no llega al sketch y se avisa.
        if (!finite(full) || !std::isfinite(extent(g))) {
            ++invalid;
            return;
        }
        converted_.clear();
        if (!addCurve(converted_, g, full)) {
            ++collapsed;
            return;
        }
        for (Geometry& out : converted_) {
            if (extent(out) <= kMaxCoordinate) {
                geometry.push_back(std::move(out));
            } else {
                ++invalid;
            }
        }
    }

    // --- Recorrido ---

    void visit(int index, const Matrix& parent, bool visible, int depth)
    {
        if (useLevel_ > 0 && ++useVisits_ > kMaxUseVisits) {
            exploded = true;
            return;
        }
        const Node& node = doc_.nodes[std::size_t(index)];
        const Element el{doc_, node};
        const std::string_view name = el.name();
        if (kNotRendered.contains(name)) {
            return;
        }
        if (depth > kMaxRenderDepth) {
            ++tooDeep;
            return;
        }
        Info scratch;
        Info& info = infoOf(index, el, scratch);
        if (info.style.displayNone) {
            if (name == "svg" && !haveRoot) {
                haveRoot = true;  // la raíz existe, pero está oculta: no se dibuja nada
                rootHidden = true;
            }
            return;  // ni él ni sus hijos
        }
        if (info.style.visibility == Visibility::Mode::Hidden) {
            visible = false;  // se hereda, pero un hijo puede volver a «visible»
        } else if (info.style.visibility == Visibility::Mode::Visible) {
            visible = true;
        }
        Matrix current = parent * info.transform;
        if (name == "svg") {
            if (!haveRoot) {
                setUpRoot(el, info);
            } else {
                // Un svg anidado es una ventana nueva: x, y y su viewBox al ancho y alto.
                current = current * translation(attribute(el, "x"), attribute(el, "y"));
                current = current * viewport(index, info, info.width, info.height, false);
            }
        } else if (name == "use") {
            visitUse(index, info, current, visible, depth);
            return;
        } else if (kUnsupported.contains(name)) {
            if (visible) {
                unsupported[std::string(name)].insert(index);
            }
            return;
        }
        if (visible) {
            emitShapes(el, info, current);
        }
        path_.push_back(index);
        for (int child = node.firstChild; child >= 0; child = doc_.nodes[std::size_t(child)].nextSibling) {
            visit(child, current, visible, depth + 1);
        }
        path_.pop_back();
    }

    // Las curvas del elemento a la salida: de la lista guardada si el elemento es pesado, o leídas ahora.
    void emitShapes(const Element& el, Info& info, const Matrix& current)
    {
        const std::string_view name = el.name();
        if (name != "path" && name != "rect" && name != "circle" && name != "ellipse" && name != "line" && name != "polyline" && name != "polygon") {
            return;
        }
        if (emitted_ >= kMaxCurves) {
            tooManyCurves = true;
            exploded = exploded || useLevel_ > 0;
            return;
        }
        const std::vector<Geometry>* list = &info.shapes;
        bool cut = info.shapesCut;
        if (!info.shapesDone) {
            // Lo guardado entre todos los elementos no pasa del tope de curvas (si no cupiera, se vuelve a leer en cada copia,
            // y eso gasta del presupuesto de trabajo).
            const bool keep = useLevel_ > 0 && el.node.attrBytes > kHeavyAttributeBytes && cachedCurves_ < kMaxCurves;
            std::vector<Geometry>& target = keep ? info.shapes : scratchShapes_;
            target.clear();
            // Cada análisis de un trazado ("d") o de unos puntos ("points") gasta del presupuesto de trabajo, también cuando se
            // repite; los demás atributos no cuentan. Si no cabe entero, se lee hasta donde llegue el presupuesto y se avisa.
            std::size_t dataLength = 0;
            if (name == "path") {
                dataLength = el.attr("d").value_or(std::string_view()).size();
            } else if (name == "polyline" || name == "polygon") {
                dataLength = el.attr("points").value_or(std::string_view()).size();
            }
            const std::size_t allowed = kMaxParsedBytes - parsedBytes_;
            if (dataLength > allowed) {
                tooMuchWork = true;
                dataLength = allowed;
            }
            parsedBytes_ += dataLength;
            cut = shapesOf(el, target, keep ? kMaxCurves - cachedCurves_ : kMaxCurves - emitted_, dataLength);
            if (keep) {
                cachedCurves_ += target.size();
                info.shapesDone = true;
                info.shapesCut = cut;
            }
            list = &target;
        }
        if (cut) {
            tooManyCurves = true;
        }
        for (const Geometry& g : *list) {
            if (emitted_ >= kMaxCurves) {
                tooManyCurves = true;
                exploded = exploded || useLevel_ > 0;
                break;
            }
            ++emitted_;
            emit(g, current);
        }
    }

    // «use»: una copia del elemento referenciado, movida x, y (la matriz ya trae el transform del propio use).
    void visitUse(int index, const Info& use, const Matrix& current, bool visible, int depth)
    {
        if (use.target == kUseNoHref || use.target == kUseMissing) {
            ++missing;
            return;
        }
        if (use.target == kUseExternal) {
            ++external;
            return;
        }
        const int referenced = use.target;
        if (referenced == index || std::ranges::find(path_, referenced) != path_.end()) {
            ++cycles;
            if (cycleIds.size() < 3) {
                const Element el{doc_, doc_.nodes[std::size_t(index)]};
                const auto href = el.attr("href") ? el.attr("href") : el.attr("xlink:href");
                cycleIds.insert(std::string(trimView(href.value_or(""))));
            }
            return;
        }
        const Matrix moved = current * translation(use.x, use.y);
        const Node& node = doc_.nodes[std::size_t(referenced)];
        const Element target{doc_, node};
        path_.push_back(index);
        ++useLevel_;
        if (target.name() == "symbol") {
            // Un symbol es una ventana: su viewBox se ajusta al ancho y alto del use (o del propio symbol).
            Info scratch;
            const Info& symbol = infoOf(referenced, target, scratch);
            if (!symbol.style.displayNone) {
                const bool symbolVisible = symbol.style.visibility == Visibility::Mode::Hidden    ? false
                                           : symbol.style.visibility == Visibility::Mode::Visible ? true
                                                                                                  : visible;
                auto width = use.width;
                auto height = use.height;
                if (!width || !height) {
                    width = width ? width : symbol.width;
                    height = height ? height : symbol.height;
                }
                if (use.badSize) {
                    badSizes.insert(index);
                }
                const Matrix inside = moved * viewport(referenced, symbol, width, height, use.badSize);
                path_.push_back(referenced);
                for (int child = node.firstChild; child >= 0; child = doc_.nodes[std::size_t(child)].nextSibling) {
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
    Matrix viewport(int index, const Info& info, std::optional<double> width, std::optional<double> height, bool sizeAlreadyReported)
    {
        if (info.badViewBox) {
            badViewBoxes.insert(index);
        }
        if (!info.viewBox) {
            return {};
        }
        if (!width || !height) {
            if (!sizeAlreadyReported) {
                ++viewBoxWithoutSize;
            }
            return {};
        }
        return viewBoxMatrix(*info.viewBox, *width, *height);
    }

    void setUpRoot(const Element& el, const Info& info)
    {
        haveRoot = true;
        if (info.badViewBox) {
            badViewBoxes.insert(0);
        }
        // Ancho y alto del documento en mm (0 = no vienen o no tienen unidad que se pueda convertir).
        double widthMm = 0.0;
        double heightMm = 0.0;
        if (const auto it = el.attr("width")) {
            widthMm = lengthMm(*it).value_or(0.0);
        }
        if (const auto it = el.attr("height")) {
            heightMm = lengthMm(*it).value_or(0.0);
        }
        if (info.viewBox) {
            unitScale = widthMm > 0.0 ? widthMm / info.viewBox->w : heightMm > 0.0 ? heightMm / info.viewBox->h : 25.4 / 96.0;
            viewX = info.viewBox->x;
            viewY = info.viewBox->y;
            viewH = info.viewBox->h;
            haveHeight = true;
        } else if (heightMm > 0.0) {
            unitScale = 25.4 / 96.0;
            viewH = heightMm / unitScale;
            haveHeight = true;
        }
        flushPending();
    }

    const Document& doc_;
    Matrix root_;
    std::vector<int> path_;                   // elementos y «use» por los que se va (para ver los ciclos)
    std::vector<Geometry> scratchShapes_;     // reutilizado entre elementos
    std::vector<Geometry> converted_;         // reutilizado entre curvas
    std::vector<std::pair<Geometry, Matrix>> pending_;  // curvas de antes de la etiqueta «svg» (casi nunca hay)
    std::unordered_map<std::string_view, int> ids_;
    bool idsBuilt_ = false;
    std::unordered_map<int, Info> cache_;
    int useLevel_ = 0;
    std::size_t useVisits_ = 0;
    std::size_t emitted_ = 0;
    std::size_t cachedCurves_ = 0;  // curvas guardadas en la caché
    std::size_t parsedBytes_ = 0;
};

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
std::vector<std::string> notesOf(const Renderer& r, const Document& doc)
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
        notes.push_back("el SVG multiplica sus «use» (más de 1 000 000 de elementos copiados): solo se dibujaron las primeras copias");
    }
    if (r.tooMuchWork) {
        notes.push_back("el SVG exige demasiado trabajo (más de 128 MB de trazados y puntos): lo que faltaba no se importó");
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
    if (!r.badSizes.empty()) {
        notes.push_back(plural(r.badSizes.size(), "«use» con ancho o alto cero o negativo", "«use» con ancho o alto cero o negativo") +
                        ": se dibujaron sin escalar");
    }
    if (!r.badViewBoxes.empty()) {
        notes.push_back(plural(r.badViewBoxes.size(), "viewBox no válido", "viewBox no válidos") +
                        " (hacen falta cuatro números y un ancho y un alto mayores que cero): se ignoraron");
    }
    if (doc.tooDeep > 0) {
        notes.push_back("el SVG anida los elementos en más de 100 niveles: " + plural(std::size_t(doc.tooDeep), "elemento sin importar", "elementos sin importar"));
    }
    if (r.tooDeep > 0) {
        notes.push_back("el SVG tiene más de 200 niveles de «use» encadenados o de elementos: " +
                        plural(std::size_t(r.tooDeep), "elemento sin dibujar", "elementos sin dibujar"));
    }
    if (r.tooManyCurves) {
        notes.push_back("el dibujo pasa de 1 000 000 curvas: solo se importaron las primeras");
    }
    if (r.invalid > 0) {
        notes.push_back(plural(std::size_t(r.invalid), "curva", "curvas") + " con coordenadas no válidas o a más de 10 km");
    }
    if (r.collapsed > 0) {
        notes.push_back(plural(std::size_t(r.collapsed), "curva", "curvas") +
                        " sin importar: una transformación (escala 0 o tan pequeña que no deja tamaño) las dejó sin forma");
    }
    if (doc.incomplete) {
        notes.push_back("el SVG está incompleto o tiene etiquetas mal cerradas: se importó lo que se pudo leer");
    }
    if (r.rootHidden) {
        notes.push_back("la etiqueta «svg» está oculta (display:none): no se dibujó nada");
    } else if (!r.haveRoot) {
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
    if (text->size() >= std::numeric_limits<std::uint32_t>::max()) {
        drawing.skipped.push_back("el archivo SVG pasa de 4 GB: no se importó nada");
        return drawing;
    }
    const Document doc = parseDocument(*text);
    Renderer renderer(doc);
    renderer.run();
    drawing.geometry = std::move(renderer.geometry);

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
    drawing.skipped = notesOf(renderer, doc);
    return drawing;
}

// Todo el contenido del flujo de una vez (con el tamaño ya conocido si el flujo lo permite: sin copias de crecimiento).
std::string slurp(std::istream& in)
{
    std::string text;
    const auto start = in.tellg();
    if (start != std::istream::pos_type(-1)) {
        in.seekg(0, std::ios::end);
        const auto end = in.tellg();
        in.seekg(start);
        if (end != std::istream::pos_type(-1) && end >= start) {
            text.resize(std::size_t(end - start));
            in.read(text.data(), std::streamsize(text.size()));
            text.resize(std::size_t(in.gcount()));
            // Un archivo abierto en modo texto puede devolver menos bytes que su tamaño: lo que falte se lee igualmente.
            text.append(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            return text;
        }
        in.clear();
    }
    return std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

} // namespace

DxfDrawing readSvg(std::istream& in)
{
    // Todo o nada: si algo falla a medias (memoria, un archivo dañado que se nos escapó) no sale un dibujo parcial ni una
    // excepción hacia la interfaz, sino un dibujo vacío que lo dice.
    try {
        return readSvgText(slurp(in));
    } catch (const std::exception&) {
        DxfDrawing failed;
        failed.skipped.push_back("no se pudo leer el SVG (archivo dañado o memoria insuficiente): no se importó nada");
        return failed;
    }
}

} // namespace nuf::sketch
