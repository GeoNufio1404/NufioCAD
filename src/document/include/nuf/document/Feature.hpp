#pragma once

// Operación del historial y el estado del modelo que van construyendo.

#include <nuf/geometry/Shape.hpp>
#include <nuf/sketch/Plane.hpp>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace nuf::document {

// Identificador estable de una operación (no cambia al reordenar).
using FeatureId = std::uint64_t;

// De qué generador (Lightbox, Caja con tapa…) salió una operación y con qué respuestas, para poder reabrir su formulario.
// Todas las de un mismo resultado comparten «lead» (el id de la primera); solo la primera guarda «values».
struct GeneratorOrigin {
    std::string generator;  // id del generador
    std::string suffix;     // el de los nombres de sus parámetros («», «_2»…)
    std::string values;     // las respuestas, codificadas con encodeValues (Generators.hpp)
    FeatureId lead = 0;     // 0: no viene de un generador
    bool operator==(const GeneratorOrigin&) const = default;
};

struct Body {
    std::string key;   // estable: «f<id>» de la operación que lo creó
    std::string name;  // «Cuerpo1»
    geometry::Shape shape;
    std::string color{};  // «#rrggbb» elegido por el usuario; vacío: el gris de siempre
};

// Sketch ya colocado en su plano.
struct SketchOutput {
    std::shared_ptr<const sketch::Sketch> sketch;
    sketch::Plane plane;
};

// Eje de construcción: una recta por un punto, con dirección unitaria.
struct AxisLine {
    sketch::Vec3 point;
    sketch::Vec3 direction{0.0, 0.0, 1.0};
};

// Lo que una unión deja dicho para que un enlace de movimiento (Fase 21) pueda mover lo que ella colocó: el eje o la
// guía por donde se mueve y qué cuerpos van con ella. «dof»: 0 = gira alrededor de «direction», 1 = se desliza por
// «xAxis», 2 = se desliza por «direction».
struct JointAxis {
    sketch::Vec3 origin;
    sketch::Vec3 direction{0.0, 0.0, 1.0};
    sketch::Vec3 xAxis{1.0, 0.0, 0.0};
    int dof = 0;
    std::vector<std::string> moved;  // claves de los cuerpos que mueve
};

// Resultado acumulado tras una operación.
struct ModelState {
    std::map<FeatureId, JointAxis> joints;      // las uniones que no son rígidas, por id
    std::vector<Body> bodies;
    std::map<FeatureId, SketchOutput> sketches;
    std::map<FeatureId, sketch::Plane> planes;  // planos de construcción
    std::map<FeatureId, AxisLine> axes;         // ejes de construcción
    // El sólido con que cada operación de modelado (extruir, revolver, agujero, cilindro, rosca…) cortó, unió o creó, y cuál de
    // las operaciones era (0 Unir, 1 Cortar, 2 Intersecar, 3 Cuerpo nuevo): el patrón y el espejo de una operación lo repiten.
    struct OperationTool {
        geometry::Shape shape;
        int operation = 0;
    };
    std::map<FeatureId, OperationTool> operationTools;
    int bodiesCreated = 0;  // los cuerpos que se han creado (en total)
    std::set<std::string> fixedBodies;          // las claves de los cuerpos fijos (Fase 21): el documento las pone
    std::map<std::string, int> bodyNameCounts;  // cuántos van de cada clase («Caja» → 2), para numerar «Caja 3»

    std::vector<geometry::Shape> shapes() const;
    // Cuerpo y cara que señala la referencia, en cualquier cuerpo.
    struct FaceHit {
        std::size_t body = 0;
        int face = 0;
    };
    std::optional<FaceHit> findFace(const geometry::ElementRef& ref) const;
    struct EdgeHit {
        std::size_t body = 0;
        int edge = 0;
    };
    std::optional<EdgeHit> findEdge(const geometry::ElementRef& ref) const;
};

enum class FeatureKind { Sketch, Extrude, Revolve, Import, Fillet, Chamfer, Shell, Hole, Mirror, Pattern, ConstructionPlane, ConstructionAxis, Gear, Thread, Sweep, Loft, Move, Combine, Joint, Box, Cylinder, Split, Align, MotionLink };

enum class Health {
    Ok,
    Warning,     // calculada, pero algo no es como se pidió
    Error,       // no se pudo calcular: el modelo sigue como antes de ella
    Suppressed,  // suprimida por el usuario
    RolledBack,  // después del marcador: no se calcula
};

struct FeatureStatus {
    Health health = Health::Ok;
    std::string message;
};

// Error al calcular una operación, con un mensaje para el usuario.
class FeatureError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Feature {
public:
    virtual ~Feature() = default;

    FeatureId id() const { return id_; }
    void setId(FeatureId id) { id_ = id; }
    const std::string& name() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }
    bool suppressed() const { return suppressed_; }
    void setSuppressed(bool suppressed) { suppressed_ = suppressed; }
    // Prefijo de los nombres de las caras que crea: «f<id>».
    std::string tag() const { return "f" + std::to_string(id_); }

    virtual FeatureKind kind() const = 0;
    virtual std::unique_ptr<Feature> clone() const = 0;

    // Aplica la operación al estado. Lanza FeatureError si no puede; si se
    // calcula con algún reparo, devuelve el aviso.
    virtual std::optional<std::string> compute(ModelState& state) const = 0;

    // Operaciones de las que depende (sketches, caras que referencia…).
    virtual std::vector<FeatureId> dependencies() const = 0;

    // Un número que puede ligarse a una expresión con parámetros. El valor que
    // se escribe está en las unidades del usuario (mm, grados…): lo guardado es
    // escrito × scale (p. ej. grados → radianes). get/set apuntan a esta operación.
    struct NumericField {
        std::string key;    // estable, para el archivo
        std::string label;  // para los mensajes
        double scale = 1.0;
        std::function<double()> get;
        std::function<void(double)> set;
    };
    virtual std::vector<NumericField> numericFields() { return {}; }

    // clave de un campo → expresión (si está ligado a parámetros).
    std::map<std::string, std::string> expressions;
    // Cortar, Unir e Intersecar: las claves de los cuerpos a los que afecta. Vacío = todos los que toca (como siempre).
    std::vector<std::string> targetBodies;

    // Si la creó un generador (lead = 0: no).
    GeneratorOrigin origin;

protected:
    Feature() = default;
    Feature(const Feature&) = default;
    Feature& operator=(const Feature&) = default;

private:
    FeatureId id_ = 0;
    std::string name_;
    bool suppressed_ = false;
};

// Nombre de un cuerpo nuevo según la operación que lo crea y cuántos de esa clase ya hay: «Caja 1», «Cilindro 2»,
// «Engranaje 1», «Extrusión 3»… (un generador pone luego sus propios nombres, como «Tapa»).
std::string newBodyName(ModelState& state, const Feature& feature);

// Operaciones a las que apunta una referencia (los «f<id>:» de su nombre).
std::vector<FeatureId> featuresIn(const geometry::ElementRef& ref);

} // namespace nuf::document
