#include <nuf/geometry/Printability.hpp>
#include <nuf/geometry/DisplayUnits.hpp>

#include <nuf/geometry/Exchange.hpp>
#include <nuf/geometry/Modeling.hpp>
#include <nuf/geometry/Occt.hpp>

#include <ShapeAnalysis_FreeBounds.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Shape.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <locale>
#include <map>
#include <optional>
#include <sstream>
#include <utility>

namespace nuf::geometry {

namespace {

double dot(const sketch::Vec3& a, const sketch::Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

bool overlap(const Box& a, const Box& b, double margin)
{
    return !(a.max.x + margin < b.min.x || b.max.x + margin < a.min.x || a.max.y + margin < b.min.y
             || b.max.y + margin < a.min.y || a.max.z + margin < b.min.z || b.max.z + margin < a.min.z);
}

// Aristas que pertenecen a una sola cara: el sólido no es hermético.
bool hasOpenEdges(const Shape& shape)
{
    const ShapeAnalysis_FreeBounds bounds(occtShape(shape), 1e-6, false, false);
    for (const TopoDS_Shape& group : {bounds.GetClosedWires(), bounds.GetOpenWires()}) {
        if (!group.IsNull() && TopExp_Explorer(group, TopAbs_EDGE).More()) {
            return true;
        }
    }
    return false;
}

// Pared más fina entre caras planas paralelas que miran hacia fuera por lados opuestos.
// Devuelve el grosor (0 si no encuentra ninguna por debajo de «below»).
double thinnestWall(const Shape& shape, double below, std::vector<int>* wallFaces = nullptr)
{
    struct FacePlane {
        sketch::Vec3 normal;
        double offset = 0.0;  // normal · punto del plano
        Box box;
        int index = 0;        // índice de la cara en la forma
    };
    std::vector<FacePlane> faces;
    for (int i = 0; i < shape.faceCount(); ++i) {
        if (const auto plane = shape.facePlane(i)) {
            faces.push_back({plane->normal, dot(plane->normal, plane->origin), shape.faceBounds(i), i});
        }
    }
    // En vez de comparar todas las caras con todas (cuadrático: con 20 000 caras eran minutos), cada cara solo se compara con
    // las que miran justo al lado contrario y quedan detrás a menos de «below»: las caras se reparten en celdas por la
    // dirección de su normal y, dentro de cada celda, se ordenan por su distancia al origen (offset) para buscar ese tramo.
    // Una celda mide 0,05 y «paralelas y opuestas» admite una diferencia de 0,0142 entre normales: basta mirar la celda
    // opuesta y sus vecinas.
    constexpr double kCell = 0.05;
    using Cell = std::array<int, 3>;
    const auto cellOf = [&](const sketch::Vec3& n, int dx, int dy, int dz) {
        return Cell{int(std::floor(n.x / kCell)) + dx, int(std::floor(n.y / kCell)) + dy, int(std::floor(n.z / kCell)) + dz};
    };
    std::map<Cell, std::vector<std::size_t>> cells;
    for (std::size_t i = 0; i < faces.size(); ++i) {
        cells[cellOf(faces[i].normal, 0, 0, 0)].push_back(i);
    }
    for (auto& [cell, members] : cells) {
        std::ranges::sort(members, [&](std::size_t a, std::size_t b) { return faces[a].offset < faces[b].offset; });
    }
    // Entre varias paredes igual de finas gana la primera (la de menor par de posiciones), como cuando se recorrían todos los pares.
    double thinnest = 0.0;
    std::size_t bestFirst = 0, bestSecond = 0;
    for (std::size_t i = 0; i < faces.size(); ++i) {
        const sketch::Vec3 opposite{-faces[i].normal.x, -faces[i].normal.y, -faces[i].normal.z};
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dz = -1; dz <= 1; ++dz) {
                    const auto found = cells.find(cellOf(opposite, dx, dy, dz));
                    if (found == cells.end()) {
                        continue;
                    }
                    const std::vector<std::size_t>& members = found->second;
                    // Con nj = -ni, la cara j queda detrás de la i (lado del material) a offset_i + offset_j: solo valen las
                    // que tienen offset_j entre 1e-6 - offset_i y below - offset_i.
                    const double lowest = 1e-6 - faces[i].offset;
                    auto it = std::ranges::lower_bound(members, lowest, {}, [&](std::size_t j) { return faces[j].offset; });
                    for (; it != members.end(); ++it) {
                        const std::size_t j = *it;
                        const double thickness = faces[i].offset + faces[j].offset;
                        if (thickness >= below) {
                            break;
                        }
                        if (j == i || thickness <= 1e-6 || dot(faces[i].normal, faces[j].normal) > -0.9999) {
                            continue;  // no son paralelas y opuestas
                        }
                        if (!overlap(faces[i].box, faces[j].box, thickness + 1e-3)) {
                            continue;
                        }
                        const std::size_t first = std::min(i, j), second = std::max(i, j);
                        if (thinnest == 0.0 || thickness < thinnest
                            || (thickness == thinnest && std::pair{first, second} < std::pair{bestFirst, bestSecond})) {
                            thinnest = thickness;
                            bestFirst = first;
                            bestSecond = second;
                        }
                    }
                }
            }
        }
    }
    if (thinnest > 0.0 && wallFaces != nullptr) {
        *wallFaces = {faces[bestFirst].index, faces[bestSecond].index};
    }
    return thinnest;
}

} // namespace

std::vector<PrintIssue> checkPrintable(const std::vector<std::pair<std::string, Shape>>& bodies,
                                       const PrintSettings& settings)
{
    using Level = PrintIssue::Level;
    std::vector<PrintIssue> issues;
    const auto add = [&](Level level, std::string text) { issues.push_back({level, std::move(text), {}, {}}); };

    // Topes de caras, medidos en este equipo (ver el registro de cambios): las paredes tardan 0,2 s con 20 000 caras; los
    // voladizos, 0,25 s con 5 000. Más allá, un aviso dice que no se revisó.
    constexpr int kMaxFacesForWalls = 20000;
    constexpr int kMaxFacesForOverhang = 5000;
    Box all;
    for (const auto& [name, shape] : bodies) {
        if (shape.isNull() || shape.solidCount() == 0) {
            add(Level::Error, "«" + name + "» no tiene volumen: no se puede imprimir");
            continue;
        }
        // La validez se comprueba una sola vez (es lo más caro de la revisión: BRepCheck) y se reutiliza abajo.
        const bool valid = shape.isValid();
        if (!valid) {
            add(Level::Error, "«" + name + "» no es un sólido válido (el slicer puede fallar)");
        } else if (hasOpenEdges(shape)) {
            add(Level::Error, "«" + name + "» tiene aristas abiertas: no es hermético");
        }
        if (shape.faceCount() > kMaxFacesForWalls) {
            add(Level::Info, "«" + name + "» tiene demasiadas caras para revisar sus paredes");
        } else {
            std::vector<int> wallFaces;
            const double wall = thinnestWall(shape, 2.0 * settings.nozzle, &wallFaces);
            if (wall > 0.0) {
                const std::size_t before = issues.size();
                if (wall < settings.nozzle) {
                    add(Level::Warning, "Pared de " + display::length(wall) + " en «" + name + "»: es más fina que tu boquilla ("
                                            + display::length(settings.nozzle, 1) + ") y no se imprimirá");
                } else {
                    add(Level::Warning, "Pared de " + display::length(wall) + " en «" + name + "»: menos de dos líneas de boquilla ("
                                            + display::length(2.0 * settings.nozzle, 1) + "), saldrá débil");
                }
                if (issues.size() > before) {
                    issues.back().body = name;
                    issues.back().faces = wallFaces;
                }
            }
        }
        // Voladizos: caras que miran hacia abajo más de 45° sin apoyarse en la cama; se avisa si pasan de 5 mm² (lo menor es ruido).
        if (valid && shape.faceCount() > kMaxFacesForOverhang) {
            add(Level::Info, "«" + name + "» tiene demasiadas caras para revisar sus voladizos");
        } else if (valid) {
            const OverhangReport overhang = analyzeOverhang(shape, MeshQuality::low(), settings.overhangAngle);
            if (overhang.overhangArea > 5.0) {
                std::ostringstream text;
                text.imbue(std::locale::classic());
                text.setf(std::ios::fixed);
                text.precision(0);
                text << "«" << name << "» tiene unos " << overhang.overhangArea / 100.0 << " cm² de voladizo (caras que miran hacia abajo más de " << settings.overhangAngle << "°): "
                     << "necesitará soportes o girar la pieza";
                add(Level::Warning, text.str());
                issues.back().body = name;
                issues.back().faces = overhang.faces;
            }
        }
        const Box box = shape.bounds();
        if (!box.empty) {
            if (all.empty) {
                all = box;
            } else {
                all.min = {std::min(all.min.x, box.min.x), std::min(all.min.y, box.min.y), std::min(all.min.z, box.min.z)};
                all.max = {std::max(all.max.x, box.max.x), std::max(all.max.y, box.max.y), std::max(all.max.z, box.max.z)};
            }
        }
    }

    // Cuerpos que se solapan: el slicer los mezclará y puede sobrar material.
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        for (std::size_t j = i + 1; j < bodies.size(); ++j) {
            const Shape& a = bodies[i].second;
            const Shape& b = bodies[j].second;
            if (a.isNull() || b.isNull() || !overlap(a.bounds(), b.bounds(), 0.0)) {
                continue;
            }
            try {
                const Shape common = boolean(BooleanOp::Common, a, b);
                if (!common.isNull() && common.volume() > 1e-3) {
                    add(Level::Warning, "«" + bodies[i].first + "» y «" + bodies[j].first + "» se solapan ("
                                            + display::volume(common.volume(), 1) + ")");
                }
            } catch (const GeometryError&) {
                add(Level::Info, "No se pudo comprobar si «" + bodies[i].first + "» y «" + bodies[j].first + "» se solapan");
            }
        }
    }

    // Cabe en la cama (pudiendo girar la pieza sobre sus ejes).
    if (!all.empty) {
        std::array<double, 3> size{all.max.x - all.min.x, all.max.y - all.min.y, all.max.z - all.min.z};
        std::array<double, 3> bed{settings.bedX, settings.bedY, settings.bedZ};
        std::ranges::sort(size);
        std::ranges::sort(bed);
        if (size[0] > bed[0] + 1e-6 || size[1] > bed[1] + 1e-6 || size[2] > bed[2] + 1e-6) {
            add(Level::Warning, "La pieza mide " + display::number(all.max.x - all.min.x, 1) + " × " + display::number(all.max.y - all.min.y, 1) + " × "
                                    + display::length(all.max.z - all.min.z, 1) + " y no cabe en tu cama ("
                                    + display::number(settings.bedX, 0) + " × " + display::number(settings.bedY, 0) + " × " + display::length(settings.bedZ, 0) + ")");
        }
    }
    return issues;
}

} // namespace nuf::geometry
