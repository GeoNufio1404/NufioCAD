#pragma once

// Lectura de dibujos DXF (ASCII) para importarlos a un sketch.
//
// Entidades: LINE, CIRCLE, ARC, POINT, LWPOLYLINE y POLYLINE (con arcos por
// «bulge»), ELLIPSE y SPLINE (que se reinterpola con nudos uniformes). Se
// ignora la coordenada Z y se suponen milímetros.

#include <nuf/sketch/Sketch.hpp>

#include <istream>
#include <string>
#include <vector>

namespace nuf::sketch {

struct DxfDrawing {
    std::vector<Geometry> geometry;
    // Lo que no se pudo importar, o se importó a medias: tipos de entidad en el DXF (sin repetir) y frases completas en español
    // en el SVG. Se muestran tal cual al usuario.
    std::vector<std::string> skipped;
};

DxfDrawing readDxf(std::istream& in);

// Añade el dibujo al sketch, desplazado por «offset», y une con
// coincidencias los extremos que caen en el mismo sitio. Devuelve las
// entidades creadas.
std::vector<EntityId> importDrawing(Sketch& sketch, const DxfDrawing& drawing, Vec2 offset = {});

} // namespace nuf::sketch
