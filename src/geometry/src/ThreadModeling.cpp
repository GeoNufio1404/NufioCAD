// Roscas: perfil roscado, tornillo, agujero y rosca sobre un cilindro.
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

double threadDepth(const ThreadSpec& spec)
{
    return (spec.profile == ThreadProfile::Trapezoidal ? 0.5 : 0.6134) * spec.pitch;
}

double threadMinorDiameter(const ThreadSpec& spec)
{
    return spec.diameter - 2.0 * threadDepth(spec);
}

// Varilla cuya sección es una curva r(φ) que gira al avanzar (un tornillo de una o más entradas): a cada altura la
// misma curva girada, así que la hélice es UNA superficie por tramos más dos tapas. «radiusAt(s)» da el radio de la
// superficie a la distancia axial s (periódica); «lead» es el avance por vuelta; «what» y «wall» solo dan nombre
// a los mensajes y a la cara lateral. «envelope», si está, es el radio máximo a cada distancia del extremo inicial (el
// chaflán de entrada): la propia superficie se estrecha ahí, sin ninguna booleana.
namespace detail {

Shape twistedRod(const std::string& tag, const sketch::Plane& plane, const std::function<double(double)>& radiusAt,
                 double lead, double length, bool leftHanded, int kPoints, int sectionsPerTurn, double smooth, const std::string& wall,
                 const char* what, const char* hint, const std::function<double(double)>& envelope)
{
    constexpr double kPi = std::numbers::pi;
    try {
        const gp_Pnt origin = toPnt(plane.origin);
        const gp_Dir normal = toDir(plane.normal);
        // Corte transversal: r(φ) = perfil(−paso·φ/2π), una curva cerrada y periódica; a cada altura es
        // la misma curva girada, así que la rosca es UNA superficie (lineal a lo largo del eje, por
        // secciones giradas) más dos tapas: 3 caras en vez de cientos, que es lo que hace rápido todo lo
        // que viene después (comprobar, mallar, booleanas).
                const double hand = leftHanded ? -1.0 : 1.0;
        occ::handle<HPntArray> array = new HPntArray(1, kPoints);
        for (int i = 0; i < kPoints; ++i) {
            const double phi = 2.0 * kPi * i / kPoints;
            // Las esquinas del perfil se suavizan (promedio en una ventana de ±paso/24): la curva por
            // puntos no se pasa de largo en las esquinas (sin ello el diámetro salía hasta un 11 % mayor)
            // y se parece más a una rosca real, con cresta y fondo redondeados.
            double r = 0.0;
            constexpr int kWindow = 9;
            for (int w = 0; w < kWindow; ++w) {
                const double offset = (double(w) / (kWindow - 1) - 0.5) * (smooth);
                r += radiusAt(-hand * lead * phi / (2.0 * kPi) + offset);
            }
            r /= kWindow;
            array->SetValue(i + 1, toPnt(plane.toWorld({r * std::cos(phi), r * std::sin(phi)})));
        }
        GeomAPI_Interpolate interpolation(array, true, 1e-7);
        interpolation.Perform();
        if (!interpolation.IsDone()) {
            throw GeometryError(std::string("No se pudo trazar el perfil de ") + what);
        }
        const occ::handle<Geom_BSplineCurve> curve = interpolation.Curve();

        const double turns = std::abs(length) / lead;
        // Una sección cada 45° (8 por vuelta), unidas por una curva cúbica en cada polo de la sección:
        // la superficie es suave (C2) en toda la hélice, que es lo que necesitan las booleanas (con
        // aristas vivas entre secciones no encontraban la intersección con los planos del bloque).
        const int sections = std::clamp(int(std::ceil(turns * sectionsPerTurn)), 6, 1600);
        const int nPoles = curve->NbPoles();
        std::vector<gp_Trsf> moves;
        for (int k = 0; k <= sections; ++k) {
            const double t = double(k) / sections;
            gp_Trsf turn;
            turn.SetRotation(gp_Ax1(origin, normal), hand * 2.0 * kPi * turns * t * (length < 0 ? -1.0 : 1.0));
            gp_Trsf slide;
            slide.SetTranslation(gp_Vec(normal).Multiplied(length * t));
            moves.push_back(slide * turn);
        }
        // Una cara por cada vuelta y media: el mallado (lo más caro de dibujar la rosca) crece más que
        // linealmente con el tamaño de cada cara (una sola de 8 vueltas: 17 s; en tramos de 1,5 vueltas: 3 s).
        const int chunks = std::max(1, int(std::ceil(turns / 1.5)));
        std::vector<TopoDS_Face> sides;
        for (int c = 0; c < chunks; ++c) {
            throwIfCancelled();
            const int k0 = int(std::lround(double(c) * sections / chunks));
            const int k1 = int(std::lround(double(c + 1) * sections / chunks));
            const int count = k1 - k0;
            occ::handle<HRealArray> parameters = new HRealArray(1, count + 1);
            for (int k = 0; k <= count; ++k) {
                parameters->SetValue(k + 1, double(k) / count);
            }
            std::vector<occ::handle<Geom_BSplineCurve>> helices;
            for (int j = 1; j <= nPoles; ++j) {
                throwIfCancelled();
                occ::handle<HPntArray> path = new HPntArray(1, count + 1);
                for (int k = 0; k <= count; ++k) {
                    gp_Pnt pole = curve->Pole(j).Transformed(moves[std::size_t(k0 + k)]);
                    if (envelope) {
                        const double from = std::abs(length) * double(k0 + k) / sections;
                        const gp_Pnt axisPoint = origin.Translated(gp_Vec(normal) * (length * double(k0 + k) / sections));
                        const gp_Vec radial(axisPoint, pole);
                        const double limit = envelope(from);
                        if (radial.Magnitude() > limit) {
                            pole = axisPoint.Translated(radial.Normalized() * limit);
                        }
                    }
                    path->SetValue(k + 1, pole);
                }
                GeomAPI_Interpolate along(path, parameters, false, 1e-9);
                along.Perform();
                if (!along.IsDone()) {
                    throw GeometryError(std::string("No se pudo trazar la hélice de ") + what);
                }
                helices.push_back(along.Curve());
            }
            const occ::handle<Geom_BSplineCurve>& first = helices.front();
            const int nU = first->NbPoles();
            NCollection_Array2<gp_Pnt> poles(1, nU, 1, nPoles);
            for (int j = 1; j <= nPoles; ++j) {
                for (int i = 1; i <= nU; ++i) {
                    poles.SetValue(i, j, helices[std::size_t(j - 1)]->Pole(i));
                }
            }
            const occ::handle<Geom_BSplineSurface> surface = new Geom_BSplineSurface(
                poles, first->Knots(), curve->Knots(), first->Multiplicities(), curve->Multiplicities(), first->Degree(),
                curve->Degree(), false, curve->IsPeriodic());
            sides.push_back(BRepBuilderAPI_MakeFace(surface, 1e-6).Face());
        }
        const TopoDS_Face& side = sides.front();

        // Las tapas: el plano de la primera y de la última sección, con el borde de la primera y de la
        // última cara.
        TopoDS_Face startCap;
        TopoDS_Face endCap;
        for (const TopoDS_Face* lateral : {&sides.front(), &sides.back()}) {
            for (TopExp_Explorer ee(*lateral, TopAbs_EDGE); ee.More(); ee.Next()) {
                const TopoDS_Edge edge = TopoDS::Edge(ee.Current());
                if (BRep_Tool::Degenerated(edge)) {
                    continue;
                }
                BRepAdaptor_Curve onEdge(edge);
                const gp_Pnt mid = onEdge.Value(0.5 * (onEdge.FirstParameter() + onEdge.LastParameter()));
                const double along = gp_Vec(origin, mid).Dot(gp_Vec(normal));
                const bool atStart = std::abs(along) < 1e-6;
                const bool atEnd = std::abs(along - length) < 1e-6;
                if ((!atStart && !atEnd) || (atStart && lateral != &sides.front()) || (atEnd && lateral != &sides.back())) {
                    continue;
                }
                const TopoDS_Wire wire = BRepBuilderAPI_MakeWire(edge).Wire();
                (atStart ? startCap : endCap) = BRepBuilderAPI_MakeFace(wire, true).Face();
            }
        }
        if (startCap.IsNull() || endCap.IsNull()) {
            throw GeometryError(std::string("No se pudo cerrar ") + what);
        }
        BRepBuilderAPI_Sewing sewing(1e-6);
        for (const TopoDS_Face& lateral : sides) {
            sewing.Add(lateral);
        }
        sewing.Add(startCap);
        sewing.Add(endCap);
        sewing.Perform();
        TopoDS_Shell shell;
        if (const TopExp_Explorer ex(sewing.SewedShape(), TopAbs_SHELL); ex.More()) {
            shell = TopoDS::Shell(ex.Current());
        }
        if (shell.IsNull()) {
            throw GeometryError(std::string("No se pudo cerrar ") + what);
        }
        BRepBuilderAPI_MakeSolid makeSolid(shell);
        TopoDS_Solid solid = makeSolid.Solid();
        // Orientación hacia fuera sin clasificar puntos (BRepLib::OrientClosedSolid lanza rayos contra la
        // superficie entera y tardaba segundos): en un punto de la cresta, la normal efectiva de la cara
        // lateral debe apuntar lejos del eje.
        {
            const TopoDS_Shape sewnSide = sewing.Modified(side);
            TopoDS_Face lateral = TopoDS::Face(sewnSide.IsNull() ? TopoDS_Shape(side) : sewnSide);
            const BRepAdaptor_Surface probe(lateral);
            gp_Pnt at;
            gp_Vec du;
            gp_Vec dv;
            probe.D1(0.5 * (probe.FirstUParameter() + probe.LastUParameter()), probe.FirstVParameter(), at, du, dv);
            gp_Vec outward = du.Crossed(dv);
            if (lateral.Orientation() == TopAbs_REVERSED) {
                outward.Reverse();
            }
            const gp_Vec axisPart = gp_Vec(normal) * gp_Vec(origin, at).Dot(gp_Vec(normal));
            const gp_Vec radial = gp_Vec(origin, at) - axisPart;
            if (outward.Dot(radial) < 0.0) {
                solid.Reverse();
            }
        }
        Namer namer(solid);
        const auto sewn = [&](const TopoDS_Face& face) {
            const TopoDS_Shape modified = sewing.Modified(face);
            return modified.IsNull() ? TopoDS_Shape(face) : modified;
        };
        namer.name(sewn(startCap), tag + ":inicio");
        namer.name(sewn(endCap), tag + ":fin");
        namer.nameUnnamed(tag + ":" + wall);
        Shape result = namer.finish(tag);
        if (!result.isValid()) {
            throw GeometryError(std::string(what) + " no es un sólido válido");
        }
        return result;
    } catch (const Standard_Failure& e) {
        throw kernelFailure(std::string("generar ") + what, hint, e);
    }
}

} // namespace detail

Shape thread(std::string_view tagView, const sketch::Plane& plane, const ThreadSpec& spec)
{
    const std::string tag(tagView);
    if (spec.pitch <= kTiny) {
        throw GeometryError("El paso de la rosca debe ser mayor que cero");
    }
    if (spec.diameter <= 2.0 * threadDepth(spec) + kTiny || threadMinorDiameter(spec) <= 0.2) {
        throw GeometryError("El diámetro es demasiado pequeño para ese paso");
    }
    if (std::abs(spec.length) < spec.pitch) {
        throw GeometryError("La rosca debe medir al menos un paso de largo");
    }
    if (spec.entryChamfer < 0.0 || spec.entryChamfer > spec.diameter / 2.0 - kTiny) {
        throw GeometryError("El chaflán de entrada debe ser positivo y menor que el radio de la rosca");
    }
    const double rMax = spec.diameter / 2.0;
    const double rMin = threadMinorDiameter(spec) / 2.0;
    const double pitch = spec.pitch;
    // Radio de la rosca a lo largo de un paso: cresta, flanco, fondo, flanco.
    const bool trapezoidal = spec.profile == ThreadProfile::Trapezoidal;
    const auto profile = [&](double s) {
        s -= pitch * std::floor(s / pitch);
        const double crest = trapezoidal ? 0.366 * pitch : pitch / 8.0;
        const double root = trapezoidal ? 0.366 * pitch : pitch / 4.0;
        const double flank = (pitch - crest - root) / 2.0;
        if (s < crest) {
            return rMax;
        }
        if (s < crest + flank) {
            return rMax - (rMax - rMin) * (s - crest) / flank;
        }
        if (s < crest + flank + root) {
            return rMin;
        }
        return rMin + (rMax - rMin) * (s - crest - flank - root) / flank;
    };
    // Chaflán de entrada: el extremo por donde empieza la rosca se estrecha en cono a 45°. Se hace en la propia superficie
    // (con una booleana contra un cono tardaba cien veces más que la rosca entera); la esquina entre el cono y las crestas
    // se suaviza un poco para que la curva por puntos no se pase del diámetro.
    std::function<double(double)> envelope;
    if (spec.entryChamfer > kTiny) {
        const double soft = 0.15 * std::min(spec.entryChamfer, pitch);
        envelope = [rMax, c = spec.entryChamfer, soft](double from) {
            const double cone = rMax - c + from;
            const double over = std::max(0.0, soft - std::abs(cone - rMax)) / soft;
            return std::min(cone, rMax) - 0.25 * soft * over * over;
        };
    }
    return twistedRod(tag, plane, profile, pitch, spec.length, spec.leftHanded, 32, 8, pitch / 12.0, "rosca", "la rosca",
                      "revisa el paso y el diámetro: el diámetro menor (diámetro − 1,23 × paso, o diámetro − paso en la trapezoidal) debe ser positivo",
                      envelope);
}

Shape threadOnCylinderTool(std::string_view tag, const Shape::CylinderInfo& info, const ThreadSpec& spec)
{
    const sketch::Plane plane = sketch::Plane::fromPointAndNormal(info.start, info.direction);
    ThreadSpec used = spec;
    used.length = info.length;
    if (info.hole) {
        used.diameter = 2.0 * info.radius + 2.0 * threadDepth(spec);
        return thread(tag, plane, used);
    }
    used.diameter = 2.0 * info.radius;
    const Shape rod = thread(tag, plane, used);
    // Un poco más ancho que el cilindro para no dejar una lámina en las crestas.
    const Shape sleeve = cylinder(tag, plane, 2.0 * info.radius + 0.1, info.length);
    return boolean(BooleanOp::Cut, sleeve, rod);
}

} // namespace nuf::geometry
