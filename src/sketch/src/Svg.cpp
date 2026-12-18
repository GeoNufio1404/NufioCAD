#include "SvgSupport.hpp"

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

using namespace svg;


namespace {


// --- Lectura del XML -----------------------------------------------------------------------------------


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
