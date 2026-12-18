#pragma once

// Piezas internas compartidas por los archivos de Modeling (Modeling.cpp, GearModeling.cpp, ThreadModeling.cpp).
// No es API pública: solo la incluyen los .cpp de src/.

#include "Naming.hpp"

#include <nuf/geometry/Cancel.hpp>
#include <nuf/geometry/Modeling.hpp>
#include <nuf/geometry/Occt.hpp>

#include <Message_ProgressIndicator.hxx>
#include <Standard_Failure.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace nuf::geometry::detail {

inline constexpr double kTiny = 1e-9;

// Deja que el kernel se detenga a media operación cuando el hilo de trabajo pide cancelar (cerrar la ventana, un
// cambio nuevo en el historial). Lo usan las booleanas y todas las construcciones que tardan: loft, redondeo, chaflán,
// vaciado, barrido y la unión de partes. Las que no admiten progreso (UnifySameDomain) se comprueban antes y después.
class ProgressCanceller final : public Message_ProgressIndicator {
protected:
    bool UserBreak() override { return cancelRequested(); }
    void Show(const Message_ProgressScope&, const bool) override {}
};

void throwIfCancelled();

// «builder.Build()» interrumpible: si se pidió cancelar, lanza «Cálculo cancelado».
template <typename Builder>
void buildCancellable(Builder& builder)
{
    occ::handle<ProgressCanceller> canceller = new ProgressCanceller();
    builder.Build(canceller->Start());
    throwIfCancelled();
}

// Cara a extruir, con el nombre de lo que origina cada arista («e5» = curva
// 5 del sketch, o el nombre de la arista del cuerpo).
struct ProfileFace {
    TopoDS_Face face;
    std::vector<std::pair<TopoDS_Edge, std::string>> sources;
    std::string key;  // perfil: «e<k>», su menor curva del contorno exterior
};

// Superficie helicoidal (rosca y tornillo sin fin): definida en ThreadModeling.cpp.
Shape twistedRod(const std::string& tag, const sketch::Plane& plane, const std::function<double(double)>& radiusAt,
                 double lead, double length, bool leftHanded, int kPoints, int sectionsPerTurn, double smooth, const std::string& wall,
                 const char* what, const char* hint, const std::function<double(double)>& envelope = {});

GeometryError kernelFailure(const std::string& action, const std::string& hint, const Standard_Failure& e);
Shape fuseAll(const std::vector<Shape>& parts, const std::string& tag);
std::vector<ProfileFace> regionFaces(const SketchRegion& region);

} // namespace nuf::geometry::detail
