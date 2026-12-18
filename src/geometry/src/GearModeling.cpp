// Engranajes (cremallera, recto, helicoidal, sin fin): la geometría de la herramienta de engranajes.
#include "Naming.hpp"
#include "ModelingSupport.hpp"

#include <nuf/geometry/Cancel.hpp>
#include <nuf/geometry/DisplayMesh.hpp>
#include <nuf/geometry/Guarded.hpp>
#include <nuf/geometry/Modeling.hpp>
#include <nuf/geometry/Occt.hpp>

#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepBndLib.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeSolid.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <TopoDS_Shell.hxx>
#include <GeomLib.hxx>
#include <Geom_BoundedSurface.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_Surface.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <Precision.hxx>
#include <gp_Cone.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepAlgoAPI_Splitter.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <GCPnts_UniformAbscissa.hxx>
#include <BRepAdaptor_CompCurve.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepOffsetAPI_MakePipeShell.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepTools.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Message_ProgressIndicator.hxx>
#include <Message_ProgressRange.hxx>
#include <NCollection_HArray1.hxx>
#include <gp_Circ.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <gp_Pnt2d.hxx>
#include <BRepGProp.hxx>
#include <BRepOffsetAPI_DraftAngle.hxx>
#include <BRepOffsetAPI_MakeOffset.hxx>
#include <BRepOffsetAPI_MakeThickSolid.hxx>
#include <NCollection_List.hxx>
#include <GProp_GProps.hxx>
#include <BRepLib.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <TopoDS_Vertex.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeHalfSpace.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepPrimAPI_MakeTorus.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <BRep_Builder.hxx>
#include <ShapeUpgrade_UnifySameDomain.hxx>
#include <Standard_Failure.hxx>
#include <Standard_Version.hxx>
#include <Law_Linear.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS_Iterator.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Solid.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Sphere.hxx>
#include <gp_Torus.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <gp_Pln.hxx>

#include <algorithm>
#include <cstdio>
#include <functional>
#include <cmath>
#include <numbers>
#include <memory>
#include <string>


namespace nuf::geometry {

using namespace detail;

namespace {

// Cremallera: barra recta con dientes trapezoidales (la involuta de radio infinito son flancos rectos).
Shape rackGear(const std::string& tag, const sketch::Plane& plane, const GearSpec& spec)
{
    constexpr double kPi = std::numbers::pi;
    constexpr double kDeg = kPi / 180.0;
    if (spec.teeth < 2 || spec.teeth > 300) {
        throw GeometryError("El número de dientes de la cremallera debe estar entre 2 y 300");
    }
    if (spec.module <= kTiny) {
        throw GeometryError("El módulo debe ser mayor que cero");
    }
    if (std::abs(spec.thickness) <= kTiny) {
        throw GeometryError("El ancho de la cremallera debe ser distinto de cero");
    }
    if (spec.pressureAngle < 5.0 * kDeg || spec.pressureAngle > 35.0 * kDeg) {
        throw GeometryError("El ángulo de presión debe estar entre 5° y 35°");
    }
    if (std::abs(spec.helixAngle) > 45.0 * kDeg) {
        throw GeometryError("El ángulo de hélice no puede pasar de 45°");
    }
    if (spec.herringbone && std::abs(spec.helixAngle) < kTiny) {
        throw GeometryError("La espina de pescado necesita un ángulo de hélice");
    }
    if (spec.rim <= kTiny) {
        throw GeometryError("El grosor de la base de la cremallera debe ser mayor que cero");
    }
    const double m = spec.module;
    const double p = kPi * m;
    const double t = std::tan(spec.pressureAngle);
    if (spec.backlash < 0.0) {
        throw GeometryError("El juego entre dientes no puede ser negativo");
    }
    // El juego adelgaza cada diente: medio juego por lado.
    const double tipHalf = p / 4.0 - m * t - spec.backlash / 2.0;
    const double rootHalf = p / 4.0 + 1.25 * m * t - spec.backlash / 2.0;
    if (tipHalf <= 0.02 * p) {
        throw GeometryError("Los dientes salen puntiagudos: prueba con menos ángulo de presión");
    }
    if (p - 2.0 * rootHalf <= 0.02 * p) {
        throw GeometryError("Los dientes se solapan en la raíz: prueba con menos ángulo de presión");
    }
    try {
        const double fullLength = spec.teeth * p;
        // Con «length» la barra se corta a esa medida (el último diente queda cortado).
        const double length = spec.length > kTiny ? spec.length : fullLength;
        if (length > fullLength + 1e-9) {
            throw GeometryError("El largo de la cremallera no puede pasar de dientes · π · módulo (" + std::to_string(fullLength) + " mm)");
        }
        if (length <= p) {
            throw GeometryError("El largo de la cremallera debe ser mayor que un paso (π · módulo = " + std::to_string(p) + " mm)");
        }
        const double bottom = -(1.25 * m + spec.rim);
        const auto at = [&](double x, double y) { return toPnt(plane.toWorld({x, y})); };
        std::vector<std::pair<TopoDS_Edge, std::string>> edges;
        const auto line = [&](double x1, double y1, double x2, double y2, const std::string& name) {
            edges.emplace_back(BRepBuilderAPI_MakeEdge(at(x1, y1), at(x2, y2)).Edge(), name);
        };
        // Los segmentos de arriba, de derecha a izquierda, empezando por el extremo de la barra entera.
        struct Top {
            double x1, y1, x2, y2;
            std::string name;
        };
        std::vector<Top> top;
        {
            double x = fullLength;
            for (int i = spec.teeth - 1; i >= 0; --i) {
                const double c = p / 2.0 + i * p;
                const std::string name = "d" + std::to_string(i + 1) + ":";
                top.push_back({x, -1.25 * m, c + rootHalf, -1.25 * m, name + "raiz_d"});
                top.push_back({c + rootHalf, -1.25 * m, c + tipHalf, m, name + "flanco_d"});
                top.push_back({c + tipHalf, m, c - tipHalf, m, name + "cabeza"});
                top.push_back({c - tipHalf, m, c - rootHalf, -1.25 * m, name + "flanco_i"});
                x = c - rootHalf;
            }
            top.push_back({x, -1.25 * m, 0.0, -1.25 * m, "raiz_i"});
        }
        // Lo que pasa del largo pedido se quita: los segmentos que quedan enteros más allá se descartan y el que lo cruza
        // se corta justo en x = length (conserva su nombre).
        std::vector<Top> kept;
        for (const Top& s : top) {
            if (s.x2 >= length - kTiny) {
                continue;
            }
            Top clipped = s;
            if (s.x1 > length + kTiny) {
                const double along = (length - s.x1) / (s.x2 - s.x1);
                clipped.x1 = length;
                clipped.y1 = s.y1 + along * (s.y2 - s.y1);
            }
            if (std::hypot(clipped.x2 - clipped.x1, clipped.y2 - clipped.y1) < 1e-6) {
                continue;  // el corte cae justo en un vértice: sin tramos de largo cero
            }
            kept.push_back(clipped);
        }
        if (kept.empty()) {
            throw GeometryError("El largo de la cremallera no deja ningún diente");
        }
        line(0.0, bottom, length, bottom, "base");
        line(length, bottom, length, kept.front().y1, "extremo_d");
        for (const Top& s : kept) {
            line(s.x1, s.y1, s.x2, s.y2, s.name);
        }
        line(0.0, -1.25 * m, 0.0, bottom, "extremo_i");
        BRepBuilderAPI_MakeWire outline;
        for (const auto& [edge, name] : edges) {
            outline.Add(edge);
            if (!outline.IsDone()) {
                throw GeometryError("No se pudo cerrar el contorno de la cremallera");
            }
        }
        {
            TopoDS_Iterator children(outline.Wire());
            for (auto& [edge, name] : edges) {
                if (!children.More()) {
                    throw GeometryError("El contorno de la cremallera quedó incompleto");
                }
                edge = TopoDS::Edge(children.Value());
                children.Next();
            }
        }
        const gp_Dir normal = toDir(plane.normal);
        const gp_Pnt origin = toPnt(plane.origin);
        if (std::abs(spec.helixAngle) < kTiny) {
            BRepBuilderAPI_MakeFace face(gp_Pln(origin, normal), outline.Wire(), true);
            BRepPrimAPI_MakePrism prism(face.Face(), gp_Vec(normal).Multiplied(spec.thickness), true);
            if (!prism.IsDone()) {
                throw GeometryError("No se pudo extruir la cremallera");
            }
            Namer namer(prism.Shape());
            namer.name(prism.FirstShape(), tag + ":inicio");
            namer.name(prism.LastShape(), tag + ":fin");
            for (const auto& [edge, name] : edges) {
                for (const TopoDS_Shape& side : prism.Generated(edge)) {
                    namer.name(side, tag + ":lado:" + name);
                }
            }
            Shape result = namer.finish(tag);
            if (!result.isValid()) {
                throw GeometryError("La cremallera no es un sólido válido");
            }
            return result;
        }

        // Con hélice los dientes van inclinados: cada sección se corre a lo largo de la barra (X del plano) tan(hélice)
        // por cada unidad de ancho, que es lo que hace el diente de una rueda helicoidal en su punto de contacto. Con
        // espina de pescado la segunda mitad deshace el corrimiento (una «V» de dientes). Se hace como el engranaje
        // helicoidal: un loft reglado por mitad, dos tapas planas, todo cosido; las caras de la segunda mitad llevan «:m2».
        const double slope = std::tan(spec.helixAngle);
        const gp_Vec along(toDir(plane.xAxis));
        const auto sectionAt = [&](double height, double shift) {
            gp_Trsf move;
            move.SetTranslation(gp_Vec(normal).Multiplied(height) + along.Multiplied(shift));
            BRepBuilderAPI_Transform moved(outline.Wire(), move, true);
            return TopoDS::Wire(moved.Shape());
        };
        struct Half {
            std::unique_ptr<BRepOffsetAPI_ThruSections> loft;
            std::vector<TopoDS_Edge> firstEdges;
        };
        std::vector<Half> halves;
        const auto makeLoft = [&](double h0, double s0, double h1, double s1, bool original) {
            Half piece;
            piece.loft = std::make_unique<BRepOffsetAPI_ThruSections>(false, true, 1e-6);
            const TopoDS_Wire first = original ? outline.Wire() : sectionAt(h0, s0);
            piece.loft->AddWire(first);
            piece.loft->AddWire(sectionAt(h1, s1));
            for (TopoDS_Iterator children(first); children.More(); children.Next()) {
                piece.firstEdges.push_back(TopoDS::Edge(children.Value()));
            }
            buildCancellable(*piece.loft);
            if (!piece.loft->IsDone()) {
                throw GeometryError("No se pudo generar la cremallera helicoidal");
            }
            halves.push_back(std::move(piece));
        };
        const double width = spec.thickness;
        TopoDS_Wire lastWire;
        if (spec.herringbone) {
            makeLoft(0.0, 0.0, width / 2.0, slope * width / 2.0, true);
            makeLoft(width / 2.0, slope * width / 2.0, width, 0.0, false);
            lastWire = sectionAt(width, 0.0);
        } else {
            makeLoft(0.0, 0.0, width, slope * width, true);
            lastWire = sectionAt(width, slope * width);
        }
        const double sign = width > 0 ? 1.0 : -1.0;
        const auto cap = [&](const gp_Pnt& where, const TopoDS_Wire& wire, bool end) {
            TopoDS_Face face = BRepBuilderAPI_MakeFace(gp_Pln(where, normal), wire, true).Face();
            if ((sign > 0) != end) {
                face.Reverse();  // el principio mira hacia atrás y el final hacia delante
            }
            return face;
        };
        const TopoDS_Face startCap = cap(origin, outline.Wire(), false);
        const TopoDS_Face endCap = cap(gp_Pnt(origin.XYZ() + normal.XYZ() * width), lastWire, true);
        BRepBuilderAPI_Sewing sewing(1e-6);
        for (const Half& each : halves) {
            for (TopExp_Explorer ex(each.loft->Shape(), TopAbs_FACE); ex.More(); ex.Next()) {
                sewing.Add(ex.Current());
            }
        }
        sewing.Add(startCap);
        sewing.Add(endCap);
        sewing.Perform();
        TopoDS_Shell shell;
        if (const TopExp_Explorer ex(sewing.SewedShape(), TopAbs_SHELL); ex.More()) {
            shell = TopoDS::Shell(ex.Current());
        }
        if (shell.IsNull()) {
            throw GeometryError("No se pudo cerrar la cremallera helicoidal");
        }
        TopoDS_Solid solid = BRepBuilderAPI_MakeSolid(shell).Solid();
        // Hacia fuera: la cara de la base (la de abajo, plana) debe mirar a -Y del plano.
        for (std::size_t index = 0; index < edges.size(); ++index) {
            if (edges[index].second != "base") {
                continue;
            }
            for (const TopoDS_Shape& side : halves.front().loft->Generated(halves.front().firstEdges[index])) {
                const TopoDS_Shape modified = sewing.Modified(side);
                const TopoDS_Face face = TopoDS::Face(modified.IsNull() ? side : modified);
                const BRepAdaptor_Surface probe(face);
                gp_Pnt onFace;
                gp_Vec du;
                gp_Vec dv;
                probe.D1(0.5 * (probe.FirstUParameter() + probe.LastUParameter()),
                         0.5 * (probe.FirstVParameter() + probe.LastVParameter()), onFace, du, dv);
                gp_Vec outward = du.Crossed(dv);
                if (face.Orientation() == TopAbs_REVERSED) {
                    outward.Reverse();
                }
                if (outward.Dot(-gp_Vec(toDir(plane.yAxis))) < 0.0) {
                    solid.Reverse();
                }
            }
            break;
        }
        Namer namer(solid);
        const auto sewnShape = [&](const TopoDS_Shape& shape) {
            const TopoDS_Shape modified = sewing.Modified(shape);
            return modified.IsNull() ? shape : modified;
        };
        namer.name(sewnShape(startCap), tag + ":inicio");
        namer.name(sewnShape(endCap), tag + ":fin");
        for (std::size_t h = 0; h < halves.size(); ++h) {
            for (std::size_t index = 0; index < edges.size(); ++index) {
                for (const TopoDS_Shape& side : halves[h].loft->Generated(halves[h].firstEdges[index])) {
                    namer.name(sewnShape(side), tag + ":lado:" + edges[index].second + (h == 0 ? "" : ":m2"));
                }
            }
        }
        Shape result = namer.finish(tag);
        if (!result.isValid()) {
            throw GeometryError("La cremallera helicoidal no es un sólido válido");
        }
        return result;
    } catch (const Standard_Failure& e) {
        throw kernelFailure("crear la cremallera", "revisa el módulo, el ángulo de presión y la base", e);
    }
}

} // namespace

namespace {

Shape gearSolid(std::string_view tagView, const sketch::Plane& plane, const GearSpec& input)
{
    const std::string tag(tagView);
    if (input.type == GearType::Rack) {
        return rackGear(tag, plane, input);
    }
    GearSpec spec = input;
    constexpr double kPi = std::numbers::pi;
    constexpr double kDeg = kPi / 180.0;
    // Cónico (E5): un diente recto de involuta en el extremo grande (con la cabeza y la raíz reducidas por el coseno del
    // ángulo del cono) y el mismo contorno reducido hacia el vértice del cono: un loft entre los dos extremos, que son
    // homotéticos respecto al vértice, así que los flancos son rectas que pasan por él (dientes cónicos rectos).
    const bool bevel = spec.type == GearType::Bevel;
    double apexHeight = 0.0;   // distancia con signo desde la cara grande hasta el vértice, a lo largo de la normal
    if (bevel) {
        if (spec.mateTeeth < 6 || spec.mateTeeth > 300) {
            throw GeometryError("Los dientes de la rueda pareja deben estar entre 6 y 300");
        }
        if (std::abs(spec.helixAngle) > kTiny || spec.herringbone) {
            throw GeometryError("Los engranajes cónicos se hacen con dientes rectos");
        }
        const double coneAngle = std::atan2(double(spec.teeth), double(spec.mateTeeth));  // eje a 90°
        const double coneDistance = spec.module * std::hypot(double(spec.teeth), double(spec.mateTeeth)) / 2.0;
        const double face = std::abs(spec.thickness);
        if (face <= kTiny) {
            throw GeometryError("El ancho de cara del engranaje cónico debe ser distinto de cero");
        }
        if (face > 0.5 * coneDistance) {
            throw GeometryError("El ancho de cara es demasiado grande: no debe pasar de un tercio de la distancia al vértice del cono (" +
                                std::to_string(coneDistance / 3.0) + " mm aquí); a partir de la mitad el diente se vuelve puntiagudo");
        }
        const double sign = spec.thickness > 0.0 ? 1.0 : -1.0;
        apexHeight = sign * coneDistance * std::cos(coneAngle);
        spec.heightScale = std::cos(coneAngle);
        spec.thickness = sign * face * std::cos(coneAngle);  // largo axial
        spec.type = GearType::External;
    }
    const bool internal = spec.type == GearType::Internal;
    if (spec.teeth < 6 || spec.teeth > 300) {
        throw GeometryError("El número de dientes debe estar entre 6 y 300");
    }
    if (spec.module <= kTiny) {
        throw GeometryError("El módulo debe ser mayor que cero");
    }
    if (std::abs(spec.thickness) <= kTiny) {
        throw GeometryError("El ancho del engranaje debe ser distinto de cero");
    }
    if (spec.pressureAngle < 5.0 * kDeg || spec.pressureAngle > 35.0 * kDeg) {
        throw GeometryError("El ángulo de presión debe estar entre 5° y 35°");
    }
    if (std::abs(spec.helixAngle) > 45.0 * kDeg) {
        throw GeometryError("El ángulo de hélice no puede pasar de 45°");
    }
    const double z = spec.teeth;
    const double rp = spec.module * z / 2.0;
    const double rb = rp * std::cos(spec.pressureAngle);
    // Interno: lo que se dibuja es el hueco (con forma de rueda), así que cabeza y raíz cambian de lado.
    const double shift = internal ? 0.0 : spec.profileShift;
    if (std::abs(spec.profileShift) > 1.0) {
        throw GeometryError("La corrección de perfil debe estar entre -1 y 1 módulos");
    }
    if (internal && std::abs(spec.profileShift) > kTiny) {
        throw GeometryError("El engranaje interno no admite corrección de perfil");
    }
    const double ra = rp + ((internal ? 1.25 : 1.0) + shift) * spec.module * spec.heightScale;
    const double rf = rp - ((internal ? 1.0 : 1.25) - shift) * spec.module * spec.heightScale;
    if (spec.herringbone && std::abs(spec.helixAngle) < kTiny) {
        throw GeometryError("La espina de pescado necesita un ángulo de hélice");
    }
    if (internal && spec.rim <= kTiny) {
        throw GeometryError("El grosor del aro del engranaje interno debe ser mayor que cero");
    }
    if (rf <= kTiny) {
        throw GeometryError("Hay muy pocos dientes para ese módulo");
    }
    const auto inv = [](double a) { return std::tan(a) - a; };
    // Mitad del ancho angular del diente a un radio r (la evolvente).
    if (spec.backlash < 0.0) {
        throw GeometryError("El juego entre dientes no puede ser negativo");
    }
    // El juego adelgaza el diente (medio juego por lado, medido sobre la primitiva): un giro constante a cualquier
    // radio. En el interno lo que se dibuja es el hueco, y el diente de la corona se adelgaza ensanchándolo.
    // La corrección de perfil engruesa el diente sobre la primitiva: 2·x·tan(α) de arco por módulo.
    const double slack = (internal ? -1.0 : 1.0) * spec.backlash / (2.0 * rp) - 2.0 * shift * std::tan(spec.pressureAngle) / z;
    const auto half = [&](double r) {
        return kPi / (2.0 * z) - slack - (inv(std::acos(std::min(1.0, rb / r))) - inv(spec.pressureAngle));
    };
    const double r0 = std::max(rb, rf);  // dónde empieza la evolvente
    const double thetaS = half(r0);
    const double thetaA = half(ra);
    const double pitch = 2.0 * kPi / z;
    if (thetaA <= 0.02 * pitch) {
        throw GeometryError("Los dientes salen puntiagudos: prueba con menos ángulo de presión o más dientes");
    }
    if (pitch - 2.0 * thetaS <= 0.02 * pitch) {
        throw GeometryError("Los dientes se solapan en la raíz");
    }
    if (!internal && (spec.bore < 0.0 || spec.bore / 2.0 >= 0.9 * rf)) {
        throw GeometryError("El agujero central es demasiado grande para el engranaje");
    }

    try {
        const gp_Pnt origin = toPnt(plane.origin);
        const gp_Dir normal = toDir(plane.normal);
        const gp_Ax2 frame(origin, normal, toDir(plane.xAxis));
        const auto at = [&](double r, double phi) {
            return toPnt(plane.toWorld({r * std::cos(phi), r * std::sin(phi)}));
        };
        const auto spline = [&](const std::vector<gp_Pnt>& points) {
            occ::handle<HPntArray> array = new HPntArray(1, int(points.size()));
            for (std::size_t i = 0; i < points.size(); ++i) {
                array->SetValue(int(i) + 1, points[i]);
            }
            GeomAPI_Interpolate interpolation(array, false, 1e-7);
            interpolation.Perform();
            if (!interpolation.IsDone()) {
                throw GeometryError("No se pudo trazar el flanco del diente");
            }
            return BRepBuilderAPI_MakeEdge(interpolation.Curve()).Edge();
        };
        constexpr int kSamples = 8;

        std::vector<std::pair<TopoDS_Edge, std::string>> edges;
        for (int i = 0; i < spec.teeth; ++i) {
            const double phi = i * pitch;
            const std::string name = "d" + std::to_string(i + 1) + ":";
            const bool radial = rb > rf + kTiny;
            if (radial) {
                edges.emplace_back(BRepBuilderAPI_MakeEdge(at(rf, phi - thetaS), at(rb, phi - thetaS)).Edge(), name + "rad_d");
            }
            std::vector<gp_Pnt> right;
            std::vector<gp_Pnt> left;
            for (int j = 0; j <= kSamples; ++j) {
                const double r = r0 + (ra - r0) * j / kSamples;
                right.push_back(at(r, phi - half(r)));
                left.push_back(at(r, phi + half(r)));
            }
            edges.emplace_back(spline(right), name + "flanco_d");
            edges.emplace_back(BRepBuilderAPI_MakeEdge(gp_Circ(frame, ra), phi - thetaA, phi + thetaA).Edge(), name + "cabeza");
            std::ranges::reverse(left);
            edges.emplace_back(spline(left), name + "flanco_i");
            if (radial) {
                edges.emplace_back(BRepBuilderAPI_MakeEdge(at(rb, phi + thetaS), at(rf, phi + thetaS)).Edge(), name + "rad_i");
            }
            edges.emplace_back(BRepBuilderAPI_MakeEdge(gp_Circ(frame, rf), phi + thetaS, phi + pitch - thetaS).Edge(), name + "raiz");
        }
        BRepBuilderAPI_MakeWire outline;
        for (const auto& [edge, name] : edges) {
            outline.Add(edge);
            if (!outline.IsDone()) {
                throw GeometryError("No se pudo cerrar el contorno del engranaje");
            }
        }
        // El constructor de caminos puede sustituir las aristas por copias (al unir vértices):
        // los nombres van con las que quedaron en el contorno, en el mismo orden.
        {
            TopoDS_Iterator children(outline.Wire());
            for (auto& [edge, name] : edges) {
                if (!children.More()) {
                    throw GeometryError("El contorno del engranaje quedó incompleto");
                }
                edge = TopoDS::Edge(children.Value());
                children.Next();
            }
        }
        const double twist = spec.thickness * std::tan(spec.helixAngle) / rp;  // giro total de la hélice
        const gp_Vec along = gp_Vec(normal).Multiplied(spec.thickness);

        if (!bevel && std::abs(twist) < 1e-9) {
            TopoDS_Edge outerEdge;
            if (internal) {
                outerEdge = BRepBuilderAPI_MakeEdge(gp_Circ(frame, ra + spec.rim)).Edge();
            }
            BRepBuilderAPI_MakeFace face = internal
                ? BRepBuilderAPI_MakeFace(gp_Pln(origin, normal), BRepBuilderAPI_MakeWire(outerEdge).Wire(), true)
                : BRepBuilderAPI_MakeFace(gp_Pln(origin, normal), outline.Wire(), true);
            if (internal) {
                face.Add(TopoDS::Wire(outline.Wire().Reversed()));
            }
            TopoDS_Edge boreEdge;
            if (!internal && spec.bore > 0.0) {
                boreEdge = BRepBuilderAPI_MakeEdge(gp_Circ(frame, spec.bore / 2.0)).Edge();
                face.Add(TopoDS::Wire(BRepBuilderAPI_MakeWire(boreEdge).Wire().Reversed()));
            }
            BRepPrimAPI_MakePrism prism(face.Face(), along, true);
            if (!prism.IsDone()) {
                throw GeometryError("No se pudo extruir el engranaje");
            }
            Namer namer(prism.Shape());
            namer.name(prism.FirstShape(), tag + ":inicio");
            namer.name(prism.LastShape(), tag + ":fin");
            for (const auto& [edge, name] : edges) {
                for (const TopoDS_Shape& side : prism.Generated(edge)) {
                    namer.name(side, tag + ":lado:" + name);
                }
            }
            if (!boreEdge.IsNull()) {
                for (const TopoDS_Shape& side : prism.Generated(boreEdge)) {
                    namer.name(side, tag + ":lado:agujero");
                }
            }
            if (!outerEdge.IsNull()) {
                for (const TopoDS_Shape& side : prism.Generated(outerEdge)) {
                    namer.name(side, tag + ":lado:exterior");
                }
            }
            Shape result = namer.finish(tag);
            if (!result.isValid()) {
                throw GeometryError("El engranaje no es un sólido válido");
            }
            return result;
        }

        // Helicoidal: secciones giradas a lo largo del ancho, unidas en una superficie lateral. Las tapas
        // (con el agujero) y la pared del agujero se hacen aparte y se cosen: así no hace falta ninguna
        // booleana contra la superficie lateral (que era casi la mitad del tiempo).
        // Espina de pescado (E1): dos mitades con la hélice contraria (la primera gira hasta la mitad del ancho y la
        // segunda deshace el giro); se hacen como dos lofts que comparten el contorno de la mitad y se cosen juntos.
        const bool herringbone = spec.herringbone;
        const int sections = bevel ? 1 : std::clamp(int(std::ceil(std::abs(herringbone ? twist / 2.0 : twist) / (15.0 * kDeg))) + 1, 3, 24);
        const auto sectionWire = [&](double height, double angle) {
            gp_Trsf turn;
            turn.SetRotation(gp_Ax1(origin, normal), angle);
            gp_Trsf slide;
            if (bevel) {
                // Homotecia respecto al vértice del cono: lleva la cara grande al plano de esa altura.
                const gp_Pnt apex(origin.XYZ() + normal.XYZ() * apexHeight);
                slide.SetScale(apex, (apexHeight - height) / apexHeight);
            } else {
                slide.SetTranslation(gp_Vec(normal).Multiplied(height));
            }
            BRepBuilderAPI_Transform moved(outline.Wire(), slide * turn, true);
            return TopoDS::Wire(moved.Shape());
        };
        // Cada loft guarda las aristas de su primera sección, en el mismo orden que «edges», para nombrar sus caras.
        struct Half {
            std::unique_ptr<BRepOffsetAPI_ThruSections> loft;
            std::vector<TopoDS_Edge> firstEdges;
        };
        std::vector<Half> halves;
        const auto makeLoft = [&](double z0, double z1, double a0, double a1, bool original) {
            Half piece;
            piece.loft = std::make_unique<BRepOffsetAPI_ThruSections>(false, false, 1e-6);
            TopoDS_Wire first;
            for (int k = 0; k <= sections; ++k) {
                throwIfCancelled();
                const double f = double(k) / sections;
                if (k == 0) {
                    first = original ? outline.Wire() : sectionWire(z0, a0);
                    piece.loft->AddWire(first);
                    continue;
                }
                piece.loft->AddWire(sectionWire(z0 + (z1 - z0) * f, a0 + (a1 - a0) * f));
            }
            for (TopoDS_Iterator children(first); children.More(); children.Next()) {
                piece.firstEdges.push_back(TopoDS::Edge(children.Value()));
            }
            buildCancellable(*piece.loft);
            if (!piece.loft->IsDone()) {
                throw GeometryError("No se pudo generar el engranaje helicoidal");
            }
            halves.push_back(std::move(piece));
        };
        TopoDS_Wire lastWire;
        if (herringbone) {
            makeLoft(0.0, spec.thickness / 2.0, 0.0, twist / 2.0, true);
            makeLoft(spec.thickness / 2.0, spec.thickness, twist / 2.0, 0.0, false);
            lastWire = sectionWire(spec.thickness, 0.0);
        } else {
            makeLoft(0.0, spec.thickness, 0.0, twist, true);
            lastWire = sectionWire(spec.thickness, twist);
        }
        const double sign = spec.thickness > 0 ? 1.0 : -1.0;
        const gp_Pnt endPoint(origin.XYZ() + normal.XYZ() * spec.thickness);
        // Tapa: cara plana con el contorno y, si hay agujero, su círculo; hacia fuera del sólido. En el interno el contorno
        // es el hueco de la corona y el círculo exterior es el del aro.
        const auto cap = [&](const gp_Pnt& where, const TopoDS_Wire& wire, bool end) {
            const auto outerWire = [&] {
                return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(where, normal, toDir(plane.xAxis)), ra + spec.rim)).Edge()).Wire();
            };
            BRepBuilderAPI_MakeFace face = internal ? BRepBuilderAPI_MakeFace(gp_Pln(where, normal), outerWire(), true)
                                                    : BRepBuilderAPI_MakeFace(gp_Pln(where, normal), wire, true);
            if (internal) {
                face.Add(TopoDS::Wire(wire.Reversed()));
            }
            if (!internal && spec.bore > 0.0) {
                const TopoDS_Edge ring = BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(where, normal, toDir(plane.xAxis)), spec.bore / 2.0)).Edge();
                face.Add(TopoDS::Wire(BRepBuilderAPI_MakeWire(ring).Wire().Reversed()));
            }
            TopoDS_Face result = face.Face();
            if ((sign > 0) != end) {
                result.Reverse();  // el principio mira hacia atrás y el final hacia delante
            }
            return result;
        };
        const TopoDS_Face startCap = cap(origin, outline.Wire(), false);
        const TopoDS_Face endCap = cap(endPoint, lastWire, true);
        TopoDS_Face outerWall;
        if (internal) {
            const gp_Pnt base(spec.thickness > 0 ? origin : endPoint);
            BRepPrimAPI_MakeCylinder ring(gp_Ax2(base, normal, toDir(plane.xAxis)), ra + spec.rim, std::abs(spec.thickness));
            for (TopExp_Explorer ex(ring.Shape(), TopAbs_FACE); ex.More(); ex.Next()) {
                if (BRepAdaptor_Surface(TopoDS::Face(ex.Current())).GetType() == GeomAbs_Cylinder) {
                    outerWall = TopoDS::Face(ex.Current());
                }
            }
        }
        TopoDS_Face boreWall;
        if (!internal && spec.bore > 0.0) {
            const gp_Pnt base(spec.thickness > 0 ? origin : endPoint);
            BRepPrimAPI_MakeCylinder bore(gp_Ax2(base, normal, toDir(plane.xAxis)), spec.bore / 2.0, std::abs(spec.thickness));
            for (TopExp_Explorer ex(bore.Shape(), TopAbs_FACE); ex.More(); ex.Next()) {
                if (BRepAdaptor_Surface(TopoDS::Face(ex.Current())).GetType() == GeomAbs_Cylinder) {
                    boreWall = TopoDS::Face(ex.Current());
                    boreWall.Reverse();  // la pared del agujero mira hacia el eje
                }
            }
        }
        BRepBuilderAPI_Sewing sewing(1e-6);
        for (const Half& each : halves) {
            for (TopExp_Explorer ex(each.loft->Shape(), TopAbs_FACE); ex.More(); ex.Next()) {
                sewing.Add(ex.Current());
            }
        }
        sewing.Add(startCap);
        sewing.Add(endCap);
        if (!boreWall.IsNull()) {
            sewing.Add(boreWall);
        }
        if (!outerWall.IsNull()) {
            sewing.Add(outerWall);
        }
        sewing.Perform();
        TopoDS_Shell shell;
        if (const TopExp_Explorer ex(sewing.SewedShape(), TopAbs_SHELL); ex.More()) {
            shell = TopoDS::Shell(ex.Current());
        }
        if (shell.IsNull()) {
            throw GeometryError("No se pudo cerrar el engranaje helicoidal");
        }
        TopoDS_Solid solid = BRepBuilderAPI_MakeSolid(shell).Solid();
        // La costura deja las caras coherentes entre sí pero no siempre hacia fuera. Se mira una cara
        // de la cabeza de un diente (su normal debe apuntar lejos del eje): mucho más barato que clasificar
        // puntos o integrar el volumen contra las superficies.
        for (std::size_t index = 0; index < edges.size(); ++index) {
            const std::string& name = edges[index].second;
            if (name.ends_with(":cabeza")) {
                for (const TopoDS_Shape& side : halves.front().loft->Generated(halves.front().firstEdges[index])) {
                    const TopoDS_Shape modified = sewing.Modified(side);
                    const TopoDS_Face face = TopoDS::Face(modified.IsNull() ? side : modified);
                    const BRepAdaptor_Surface probe(face);
                    gp_Pnt tip;
                    gp_Vec du;
                    gp_Vec dv;
                    probe.D1(0.5 * (probe.FirstUParameter() + probe.LastUParameter()),
                             0.5 * (probe.FirstVParameter() + probe.LastVParameter()), tip, du, dv);
                    gp_Vec outward = du.Crossed(dv);
                    if (face.Orientation() == TopAbs_REVERSED) {
                        outward.Reverse();
                    }
                    const gp_Vec radial = gp_Vec(origin, tip) - gp_Vec(normal) * gp_Vec(origin, tip).Dot(gp_Vec(normal));
                    // Los dientes de una corona son un hueco: su normal hacia fuera del sólido mira al eje.
                    if ((internal ? -1.0 : 1.0) * outward.Dot(radial) < 0.0) {
                        solid.Reverse();
                    }
                }
                break;
            }
        }
        Namer namer(solid);
        const auto sewnShape = [&](const TopoDS_Shape& shape) {
            const TopoDS_Shape modified = sewing.Modified(shape);
            return modified.IsNull() ? shape : modified;
        };
        namer.name(sewnShape(startCap), tag + ":inicio");
        namer.name(sewnShape(endCap), tag + ":fin");
        if (!boreWall.IsNull()) {
            namer.name(sewnShape(boreWall), tag + ":lado:agujero");
        }
        if (!outerWall.IsNull()) {
            namer.name(sewnShape(outerWall), tag + ":lado:exterior");
        }
        for (std::size_t h = 0; h < halves.size(); ++h) {
            for (std::size_t index = 0; index < edges.size(); ++index) {
                for (const TopoDS_Shape& side : halves[h].loft->Generated(halves[h].firstEdges[index])) {
                    // La segunda mitad de una espina de pescado lleva «:m2» al final del nombre.
                    namer.name(sewnShape(side), tag + ":lado:" + edges[index].second + (h == 0 ? "" : ":m2"));
                }
            }
        }
        Shape result = namer.finish(tag);
        if (!result.isValid()) {
            throw GeometryError("El engranaje helicoidal no es un sólido válido");
        }
        return result;
    } catch (const Standard_Failure& e) {
        throw kernelFailure("generar el engranaje", "prueba con otro módulo, otro número de dientes o menos ángulo de presión y de hélice", e);
    }
}

// Chaflán en el contorno de la cara inicial (la primera capa al imprimir), sin tocar el agujero central.
Shape chamferStart(const std::string& tag, const Shape& body, double distance)
{
    const Shape::Impl& in = *body.impl();
    int start = -1;
    for (int i = 0; i < body.faceCount(); ++i) {
        if (body.faceName(i) == tag + ":inicio") {
            start = i;
            break;
        }
    }
    if (start < 0) {
        throw GeometryError("No se encontró la cara inicial del engranaje");
    }
    NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher> ancestors;
    TopExp::MapShapesAndAncestors(in.shape, TopAbs_EDGE, TopAbs_FACE, ancestors);
    std::vector<int> edges;
    for (TopExp_Explorer ex(in.faces(start + 1), TopAbs_EDGE); ex.More(); ex.Next()) {
        const int index = in.edges.FindIndex(ex.Current());
        if (index <= 0) {
            continue;
        }
        bool bore = false;
        for (const TopoDS_Shape& face : ancestors.FindFromKey(ex.Current())) {
            const int faceIndex = in.faces.FindIndex(face);
            if (faceIndex > 0 && in.faceNames[std::size_t(faceIndex - 1)].ends_with(":lado:agujero")) {
                bore = true;
            }
        }
        if (!bore && std::ranges::find(edges, index - 1) == edges.end()) {
            edges.push_back(index - 1);
        }
    }
    // El kernel falla de forma irregular con algunas medidas: con 24 dientes y módulo 2 admite hasta 0,20 y falla de 0,21
    // a 0,30; con 30 dientes falla de 0,13 a 0,23 pero admite 0,25; con 40 falla de 0,07 a 0,11. No es un tope de tamaño
    // sino de la geometría de la raíz. Se reintenta con medidas apenas distintas (hasta un 6 % menos o más) y, si ninguna
    // sirve, se avisa de que otra medida cercana puede funcionar.
    for (const double factor : {1.0, 0.98, 1.02, 0.96, 1.04, 0.94, 1.06}) {
        try {
            return chamfer(tag, body, edges, distance * factor);
        } catch (const GeometryError&) {
            // siguiente medida
        }
    }
    throw GeometryError("No se pudo achaflanar la base del engranaje con esa medida: prueba con otra cercana (a veces una algo mayor o menor sí funciona)");
}

} // namespace

double recommendedProfileShift(int teeth, double pressureAngle)
{
    const double s = std::sin(pressureAngle);
    const double zMin = s > 1e-6 ? 2.0 / (s * s) : 1e9;
    if (teeth >= zMin || teeth < 2) {
        return 0.0;
    }
    const double wanted = std::min(1.0, (zMin - teeth) / zMin);
    // La corrección engruesa el diente pero también alarga la cabeza, y con pocos dientes la punta se afila: se queda
    // la mayor corrección (hasta la que quita el socavado) que deja una punta de al menos 0,2 módulos.
    const auto inv = [](double a) { return std::tan(a) - a; };
    const double z = teeth;
    const double rb = z / 2.0 * std::cos(pressureAngle);
    double best = 0.0;
    for (double x = 0.0; x <= wanted + 1e-9; x += 0.01) {
        const double ra = z / 2.0 + 1.0 + x;
        const double half = (std::numbers::pi / 2.0 + 2.0 * x * std::tan(pressureAngle)) / z -
                            (inv(std::acos(std::min(1.0, rb / ra))) - inv(pressureAngle));
        if (half * ra >= 0.2) {
            best = x;
        }
    }
    return best;
}

Shape gear(std::string_view tagView, const sketch::Plane& plane, const GearSpec& spec)
{
    if (spec.type == GearType::Worm) {
        WormSpec w;
        w.module = spec.module;
        w.starts = spec.teeth;
        w.pitchDiameter = spec.wormDiameter;
        w.length = spec.thickness;
        w.pressureAngle = spec.pressureAngle;
        w.leftHanded = spec.leftHanded;
        return worm(tagView, plane, w);
    }
    if (spec.baseChamfer < 0.0) {
        throw GeometryError("El chaflán de la base no puede ser negativo");
    }
    if (spec.baseChamfer > kTiny && std::abs(spec.helixAngle) > kTiny) {
        // Las caras laterales de la hélice son superficies libres: el kernel no las achaflanó en la prueba (0,15 mm).
        throw GeometryError("El chaflán de la base solo se hace con dientes rectos (sin ángulo de hélice)");
    }
    if (spec.herringboneGroove < 0.0 || (spec.herringboneGroove > kTiny && !spec.herringbone)) {
        throw GeometryError("El surco central solo existe en la espina de pescado, y no puede ser negativo");
    }
    Shape solid = gearSolid(tagView, plane, spec);
    if (spec.herringboneGroove > kTiny) {
        const double width = spec.herringboneGroove;
        if (width >= 0.5 * std::abs(spec.thickness)) {
            throw GeometryError("El surco central es demasiado ancho para el ancho del engranaje");
        }
        const double rp = spec.module * spec.teeth / 2.0;
        sketch::Plane mid = plane;
        const double sign = spec.thickness > 0.0 ? 1.0 : -1.0;
        const double along = spec.thickness / 2.0 - sign * width / 2.0;  // dónde empieza el surco, a lo largo del eje
        mid.origin = {plane.origin.x + plane.normal.x * along, plane.origin.y + plane.normal.y * along,
                      plane.origin.z + plane.normal.z * along};
        if (spec.type == GearType::Rack) {
            // Una losa a media altura que quita los dientes hasta la raíz: de un extremo al otro de la barra.
            const double barLength = spec.length > kTiny ? spec.length : spec.teeth * std::numbers::pi * spec.module;
            sketch::Plane slab = mid;
            slab.origin = mid.toWorld({-1.0, -1.25 * spec.module});
            const Shape groove = box("surco", slab, barLength + 2.0, 2.25 * spec.module + 1.0, sign * width, false, 0.0);
            solid = boolean(BooleanOp::Cut, solid, groove);
        } else if (spec.type == GearType::Internal) {
            // Corona: un anillo desde dentro de las cabezas de los dientes hasta su raíz (sin tocar el aro).
            const double inner = rp - spec.module - 1.0;
            const double root = rp + 1.25 * spec.module;
            const Shape disc = cylinder("surco", mid, 2.0 * root, sign * width);
            const Shape core = cylinder("nucleo", mid, 2.0 * inner, sign * width);
            solid = boolean(BooleanOp::Cut, solid, boolean(BooleanOp::Cut, disc, core));
        } else {
            // Una corona (de la altura del surco, a media altura) desde la raíz de los dientes hacia fuera.
            const double outer = rp + (1.0 + spec.profileShift) * spec.module + 1.0;
            const double root = rp - (1.25 - spec.profileShift) * spec.module;
            const Shape disc = cylinder("surco", mid, 2.0 * outer, sign * width);
            const Shape core = cylinder("nucleo", mid, 2.0 * root, sign * width);
            solid = boolean(BooleanOp::Cut, solid, boolean(BooleanOp::Cut, disc, core));
        }
    }
    if (spec.baseChamfer <= kTiny) {
        return solid;
    }
    if (spec.baseChamfer >= 0.5 * std::abs(spec.thickness) || spec.baseChamfer >= spec.module) {
        throw GeometryError("El chaflán de la base es demasiado grande para el módulo o el ancho del engranaje");
    }
    return chamferStart(std::string(tagView), solid, spec.baseChamfer);
}

double wormLeadAngle(const WormSpec& spec)
{
    return std::atan(spec.starts * spec.module / spec.pitchDiameter);
}

Shape worm(std::string_view tagView, const sketch::Plane& plane, const WormSpec& spec)
{
    const std::string tag(tagView);
    constexpr double kPi = std::numbers::pi;
    if (spec.module <= kTiny) {
        throw GeometryError("El módulo debe ser mayor que cero");
    }
    if (spec.starts < 1 || spec.starts > 4) {
        throw GeometryError("El tornillo sin fin tiene de 1 a 4 entradas");
    }
    if (spec.pressureAngle < 5.0 * kPi / 180.0 || spec.pressureAngle > 35.0 * kPi / 180.0) {
        throw GeometryError("El ángulo de presión debe estar entre 5° y 35°");
    }
    const double m = spec.module;
    const double rp = spec.pitchDiameter / 2.0;
    if (rp - 1.25 * m < 0.5 * m) {
        throw GeometryError("El diámetro primitivo del tornillo es demasiado pequeño para ese módulo (usa al menos 5 módulos)");
    }
    const double axialPitch = kPi * m;
    const double lead = spec.starts * axialPitch;
    const double tanA = std::tan(spec.pressureAngle);
    if (axialPitch / 4.0 - m * tanA < 0.05 * m) {
        throw GeometryError("Con ese ángulo de presión el filete sale puntiagudo: usa menos ángulo");
    }
    if (std::abs(spec.length) < lead) {
        throw GeometryError("El tornillo debe medir al menos una vuelta (entradas × π × módulo) de largo");
    }
    // Radio a la distancia axial s: un diente de cremallera por cada paso axial, centrado en s = 0.
    const auto radiusAt = [=](double s) {
        s -= axialPitch * std::floor(s / axialPitch + 0.5);
        const double height = (axialPitch / 4.0 - std::abs(s)) / tanA;
        return rp + std::clamp(height, -1.25 * m, m);
    };
    return twistedRod(tag, plane, radiusAt, lead, spec.length, spec.leftHanded, 32 * spec.starts, 8 * spec.starts, axialPitch / 24.0, "tornillo",
                      "el tornillo sin fin", "prueba con otro módulo, más diámetro primitivo o menos entradas");
}

Shape sweep(std::string_view tagView, const SketchRegion& profile, const sketch::Sketch& pathSketch,
            const sketch::Plane& pathPlane, const std::vector<sketch::EntityId>& pathEntities, const SweepSpec& spec)
{
    const std::string tag(tagView);
    if (pathEntities.empty()) {
        throw GeometryError("Elige la trayectoria del barrido");
    }
    if (spec.endScale <= 0.01 || spec.endScale > 100.0) {
        throw GeometryError("La escala al final del barrido debe estar entre 0,01 y 100");
    }
    try {
        const gp_Ax3 pathAxes = toAx3(pathPlane);
        NCollection_List<TopoDS_Shape> edges;
        for (const sketch::EntityId id : pathEntities) {
            const sketch::Entity* entity = pathSketch.entity(id);
            const auto edge = entity ? sketchEdge(*entity, pathAxes) : std::nullopt;
            if (!edge) {
                throw GeometryError("Una curva de la trayectoria ya no existe o no se puede usar");
            }
            edges.Append(*edge);
        }
        BRepBuilderAPI_MakeWire pathMaker;
        pathMaker.Add(edges);
        if (!pathMaker.IsDone()) {
            throw GeometryError("Las curvas de la trayectoria no forman un camino continuo");
        }
        const TopoDS_Wire path = pathMaker.Wire();

        std::vector<Shape> parts;
        for (const ProfileFace& pf : regionFaces(profile)) {
            const TopoDS_Wire outer = BRepTools::OuterWire(pf.face);
            // Barre un contorno y devuelve el sólido (orientado hacia fuera).
            const auto sweepWire = [&](const TopoDS_Wire& wire, BRepOffsetAPI_MakePipeShell& pipe) -> TopoDS_Shape {
                pipe.SetTransitionMode(BRepBuilderAPI_RoundCorner);
                if (!spec.followPath) {
                    pipe.SetMode(gp_Ax2(toPnt(profile.plane.origin), toDir(profile.plane.normal)));
                }
                pipe.Add(wire, false, false);
                if (std::abs(spec.endScale - 1.0) > 1e-9) {
                    // La escala va de 1 al principio a «endScale» al final, linealmente a lo largo de la trayectoria.
                    occ::handle<Law_Linear> law = new Law_Linear();
                    law->Set(0.0, 1.0, 1.0, spec.endScale);
                    pipe.SetLaw(wire, law, false, false);
                }
                buildCancellable(pipe);
                if (!pipe.IsDone() || !pipe.MakeSolid()) {
                    throw GeometryError("No se pudo barrer el perfil (¿está en el inicio de la trayectoria y de frente a ella?)");
                }
                TopoDS_Shape result = pipe.Shape();
                TopExp_Explorer solids(result, TopAbs_SOLID);
                if (!solids.More()) {
                    throw GeometryError("El barrido no dio un sólido");
                }
                TopoDS_Solid solid = TopoDS::Solid(solids.Current());
                BRepLib::OrientClosedSolid(solid);
                return solid;
            };
            BRepOffsetAPI_MakePipeShell pipe(path);
            const TopoDS_Shape solid = sweepWire(outer, pipe);
            Namer namer(solid);
            namer.name(pipe.FirstShape(), tag + ":inicio:" + pf.key);
            namer.name(pipe.LastShape(), tag + ":fin:" + pf.key);
            for (const auto& [edge, source] : pf.sources) {
                for (const TopoDS_Shape& side : pipe.Generated(edge)) {
                    namer.name(side, tag + ":lado:" + source);
                }
            }
            Shape part = namer.finish(tag);
            // Los huecos del perfil se barren aparte y se restan.
            for (TopExp_Explorer ex(pf.face, TopAbs_WIRE); ex.More(); ex.Next()) {
                const TopoDS_Wire hole = TopoDS::Wire(ex.Current());
                if (hole.IsSame(outer)) {
                    continue;
                }
                BRepOffsetAPI_MakePipeShell holePipe(path);
                Namer holeNamer(sweepWire(hole, holePipe));
                holeNamer.nameUnnamed(tag + ":hueco");
                part = boolean(BooleanOp::Cut, part, holeNamer.finish(tag));
            }
            parts.push_back(std::move(part));
        }
        Shape result = fuseAll(parts, tag);
        if (!result.isValid()) {
            throw GeometryError("El barrido no es un sólido válido");
        }
        return result;
    } catch (const Standard_Failure& e) {
        throw kernelFailure("barrer el perfil", "revisa que el perfil esté al inicio de la trayectoria y de frente a ella, y que el camino no tenga esquinas muy cerradas", e);
    }
}

} // namespace nuf::geometry
