#pragma once

// Piezas internas del formato de archivo (JSON de bocetos y operaciones, tablas de enumeraciones): las comparten
// DocumentFile.cpp, DocumentFeatures.cpp y BodyClipboard.cpp. No es API pública.

#include <nuf/io/DocumentFile.hpp>

#include <nuf/document/Features.hpp>
#include <nuf/geometry/Exchange.hpp>

#include <nlohmann/json.hpp>

#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string_view>
#include <thread>


namespace nuf::io::detail {

using Json = nlohmann::json;
using namespace nuf::document;
namespace sk = nuf::sketch;
namespace geo = nuf::geometry;

inline constexpr const char* kUnits = "mm";

// ---------------------------------------------------------------------------
// Enumeraciones como texto: reordenar un enum en el código no debe cambiar el
// significado de los archivos ya guardados.
// ---------------------------------------------------------------------------

template <typename E, std::size_t N>
using Table = std::array<std::pair<E, const char*>, N>;

template <typename E, std::size_t N>
inline const char* nameOf(const Table<E, N>& table, E value)
{
    for (const auto& [e, text] : table) {
        if (e == value) {
            return text;
        }
    }
    throw NufError("Valor interno desconocido al guardar");
}

template <typename E, std::size_t N>
inline E parseEnum(const Table<E, N>& table, const std::string& text, const char* what)
{
    for (const auto& [e, name] : table) {
        if (text == name) {
            return e;
        }
    }
    throw NufError(std::string("Valor desconocido en el archivo (") + what + "): " + text);
}

using CT = sk::ConstraintType;
inline const Table<CT, 22> kConstraintTypes{{
    {CT::Coincident, "coincident"}, {CT::PointOnObject, "pointOnObject"}, {CT::Horizontal, "horizontal"},
    {CT::Vertical, "vertical"}, {CT::Parallel, "parallel"}, {CT::Perpendicular, "perpendicular"},
    {CT::Tangent, "tangent"}, {CT::Equal, "equal"}, {CT::Collinear, "collinear"},
    {CT::Concentric, "concentric"}, {CT::Midpoint, "midpoint"}, {CT::Symmetric, "symmetric"},
    {CT::Fix, "fix"}, {CT::Curvature, "curvature"}, {CT::Distance, "distance"},
    {CT::DistanceX, "distanceX"}, {CT::DistanceY, "distanceY"}, {CT::Angle, "angle"},
    {CT::Radius, "radius"}, {CT::Diameter, "diameter"}, {CT::MajorRadius, "majorRadius"},
    {CT::MinorRadius, "minorRadius"},
}};

inline const Table<sk::Part, 5> kParts{{
    {sk::Part::Whole, "whole"}, {sk::Part::Start, "start"}, {sk::Part::End, "end"},
    {sk::Part::Center, "center"}, {sk::Part::Pole, "pole"},
}};

inline const Table<OriginPlane, 3> kOriginPlanes{{{OriginPlane::XY, "XY"}, {OriginPlane::XZ, "XZ"}, {OriginPlane::YZ, "YZ"}}};

inline const Table<Operation, 4> kOperations{{
    {Operation::Join, "join"}, {Operation::Cut, "cut"}, {Operation::Intersect, "intersect"},
    {Operation::NewBody, "newBody"},
}};

inline const Table<geo::Extent, 3> kExtents{{
    {geo::Extent::Distance, "distance"}, {geo::Extent::ThroughAll, "throughAll"}, {geo::Extent::ToFace, "toFace"},
}};

inline const Table<geo::ExtrudeDirection, 3> kDirections{{
    {geo::ExtrudeDirection::One, "one"}, {geo::ExtrudeDirection::Symmetric, "symmetric"},
    {geo::ExtrudeDirection::Two, "two"},
}};

inline const Table<geo::RevolveExtent, 2> kRevolveExtents{{
    {geo::RevolveExtent::Angle, "angle"}, {geo::RevolveExtent::Full, "full"},
}};

inline const Table<geo::HoleKind, 3> kHoleKinds{{
    {geo::HoleKind::Simple, "simple"}, {geo::HoleKind::Counterbore, "counterbore"},
    {geo::HoleKind::Countersink, "countersink"},
}};

inline const Table<PatternLayout, 3> kPatternLayouts{{
    {PatternLayout::Linear, "linear"}, {PatternLayout::Circular, "circular"}, {PatternLayout::Path, "path"},
}};

inline const Table<JointType, 7> kJointTypes{{
    {JointType::Rigid, "rigid"}, {JointType::Revolute, "revolute"}, {JointType::Slider, "slider"},
    {JointType::Cylindrical, "cylindrical"}, {JointType::PinSlot, "pinslot"}, {JointType::Planar, "planar"},
    {JointType::Ball, "ball"},
}};

inline const Table<AxisRef::Kind, 6> kAxisKinds{{
    {AxisRef::Kind::OriginX, "originX"}, {AxisRef::Kind::OriginY, "originY"}, {AxisRef::Kind::OriginZ, "originZ"},
    {AxisRef::Kind::SketchLine, "sketchLine"}, {AxisRef::Kind::Edge, "edge"},
    {AxisRef::Kind::Construction, "construction"},
}};

// ---------------------------------------------------------------------------
// Lectura con comprobaciones
// ---------------------------------------------------------------------------

inline double finite(const Json& j)
{
    const double value = j.get<double>();
    if (!std::isfinite(value)) {
        throw NufError("Número no válido en el archivo");
    }
    return value;
}

inline double number(const Json& j, const char* key)
{
    return finite(j.at(key));
}

// Cantidades enteras que son ids o índices: no negativas y razonables.
inline std::uint64_t unsignedValue(const Json& j, const char* key)
{
    const Json& v = j.at(key);
    if (!v.is_number_unsigned()) {
        throw NufError(std::string("Se esperaba un entero no negativo en «") + key + "»");
    }
    return v.get<std::uint64_t>();
}

inline std::string text(const Json& j, const char* key)
{
    return j.at(key).get<std::string>();
}

// ---------------------------------------------------------------------------
// Tipos pequeños
// ---------------------------------------------------------------------------

inline Json toJson(sk::Vec2 v) { return Json::array({v.x, v.y}); }
inline sk::Vec2 vec2(const Json& j)
{
    if (!j.is_array() || j.size() != 2) {
        throw NufError("Punto 2D mal formado");
    }
    return {finite(j[0]), finite(j[1])};
}

inline Json toJson(sk::Vec3 v) { return Json::array({v.x, v.y, v.z}); }
inline sk::Vec3 vec3(const Json& j)
{
    if (!j.is_array() || j.size() != 3) {
        throw NufError("Punto 3D mal formado");
    }
    return {finite(j[0]), finite(j[1]), finite(j[2])};
}

inline Json toJson(const sk::Plane& p)
{
    return {{"origin", toJson(p.origin)}, {"x", toJson(p.xAxis)}, {"y", toJson(p.yAxis)}, {"n", toJson(p.normal)}};
}
inline sk::Plane plane(const Json& j)
{
    sk::Plane p;
    p.origin = vec3(j.at("origin"));
    p.xAxis = vec3(j.at("x"));
    p.yAxis = vec3(j.at("y"));
    p.normal = vec3(j.at("n"));
    return p;
}

inline Json toJson(const geo::ElementRef& r)
{
    Json j = {{"name", r.name}, {"occurrence", r.occurrence}};
    if (!r.body.empty()) {
        j["body"] = r.body;
    }
    return j;
}
inline Json toJson(const std::vector<geo::ElementRef>& refs)
{
    Json list = Json::array();
    for (const geo::ElementRef& r : refs) {
        list.push_back(toJson(r));
    }
    return list;
}
inline geo::ElementRef elementRef(const Json& j)
{
    geo::ElementRef r;
    r.name = text(j, "name");
    r.occurrence = j.at("occurrence").get<int>();
    if (j.contains("body")) {
        r.body = text(j, "body");
    }
    return r;
}

// ---------------------------------------------------------------------------
// Sketch
// ---------------------------------------------------------------------------

inline Json toJson(const sk::Geometry& g)
{
    if (const auto* p = std::get_if<sk::Point>(&g)) {
        return {{"t", "point"}, {"at", toJson(p->position)}};
    }
    if (const auto* l = std::get_if<sk::Line>(&g)) {
        return {{"t", "line"}, {"start", toJson(l->start)}, {"end", toJson(l->end)}};
    }
    if (const auto* c = std::get_if<sk::Circle>(&g)) {
        return {{"t", "circle"}, {"center", toJson(c->center)}, {"radius", c->radius}};
    }
    if (const auto* a = std::get_if<sk::Arc>(&g)) {
        return {{"t", "arc"}, {"center", toJson(a->center)}, {"radius", a->radius},
                {"startAngle", a->startAngle}, {"endAngle", a->endAngle}};
    }
    const auto ellipse = [](const sk::Ellipse& e) {
        return Json{{"center", toJson(e.center)}, {"major", e.majorRadius}, {"minor", e.minorRadius},
                    {"rotation", e.rotation}};
    };
    if (const auto* e = std::get_if<sk::Ellipse>(&g)) {
        Json j = ellipse(*e);
        j["t"] = "ellipse";
        return j;
    }
    if (const auto* ea = std::get_if<sk::EllipseArc>(&g)) {
        Json j = ellipse(ea->ellipse);
        j["t"] = "ellipseArc";
        j["startParam"] = ea->startParam;
        j["endParam"] = ea->endParam;
        return j;
    }
    const auto& s = std::get<sk::BSpline>(g);
    Json poles = Json::array();
    for (const sk::Vec2& p : s.poles) {
        poles.push_back(toJson(p));
    }
    return {{"t", "bspline"}, {"poles", poles}, {"weights", s.weights}, {"degree", s.degree}};
}

inline sk::Ellipse ellipseOf(const Json& j)
{
    sk::Ellipse e;
    e.center = vec2(j.at("center"));
    e.majorRadius = number(j, "major");
    e.minorRadius = number(j, "minor");
    e.rotation = number(j, "rotation");
    return e;
}

inline sk::Geometry geometry(const Json& j)
{
    const std::string t = text(j, "t");
    if (t == "point") {
        return sk::Point{vec2(j.at("at"))};
    }
    if (t == "line") {
        return sk::Line{vec2(j.at("start")), vec2(j.at("end"))};
    }
    if (t == "circle") {
        return sk::Circle{vec2(j.at("center")), number(j, "radius")};
    }
    if (t == "arc") {
        return sk::Arc{vec2(j.at("center")), number(j, "radius"), number(j, "startAngle"), number(j, "endAngle")};
    }
    if (t == "ellipse") {
        return ellipseOf(j);
    }
    if (t == "ellipseArc") {
        return sk::EllipseArc{ellipseOf(j), number(j, "startParam"), number(j, "endParam")};
    }
    if (t == "bspline") {
        sk::BSpline s;
        for (const Json& p : j.at("poles")) {
            s.poles.push_back(vec2(p));
        }
        for (const Json& w : j.at("weights")) {
            s.weights.push_back(finite(w));
        }
        s.degree = j.at("degree").get<int>();
        if (s.poles.size() < 2 || (!s.weights.empty() && s.weights.size() != s.poles.size())) {
            throw NufError("Spline mal formada");
        }
        for (double w : s.weights) {
            if (w <= 0.0) {
                throw NufError("Spline con pesos no positivos");
            }
        }
        return s;
    }
    throw NufError("Tipo de geometría desconocido: " + t);
}

inline Json toJson(const sk::Ref& r)
{
    return {{"entity", r.entity}, {"part", nameOf(kParts, r.part)}, {"index", r.index}};
}
inline sk::Ref ref(const Json& j)
{
    sk::Ref r;
    r.entity = static_cast<sk::EntityId>(unsignedValue(j, "entity"));
    r.part = parseEnum(kParts, text(j, "part"), "parte");
    r.index = j.at("index").get<int>();
    return r;
}

inline Json toJson(const sk::Sketch& s)
{
    Json entities = Json::array();
    for (const sk::Entity& e : s.entities()) {
        Json je = toJson(e.geometry);
        je["id"] = e.id;
        je["construction"] = e.construction;
        je["reference"] = e.reference;
        je["locked"] = e.locked;
        if (e.link) {
            je["link"] = {{"edge", e.link->edge}, {"occurrence", e.link->occurrence}, {"piece", e.link->piece}};
        }
        if (e.textOwner != 0) {
            je["textOwner"] = e.textOwner;
        }
        if (e.text) {
            je["text"] = {{"text", e.text->text}, {"family", e.text->family}, {"height", e.text->height},
                          {"x", e.text->at.x}, {"y", e.text->at.y}};
        }
        entities.push_back(std::move(je));
    }
    Json constraints = Json::array();
    for (const sk::Constraint& c : s.constraints()) {
        constraints.push_back({{"id", c.id}, {"type", nameOf(kConstraintTypes, c.type)}, {"first", toJson(c.first)},
                               {"second", toJson(c.second)}, {"third", toJson(c.third)}, {"value", c.value},
                               {"driving", c.driving}});
    }
    return {{"entities", entities}, {"constraints", constraints}, {"nextEntity", s.nextEntityId()},
            {"nextConstraint", s.nextConstraintId()}};
}

inline sk::Sketch sketchOf(const Json& j)
{
    std::vector<sk::Entity> entities;
    for (const Json& je : j.at("entities")) {
        sk::Entity e;
        e.id = static_cast<sk::EntityId>(unsignedValue(je, "id"));
        e.geometry = geometry(je);
        e.construction = je.at("construction").get<bool>();
        e.reference = je.at("reference").get<bool>();
        e.locked = je.at("locked").get<bool>();
        if (je.contains("link")) {
            const Json& jl = je.at("link");
            e.link = sk::ModelLink{text(jl, "edge"), jl.at("occurrence").get<int>(), jl.at("piece").get<int>()};
        }
        // Los archivos anteriores no traen el texto: sus letras siguen siendo curvas sueltas.
        e.textOwner = static_cast<sk::EntityId>(je.value("textOwner", 0ULL));
        if (je.contains("text")) {
            const Json& jt = je.at("text");
            e.text = sk::TextInfo{text(jt, "text"), text(jt, "family"), jt.at("height").get<double>(),
                                  {jt.at("x").get<double>(), jt.at("y").get<double>()}};
        }
        entities.push_back(std::move(e));
    }
    std::vector<sk::Constraint> constraints;
    for (const Json& jc : j.at("constraints")) {
        sk::Constraint c;
        c.id = static_cast<sk::ConstraintId>(unsignedValue(jc, "id"));
        c.type = parseEnum(kConstraintTypes, text(jc, "type"), "restricción");
        c.first = ref(jc.at("first"));
        c.second = ref(jc.at("second"));
        c.third = ref(jc.at("third"));
        c.value = number(jc, "value");
        c.driving = jc.at("driving").get<bool>();
        constraints.push_back(c);
    }
    try {
        return sk::Sketch::restore(std::move(entities), std::move(constraints),
                                   static_cast<sk::EntityId>(unsignedValue(j, "nextEntity")),
                                   static_cast<sk::ConstraintId>(unsignedValue(j, "nextConstraint")));
    } catch (const std::invalid_argument& e) {
        throw NufError(std::string("Sketch incoherente: ") + e.what());
    }
}

// ---------------------------------------------------------------------------
// Operaciones
// ---------------------------------------------------------------------------

inline Json toJson(const std::vector<ProfileRef>& profiles)
{
    Json result = Json::array();
    for (const ProfileRef& p : profiles) {
        Json item = {{"sketch", p.sketch}, {"outer", p.outer}};
        if (p.located) {
            // Un punto dentro de la región, su área y su centroide: distinguen las regiones que comparten curvas.
            // Los archivos viejos y las versiones que no los conocen simplemente los ignoran.
            item["point"] = {p.point.x, p.point.y};
            item["area"] = p.area;
            item["centroid"] = {p.centroid.x, p.centroid.y};
        }
        result.push_back(std::move(item));
    }
    return result;
}
inline std::vector<ProfileRef> profilesOf(const Json& j)
{
    std::vector<ProfileRef> result;
    for (const Json& jp : j) {
        ProfileRef p;
        p.sketch = unsignedValue(jp, "sketch");
        for (const Json& id : jp.at("outer")) {
            if (!id.is_number_unsigned()) {
                throw NufError("Perfil mal formado");
            }
            p.outer.push_back(id.get<sk::EntityId>());
        }
        // Los campos de región llegaron después: faltan en los archivos viejos (y entonces solo valen las curvas).
        if (jp.contains("point") && jp.contains("area") && jp.contains("centroid")) {
            const Json& point = jp.at("point");
            const Json& centroid = jp.at("centroid");
            if (!point.is_array() || point.size() != 2 || !centroid.is_array() || centroid.size() != 2 ||
                !point[0].is_number() || !point[1].is_number() || !centroid[0].is_number() ||
                !centroid[1].is_number() || !jp.at("area").is_number()) {
                throw NufError("Perfil mal formado");
            }
            p.located = true;
            p.point = {point[0].get<double>(), point[1].get<double>()};
            p.area = jp.at("area").get<double>();
            p.centroid = {centroid[0].get<double>(), centroid[1].get<double>()};
        }
        result.push_back(std::move(p));
    }
    return result;
}

inline Json toJson(const geo::ExtrudeSide& s)
{
    return {{"extent", nameOf(kExtents, s.extent)}, {"distance", s.distance}, {"taper", s.taper},
            {"face", toJson(s.face)}};
}
inline geo::ExtrudeSide sideOf(const Json& j)
{
    geo::ExtrudeSide s;
    s.extent = parseEnum(kExtents, text(j, "extent"), "extensión");
    s.distance = number(j, "distance");
    s.taper = number(j, "taper");
    s.face = elementRef(j.at("face"));
    return s;
}

inline Json toJson(const SketchAttachment& a)
{
    Json j{{"face", toJson(a.face)}, {"lastPlane", toJson(a.lastPlane)}};
    if (a.reference != 0) {
        j["reference"] = a.reference;
    }
    if (a.origin) {
        j["origin"] = nameOf(kOriginPlanes, *a.origin);
    }
    return j;
}
inline SketchAttachment attachmentOf(const Json& j)
{
    SketchAttachment a;
    a.origin.reset();
    if (j.contains("origin")) {
        a.origin = parseEnum(kOriginPlanes, text(j, "origin"), "plano de origen");
    }
    a.face = elementRef(j.at("face"));
    a.lastPlane = plane(j.at("lastPlane"));
    if (j.contains("reference")) {
        a.reference = unsignedValue(j, "reference");
    }
    if (!a.origin && a.face.empty() && a.reference == 0) {
        throw NufError("Un sketch no dice dónde va");
    }
    return a;
}

inline Json toJson(const AxisRef& a)
{
    Json j{{"kind", nameOf(kAxisKinds, a.kind)}, {"sketch", a.sketch}, {"entity", a.entity}, {"edge", toJson(a.edge)}};
    if (a.reference != 0) {
        j["reference"] = a.reference;
    }
    return j;
}
inline AxisRef axisOf(const Json& j)
{
    AxisRef a;
    a.kind = parseEnum(kAxisKinds, text(j, "kind"), "eje");
    a.sketch = unsignedValue(j, "sketch");
    a.entity = static_cast<sk::EntityId>(unsignedValue(j, "entity"));
    a.edge = elementRef(j.at("edge"));
    if (j.contains("reference")) {
        a.reference = unsignedValue(j, "reference");
    }
    return a;
}

// Dónde va el sólido de una importación dentro de la tabla de datos.
inline std::string blobKey(FeatureId id)
{
    return "import:" + std::to_string(id);
}


// Definidas en DocumentFeatures.cpp.
FeatureRow rowOf(const Feature& f);
std::unique_ptr<Feature> featureOf(const FeatureRow& row, const NufFile& file);

} // namespace nuf::io::detail
