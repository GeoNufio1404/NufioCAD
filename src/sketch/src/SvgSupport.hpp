#pragma once

// Piezas internas del lector de SVG compartidas por Svg.cpp, SvgPath.cpp y SvgXml.cpp. No es API pública.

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

namespace nuf::sketch::svg {

inline constexpr double kPi = std::numbers::pi;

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

// Límites contra archivos dañados o hechos para colgar el programa. Son de TRABAJO (no solo de elementos): visitas por «use»,
// curvas y bytes de trazados. Lo que no pasa por esos contadores se acota por otro lado: lo que cuesta un elemento «ligero»
// (hasta 256 bytes contando 8 por atributo) es pequeño por construcción, y uno «pesado» se analiza una sola vez.
inline constexpr std::size_t kMaxNesting = 100;          // niveles de etiquetas que se leen
inline constexpr int kMaxRenderDepth = 200;               // niveles al dibujar, contando los «use» encadenados
inline constexpr std::size_t kMaxUseVisits = 1000000;     // elementos visitados a través de «use» (cada copia cuenta)
inline constexpr std::size_t kMaxCurves = 1000000;        // curvas en todo el dibujo (se aplica mientras se lee cada trazado)
inline constexpr std::size_t kMaxParsedBytes = std::size_t(128) << 20;  // bytes de trazados y puntos analizados (cada análisis cuenta)
inline constexpr std::size_t kHeavyAttributeBytes = 256;  // un elemento con más atributos que esto se analiza una sola vez
inline constexpr double kMaxCoordinate = 1e7;             // mm (10 km): más lejos es un número absurdo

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

// Definidos en SvgPath.cpp y SvgXml.cpp.
std::string_view trimView(std::string_view s);
Matrix parseTransform(std::string_view text);
std::optional<double> lengthMm(std::string_view text);
bool addCurve(std::vector<Geometry>& out, const Geometry& g, const Matrix& m);
bool nearly(Vec2 a, Vec2 b);
void svgArc(std::vector<Geometry>& out, Vec2 from, Vec2 to, double rx, double ry, double phiDeg, bool large, bool sweep);
bool parsePath(std::vector<Geometry>& out, std::string_view text, std::size_t room);
Document parseDocument(std::string_view text);

} // namespace nuf::sketch::svg
