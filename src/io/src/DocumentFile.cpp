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

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace nuf::io {

namespace {

using Json = nlohmann::json;
using namespace nuf::document;
namespace sk = nuf::sketch;
namespace geo = nuf::geometry;

constexpr const char* kUnits = "mm";

// ---------------------------------------------------------------------------
// Enumeraciones como texto: reordenar un enum en el código no debe cambiar el
// significado de los archivos ya guardados.
// ---------------------------------------------------------------------------

template <typename E, std::size_t N>
using Table = std::array<std::pair<E, const char*>, N>;

template <typename E, std::size_t N>
const char* nameOf(const Table<E, N>& table, E value)
{
    for (const auto& [e, text] : table) {
        if (e == value) {
            return text;
        }
    }
    throw NufError("Valor interno desconocido al guardar");
}

template <typename E, std::size_t N>
E parseEnum(const Table<E, N>& table, const std::string& text, const char* what)
{
    for (const auto& [e, name] : table) {
        if (text == name) {
            return e;
        }
    }
    throw NufError(std::string("Valor desconocido en el archivo (") + what + "): " + text);
}

using CT = sk::ConstraintType;
const Table<CT, 22> kConstraintTypes{{
    {CT::Coincident, "coincident"}, {CT::PointOnObject, "pointOnObject"}, {CT::Horizontal, "horizontal"},
    {CT::Vertical, "vertical"}, {CT::Parallel, "parallel"}, {CT::Perpendicular, "perpendicular"},
    {CT::Tangent, "tangent"}, {CT::Equal, "equal"}, {CT::Collinear, "collinear"},
    {CT::Concentric, "concentric"}, {CT::Midpoint, "midpoint"}, {CT::Symmetric, "symmetric"},
    {CT::Fix, "fix"}, {CT::Curvature, "curvature"}, {CT::Distance, "distance"},
    {CT::DistanceX, "distanceX"}, {CT::DistanceY, "distanceY"}, {CT::Angle, "angle"},
    {CT::Radius, "radius"}, {CT::Diameter, "diameter"}, {CT::MajorRadius, "majorRadius"},
    {CT::MinorRadius, "minorRadius"},
}};

const Table<sk::Part, 5> kParts{{
    {sk::Part::Whole, "whole"}, {sk::Part::Start, "start"}, {sk::Part::End, "end"},
    {sk::Part::Center, "center"}, {sk::Part::Pole, "pole"},
}};

const Table<OriginPlane, 3> kOriginPlanes{{{OriginPlane::XY, "XY"}, {OriginPlane::XZ, "XZ"}, {OriginPlane::YZ, "YZ"}}};

const Table<Operation, 4> kOperations{{
    {Operation::Join, "join"}, {Operation::Cut, "cut"}, {Operation::Intersect, "intersect"},
    {Operation::NewBody, "newBody"},
}};

const Table<geo::Extent, 3> kExtents{{
    {geo::Extent::Distance, "distance"}, {geo::Extent::ThroughAll, "throughAll"}, {geo::Extent::ToFace, "toFace"},
}};

const Table<geo::ExtrudeDirection, 3> kDirections{{
    {geo::ExtrudeDirection::One, "one"}, {geo::ExtrudeDirection::Symmetric, "symmetric"},
    {geo::ExtrudeDirection::Two, "two"},
}};

const Table<geo::RevolveExtent, 2> kRevolveExtents{{
    {geo::RevolveExtent::Angle, "angle"}, {geo::RevolveExtent::Full, "full"},
}};

const Table<geo::HoleKind, 3> kHoleKinds{{
    {geo::HoleKind::Simple, "simple"}, {geo::HoleKind::Counterbore, "counterbore"},
    {geo::HoleKind::Countersink, "countersink"},
}};

const Table<PatternLayout, 3> kPatternLayouts{{
    {PatternLayout::Linear, "linear"}, {PatternLayout::Circular, "circular"}, {PatternLayout::Path, "path"},
}};

const Table<JointType, 7> kJointTypes{{
    {JointType::Rigid, "rigid"}, {JointType::Revolute, "revolute"}, {JointType::Slider, "slider"},
    {JointType::Cylindrical, "cylindrical"}, {JointType::PinSlot, "pinslot"}, {JointType::Planar, "planar"},
    {JointType::Ball, "ball"},
}};

const Table<AxisRef::Kind, 6> kAxisKinds{{
    {AxisRef::Kind::OriginX, "originX"}, {AxisRef::Kind::OriginY, "originY"}, {AxisRef::Kind::OriginZ, "originZ"},
    {AxisRef::Kind::SketchLine, "sketchLine"}, {AxisRef::Kind::Edge, "edge"},
    {AxisRef::Kind::Construction, "construction"},
}};

// ---------------------------------------------------------------------------
// Lectura con comprobaciones
// ---------------------------------------------------------------------------

double finite(const Json& j)
{
    const double value = j.get<double>();
    if (!std::isfinite(value)) {
        throw NufError("Número no válido en el archivo");
    }
    return value;
}

double number(const Json& j, const char* key)
{
    return finite(j.at(key));
}

// Cantidades enteras que son ids o índices: no negativas y razonables.
std::uint64_t unsignedValue(const Json& j, const char* key)
{
    const Json& v = j.at(key);
    if (!v.is_number_unsigned()) {
        throw NufError(std::string("Se esperaba un entero no negativo en «") + key + "»");
    }
    return v.get<std::uint64_t>();
}

std::string text(const Json& j, const char* key)
{
    return j.at(key).get<std::string>();
}

// ---------------------------------------------------------------------------
// Tipos pequeños
// ---------------------------------------------------------------------------

Json toJson(sk::Vec2 v) { return Json::array({v.x, v.y}); }
sk::Vec2 vec2(const Json& j)
{
    if (!j.is_array() || j.size() != 2) {
        throw NufError("Punto 2D mal formado");
    }
    return {finite(j[0]), finite(j[1])};
}

Json toJson(sk::Vec3 v) { return Json::array({v.x, v.y, v.z}); }
sk::Vec3 vec3(const Json& j)
{
    if (!j.is_array() || j.size() != 3) {
        throw NufError("Punto 3D mal formado");
    }
    return {finite(j[0]), finite(j[1]), finite(j[2])};
}

Json toJson(const sk::Plane& p)
{
    return {{"origin", toJson(p.origin)}, {"x", toJson(p.xAxis)}, {"y", toJson(p.yAxis)}, {"n", toJson(p.normal)}};
}
sk::Plane plane(const Json& j)
{
    sk::Plane p;
    p.origin = vec3(j.at("origin"));
    p.xAxis = vec3(j.at("x"));
    p.yAxis = vec3(j.at("y"));
    p.normal = vec3(j.at("n"));
    return p;
}

Json toJson(const geo::ElementRef& r) { return {{"name", r.name}, {"occurrence", r.occurrence}}; }
Json toJson(const std::vector<geo::ElementRef>& refs)
{
    Json list = Json::array();
    for (const geo::ElementRef& r : refs) {
        list.push_back(toJson(r));
    }
    return list;
}
geo::ElementRef elementRef(const Json& j)
{
    geo::ElementRef r;
    r.name = text(j, "name");
    r.occurrence = j.at("occurrence").get<int>();
    return r;
}

// ---------------------------------------------------------------------------
// Sketch
// ---------------------------------------------------------------------------

Json toJson(const sk::Geometry& g)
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

sk::Ellipse ellipseOf(const Json& j)
{
    sk::Ellipse e;
    e.center = vec2(j.at("center"));
    e.majorRadius = number(j, "major");
    e.minorRadius = number(j, "minor");
    e.rotation = number(j, "rotation");
    return e;
}

sk::Geometry geometry(const Json& j)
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

Json toJson(const sk::Ref& r)
{
    return {{"entity", r.entity}, {"part", nameOf(kParts, r.part)}, {"index", r.index}};
}
sk::Ref ref(const Json& j)
{
    sk::Ref r;
    r.entity = static_cast<sk::EntityId>(unsignedValue(j, "entity"));
    r.part = parseEnum(kParts, text(j, "part"), "parte");
    r.index = j.at("index").get<int>();
    return r;
}

Json toJson(const sk::Sketch& s)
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

sk::Sketch sketchOf(const Json& j)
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

Json toJson(const std::vector<ProfileRef>& profiles)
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
std::vector<ProfileRef> profilesOf(const Json& j)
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

Json toJson(const geo::ExtrudeSide& s)
{
    return {{"extent", nameOf(kExtents, s.extent)}, {"distance", s.distance}, {"taper", s.taper},
            {"face", toJson(s.face)}};
}
geo::ExtrudeSide sideOf(const Json& j)
{
    geo::ExtrudeSide s;
    s.extent = parseEnum(kExtents, text(j, "extent"), "extensión");
    s.distance = number(j, "distance");
    s.taper = number(j, "taper");
    s.face = elementRef(j.at("face"));
    return s;
}

Json toJson(const SketchAttachment& a)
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
SketchAttachment attachmentOf(const Json& j)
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

Json toJson(const AxisRef& a)
{
    Json j{{"kind", nameOf(kAxisKinds, a.kind)}, {"sketch", a.sketch}, {"entity", a.entity}, {"edge", toJson(a.edge)}};
    if (a.reference != 0) {
        j["reference"] = a.reference;
    }
    return j;
}
AxisRef axisOf(const Json& j)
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
std::string blobKey(FeatureId id)
{
    return "import:" + std::to_string(id);
}

FeatureRow rowOf(const Feature& f)
{
    FeatureRow row;
    row.id = static_cast<std::int64_t>(f.id());
    row.name = f.name();
    row.suppressed = f.suppressed();
    Json params;
    switch (f.kind()) {
    case FeatureKind::Sketch: {
        const auto& s = static_cast<const SketchFeature&>(f);
        row.type = "sketch";
        params = {{"attachment", toJson(s.attachment())}, {"sketch", toJson(s.sketch())}};
        break;
    }
    case FeatureKind::Extrude: {
        const auto& e = static_cast<const ExtrudeFeature&>(f);
        row.type = "extrude";
        params = {{"profiles", toJson(e.profiles)}, {"face", toJson(e.face)},
                  {"direction", nameOf(kDirections, e.spec.direction)}, {"side1", toJson(e.spec.side1)},
                  {"side2", toJson(e.spec.side2)}, {"startOffset", e.spec.startOffset},
                  {"operation", nameOf(kOperations, e.operation)}};
        break;
    }
    case FeatureKind::Revolve: {
        const auto& r = static_cast<const RevolveFeature&>(f);
        row.type = "revolve";
        params = {{"profiles", toJson(r.profiles)}, {"axis", toJson(r.axis)},
                  {"extent", nameOf(kRevolveExtents, r.spec.extent)},
                  {"direction", nameOf(kDirections, r.spec.direction)}, {"angle1", r.spec.angle1},
                  {"angle2", r.spec.angle2}, {"operation", nameOf(kOperations, r.operation)}};
        break;
    }
    case FeatureKind::Fillet:
    case FeatureKind::Chamfer: {
        const auto& e = static_cast<const EdgeFeature&>(f);
        row.type = f.kind() == FeatureKind::Fillet ? "fillet" : "chamfer";
        params = {{"edges", toJson(e.edges)}, {"size", e.size}};
        if (f.kind() == FeatureKind::Fillet && e.variable) {
            params["variable"] = true;
            params["size2"] = e.size2;
            if (e.middle > 0.0) {
                params["middle"] = e.middle;
            }
        }
        if (f.kind() == FeatureKind::Chamfer) {
            params["style"] = e.style == geometry::ChamferStyle::TwoDistances ? "two" : e.style == geometry::ChamferStyle::DistanceAngle ? "angle" : "equal";
            params["size2"] = e.size2;
            params["angle"] = e.angle;
            params["flip"] = e.flip;
        }
        break;
    }
    case FeatureKind::Mirror: {
        const auto& m = static_cast<const MirrorFeature&>(f);
        row.type = "mirror";
        params = {{"body", m.body}, {"plane", toJson(m.plane)}, {"operation", nameOf(kOperations, m.operation)}};
        if (!m.alsoBodies.empty()) {
            params["alsoBodies"] = m.alsoBodies;
        }
        if (m.sourceFeature != 0) {
            params["source"] = m.sourceFeature;
        }
        break;
    }
    case FeatureKind::Split: {
        const auto& sp = static_cast<const SplitFeature&>(f);
        row.type = "split";
        params = {{"body", sp.body}, {"plane", toJson(sp.plane)}, {"offset", sp.offset}};
        if (sp.byFace) {
            params["byFace"] = true;
            params["toolFace"] = toJson(sp.toolFace);
        }
        break;
    }
    case FeatureKind::ConstructionPlane: {
        const auto& cp = static_cast<const ConstructionPlaneFeature&>(f);
        row.type = "plane";
        params = {{"base", toJson(cp.base)}, {"offset", cp.offset}, {"angle", cp.angle}, {"angleAxis", cp.angleAxis}};
        break;
    }
    case FeatureKind::Joint: {
        const auto& j = static_cast<const JointFeature&>(f);
        row.type = "joint";
        params = {{"fixed", toJson(j.fixedFace)}, {"moving", toJson(j.movingFace)}, {"type", nameOf(kJointTypes, j.type)},
                  {"offset", j.offset}, {"angle", j.angle}, {"slide", j.slide}, {"flip", j.flip}};
        // Lo que se añadió en la Fase 21 solo se escribe si no es lo de siempre (los archivos viejos siguen igual).
        if (j.fixedEdge) { params["fixedEdge"] = true; }
        if (j.movingEdge) { params["movingEdge"] = true; }
        if (!j.alsoMove.empty()) { params["alsoMove"] = j.alsoMove; }
        if (j.slideY != 0.0) { params["slideY"] = j.slideY; }
        if (j.tiltX != 0.0) { params["tiltX"] = j.tiltX; }
        if (j.tiltY != 0.0) { params["tiltY"] = j.tiltY; }
        if (j.limitAngle) { params["limitAngle"] = {j.angleMin, j.angleMax}; }
        if (j.limitSlide) { params["limitSlide"] = {j.slideMin, j.slideMax}; }
        break;
    }
    case FeatureKind::Align: {
        const auto& a = static_cast<const AlignFeature&>(f);
        row.type = "align";
        params = {{"moving", toJson(a.moving.ref)}, {"movingEdge", a.moving.edge}, {"target", toJson(a.target.ref)},
                  {"targetEdge", a.target.edge}, {"alsoMove", a.alsoMove}, {"flip", a.flip}, {"angle", a.angle},
                  {"offset", a.offset}};
        break;
    }
    case FeatureKind::MotionLink: {
        const auto& l = static_cast<const MotionLinkFeature&>(f);
        row.type = "motionlink";
        Json members = Json::array();
        for (const auto& m : l.members) {
            members.push_back({{"joint", m.joint}, {"ratio", m.ratio}});
        }
        params = {{"members", members}, {"position", l.position}};
        break;
    }
    case FeatureKind::Move: {
        const auto& m = static_cast<const MoveFeature&>(f);
        row.type = "move";
        params = {{"body", m.body}, {"translation", {m.translation.x, m.translation.y, m.translation.z}},
                  {"axis", m.axis}, {"axisRef", m.axisRef}, {"aroundOrigin", m.aroundOrigin},
                  {"angle", m.angle}, {"copy", m.copy}, {"rotation", {m.rotation.x, m.rotation.y, m.rotation.z}}, {"alsoMove", m.alsoMove}};
        break;
    }
    case FeatureKind::Combine: {
        const auto& c = static_cast<const CombineFeature&>(f);
        row.type = "combine";
        params = {{"target", c.target}, {"tools", c.tools}, {"operation", nameOf(kOperations, c.operation)},
                  {"keepTools", c.keepTools}};
        break;
    }
    case FeatureKind::Loft: {
        const auto& l = static_cast<const LoftFeature&>(f);
        row.type = "loft";
        params = {{"profiles", toJson(l.profiles)}, {"ruled", l.ruled}, {"operation", nameOf(kOperations, l.operation)}};
        break;
    }
    case FeatureKind::Sweep: {
        const auto& s = static_cast<const SweepFeature&>(f);
        row.type = "sweep";
        Json path = Json::array();
        for (const sk::EntityId id : s.path) {
            path.push_back(id);
        }
        params = {{"profiles", toJson(s.profiles)}, {"pathSketch", s.pathSketch}, {"path", path},
                  {"followPath", s.spec.followPath}, {"endScale", s.spec.endScale}, {"operation", nameOf(kOperations, s.operation)}};
        break;
    }
    case FeatureKind::Box: {
        const auto& b = static_cast<const BoxFeature&>(f);
        row.type = "box";
        params = {{"base", toJson(b.base)}, {"x", b.x}, {"y", b.y}, {"z", b.z}, {"width", b.width},
                  {"depth", b.depth}, {"height", b.height}, {"cornerRadius", b.cornerRadius}, {"centered", b.centered},
                  {"symmetric", b.symmetric}, {"operation", nameOf(kOperations, b.operation)}};
        break;
    }
    case FeatureKind::Cylinder: {
        const auto& c = static_cast<const CylinderFeature&>(f);
        row.type = "cylinder";
        params = {{"base", toJson(c.base)}, {"x", c.x}, {"y", c.y}, {"z", c.z}, {"diameter", c.diameter},
                  {"height", c.height}, {"symmetric", c.symmetric}, {"baseRound", c.baseRound},
                  {"topChamfer", c.topChamfer},
                  {"innerDiameter", c.innerDiameter},
                  {"operation", nameOf(kOperations, c.operation)}};
        break;
    }
    case FeatureKind::Thread: {
        const auto& t = static_cast<const ThreadFeature&>(f);
        row.type = "thread";
        params = {{"base", toJson(t.base)}, {"x", t.x}, {"y", t.y}, {"z", t.z}, {"clearance", t.clearance},
                  {"diameter", t.spec.diameter}, {"pitch", t.spec.pitch},
                  {"length", t.spec.length}, {"leftHanded", t.spec.leftHanded},
                  {"operation", nameOf(kOperations, t.operation)}};
        if (t.spec.profile == geometry::ThreadProfile::Trapezoidal) {
            params["profile"] = "trapezoidal";
        }
        if (t.spec.entryChamfer > 0.0) {
            params["entryChamfer"] = t.spec.entryChamfer;
        }
        if (t.onCylinder) {
            params["onCylinder"] = true;
            params["cylinderFace"] = toJson(t.cylinderFace);
        }
        break;
    }
    case FeatureKind::Gear: {
        const auto& g = static_cast<const GearFeature&>(f);
        row.type = "gear";
        params = {{"base", toJson(g.base)}, {"x", g.x}, {"y", g.y}, {"rotation", g.rotation}, {"module", g.spec.module},
                  {"teeth", g.spec.teeth},
                  {"pressureAngle", g.spec.pressureAngle}, {"thickness", g.spec.thickness}, {"bore", g.spec.bore},
                  {"helixAngle", g.spec.helixAngle}, {"operation", nameOf(kOperations, g.operation)},
                  {"gearType", g.spec.type == geometry::GearType::Internal ? "internal"
                               : g.spec.type == geometry::GearType::Rack   ? "rack"
                               : g.spec.type == geometry::GearType::Worm   ? "worm"
                               : g.spec.type == geometry::GearType::Bevel  ? "bevel"
                                                                           : "external"},
                  {"rim", g.spec.rim}, {"length", g.spec.length},
                  {"backlash", g.spec.backlash}, {"baseChamfer", g.spec.baseChamfer},
                  {"herringbone", g.spec.herringbone}, {"profileShift", g.spec.profileShift}, {"wormDiameter", g.spec.wormDiameter},
                  {"leftHanded", g.spec.leftHanded}, {"mateTeeth", g.spec.mateTeeth},
                  {"herringboneGroove", g.spec.herringboneGroove}};
        break;
    }
    case FeatureKind::ConstructionAxis: {
        const auto& ca = static_cast<const ConstructionAxisFeature&>(f);
        row.type = "axis";
        params = {{"first", toJson(ca.first)}, {"useSecond", ca.useSecond}, {"second", toJson(ca.second)}};
        break;
    }
    case FeatureKind::Pattern: {
        const auto& pt = static_cast<const PatternFeature&>(f);
        row.type = "pattern";
        params = {{"body", pt.body}, {"layout", nameOf(kPatternLayouts, pt.layout)}, {"axis", pt.axis},
                  {"axisRef", pt.axisRef}, {"count", pt.count}, {"spacing", pt.spacing}, {"angle", pt.angle},
                  {"operation", nameOf(kOperations, pt.operation)}};
        if (!pt.alsoBodies.empty()) {
            params["alsoBodies"] = pt.alsoBodies;
        }
        if (pt.sourceFeature != 0) {
            params["source"] = pt.sourceFeature;
        }
        if (pt.layout == PatternLayout::Path) {
            params["pathSketch"] = pt.pathSketch;
            if (pt.followPath) {
                params["followPath"] = true;
            }
            Json pathIds = Json::array();
            for (const sk::EntityId id : pt.path) {
                pathIds.push_back(std::uint64_t(id));
            }
            params["path"] = pathIds;
        }
        break;
    }
    case FeatureKind::Hole: {
        const auto& h = static_cast<const HoleFeature&>(f);
        row.type = "hole";
        params = {{"sketch", h.sketch}, {"kind", nameOf(kHoleKinds, h.spec.kind)}, {"diameter", h.spec.diameter},
                  {"depth", h.spec.depth}, {"throughAll", h.spec.throughAll}, {"headDiameter", h.spec.headDiameter},
                  {"headDepth", h.spec.headDepth}, {"headAngle", h.spec.headAngle}, {"flip", h.flip}};
        if (h.onFace) {
            params["onFace"] = true;
            params["base"] = toJson(h.base);
            params["x"] = h.x;
            params["y"] = h.y;
        }
        break;
    }
    case FeatureKind::Shell: {
        const auto& s = static_cast<const ShellFeature&>(f);
        row.type = "shell";
        params = {{"faces", toJson(s.faces)}, {"thickness", s.thickness}, {"outward", s.outward}, {"closed", s.closed}};
        break;
    }
    case FeatureKind::Import: {
        const auto& i = static_cast<const ImportFeature&>(f);
        row.type = "import";
        params = {{"source", i.source}, {"notes", i.notes}, {"blob", blobKey(f.id())}};
        if (!i.sourcePath.empty()) {
            params["sourcePath"] = i.sourcePath;
        }
        break;
    }
    }
    if (!f.expressions.empty()) {
        params["expressions"] = f.expressions;
    }
    if (f.origin.lead != 0) {
        params["origin"] = {{"generator", f.origin.generator}, {"suffix", f.origin.suffix},
                            {"values", f.origin.values}, {"lead", f.origin.lead}};
    }
    row.params = params.dump();
    return row;
}

std::unique_ptr<Feature> featureOf(const FeatureRow& row, const NufFile& file)
{
    if (row.id <= 0) {
        throw NufError("Operación con id no válido");
    }
    const Json p = Json::parse(row.params);
    std::unique_ptr<Feature> feature;
    if (row.type == "sketch") {
        feature = std::make_unique<SketchFeature>(sketchOf(p.at("sketch")), attachmentOf(p.at("attachment")));
    } else if (row.type == "extrude") {
        auto e = std::make_unique<ExtrudeFeature>();
        e->profiles = profilesOf(p.at("profiles"));
        e->face = elementRef(p.at("face"));
        e->spec.direction = parseEnum(kDirections, text(p, "direction"), "dirección");
        e->spec.side1 = sideOf(p.at("side1"));
        e->spec.side2 = sideOf(p.at("side2"));
        e->spec.startOffset = number(p, "startOffset");
        e->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        feature = std::move(e);
    } else if (row.type == "revolve") {
        auto r = std::make_unique<RevolveFeature>();
        r->profiles = profilesOf(p.at("profiles"));
        r->axis = axisOf(p.at("axis"));
        r->spec.extent = parseEnum(kRevolveExtents, text(p, "extent"), "extensión de la revolución");
        r->spec.direction = parseEnum(kDirections, text(p, "direction"), "dirección");
        r->spec.angle1 = number(p, "angle1");
        r->spec.angle2 = number(p, "angle2");
        r->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        feature = std::move(r);
    } else if (row.type == "fillet" || row.type == "chamfer") {
        std::unique_ptr<EdgeFeature> e;
        if (row.type == "fillet") {
            e = std::make_unique<FilletFeature>();
        } else {
            e = std::make_unique<ChamferFeature>();
        }
        for (const Json& edge : p.at("edges")) {
            e->edges.push_back(elementRef(edge));
        }
        e->size = number(p, "size");
        e->variable = p.value("variable", false);
        e->middle = p.value("middle", 0.0);
        // Los archivos anteriores solo tienen chaflán con una distancia.
        {
            const std::string style = p.value("style", std::string("equal"));
            e->style = style == "two" ? geometry::ChamferStyle::TwoDistances
                       : style == "angle" ? geometry::ChamferStyle::DistanceAngle
                                          : geometry::ChamferStyle::Equal;
            e->size2 = p.value("size2", e->size);
            e->angle = p.value("angle", 0.7853981633974483);
            e->flip = p.value("flip", false);
        }
        feature = std::move(e);
    } else if (row.type == "split") {
        auto sp = std::make_unique<SplitFeature>();
        sp->body = text(p, "body");
        sp->plane = attachmentOf(p.at("plane"));
        sp->offset = number(p, "offset");
        sp->byFace = p.value("byFace", false);
        if (sp->byFace) {
            sp->toolFace = elementRef(p.at("toolFace"));
        }
        feature = std::move(sp);
    } else if (row.type == "mirror") {
        auto m = std::make_unique<MirrorFeature>();
        m->body = text(p, "body");
        m->plane = attachmentOf(p.at("plane"));
        m->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        if (p.contains("alsoBodies")) {
            for (const Json& other : p.at("alsoBodies")) {
                m->alsoBodies.push_back(other.get<std::string>());
            }
        }
        m->sourceFeature = p.value("source", std::uint64_t(0));
        feature = std::move(m);
    } else if (row.type == "plane") {
        auto cp = std::make_unique<ConstructionPlaneFeature>();
        cp->base = attachmentOf(p.at("base"));
        cp->offset = number(p, "offset");
        cp->angle = number(p, "angle");
        cp->angleAxis = p.at("angleAxis").get<int>();
        feature = std::move(cp);
    } else if (row.type == "joint") {
        auto j = std::make_unique<JointFeature>();
        j->fixedFace = elementRef(p.at("fixed"));
        j->movingFace = elementRef(p.at("moving"));
        j->type = parseEnum(kJointTypes, text(p, "type"), "tipo de unión");
        j->offset = number(p, "offset");
        j->angle = number(p, "angle");
        j->slide = number(p, "slide");
        j->flip = p.at("flip").get<bool>();
        j->fixedEdge = p.value("fixedEdge", false);
        j->movingEdge = p.value("movingEdge", false);
        if (p.contains("alsoMove")) { j->alsoMove = p.at("alsoMove").get<std::vector<std::string>>(); }
        j->slideY = p.contains("slideY") ? number(p, "slideY") : 0.0;
        j->tiltX = p.contains("tiltX") ? number(p, "tiltX") : 0.0;
        j->tiltY = p.contains("tiltY") ? number(p, "tiltY") : 0.0;
        if (p.contains("limitAngle")) {
            j->limitAngle = true;
            j->angleMin = finite(p.at("limitAngle").at(0));
            j->angleMax = finite(p.at("limitAngle").at(1));
        }
        if (p.contains("limitSlide")) {
            j->limitSlide = true;
            j->slideMin = finite(p.at("limitSlide").at(0));
            j->slideMax = finite(p.at("limitSlide").at(1));
        }
        feature = std::move(j);
    } else if (row.type == "align") {
        auto a = std::make_unique<AlignFeature>();
        a->moving = {elementRef(p.at("moving")), p.value("movingEdge", false)};
        a->target = {elementRef(p.at("target")), p.value("targetEdge", false)};
        a->alsoMove = p.at("alsoMove").get<std::vector<std::string>>();
        a->flip = p.at("flip").get<bool>();
        a->angle = number(p, "angle");
        a->offset = number(p, "offset");
        feature = std::move(a);
    } else if (row.type == "motionlink") {
        auto l = std::make_unique<MotionLinkFeature>();
        for (const Json& m : p.at("members")) {
            l->members.push_back({unsignedValue(m, "joint"), finite(m.at("ratio"))});
        }
        l->position = number(p, "position");
        feature = std::move(l);
    } else if (row.type == "move") {
        auto m = std::make_unique<MoveFeature>();
        m->body = text(p, "body");
        const Json& t = p.at("translation");
        m->translation = {t.at(0).get<double>(), t.at(1).get<double>(), t.at(2).get<double>()};
        m->axis = p.at("axis").get<int>();
        m->axisRef = unsignedValue(p, "axisRef");
        m->aroundOrigin = p.at("aroundOrigin").get<bool>();
        m->angle = number(p, "angle");
        m->copy = p.at("copy").get<bool>();
        if (p.contains("rotation")) {  // los diseños anteriores no lo traen: sin giro
            const Json& r = p.at("rotation");
            m->rotation = {r.at(0).get<double>(), r.at(1).get<double>(), r.at(2).get<double>()};
        }
        if (p.contains("alsoMove")) {  // los anteriores mueven un solo cuerpo
            for (const Json& key : p.at("alsoMove")) {
                m->alsoMove.push_back(key.get<std::string>());
            }
        }
        feature = std::move(m);
    } else if (row.type == "combine") {
        auto c = std::make_unique<CombineFeature>();
        c->target = text(p, "target");
        for (const Json& key : p.at("tools")) {
            c->tools.push_back(key.get<std::string>());
        }
        c->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        c->keepTools = p.at("keepTools").get<bool>();
        feature = std::move(c);
    } else if (row.type == "loft") {
        auto l = std::make_unique<LoftFeature>();
        l->profiles = profilesOf(p.at("profiles"));
        l->ruled = p.at("ruled").get<bool>();
        l->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        feature = std::move(l);
    } else if (row.type == "sweep") {
        auto s = std::make_unique<SweepFeature>();
        s->profiles = profilesOf(p.at("profiles"));
        s->pathSketch = unsignedValue(p, "pathSketch");
        for (const Json& id : p.at("path")) {
            s->path.push_back(static_cast<sk::EntityId>(id.get<std::uint64_t>()));
        }
        s->spec.followPath = p.at("followPath").get<bool>();
        s->spec.endScale = p.value("endScale", 1.0);
        s->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        feature = std::move(s);
    } else if (row.type == "box") {
        auto b = std::make_unique<BoxFeature>();
        b->base = attachmentOf(p.at("base"));
        b->x = number(p, "x");
        b->y = number(p, "y");
        b->z = number(p, "z");
        b->width = number(p, "width");
        b->depth = number(p, "depth");
        b->height = number(p, "height");
        b->cornerRadius = p.value("cornerRadius", 0.0);
        b->centered = p.at("centered").get<bool>();
        b->symmetric = p.at("symmetric").get<bool>();
        b->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        feature = std::move(b);
    } else if (row.type == "cylinder") {
        auto c = std::make_unique<CylinderFeature>();
        c->base = attachmentOf(p.at("base"));
        c->x = number(p, "x");
        c->y = number(p, "y");
        c->z = number(p, "z");
        c->diameter = number(p, "diameter");
        c->height = number(p, "height");
        c->symmetric = p.at("symmetric").get<bool>();
        c->baseRound = p.value("baseRound", 0.0);
        c->topChamfer = p.value("topChamfer", 0.0);
        c->innerDiameter = p.value("innerDiameter", 0.0);
        c->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        feature = std::move(c);
    } else if (row.type == "thread") {
        auto t = std::make_unique<ThreadFeature>();
        t->base = attachmentOf(p.at("base"));
        t->onCylinder = p.value("onCylinder", false);
        if (t->onCylinder) {
            t->cylinderFace = elementRef(p.at("cylinderFace"));
        }
        t->x = p.value("x", 0.0);  // los archivos anteriores no lo traen
        t->y = p.value("y", 0.0);
        t->z = p.value("z", 0.0);
        t->clearance = p.value("clearance", 0.0);
        t->spec.diameter = number(p, "diameter");
        t->spec.pitch = number(p, "pitch");
        t->spec.length = number(p, "length");
        t->spec.leftHanded = p.at("leftHanded").get<bool>();
        // Los archivos anteriores no traen perfil ni chaflán: métrica y sin chaflán.
        t->spec.profile = p.value("profile", std::string("metric")) == "trapezoidal" ? geometry::ThreadProfile::Trapezoidal
                                                                                      : geometry::ThreadProfile::Metric;
        t->spec.entryChamfer = p.value("entryChamfer", 0.0);
        t->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        feature = std::move(t);
    } else if (row.type == "gear") {
        auto g = std::make_unique<GearFeature>();
        g->base = attachmentOf(p.at("base"));
        g->x = p.value("x", 0.0);
        g->y = p.value("y", 0.0);
        g->rotation = p.value("rotation", 0.0);
        g->spec.module = number(p, "module");
        g->spec.teeth = p.at("teeth").get<int>();
        g->spec.pressureAngle = number(p, "pressureAngle");
        g->spec.thickness = number(p, "thickness");
        g->spec.bore = number(p, "bore");
        g->spec.helixAngle = number(p, "helixAngle");
        {
            // Los archivos anteriores no traen tipo ni aro: rueda exterior.
            const std::string type = p.value("gearType", std::string("external"));
            g->spec.type = type == "internal" ? geometry::GearType::Internal
                           : type == "rack"   ? geometry::GearType::Rack
                           : type == "worm"   ? geometry::GearType::Worm
                           : type == "bevel"  ? geometry::GearType::Bevel
                                              : geometry::GearType::External;
            g->spec.rim = p.value("rim", 5.0);
            g->spec.length = p.value("length", 0.0);  // los anteriores: barra de dientes completos
            g->spec.backlash = p.value("backlash", 0.0);  // los anteriores: sin juego ni chaflán
            g->spec.baseChamfer = p.value("baseChamfer", 0.0);
            g->spec.wormDiameter = p.value("wormDiameter", 20.0);
            g->spec.leftHanded = p.value("leftHanded", false);
            g->spec.mateTeeth = p.value("mateTeeth", 20);
            g->spec.herringboneGroove = p.value("herringboneGroove", 0.0);
            g->spec.profileShift = p.value("profileShift", 0.0);  // los anteriores: sin corrección
            g->spec.herringbone = p.value("herringbone", false);  // los anteriores: sin espina de pescado
        }
        g->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        feature = std::move(g);
    } else if (row.type == "axis") {
        auto ca = std::make_unique<ConstructionAxisFeature>();
        ca->first = attachmentOf(p.at("first"));
        ca->useSecond = p.at("useSecond").get<bool>();
        ca->second = attachmentOf(p.at("second"));
        feature = std::move(ca);
    } else if (row.type == "pattern") {
        auto pt = std::make_unique<PatternFeature>();
        pt->body = text(p, "body");
        pt->layout = parseEnum(kPatternLayouts, text(p, "layout"), "tipo de patrón");
        pt->axis = p.at("axis").get<int>();
        if (p.contains("axisRef")) {
            pt->axisRef = unsignedValue(p, "axisRef");
        }
        pt->count = p.at("count").get<int>();
        pt->spacing = number(p, "spacing");
        pt->angle = number(p, "angle");
        pt->operation = parseEnum(kOperations, text(p, "operation"), "operación");
        if (p.contains("alsoBodies")) {
            for (const Json& other : p.at("alsoBodies")) {
                pt->alsoBodies.push_back(other.get<std::string>());
            }
        }
        pt->sourceFeature = p.value("source", std::uint64_t(0));
        if (pt->layout == PatternLayout::Path) {
            pt->pathSketch = unsignedValue(p, "pathSketch");
            pt->followPath = p.value("followPath", false);
            for (const Json& entity : p.at("path")) {
                pt->path.push_back(static_cast<sk::EntityId>(entity.get<std::uint64_t>()));
            }
        }
        feature = std::move(pt);
    } else if (row.type == "hole") {
        auto h = std::make_unique<HoleFeature>();
        h->sketch = unsignedValue(p, "sketch");
        h->onFace = p.value("onFace", false);
        if (h->onFace) {
            h->base = attachmentOf(p.at("base"));
            h->x = p.value("x", 0.0);
            h->y = p.value("y", 0.0);
        }
        h->spec.kind = parseEnum(kHoleKinds, text(p, "kind"), "tipo de agujero");
        h->spec.diameter = number(p, "diameter");
        h->spec.depth = number(p, "depth");
        h->spec.throughAll = p.at("throughAll").get<bool>();
        h->spec.headDiameter = number(p, "headDiameter");
        h->spec.headDepth = number(p, "headDepth");
        h->spec.headAngle = number(p, "headAngle");
        h->flip = p.at("flip").get<bool>();
        feature = std::move(h);
    } else if (row.type == "shell") {
        auto s = std::make_unique<ShellFeature>();
        for (const Json& face : p.at("faces")) {
            s->faces.push_back(elementRef(face));
        }
        s->thickness = number(p, "thickness");
        s->outward = p.at("outward").get<bool>();
        s->closed = p.value("closed", false);  // los anteriores: vaciado con caras abiertas
        feature = std::move(s);
    } else if (row.type == "import") {
        auto i = std::make_unique<ImportFeature>();
        i->source = text(p, "source");
        i->sourcePath = p.value("sourcePath", std::string());
        for (const Json& note : p.at("notes")) {
            i->notes.push_back(note.get<std::string>());
        }
        const auto data = file.readBlob(blobKey(static_cast<FeatureId>(row.id)));
        if (!data || data->empty()) {
            throw NufError("Falta el sólido importado de «" + row.name + "» en el archivo");
        }
        i->brep = std::make_shared<const std::string>(*data);
        feature = std::move(i);
    } else {
        throw NufError("Tipo de operación desconocido: " + row.type + " (¿archivo de una versión más reciente?)");
    }
    feature->setId(static_cast<FeatureId>(row.id));
    feature->setName(row.name);
    feature->setSuppressed(row.suppressed);
    if (p.contains("expressions")) {
        for (const auto& [key, expression] : p.at("expressions").items()) {
            feature->expressions[key] = expression.get<std::string>();
        }
    }
    if (p.contains("origin")) {
        const auto& o = p.at("origin");
        feature->origin = {o.value("generator", std::string()), o.value("suffix", std::string()),
                           o.value("values", std::string()), o.value("lead", FeatureId(0))};
    }
    return feature;
}

// ---------------------------------------------------------------------------
// Vista y metadatos
// ---------------------------------------------------------------------------

} // namespace

// true si el plano guardado de un corte se puede usar: valores finitos y una normal que no sea (casi) nula.
static bool validPlane(const SectionCut& cut)
{
    double norm = 0.0;
    for (int k = 0; k < 3; ++k) {
        if (!std::isfinite(cut.origin[k]) || !std::isfinite(cut.normal[k])) {
            return false;
        }
        norm += cut.normal[k] * cut.normal[k];
    }
    return std::sqrt(norm) >= 1e-9;
}

std::optional<SectionPlane> sectionPlaneOf(const SectionCut& cut)
{
    const double flipSign = cut.flip ? -1.0 : 1.0;
    if (cut.kind >= 3) {
        if (!cut.hasCustom || !validPlane(cut) || !std::isfinite(cut.offset)) {
            return std::nullopt;
        }
        // La normal de la cara apunta hacia fuera del sólido: se quita el lado de fuera y la posición mete el corte hacia dentro.
        const auto& n = cut.normal;
        return SectionPlane{{cut.origin[0] - n[0] * cut.offset, cut.origin[1] - n[1] * cut.offset, cut.origin[2] - n[2] * cut.offset},
                            {-n[0] * flipSign, -n[1] * flipSign, -n[2] * flipSign}};
    }
    // Por defecto se quita el lado que da a la cámara isométrica (arriba, delante, derecha) para que el corte se vea.
    const double sign = (cut.kind == 1 ? 1.0 : -1.0) * flipSign;
    SectionPlane plane{{0.0, 0.0, 0.0}, {0.0, 0.0, sign}};
    if (cut.kind == 0) {
        plane.origin[2] = cut.offset;
    } else if (cut.kind == 1) {
        plane.origin[1] = cut.offset;
        plane.normal = {0.0, sign, 0.0};
    } else {
        plane.origin[0] = cut.offset;
        plane.normal = {sign, 0.0, 0.0};
    }
    return plane;
}

static Json sectionToJson(const ViewState& v)
{
    Json cuts = Json::array();
    for (const SectionCut& cut : v.sections) {
        Json item = {{"kind", cut.kind}, {"offset", cut.offset}, {"flip", cut.flip}};
        if (cut.hasCustom) {
            item["origin"] = cut.origin;
            item["normal"] = cut.normal;
        }
        cuts.push_back(item);
    }
    return {{"active", v.sectionActive}, {"cuts", cuts}};
}

void readSection(const std::string& json, ViewState& view)
{
    view.sections.clear();
    view.sectionActive = false;
    // Lo que no se entiende deja la sección vacía: un archivo con la sección rota se abre igual (el diseño es lo que importa).
    try {
        const Json j = Json::parse(json);
        std::vector<SectionCut> cuts;
        for (const Json& item : j.at("cuts")) {
            SectionCut cut;
            cut.kind = item.at("kind").get<int>();
            cut.offset = item.at("offset").get<double>();
            cut.flip = item.value("flip", false);
            if (cut.kind < 0 || cut.kind > 3 || !std::isfinite(cut.offset)) {
                return;
            }
            if (item.contains("origin") && item.contains("normal")) {
                cut.origin = item.at("origin").get<std::array<double, 3>>();
                cut.normal = item.at("normal").get<std::array<double, 3>>();
                cut.hasCustom = true;
                if (!validPlane(cut)) {
                    return;  // un plano roto (no finito, normal nula): se rechaza la sección entera, el diseño se abre igual
                }
            }
            cuts.push_back(cut);
            if (cuts.size() == kMaxSectionCuts) {
                break;
            }
        }
        view.sections = std::move(cuts);
        view.sectionActive = j.value("active", false) && !view.sections.empty();
    } catch (const std::exception&) {
        view.sections.clear();
        view.sectionActive = false;
    }
}

namespace {

Json toJson(const ViewState& v)
{
    Json sketches = Json::object();
    for (const auto& [id, visible] : v.sketchVisibility) {
        sketches[std::to_string(id)] = visible;
    }
    return {{"hiddenBodies", v.hiddenBodies}, {"sketches", sketches}, {"origin", v.originVisible},
            {"ground", v.groundVisible}, {"displayUnit", v.displayUnit}, {"camera", v.camera}, {"section", sectionToJson(v)}};
}

ViewState viewOf(const Json& j)
{
    ViewState v;
    for (const Json& key : j.at("hiddenBodies")) {
        v.hiddenBodies.insert(key.get<std::string>());
    }
    for (const auto& [key, visible] : j.at("sketches").items()) {
        v.sketchVisibility[std::stoull(key)] = visible.get<bool>();
    }
    v.originVisible = j.at("origin").get<bool>();
    v.groundVisible = j.at("ground").get<bool>();
    v.displayUnit = j.value("displayUnit", std::string());
    if (j.contains("camera") && j.at("camera").is_array()) {
        for (const Json& value : j.at("camera")) {
            v.camera.push_back(value.get<double>());
        }
        if (v.camera.size() != 11) {
            v.camera.clear();
        }
    }
    if (j.contains("section")) {
        readSection(j.at("section").dump(), v);
    }
    return v;
}

// Huella del contenido (FNV-1a de 64 bits, con el largo de cada pieza para que no se puedan correr de una a otra): detecta un
// byte cambiado que SQLite y el JSON dan por bueno (un dígito de una medida).
class Digest {
public:
    void add(std::string_view piece)
    {
        mix(std::to_string(piece.size()));
        mix(piece);
    }
    std::string text() const
    {
        char buffer[17];
        std::snprintf(buffer, sizeof buffer, "%016llx", static_cast<unsigned long long>(hash_));
        return buffer;
    }

private:
    void mix(std::string_view piece)
    {
        for (const char c : piece) {
            hash_ = (hash_ ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
        }
    }
    unsigned long long hash_ = 14695981039346656037ULL;
};

std::string digestOf(const std::string& name, const std::string& marker, const std::string& nextId, const std::string& view,
                     const std::optional<std::string>& bodies, const std::vector<FeatureRow>& rows,
                     const std::vector<std::pair<std::string, std::string>>& parameters)
{
    Digest digest;
    for (const std::string* piece : {&name, &marker, &nextId, &view}) {
        digest.add(*piece);
    }
    digest.add(bodies ? *bodies : std::string());
    for (const FeatureRow& row : rows) {
        digest.add(std::to_string(row.id));
        digest.add(row.type);
        digest.add(row.name);
        digest.add(row.suppressed ? "1" : "0");
        digest.add(row.params);
    }
    for (const auto& [parameter, expression] : parameters) {
        digest.add(parameter);
        digest.add(expression);
    }
    return digest.text();
}

std::string metaOrThrow(const NufFile& file, const char* key)
{
    const auto value = file.meta(key);
    if (!value) {
        throw NufError(std::string("Falta «") + key + "» en el archivo");
    }
    return *value;
}

// Reemplaza «to» por «from» de una vez (o queda el de antes, o el nuevo) y espera a que esté en el disco: si se va la luz justo
// después de «Guardado», el archivo está.
std::error_code replaceDurably(const std::filesystem::path& from, const std::filesystem::path& to)
{
#ifdef _WIN32
    if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0) {
        return {};
    }
    return {int(GetLastError()), std::system_category()};
#else
    std::error_code error;
    std::filesystem::rename(from, to, error);
    if (!error) {
        // El cambio de nombre vive en la carpeta: también se baja al disco.
        const int folder = ::open((to.has_parent_path() ? to.parent_path() : std::filesystem::path(".")).c_str(), O_RDONLY);
        if (folder >= 0) {
            ::fsync(folder);
            ::close(folder);
        }
    }
    return error;
#endif
}

// Un nombre temporal que no usa nadie más: dos ventanas que guardan el mismo archivo a la vez no se pisan el temporal.
std::filesystem::path temporaryFor(const std::filesystem::path& path)
{
    static std::atomic<unsigned> counter{0};
#ifdef _WIN32
    const unsigned long process = GetCurrentProcessId();
#else
    const unsigned long process = static_cast<unsigned long>(::getpid());
#endif
    std::filesystem::path temp = path;
    temp += "." + std::to_string(process) + "-" + std::to_string(++counter) + ".guardando";
    return temp;
}

// Con OneDrive o un antivirus mirando, el reemplazo puede fallar un instante.
void replaceFile(const std::filesystem::path& from, const std::filesystem::path& to)
{
    std::error_code error;
    for (int attempt = 0; attempt < 5; ++attempt) {
        error = replaceDurably(from, to);
        if (!error) {
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(150 * (attempt + 1)));
    }
    throw NufError("No se pudo reemplazar el archivo: " + error.message());
}

} // namespace

struct SavePlan::Impl {
    std::string name;
    std::string marker;
    std::string nextId;
    std::string view;
    std::optional<std::string> bodies;
    std::vector<FeatureRow> rows;
    std::vector<std::pair<std::string, std::string>> parameters;
    std::vector<std::pair<std::string, std::shared_ptr<const std::string>>> imports;  // clave del blob y su BREP
    std::string thumbnail;
    int schemaVersion = 1;
};

std::string featureFingerprint(const Feature& feature)
{
    const FeatureRow row = rowOf(feature);
    std::string print = std::to_string(row.id) + '|' + row.type + '|' + (row.suppressed ? "s" : "a") + '|' + row.params;
    // El sólido de una importación no va en los parámetros (se guarda aparte): se añade su contenido.
    if (const auto* imported = dynamic_cast<const ImportFeature*>(&feature); imported != nullptr && imported->brep) {
        print += '|' + std::to_string(imported->brep->size()) + ':' + std::to_string(std::hash<std::string>{}(*imported->brep));
    }
    return print;
}

SavePlan prepareSave(const Document& document, const ViewState& view, const std::string& thumbnailPng)
{
    auto plan = std::make_shared<SavePlan::Impl>();
    plan->name = document.name();
    plan->marker = std::to_string(document.marker());
    plan->nextId = std::to_string(document.nextId());
    plan->view = toJson(view).dump();
    for (std::size_t i = 0; i < document.featureCount(); ++i) {
        plan->rows.push_back(rowOf(document.feature(i)));
        if (const auto* c = dynamic_cast<const CylinderFeature*>(&document.feature(i));
            c != nullptr && (c->topChamfer > 0.0 || c->innerDiameter > 0.0 || c->expressions.contains("topChamfer")
                             || c->expressions.contains("innerDiameter"))) {
            plan->schemaVersion = 2;
        }
    }
    for (const Parameter& p : document.parameters()) {
        plan->parameters.emplace_back(p.name, p.expression);
    }
    if (!document.bodyInfo().empty()) {
        Json bodies = Json::object();
        for (const auto& [key, info] : document.bodyInfo()) {
            bodies[key] = {{"name", info.name}, {"component", info.component}};
            if (!info.color.empty()) {
                bodies[key]["color"] = info.color;
            }
            if (info.fixed) {
                bodies[key]["fixed"] = true;
            }
        }
        plan->bodies = bodies.dump();
    }
    for (std::size_t i = 0; i < document.featureCount(); ++i) {
        if (document.feature(i).kind() == FeatureKind::Import) {
            const auto& imported = static_cast<const ImportFeature&>(document.feature(i));
            if (imported.brep) {
                plan->imports.emplace_back(blobKey(imported.id()), imported.brep);
            }
        }
    }
    plan->thumbnail = thumbnailPng;
    return SavePlan{std::move(plan)};
}

void writeSave(const std::filesystem::path& path, const SavePlan& savePlan)
{
    if (!savePlan.impl) {
        throw NufError("No hay nada que guardar");
    }
    const SavePlan::Impl& plan = *savePlan.impl;
    const std::filesystem::path temp = temporaryFor(path);
    std::error_code ignored;
    const auto removeTemp = [&] {
        std::filesystem::remove(temp, ignored);
        std::filesystem::path journal = temp;
        journal += "-journal";
        std::filesystem::remove(journal, ignored);
    };

    try {
        {
            NufFile file = NufFile::create(temp);
            file.begin();
            try {
                file.setSchemaVersion(plan.schemaVersion);
                file.setMeta("nombre", plan.name);
                file.setMeta("unidades", kUnits);
                file.setMeta("marcador", plan.marker);
                file.setMeta("siguiente_id", plan.nextId);
                file.setMeta("vista", plan.view);
                file.writeFeatures(plan.rows);
                file.writeParameters(plan.parameters);
                file.setMeta("huella", digestOf(plan.name, plan.marker, plan.nextId, plan.view, plan.bodies, plan.rows, plan.parameters));
                if (plan.bodies) {
                    file.setMeta("cuerpos", *plan.bodies);
                }
                for (const auto& [key, brep] : plan.imports) {
                    file.writeBlob(key, "import", *brep);
                }
                if (!plan.thumbnail.empty()) {
                    file.writeBlob("thumbnail", "thumbnail", plan.thumbnail);
                }
                file.commit();
            } catch (...) {
                file.rollback();
                throw;
            }
            // Antes de tocar el archivo bueno, se comprueba que el nuevo está entero.
            file.checkIntegrity();
            if (file.readFeatures().size() != plan.rows.size() || file.readParameters().size() != plan.parameters.size()) {
                throw NufError("Lo escrito no coincide con el diseño: no se reemplaza el archivo");
            }
        }  // se cierra antes de moverlo (Windows no mueve un archivo abierto)
        replaceFile(temp, path);
    } catch (...) {
        removeTemp();
        throw;
    }
}

void saveDocument(const std::filesystem::path& path, const Document& document, const ViewState& view,
                  const std::string& thumbnailPng)
{
    writeSave(path, prepareSave(document, view, thumbnailPng));
}

std::optional<std::string> readThumbnail(const std::filesystem::path& path) noexcept
{
    try {
        return NufFile::openReadOnly(path).readBlob("thumbnail");
    } catch (...) {
        return std::nullopt;
    }
}

void loadDocument(const std::filesystem::path& path, Document& document, ViewState& view)
{
    std::vector<std::unique_ptr<Feature>> features;
    std::vector<Parameter> parameters;
    std::map<std::string, BodyInfo> bodyInfo;
    std::string name;
    std::size_t marker = 0;
    FeatureId nextId = 1;
    ViewState loadedView;
    try {
        const NufFile file = NufFile::openReadOnly(path);
        file.checkIntegrity();
        const auto units = file.meta("unidades");
        if (units && *units != kUnits) {
            throw NufError("El archivo usa unidades que esta versión no admite: " + *units);
        }
        name = metaOrThrow(file, "nombre");
        marker = std::stoull(metaOrThrow(file, "marcador"));
        nextId = std::stoull(metaOrThrow(file, "siguiente_id"));
        loadedView = viewOf(Json::parse(metaOrThrow(file, "vista")));
        const std::vector<FeatureRow> rows = file.readFeatures();
        for (const FeatureRow& row : rows) {
            features.push_back(featureOf(row, file));
        }
        // Los archivos anteriores no la llevan. Si no coincide, se abre igual (negarse sería perder el diseño) y se avisa.
        if (const auto expected = file.meta("huella");
            expected && *expected != digestOf(name, metaOrThrow(file, "marcador"), metaOrThrow(file, "siguiente_id"), metaOrThrow(file, "vista"),
                                              file.meta("cuerpos"), rows, file.readParameters())) {
            loadedView.warning = "El contenido del archivo no coincide con su huella: algún dato cambió desde que se guardó (disco, copia "
                                 "interrumpida o edición a mano). Revisa las medidas antes de seguir, o abre una copia anterior";
        }
        if (const auto bodies = file.meta("cuerpos")) {
            const Json parsed = Json::parse(*bodies);  // con nombre: items() de un temporal queda colgando
            for (const auto& [key, value] : parsed.items()) {
                bodyInfo[key] = {value.at("name").get<std::string>(), value.at("component").get<std::string>(),
                                 value.contains("color") ? value.at("color").get<std::string>() : std::string(),
                                 value.value("fixed", false)};
            }
        }
        for (auto& [pname, expression] : file.readParameters()) {
            parameters.push_back({std::move(pname), std::move(expression)});
        }
        if (marker > features.size()) {
            throw NufError("El marcador está fuera del historial");
        }
    } catch (const NufError&) {
        throw;
    } catch (const std::exception& e) {
        throw NufError(std::string("El archivo está dañado: ") + e.what());
    }
    try {
        document.restore(std::move(name), std::move(features), marker, nextId, std::move(parameters));
        document.setBodyInfo(std::move(bodyInfo));
    } catch (const std::exception& e) {
        throw NufError(std::string("El archivo está dañado: ") + e.what());
    }
    view = std::move(loadedView);
}

std::string dumpDocument(const std::filesystem::path& path)
{
    try {
        const NufFile file = NufFile::openReadOnly(path);
        file.checkIntegrity();
        Json meta = Json::object();
        for (const auto& [key, value] : file.allMeta()) {
            // «vista» ya es JSON: se muestra anidado.
            meta[key] = key == "vista" ? Json::parse(value) : Json(value);
        }
        Json features = Json::array();
        for (const FeatureRow& row : file.readFeatures()) {
            features.push_back({{"id", row.id}, {"type", row.type}, {"name", row.name},
                                {"suppressed", row.suppressed}, {"params", Json::parse(row.params)}});
        }
        // Es para depurar: un nombre con bytes que no son UTF-8 (archivo dañado) se muestra como se pueda.
        return Json{{"meta", meta}, {"features", features}}.dump(2, ' ', false, Json::error_handler_t::replace);
    } catch (const NufError&) {
        throw;
    } catch (const std::exception& e) {
        throw NufError(std::string("El archivo está dañado: ") + e.what());
    }
}

// ---------------------------------------------------------------------------
// Portapapeles de cuerpos (A7)
// ---------------------------------------------------------------------------

namespace {

// Formato: cabecera, suma FNV-1a de 64 bits del resto (8 bytes) y el contenido. La suma se comprueba ANTES de leer nada: el lector
// de BREP de OpenCASCADE no está protegido contra datos manipulados (puede caerse), así que unos bytes dañados no deben llegarle.
constexpr std::string_view kClipboardMagic = "NUFCUERPOS2\n";
constexpr std::uint32_t kClipboardMaxBodies = 10000;

std::uint64_t fnv1a(std::string_view data)
{
    std::uint64_t hash = 14695981039346656037ull;
    for (const char c : data) {
        hash ^= static_cast<unsigned char>(c);
        hash *= 1099511628211ull;
    }
    return hash;
}

void putU32(std::string& out, std::uint32_t value)
{
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<char>((value >> (8 * i)) & 0xFFu));
    }
}

void putString(std::string& out, const std::string& text)
{
    putU32(out, static_cast<std::uint32_t>(text.size()));
    out += text;
}

// Lector que nunca se sale de los datos: cualquier longitud que no cabe es «datos cortados».
class ClipboardReader {
public:
    explicit ClipboardReader(const std::string& bytes)
        : bytes_(bytes)
    {
        if (bytes_.size() < kClipboardMagic.size() || bytes_.compare(0, kClipboardMagic.size(), kClipboardMagic) != 0) {
            throw NufError("El portapapeles no trae cuerpos de NufioCAD");
        }
        pos_ = kClipboardMagic.size();
        if (bytes_.size() - pos_ < 8) {
            throw truncated();
        }
        std::uint64_t stored = 0;
        for (int i = 0; i < 8; ++i) {
            stored |= static_cast<std::uint64_t>(static_cast<unsigned char>(bytes_[pos_ + i])) << (8 * i);
        }
        pos_ += 8;
        if (fnv1a(std::string_view(bytes_).substr(pos_)) != stored) {
            throw truncated();
        }
    }
    std::uint32_t u32()
    {
        if (bytes_.size() - pos_ < 4) {
            throw truncated();
        }
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) {
            value |= static_cast<std::uint32_t>(static_cast<unsigned char>(bytes_[pos_ + i])) << (8 * i);
        }
        pos_ += 4;
        return value;
    }
    std::string str()
    {
        const std::uint32_t size = u32();
        if (size > bytes_.size() - pos_) {
            throw truncated();
        }
        std::string text = bytes_.substr(pos_, size);
        pos_ += size;
        return text;
    }

private:
    static NufError truncated() { return NufError("Los cuerpos copiados están incompletos o dañados"); }
    const std::string& bytes_;
    std::size_t pos_ = 0;
};

} // namespace

BodyClipboardEntry makeClipboardEntry(const geometry::Shape& shape, const std::string& name, const std::string& color)
{
    // Un STEP temporal con nombre único (un número al azar por proceso, hora y contador) para que dos copias a la vez, en este
    // proceso o en otra ventana de NufioCAD, no se pisen.
    static std::atomic<unsigned> counter{0};
    static const unsigned processTag = std::random_device{}();
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path path = std::filesystem::temp_directory_path() /
                                       ("nufiocad_copia_" + std::to_string(processTag) + "_" + std::to_string(stamp) + "_" +
                                        std::to_string(counter.fetch_add(1)) + ".step");
    struct Remover {
        std::filesystem::path file;
        ~Remover()
        {
            std::error_code ignored;
            std::filesystem::remove(file, ignored);
        }
    } remover{path};
    geometry::writeStep(path, {shape});
    BodyClipboardEntry entry;
    entry.name = name;
    entry.color = color;
    geometry::StepImport imported = geometry::readStep(path);
    entry.brep = std::move(imported.brep);
    entry.solids = imported.solids;
    return entry;
}

std::string encodeBodyClipboard(const std::string& origin, const std::vector<BodyClipboardEntry>& bodies)
{
    std::string payload;
    putString(payload, origin);
    putU32(payload, static_cast<std::uint32_t>(bodies.size()));
    for (const BodyClipboardEntry& body : bodies) {
        putString(payload, body.name);
        putString(payload, body.color);
        putString(payload, body.brep);
    }
    std::string out(kClipboardMagic);
    const std::uint64_t sum = fnv1a(payload);
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<char>((sum >> (8 * i)) & 0xFFu));
    }
    out += payload;
    return out;
}

std::string bodyClipboardOrigin(const std::string& bytes)
{
    ClipboardReader reader(bytes);
    return reader.str();
}

BodyClipboard decodeBodyClipboard(const std::string& bytes)
{
    ClipboardReader reader(bytes);
    BodyClipboard result;
    result.origin = reader.str();
    const std::uint32_t count = reader.u32();
    if (count == 0) {
        throw NufError("Los cuerpos copiados están vacíos");
    }
    if (count > kClipboardMaxBodies) {
        throw NufError("Los cuerpos copiados están incompletos o dañados");
    }
    for (std::uint32_t i = 0; i < count; ++i) {
        BodyClipboardEntry entry;
        entry.name = reader.str();
        entry.color = reader.str();
        entry.brep = reader.str();
        try {
            entry.solids = static_cast<int>(geometry::shapesFromBrep(entry.brep, "p").size());
        } catch (const std::exception&) {
            throw NufError("Los cuerpos copiados están dañados: no se pueden leer");
        }
        result.bodies.push_back(std::move(entry));
    }
    return result;
}

} // namespace nuf::io
