#pragma once

// Herramientas generadoras (tipo MakerLab): hacen unas preguntas y producen un diseño normal (operaciones del
// historial ligadas a parámetros con nombre, cuerpos con nombre y un componente), que luego se puede seguir
// editando con el resto del CAD. Aquí solo está la receta; la interfaz y el comando que la aplica, aparte.

#include <nuf/document/Document.hpp>
#include <nuf/document/Feature.hpp>

#include <nuf/sketch/Sketch.hpp>

#include <array>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace nuf::document {

// Una pregunta del formulario del generador.
struct GeneratorField {
    enum class Kind { Length, Choice, Text, Font, Count, Angle };
    bool multiline = false;            // Text: varias líneas (un cuadro de texto en vez de una línea)
    std::string key;
    std::string label;
    std::string hint;                  // ayuda breve bajo el campo
    std::string group;                 // sección plegable de la interfaz en que va (vacía: sin sección)
    Kind kind = Kind::Length;
    double value = 0.0;                // valor por defecto, o la opción elegida (Choice)
    double min = 0.0;                  // mm (Length), cantidad (Count) o grados (Angle)
    double max = 100000.0;
    std::vector<std::string> choices;  // Choice
    std::string text;                  // valor por defecto de Text y Font (la fuente vacía = la de la interfaz)
    // Solo se muestra si la pregunta «showKey» (de opciones) vale «showIndex» (vacía: siempre).
    std::string showKey;
    int showIndex = 0;
};

// Lo elegido en el formulario: números (longitudes en mm, opciones como índice) y textos.
struct GeneratorValues : std::map<std::string, double> {
    std::map<std::string, std::string> texts;
};

// El contorno de un texto como curvas del sketch (letras en el plano XY, la base del texto en Y = 0, empezando
// en X = 0): lo pone la interfaz, que es la que sabe de fuentes.
using TextOutliner =
    std::function<std::vector<sketch::Geometry>(const std::string& text, double height, const std::string& family)>;
void setTextOutliner(TextOutliner outliner);
std::vector<sketch::Geometry> textOutline(const std::string& text, double height, const std::string& family);

// Las operaciones de una receta que usan el sketch hecho en la misma receta lo nombran con este id; al aplicarla
// se cambia por el real.
constexpr FeatureId kRecipeSketch = 0x7FFFFFF0;
// Las uniones y los enlaces de una receta nombran a otras operaciones de la misma receta (Fase 21): un enlace, a sus
// uniones con «kRecipeFeatureBase + k» (k = el lugar de la unión en la receta); una unión, al eje de un cuerpo con una
// referencia «@axis:#k» (k = el lugar de la operación que lo crea). Al aplicarla se cambian por los ids reales.
constexpr FeatureId kRecipeFeatureBase = 0x7FFF0000;
// Una copia de la operación con el sketch de la receta y las operaciones de la receta ya resueltos: «ids» son los ids
// de las operaciones anteriores de la receta, por su lugar.
std::unique_ptr<Feature> instantiate(const Feature& feature, FeatureId recipeSketch, const std::vector<FeatureId>& ids = {});

// Lo que hace un generador: parámetros, operaciones y cómo llamar a los cuerpos que salgan.
struct Recipe {
    std::vector<Parameter> parameters;
    std::vector<std::unique_ptr<Feature>> features;
    std::vector<std::string> bodyNames;  // los de los cuerpos nuevos, en el orden en que salen
    std::vector<int> fixedBodies;        // cuáles de ellos (por ese orden) salen fijos (Fase 21)
    std::string component;               // al que se agrupan (vacío: ninguno)
    // De dónde sale (id del generador, sufijo y respuestas codificadas); lo pone quien arma la receta para que
    // las operaciones queden marcadas y se pueda reabrir el formulario. «lead» lo pone el comando.
    GeneratorOrigin origin;
    // Cuánto se corrió todo en X e Y (mm) para no pisar lo que ya había (0: salió en el origen, como siempre). Solo informa:
    // el desplazamiento ya está aplicado en las operaciones.
    double placedX = 0.0;
    double placedY = 0.0;
};

class Generator {
public:
    virtual ~Generator() = default;

    virtual std::string id() const = 0;
    virtual std::string title() const = 0;
    // A qué familia pertenece («Cajas», «Letreros», «Engranajes»): la pestaña y el menú Herramientas las agrupan así.
    virtual std::string category() const { return "Otros"; }
    virtual std::string description() const = 0;
    // Un resumen de lo que saldría con esos valores (relación de transmisión…), para mostrarlo en el formulario.
    virtual std::string summary(const GeneratorValues& /*values*/) const { return {}; }
    // Nombre del icono (de la interfaz) de su botón.
    virtual std::string icon() const { return "lightbox-solid"; }
    virtual std::vector<GeneratorField> fields() const = 0;
    // Dónde se dibuja la flecha de una medida mientras se edita su pregunta: a lo largo de «axis» (x, y o z), sobre el
    // cuerpo «body» de la receta (por orden de salida), desde su borde mínimo (suma el valor) o máximo (lo resta), por
    // el centro del cuerpo en los otros ejes. Solo las preguntas que son una medida sobre una pieza.
    struct ArrowSpec {
        int body = 0;
        char axis = 'x';
        bool fromMax = false;
        bool centered = false;  // la flecha va centrada en el punto de partida, de -valor/2 a +valor/2 (un diámetro)
        // Para lo que no está en un borde (un poste, un agujero): dónde empieza la flecha, a partir de la esquina mínima
        // de la caja del cuerpo, en X, Y y Z (kCenter = el centro del cuerpo en ese eje). Con esto puesto, «fromMax» no cuenta.
        std::function<std::array<double, 3>(const GeneratorValues&)> at{};
        // Si la medida no es el valor de la pregunta sino un cálculo con las respuestas (el Ø primitivo de un engranaje).
        std::function<double(const GeneratorValues&)> length{};
        // El eje, si depende de las respuestas (el agujero del cable va por una pared u otra).
        std::function<char(const GeneratorValues&)> axisOf{};
    };
    // Con «body» = kWorld, «at» da el punto en coordenadas del diseño (el generador coloca sus piezas en el origen): no
    // depende de la caja de ningún cuerpo, que se corre si la pieza lleva patas, clips o bisagra.
    static constexpr int kWorld = -1;
    static constexpr double kCenter = std::numeric_limits<double>::quiet_NaN();
    virtual std::map<std::string, ArrowSpec> arrows() const { return {}; }
    // Dónde se dibuja el arco de una pregunta que es un ángulo (grados): alrededor del eje «axis» (x, y o z) que pasa por
    // «center» (coordenadas del diseño), empezando en la dirección «startAxis» (con «startSign» = ±1) a «radius» mm del centro
    // y girando el valor de la pregunta. Sirve igual para cualquier generador; la interfaz solo lo dibuja.
    struct ArcSpec {
        char axis = 'z';
        char startAxis = 'y';
        double startSign = 1.0;
        std::function<std::array<double, 3>(const GeneratorValues&)> center{};
        std::function<double(const GeneratorValues&)> radius{};
    };
    virtual std::map<std::string, ArcSpec> arcs() const { return {}; }
    // «suffix» se agrega a los nombres de los parámetros (« », «_2», «_3»…) para no chocar con los que ya haya.
    // Arma la receta con «build» (las piezas alrededor del origen) y, si «values» trae lo ocupado del diseño (setOccupied)
    // y lo generado lo pisaría, la corre a un sitio libre (placeClear). Todos los que arman recetas pasan por aquí.
    Recipe make(const GeneratorValues& values, const std::string& suffix) const;
    // La receta tal cual, con las piezas alrededor del origen (lo que cada generador sabe hacer).
    virtual Recipe build(const GeneratorValues& values, const std::string& suffix) const = 0;

    // Los valores por defecto de las preguntas.
    GeneratorValues defaults() const;
};

// Sitio libre (MD8). «setOccupied» anota en las respuestas la caja (en planta, XY) de los cuerpos que ya hay: así, el
// sitio queda guardado con las respuestas y reabrir el generador, deshacer o abrir el archivo dan la misma colocación.
// Sin cuerpos no anota nada (las respuestas, y la receta, quedan exactamente como siempre).
void setOccupied(GeneratorValues& values, const std::vector<Body>& bodies);
// Copia a «values» lo ocupado que traiga «from» (al reabrir, se conserva el sitio de entonces).
void copyOccupied(GeneratorValues& values, const GeneratorValues& from);
// Si la caja de lo que sale de la receta pisa lo ocupado de «values» (en planta), corre toda la receta: a la derecha de
// lo ocupado (+X) con un margen de 10 mm o el 10 % de lo generado, el mayor; si alguna operación no se puede correr en
// X (un engranaje sobre un plano lateral), hacia +Y. Devuelve si la corrió (y lo anota en placedX/placedY).
bool placeClear(Recipe& recipe, const GeneratorValues& values);

// Las respuestas de un formulario como texto (para guardarlas en las operaciones) y de vuelta.
std::string encodeValues(const GeneratorValues& values);
GeneratorValues decodeValues(const std::string& text);

// Todos los generadores.
const std::vector<const Generator*>& generators();
const Generator* findGenerator(const std::string& id);

// El primer sufijo («», «_2», «_3»…) con el que ningún parámetro de la receta choca con los del documento.
std::string freeSuffix(const Document& doc, const Generator& generator, const GeneratorValues& values);
// Lo mismo con una copia de los parámetros del documento: para un hilo de trabajo (arma la receta, que puede tardar).
std::string freeSuffix(const std::vector<Parameter>& used, const Generator& generator, const GeneratorValues& values);

// Las operaciones que salieron de un mismo generador (las que tienen ese «lead»), en el orden del historial.
std::vector<FeatureId> generatedGroup(const Document& doc, FeatureId lead);

// Aplica la receta a un documento (parámetros, operaciones al final del historial y nombres de cuerpos).
// Sirve para la vista previa en un documento vacío; el comando de la interfaz hace lo mismo con deshacer.
void applyRecipe(Document& doc, const Recipe& recipe);

// El nombre del componente de una receta con su número: «Par de engranajes 1», y el siguiente que se haga, «… 2»
// (el menor número que no está ya en uso). Vacío si la receta no agrupa.
std::string numberedComponent(const std::map<std::string, BodyInfo>& info, const std::string& base);

} // namespace nuf::document
