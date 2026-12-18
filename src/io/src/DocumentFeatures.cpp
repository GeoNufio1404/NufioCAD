// Cada operación del historial <-> su fila del archivo (rowOf: guardar; featureOf: abrir).
#include "DocumentFileSupport.hpp"

namespace nuf::io::detail {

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
    if (!f.targetBodies.empty()) {
        params["targetBodies"] = f.targetBodies;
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
    if (p.contains("targetBodies")) {
        feature->targetBodies = p.at("targetBodies").get<std::vector<std::string>>();
    }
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

} // namespace nuf::io::detail
