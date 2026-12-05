#include <QColor>
#include <QApplication>
#include <QLabel>
#include <QCursor>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include "ViewportImpl.hpp"

#include <SelectMgr_ViewerSelector.hxx>
#include <StdSelect_ViewerSelector3d.hxx>

#include <cmath>
#include <mutex>

namespace nuf::render {

namespace {

// Cruz con núcleo blanco y contorno oscuro: se ve sobre el fondo gris, el
// claro y el oscuro (la del sistema es negra y se pierde en el gris).
QCursor crossCursor()
{
    constexpr int size = 33;
    constexpr int mid = size / 2;
    constexpr int gap = 3;  // hueco en el centro para ver el punto exacto
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    const auto cross = [&](const QPen& pen) {
        painter.setPen(pen);
        painter.drawLine(0, mid, mid - gap, mid);
        painter.drawLine(mid + gap, mid, size - 1, mid);
        painter.drawLine(mid, 0, mid, mid - gap);
        painter.drawLine(mid, mid + gap, mid, size - 1);
    };
    cross(QPen(QColor(0x10, 0x12, 0x16), 3, Qt::SolidLine, Qt::FlatCap));
    cross(QPen(QColor(0xFF, 0xFF, 0xFF), 1, Qt::SolidLine, Qt::FlatCap));
    painter.end();
    return QCursor(pixmap, mid, mid);
}

} // namespace

Viewport::Viewport(QWidget* parent)
    : QOpenGLWidget(parent)
    , impl_(std::make_unique<Impl>(*this))
{
    setMinimumSize(320, 240);
    setMouseTracking(true); // resaltado al pasar el cursor
    setFocusPolicy(Qt::StrongFocus);
    setUpdateBehavior(QOpenGLWidget::NoPartialUpdate);

    setFormat(defaultFormat());
}

QSurfaceFormat Viewport::defaultFormat()
{
    QSurfaceFormat format;
    format.setDepthBufferSize(24);   // sin depth/stencil OCCT advierte que la
    format.setStencilBufferSize(8);  // ventana está incompleta
    if (kCoreProfile) {
        format.setVersion(4, 5);
    }
    format.setProfile(kCoreProfile ? QSurfaceFormat::CoreProfile : QSurfaceFormat::CompatibilityProfile);
    return format;
}

Viewport::~Viewport()
{
    impl_->cancelMeshTasks();
    // Los recursos de OpenGL se liberan con el contexto activo.
    makeCurrent();
    Handle(Aspect_DisplayConnection) display = impl_->viewer->Driver()->GetDisplayConnection();
    impl_->context->RemoveAll(false);
    impl_->context.Nullify();
    impl_->view->Remove();
    impl_->view.Nullify();
    impl_->viewer.Nullify();
    doneCurrent();
}

void Viewport::fitAll()
{
    // Si faltan cuerpos por mostrar (su malla se prepara en segundo plano), encuadrar ahora vería solo lo anterior:
    // se encuadra cuando estén.
    if (impl_->waitingForMesh) {
        impl_->fitWhenReady = true;
        return;
    }
    // Solo lo que es del modelo (las rejillas no cuentan).
    Bnd_Box box;
    for (const auto& body : impl_->bodies) {
        BRepBndLib::Add(geometry::occtShape(body.shape), box);
    }
    for (const auto& [id, shown] : impl_->finished) {
        for (const auto& [region, index] : shown.regions) {
            BRepBndLib::Add(region->Shape(), box);
        }
        BRepBndLib::Add(shown.curves->Shape(), box);
    }
    if (box.IsVoid()) {
        box.Update(-50.0, -50.0, -50.0, 50.0, 50.0, 50.0);
    }
    impl_->view->FitAll(box, 0.05, false);
    update();
}

Viewport::CameraState Viewport::cameraState() const
{
    CameraState state;
    const Handle(Graphic3d_Camera) camera = impl_->view->Camera();
    if (camera.IsNull()) {
        return state;
    }
    const gp_Pnt eye = camera->Eye();
    const gp_Pnt center = camera->Center();
    const gp_Dir up = camera->Up();
    state.valid = true;
    state.eye = {eye.X(), eye.Y(), eye.Z()};
    state.center = {center.X(), center.Y(), center.Z()};
    state.up = {up.X(), up.Y(), up.Z()};
    state.scale = camera->Scale();
    state.orthographic = camera->IsOrthographic();
    return state;
}

void Viewport::setCameraState(const CameraState& state)
{
    if (!state.valid || impl_->view->Camera().IsNull()) {
        return;
    }
    const Handle(Graphic3d_Camera) camera = impl_->view->Camera();
    if (state.orthographic) {
        camera->SetProjectionType(Graphic3d_Camera::Projection_Orthographic);
    } else {
        camera->SetProjectionType(Graphic3d_Camera::Projection_Perspective);
    }
    camera->SetEyeAndCenter(gp_Pnt(state.eye[0], state.eye[1], state.eye[2]), gp_Pnt(state.center[0], state.center[1], state.center[2]));
    camera->SetUp(gp_Dir(state.up[0], state.up[1], state.up[2]));
    camera->SetScale(state.scale);
    impl_->view->Invalidate();
    update();
}

void Viewport::resetView()
{
    impl_->view->SetProj(V3d_TypeOfOrientation_Zup_AxoRight, false);
    fitAll();
}

void Viewport::pickSketchPlane()
{
    impl_->pickSketchPlane();
    impl_->view->Invalidate();
    update();
}

void Viewport::cancelPickSketchPlane()
{
    impl_->cancelPickSketchPlane();
    impl_->view->Invalidate();
    update();
}

bool Viewport::isPickingSketchPlane() const { return impl_->mode == Impl::Mode::PickPlane; }

void Viewport::beginSketch(const sketch::Plane& plane)
{
    impl_->beginSketch(plane);
    impl_->view->Invalidate();
    update();
}

void Viewport::endSketch()
{
    impl_->endSketch();
    impl_->view->Invalidate();
    update();
}

void Viewport::hideFinishedSketch(document::FeatureId id)
{
    impl_->hideFinishedSketch(id);
    impl_->view->Invalidate();
    update();
}

void Viewport::showFinishedSketch(document::FeatureId id, const QString& name, const sketch::Sketch& sketch,
                                  const sketch::Plane& plane)
{
    impl_->showFinishedSketch(id, name, sketch, plane);
    impl_->view->Invalidate();
    update();
}

void Viewport::setGroundVisible(bool visible)
{
    impl_->groundShown = visible;
    impl_->updateGround(true);
    impl_->view->Invalidate();
    update();
}

void Viewport::setSketchShowAll(bool measures, bool constraints)
{
    impl_->measuresAll = measures;
    impl_->constraintsAll = constraints;
    impl_->rebuildSketch();
    impl_->view->Invalidate();
    update();
}

void Viewport::setSketchPointsVisible(bool visible)
{
    impl_->pointsVisible = visible;
    impl_->rebuildSketch();
    impl_->view->Invalidate();
    update();
}

void Viewport::setSketchMeasuresVisible(bool visible)
{
    impl_->measuresVisible = visible;
    impl_->rebuildSketch();
    impl_->view->Invalidate();
    update();
}

void Viewport::setOriginVisible(bool visible)
{
    impl_->originShown = visible;
    if (impl_->mode != Impl::Mode::PickPlane) {
        impl_->showOrigin();
    }
    impl_->view->Invalidate();
    update();
}

void Viewport::showConstructionPlanes(const std::vector<ConstructionPlaneView>& planes)
{
    impl_->showConstructionPlanes(planes);
    impl_->view->Invalidate();
    update();
}

void Viewport::showConstructionAxes(const std::vector<ConstructionAxisView>& axes)
{
    impl_->showConstructionAxes(axes);
    impl_->view->Invalidate();
    update();
}

bool Viewport::preparingDrawing() const
{
    return impl_->waitingForMesh || !impl_->meshTasks.empty();
}

void Viewport::showBodies(const std::vector<document::Body>& bodies)
{
    impl_->showBodies(bodies);
    impl_->view->Invalidate();
    update();
}

void Viewport::setSectionPlanes(const std::vector<SectionPlane>& planes)
{
    impl_->setSections(planes);
    impl_->view->Invalidate();
    update();
}

std::size_t Viewport::sectionPlaneCount() const
{
    return impl_->clipSections.size();
}

void Viewport::clearSectionPlane()
{
    impl_->clearSection();
    impl_->view->Invalidate();
    update();
}

void Viewport::showToolPreview(const geometry::Shape& tool, bool removes)
{
    impl_->showToolPreview(tool, removes);
    impl_->view->Invalidate();
    update();
}

bool Viewport::toolEdgesShown() const
{
    return impl_->hasToolEdges();
}

bool Viewport::toolPreviewShown() const
{
    return impl_->hasToolPreview();
}

void Viewport::showToolEdges(const geometry::Shape& body, const std::vector<int>& edges)
{
    impl_->showToolEdges(body, edges);
    impl_->view->Invalidate();
    update();
}

void Viewport::showToolFaces(const geometry::Shape& body, const std::vector<int>& faces)
{
    impl_->showToolFaces(body, faces);
    impl_->view->Invalidate();
    update();
}

void Viewport::showToolPicks(const std::vector<std::pair<geometry::Shape, int>>& faces,
                             const std::vector<std::pair<geometry::Shape, int>>& edges)
{
    impl_->showToolPicks(faces, edges);
    impl_->view->Invalidate();
    update();
}

void Viewport::clearToolPreview()
{
    impl_->clearToolPreview();
    impl_->view->Invalidate();
    update();
}

ModelSelection Viewport::modelSelection() const { return impl_->modelSelection(); }

std::optional<sketch::Vec3> Viewport::lastPickPoint() const
{
    if (!impl_->lastPick) {
        return std::nullopt;
    }
    return sketch::Vec3{impl_->lastPick->X(), impl_->lastPick->Y(), impl_->lastPick->Z()};
}

void Viewport::clearModelSelection()
{
    impl_->context->ClearSelected(false);
    impl_->describeSelection();
    impl_->view->Invalidate();
    update();
}

void Viewport::selectProfiles(const std::vector<ModelSelection::Profile>& profiles)
{
    for (const ModelSelection::Profile& wanted : profiles) {
        const auto it = impl_->finished.find(wanted.sketch);
        if (it == impl_->finished.end()) {
            continue;
        }
        for (const auto& [region, index] : it->second.regions) {
            if (index == wanted.index && !impl_->context->IsSelected(region)) {
                impl_->context->AddOrRemoveSelected(region, false);
            }
        }
    }
    impl_->view->Invalidate();
    update();
}

void Viewport::setAdditiveSelection(bool on) { impl_->setAdditiveSelection(on); }

bool Viewport::edgeHoverActive() const { return !impl_->hoverEdge.IsNull(); }

void Viewport::setEdgeAssist(bool on)
{
    impl_->setEdgeAssist(on);
    update();
}

// Cambiar la ubicación de un objeto del contexto (SetLocation) o mostrarlo sin actualizar no marca la vista como
// cambiada: sin Invalidate() la pantalla seguía con el cuadro anterior y la sombra no se veía.
void Viewport::showGizmo(GizmoKind kind, const sketch::Vec3& origin)
{
    impl_->showGizmo(kind, origin);
    impl_->view->Invalidate();
    update();
}

void Viewport::setGizmoAxes(int mask)
{
    mask &= 7;
    if (impl_->gizmoMask != mask) {
        impl_->gizmoMask = mask;
        impl_->clearGizmoShapes();  // la próxima vez se dibuja solo con esos ejes
    }
}

std::optional<QPointF> Viewport::worldToPixel(const sketch::Vec3& point) const
{
    if (impl_->view.IsNull() || impl_->view->Window().IsNull()) {
        return std::nullopt;
    }
    int px = 0, py = 0;
    impl_->view->Convert(point.x, point.y, point.z, px, py);
    const qreal ratio = devicePixelRatioF();
    return QPointF(px / ratio, py / ratio);
}

void Viewport::hideGizmo()
{
    impl_->hideGizmo();
    setGizmoValueText(QString());
    impl_->view->Invalidate();
    update();
}

sketch::Vec3 Viewport::gizmoScreenAxis() const
{
    return {impl_->gizmoScreenNormal.X(), impl_->gizmoScreenNormal.Y(), impl_->gizmoScreenNormal.Z()};
}

namespace {
// El valor del arrastre va debajo y a la derecha del cursor; si no cabe, del otro lado (siempre dentro del visor).
void placeGizmoValueLabel(QLabel* label, const QWidget* viewport, const QPointF& cursor)
{
    constexpr int kGap = 18;
    int x = int(cursor.x()) + kGap;
    int y = int(cursor.y()) + kGap;
    if (x + label->width() > viewport->width()) {
        x = int(cursor.x()) - kGap - label->width();
    }
    if (y + label->height() > viewport->height()) {
        y = int(cursor.y()) - kGap - label->height();
    }
    label->move(std::max(0, x), std::max(0, y));
}
}

void Viewport::setGizmoValueText(const QString& text)
{
    QLabel*& label = impl_->gizmoValueLabel;
    if (text.isEmpty()) {
        if (label != nullptr) {
            label->hide();
        }
        return;
    }
    if (label == nullptr) {
        label = new QLabel(this);
        label->setAttribute(Qt::WA_TransparentForMouseEvents);  // nunca estorba al arrastre
        label->setStyleSheet(QStringLiteral("QLabel { background: rgba(20, 24, 32, 225); color: #ffffff; "
                                            "border: 1px solid #3FD0E0; border-radius: 4px; padding: 2px 7px; font-weight: 600; }"));
    }
    if (label->text() != text) {
        label->setText(text);
        label->adjustSize();
    }
    placeGizmoValueLabel(label, this, impl_->gizmoCursor);
    if (!label->isVisible()) {
        label->show();
        label->raise();
    }
}

QString Viewport::gizmoValueText() const
{
    return impl_->gizmoValueLabel != nullptr ? impl_->gizmoValueLabel->text() : QString();
}

bool Viewport::gizmoValueVisible() const
{
    return impl_->gizmoValueLabel != nullptr && impl_->gizmoValueLabel->isVisible();
}

QRect Viewport::gizmoValueGeometry() const
{
    return impl_->gizmoValueLabel != nullptr ? impl_->gizmoValueLabel->geometry() : QRect();
}

void Viewport::isolateGizmo(int axis)
{
    if (axis >= 0) {
        impl_->hideOtherGizmoShapes(axis);
    } else {
        impl_->restoreGizmoShapes();
    }
    impl_->view->Invalidate();
    update();
}

void Viewport::showGhost(const std::vector<geometry::Shape>& bodies, bool alert)
{
    impl_->showGhost(bodies, alert);
    impl_->view->Invalidate();
    update();
}

void Viewport::setGhostMotion(const sketch::Vec3& pivot, const sketch::Vec3& rotation, const sketch::Vec3& translation)
{
    impl_->setGhostMotion(pivot, rotation, translation);
    impl_->view->Invalidate();
    update();
}

void Viewport::hideGhost()
{
    impl_->hideGhost();
    impl_->view->Invalidate();
    update();
}

void Viewport::showAngleSweep(const sketch::Vec3& center, const sketch::Vec3& axis, const sketch::Vec3& start, double angle)
{
    impl_->showAngleSweep(center, axis, start, angle);
    impl_->view->Invalidate();
    update();
}

void Viewport::hideAngleSweep()
{
    impl_->hideAngleSweep();
    impl_->view->Invalidate();
    update();
}

void Viewport::showAlignmentLine(const sketch::Vec3& from, const sketch::Vec3& to)
{
    impl_->showAlignmentLine(from, to);
    impl_->view->Invalidate();
    update();
}

void Viewport::hideAlignmentLine()
{
    impl_->hideAlignmentLine();
    impl_->view->Invalidate();
    update();
}

void Viewport::showDistanceHandle(const sketch::Vec3& origin, const sketch::Vec3& direction, double distance)
{
    impl_->showDistanceHandle(origin, direction, distance);
    impl_->view->Invalidate();
    update();
}

void Viewport::showDimensionArrow(const sketch::Vec3& from, const sketch::Vec3& to)
{
    impl_->showDimensionArrow(from, to);
    impl_->view->Invalidate();
    update();
}

void Viewport::showDimensionArc(const sketch::Vec3& center, const sketch::Vec3& axis, const sketch::Vec3& start, double angle)
{
    impl_->showDimensionArc(center, axis, start, angle);
    impl_->view->Invalidate();
    update();
}

void Viewport::hideDimensionArrow()
{
    impl_->hideDimensionArrow();
    impl_->view->Invalidate();
    update();
}

void Viewport::hideDistanceHandle()
{
    impl_->hideDistanceHandle();
    impl_->view->Invalidate();
    update();
}

bool Viewport::isSketching() const { return impl_->mode == Impl::Mode::Sketch; }

void Viewport::setNavigationMode(NavigationMode mode)
{
    impl_->setNavigationMode(mode);
    switch (mode) {
    case NavigationMode::Orbit: setCursor(Qt::SizeAllCursor); break;
    case NavigationMode::Pan: setCursor(Qt::OpenHandCursor); break;
    case NavigationMode::Zoom: setCursor(Qt::SizeVerCursor); break;
    case NavigationMode::Default: unsetCursor(); break;
    }
}

void Viewport::lookAtSketch()
{
    impl_->lookAtSketch();
    update();
}

void Viewport::showSketch(const sketch::Sketch& sketch, const std::vector<sketch::EntityId>& underconstrained,
                          const SketchHighlight& highlight)
{
    if (isSketching()) {
        impl_->showSketch(sketch, underconstrained, highlight);
        update();
    }
}

void Viewport::showSketchPreview(const std::vector<sketch::Geometry>& geometry, std::optional<sketch::Vec2> snapPoint,
                                 const std::vector<std::pair<sketch::Vec2, sketch::Vec2>>& guides,
                                 const std::string& badge, sketch::Vec2 badgeAt, bool markerSquare,
                                 const std::vector<sketch::Vec2>& awake)
{
    if (isSketching()) {
        impl_->showSketchPreview(geometry, snapPoint, guides, badge, badgeAt, markerSquare, awake);
        update();
    }
}

void Viewport::setSketchToolActive(bool active)
{
    impl_->sketchToolActive = active;
    impl_->leftPressed = false;
    setCursor(active ? crossCursor() : QCursor(Qt::ArrowCursor));
}

void Viewport::setSketchProjectMode(bool on)
{
    if (isSketching()) {
        impl_->setProjectMode(on);
        impl_->view->Invalidate();
        update();
    }
}

std::vector<sketch::Geometry> Viewport::sketchSection() const
{
    return isSketching() ? impl_->section() : std::vector<sketch::Geometry>{};
}

std::vector<sketch::Geometry> Viewport::textOutline(const QString& text, double height, const QString& family) const
{
    // Los generadores arman su receta en un hilo de trabajo y el texto del sketch se pide desde la interfaz: el gestor
    // de fuentes de OpenCASCADE se usa de una en una.
    static std::mutex fonts;
    const std::lock_guard<std::mutex> lock(fonts);
    return impl_->textOutline(text, height, family);
}

bool Viewport::showSketchImage(const QString& path, sketch::Vec2 corner, double width, double height)
{
    if (!isSketching()) {
        return false;
    }
    const bool shown = impl_->showImage(path, corner, width, height);
    impl_->view->Invalidate();
    update();
    return shown;
}

void Viewport::grabSketchDrag()
{
    if (impl_->leftPressed) {
        impl_->sketchDragging = true;
    }
}

double Viewport::sketchPixelSize() const { return impl_->pixelSize(); }

bool Viewport::sketchPointAtGlobal(const QPoint& globalPos, double& x, double& y) const
{
    const QPoint local = mapFromGlobal(globalPos);
    if (!rect().contains(local)) {
        return false;
    }
    const qreal ratio = devicePixelRatioF();
    const auto p = impl_->sketchPointAt(Vec2i(int(local.x() * ratio), int(local.y() * ratio)));
    if (!p) {
        return false;
    }
    x = p->x;
    y = p->y;
    return true;
}

std::vector<sketch::Annotation> Viewport::sketchAnnotations(const sketch::Sketch& sketch)
{
    return sketch::layoutAnnotations(sketch, impl_->pixelSize(), &impl_->layoutMemory);
}

double Viewport::sketchGridStep() const { return impl_->gridStep(); }

void Viewport::setBodyDragEnabled(bool on)
{
    impl_->bodyDragEnabled = on;
    if (!on) {
        impl_->bodyDragging = false;
        impl_->bodyPressed = false;
        impl_->bodyRefused = false;
    }
}

bool Viewport::bodyDragEnabled() const { return impl_->bodyDragEnabled; }

void Viewport::setBodyDragMotion(BodyDragMotion motion, double groundOffsetZ)
{
    impl_->dragMotion = motion;
    impl_->dragGroundOffsetZ = groundOffsetZ;
    impl_->dragAnchored = false;
    impl_->dragBase = gp_Vec(0, 0, 0);
    impl_->dragLast = gp_Vec(0, 0, 0);
    impl_->dragVertical = false;
}

// Dónde corta el rayo del ratón el plano horizontal del punto agarrado; nada si la vista está casi de canto (< ~10°).
std::optional<gp_Pnt> Viewport::Impl::groundPoint(const Vec2i& pixel) const
{
    double x = 0, y = 0, z = 0, dx = 0, dy = 0, dz = 0;
    view->ConvertWithProj(pixel.x(), pixel.y(), x, y, z, dx, dy, dz);
    const gp_Vec ray(dx, dy, dz);
    if (ray.Magnitude() < 1e-12 || std::abs(ray.Z() / ray.Magnitude()) < 0.17364817766693033 /* sen 10° */) {
        return std::nullopt;
    }
    const double t = (dragGrab.Z() + dragGroundOffsetZ + dragBase.Z() - z) / ray.Z();
    return gp_Pnt(x, y, z).Translated(ray * t);
}

// El punto de X/Y que sigue al ratón: el del plano horizontal o, con la vista casi de canto, el del plano de la pantalla
// (el movimiento de pantalla proyectado sobre X/Y).
std::optional<gp_Pnt> Viewport::Impl::horizontalPoint(const Vec2i& pixel) const
{
    if (const auto hit = groundPoint(pixel)) {
        return hit;
    }
    return dragPlanePoint(pixel);
}

// El desplazamiento total del arrastre según el modo; nada si no se puede medir con este píxel.
std::optional<gp_Vec> Viewport::Impl::bodyDragDelta(const Vec2i& pixel, bool shift, bool alt)
{
    if (dragMotion == Viewport::BodyDragMotion::Screen) {
        const auto hit = dragPlanePoint(pixel);
        if (!hit) {
            return std::nullopt;
        }
        return gp_Vec(dragGrab, *hit);
    }
    const bool vertical = (dragMotion == Viewport::BodyDragMotion::GroundOrShiftVertical && (shift || alt)) ||
                          (dragMotion == Viewport::BodyDragMotion::GroundOrAltVertical && alt);
    if (alt && dragMotion != Viewport::BodyDragMotion::Ground) {
        dragUsedAlt = true;
    }
    if (!dragAnchored || vertical != dragVertical) {
        // Se ancla de nuevo en el punto de ahora, con lo ya arrastrado como base: sin saltos al cambiar de modo.
        const Vec2i anchor = dragAnchored ? pixel : dragPressPoint;  // el primero, desde donde se pulsó
        dragBase = dragLast;
        dragVertical = vertical;
        dragAnchored = true;
        dragAnchorPixel = anchor;
        dragAnchorHit = horizontalPoint(anchor).value_or(gp_Pnt(dragGrab.X() + dragBase.X(), dragGrab.Y() + dragBase.Y(), dragGrab.Z()));
    }
    gp_Vec delta = dragBase;
    if (vertical) {
        // Cuántos píxeles ocupa un milímetro del eje Z en pantalla, y se proyecta el movimiento del ratón sobre él.
        int p0x = 0, p0y = 0, p1x = 0, p1y = 0;
        const double z0 = dragGrab.Z() + dragBase.Z();
        view->Convert(dragGrab.X() + dragBase.X(), dragGrab.Y() + dragBase.Y(), z0, p0x, p0y);
        view->Convert(dragGrab.X() + dragBase.X(), dragGrab.Y() + dragBase.Y(), z0 + 100.0, p1x, p1y);
        const double sx = (p1x - p0x) / 100.0;
        const double sy = (p1y - p0y) / 100.0;
        const double len2 = sx * sx + sy * sy;
        const double mx = pixel.x() - dragAnchorPixel.x();
        const double my = pixel.y() - dragAnchorPixel.y();
        // Píxeles por milímetro de algo paralelo a la pantalla: si el eje Z se ve mucho más corto (vista casi desde arriba o
        // desde abajo, el eje apunta a la pantalla), proyectar sobre él no movería nada o daría saltos enormes; entonces
        // subir el ratón sube la pieza, a la escala de la pantalla.
        const double full = 1.0 / std::max(pixelSize(), 1e-12);
        if (len2 > 0.09 * full * full) {
            delta.SetZ(dragBase.Z() + (mx * sx + my * sy) / len2);
        } else {
            delta.SetZ(dragBase.Z() - my / full);
        }
    } else if (const auto hit = horizontalPoint(pixel)) {
        delta.SetX(dragBase.X() + hit->X() - dragAnchorHit.X());
        delta.SetY(dragBase.Y() + hit->Y() - dragAnchorHit.Y());
    }
    dragLast = delta;
    return delta;
}

void Viewport::setBodyDragFilter(std::function<bool(const std::string& key)> filter)
{
    impl_->bodyDragFilter = std::move(filter);
}

Qt::MouseButtons Viewport::navigationButtons(Qt::MouseButtons buttons) const
{
    if (impl_->navMode != NavigationMode::Default) {
        return buttons;
    }
    if (((impl_->sketchToolActive || impl_->sketchDragging) && isSketching()) || impl_->handleDragging ||
        impl_->gizmoActive >= 0 || impl_->bodyDragging || impl_->bodyPressed) {
        buttons &= ~Qt::MouseButtons(Qt::LeftButton);
    }
    return buttons;
}

void Viewport::initializeGL()
{
    const qreal ratio = devicePixelRatioF();
    const Vec2i viewSize(int(width() * ratio), int(height() * ratio));

    const Aspect_Drawable nativeWindow = nativeDrawable(*this);

    Handle(OpenGl_Context) glContext = new OpenGl_Context();
    if (!glContext->Init(kCoreProfile)) {
        qWarning("NufioCAD: OpenCASCADE no pudo usar el contexto OpenGL de Qt");
        return;
    }

    Handle(Aspect_NeutralWindow) neutralWindow = Handle(Aspect_NeutralWindow)::DownCast(impl_->view->Window());
    const bool firstTime = neutralWindow.IsNull();
    if (firstTime) {
        neutralWindow = new Aspect_NeutralWindow();
    }
    neutralWindow->SetNativeHandle(nativeWindow);
    neutralWindow->SetSize(viewSize.x(), viewSize.y());
    impl_->view->SetWindow(neutralWindow, glContext->RenderingContext());

    if (firstTime) {
        // El ViewCube se muestra cuando la vista ya tiene ventana.
        impl_->context->Display(impl_->viewCube, 0, 0, false);
        impl_->applyTheme(palette().color(QPalette::Window).lightness() < 128);
        resetView();
    }
}

void Viewport::paintGL()
{
    if (impl_->view->Window().IsNull()) {
        return;
    }
    // Qt cambió la ventana nativa (por ejemplo, al recrearla): se enlaza OCCT
    // de nuevo, como en el ejemplo oficial de OCCT para Qt.
    if (impl_->view->Window()->NativeHandle() != nativeDrawable(*this)) {
        initializeGL();
    }

    Handle(OpenGl_Context) glContext =
        Handle(OpenGl_GraphicDriver)::DownCast(impl_->viewer->Driver())->GetSharedContext();
    Handle(OpenGl_FrameBuffer) frameBuffer = glContext->DefaultFrameBuffer();
    if (frameBuffer.IsNull()) {
        frameBuffer = new QtFrameBuffer();
        glContext->SetDefaultFrameBuffer(frameBuffer);
    }
    if (!frameBuffer->InitWrapper(glContext)) {
        frameBuffer.Nullify();
        qWarning("NufioCAD: no se pudo envolver el framebuffer de Qt");
        return;
    }

    // Ajusta la vista si cambió el tamaño del widget.
    Vec2i oldSize;
    const Vec2i newSize = frameBuffer->GetVPSize();
    Handle(Aspect_NeutralWindow) neutralWindow = Handle(Aspect_NeutralWindow)::DownCast(impl_->view->Window());
    neutralWindow->Size(oldSize.x(), oldSize.y());
    if (newSize != oldSize) {
        neutralWindow->SetSize(newSize.x(), newSize.y());
        impl_->view->MustBeResized();
        impl_->view->Invalidate();
    }

    // Escala de pantalla (Fase 20, R5): los textos y símbolos de OpenCASCADE se miden en puntos a la resolución de la
    // vista (72 por defecto); con 125 %, 150 % o 200 % de escala se suben para que el cubo de vistas, las cotas y los
    // iconos del sketch tengan el mismo tamaño aparente que el resto de la interfaz. Se rehace también al pasar la
    // ventana a un monitor con otra escala.
    const unsigned int wantedResolution = static_cast<unsigned int>(72.0 * devicePixelRatioF() + 0.5);
    if (impl_->view->RenderingParams().Resolution != wantedResolution) {
        impl_->view->ChangeRenderingParams().Resolution = wantedResolution;
        // El cubo de vistas se mide en píxeles: crece con la escala igual que sus letras.
        const double scale = double(wantedResolution) / 72.0;
        impl_->viewCube->SetSize(55.0 * scale);
        impl_->viewCube->SetTransformPersistence(new Graphic3d_TransformPers(
            Graphic3d_TMF_TriedronPers, Aspect_TOTP_RIGHT_UPPER, Vec2i(int(85.0 * scale), int(85.0 * scale))));
        impl_->context->Redisplay(impl_->viewCube, false);
        impl_->view->Invalidate();
    }

    impl_->view->InvalidateImmediate();
    impl_->FlushViewEvents(impl_->context, impl_->view, true);
}

void Viewport::changeEvent(QEvent* event)
{
    QOpenGLWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && !impl_->view->Window().IsNull()) {
        impl_->applyTheme(palette().color(QPalette::Window).lightness() < 128);
        update();
    }
}

void Viewport::flushGizmoDrag()
{
    if (impl_->gizmoFlush != nullptr) {
        impl_->gizmoFlush->stop();
    }
    if (impl_->gizmoHasPending && impl_->gizmoActive >= 0) {
        impl_->gizmoHasPending = false;
        impl_->gizmoClock.restart();
        if (impl_->gizmoActive >= 3 && impl_->gizmoActive <= 5) {
            emit gizmoPlaneDragged(impl_->gizmoActive, impl_->gizmoPending, impl_->gizmoPending2);
        } else {
            emit gizmoDragged(impl_->gizmoActive, impl_->gizmoPending);
        }
    }
}

void Viewport::mousePressEvent(QMouseEvent* event)
{
    const qreal ratio = devicePixelRatioF();
    const Vec2i point(int(event->position().x() * ratio), int(event->position().y() * ratio));
    const bool navigating = impl_->navMode != NavigationMode::Default;
    if (event->button() == Qt::LeftButton) {
        impl_->bodyPressed = false;
        impl_->bodyRefused = false;
    }
    if (event->button() == Qt::LeftButton && !navigating && !isSketching() && impl_->gizmoKind != GizmoKind::None) {
        // ¿Se agarra una flecha o un anillo?
        impl_->context->MoveTo(point.x(), point.y(), impl_->view, false);
        if (impl_->context->HasDetected()) {
            for (int k = 0; k < Impl::kGizmoShapes; ++k) {
                if (impl_->context->DetectedInteractive() == impl_->gizmoShapes[k] && impl_->startGizmoDrag(k, point)) {
                    emit gizmoPressed(k);
                    break;
                }
            }
        }
    }
    // Con Mayús pulsado manda OpenCASCADE (rectángulo de selección): ni arrastre ni aviso de fijo.
    if (event->button() == Qt::LeftButton && !navigating && !isSketching() && impl_->bodyDragEnabled &&
        !(event->modifiers() & Qt::ShiftModifier) && impl_->gizmoActive < 0 && impl_->mode == Impl::Mode::Model) {
        // ¿Se agarra un cuerpo para arrastrarlo (Fase 21)?
        impl_->context->MoveTo(point.x(), point.y(), impl_->view, false);
        if (impl_->context->HasDetected()) {
            if (const auto* body = impl_->bodyOf(impl_->context->DetectedInteractive())) {
                impl_->dragKey = body->key;
                impl_->dragUsedAlt = false;
                impl_->dragPress = event->position();
                impl_->dragPressPoint = point;
                impl_->dragMoved = false;
                if (!impl_->bodyDragFilter || impl_->bodyDragFilter(body->key)) {
                    double vx = 0, vy = 0, vz = 0;
                    impl_->view->Proj(vx, vy, vz);
                    impl_->dragNormal = gp_Dir(vx, vy, vz);
                    impl_->dragGrab = impl_->context->MainSelector()->PickedPoint(1);
                    // Hasta que el ratón se mueva no se sabe si es un clic (selecciona) o un arrastre.
                    impl_->bodyPressed = true;
                } else {
                    impl_->bodyRefused = true;
                }
            }
        }
    }
    if (event->button() == Qt::LeftButton && !navigating && !isSketching() && !impl_->handle.IsNull()) {
        // ¿Se agarra la flecha de distancia?
        impl_->context->MoveTo(point.x(), point.y(), impl_->view, false);
        if (impl_->context->HasDetected() && impl_->context->DetectedInteractive() == impl_->handle) {
            if (const auto t = impl_->handleParameterAt(point)) {
                impl_->handleDragging = true;
                impl_->handleGrab = *t - impl_->handleDistance;
            }
        }
    }
    if (event->button() == Qt::LeftButton && !navigating && isSketching()) {
        impl_->leftPressed = true;
        impl_->pressPosition = event->position();
        impl_->pressSketchPoint = impl_->sketchPointAt(point);
        // Quien escucha puede llamar a grabSketchDrag() para arrastrar geometría.
        if (!impl_->sketchToolActive) {
            if (const auto p = impl_->sketchPointAt(point)) {
                emit sketchPressed(p->x, p->y);
            }
        }
    }
    if (event->button() == Qt::RightButton && event->buttons() == Qt::RightButton) {
        // Clic derecho solo: OpenCASCADE empezaría a desplazar la vista con el primer píxel que se mueva el ratón (el
        // temblor de la mano), y la vista se corría al abrirse el menú radial. Se le avisa recién al pasar de unos píxeles.
        impl_->rightDeferred = true;
        impl_->rightPressPos = event->position();
        impl_->rightPressPoint = point;
        return;
    }
    impl_->rightDeferred = false;
    if (impl_->UpdateMouseButtons(point, toOcctButtons(navigationButtons(event->buttons())),
                                  toOcctModifiers(event->modifiers()), false)) {
        update();
    }
}

void Viewport::mouseReleaseEvent(QMouseEvent* event)
{
    const qreal ratio = devicePixelRatioF();
    const Vec2i point(int(event->position().x() * ratio), int(event->position().y() * ratio));
    if (event->button() == Qt::LeftButton && (impl_->bodyPressed || impl_->bodyRefused) && !impl_->bodyDragging) {
        // Un clic sin mover (o sobre un cuerpo que no se arrastra): selecciona como siempre. OpenCASCADE no vio la
        // pulsación (se le quitó para que no orbite), así que se le repite entera aquí.
        const bool replay = impl_->bodyPressed;
        impl_->bodyPressed = false;
        impl_->bodyRefused = false;
        if (replay) {
            impl_->UpdateMouseButtons(impl_->dragPressPoint, toOcctButtons(Qt::LeftButton),
                                      toOcctModifiers(event->modifiers()), false);
        }
    } else if (event->button() == Qt::LeftButton && impl_->bodyDragging) {
        impl_->bodyDragging = false;
        impl_->bodyPressed = false;
        emit bodyDragFinished(QString::fromStdString(impl_->dragKey), impl_->dragMoved);
    } else if (event->button() == Qt::LeftButton && impl_->gizmoActive >= 0) {
        flushGizmoDrag();  // lo último que se movió llega antes de soltar
        const int axis = impl_->gizmoActive;
        impl_->gizmoActive = -1;
        setGizmoValueText(QString());  // el valor junto al cursor desaparece al soltar
        emit gizmoReleased(axis);
    } else if (event->button() == Qt::LeftButton && impl_->handleDragging) {
        impl_->handleDragging = false;
        emit distanceHandleReleased();
    } else if (event->button() == Qt::LeftButton && impl_->sketchDragging) {
        impl_->sketchDragging = false;
        impl_->leftPressed = false;
        const bool moved = (event->position() - impl_->pressPosition).manhattanLength() > 5.0;
        emit sketchDragFinished();
        // Sin moverse, cuenta como un clic (selección).
        if (!moved) {
            if (const auto p = impl_->sketchPointAt(point)) {
                emit sketchClicked(p->x, p->y, event->modifiers());
            }
        }
    } else if (event->button() == Qt::LeftButton && impl_->leftPressed) {
        impl_->leftPressed = false;
        // Un clic, no un arrastre; tras un doble clic se ignora la suelta.
        const QPointF moved = event->position() - impl_->pressPosition;
        if (impl_->ignoreNextRelease) {
            impl_->ignoreNextRelease = false;
        } else if (moved.manhattanLength() <= 5.0 && impl_->projectMode) {
            const auto [projected, source] = impl_->projectionAt(point);
            if (!projected.empty()) {
                emit sketchEdgeProjected(projected, source);
            }
        } else if (moved.manhattanLength() <= 5.0) {
            if (const auto p = impl_->sketchPointAt(point)) {
                emit sketchClicked(p->x, p->y, event->modifiers());
            }
        } else if (impl_->sketchToolActive && impl_->pressSketchPoint) {
            if (const auto p = impl_->sketchPointAt(point)) {
                emit sketchToolDragReleased(impl_->pressSketchPoint->x, impl_->pressSketchPoint->y, p->x, p->y);
            }
        } else if ((event->modifiers() & Qt::ShiftModifier) && impl_->pressSketchPoint) {
            // Shift + arrastre: OCCT dibuja el rectángulo; aquí se informa de él.
            if (const auto p = impl_->sketchPointAt(point)) {
                emit sketchBoxSelected(impl_->pressSketchPoint->x, impl_->pressSketchPoint->y, p->x, p->y);
            }
        }
    }
    if (event->button() == Qt::RightButton && impl_->rightDeferred) {
        impl_->rightDeferred = false;  // un clic derecho sin mover: la vista no vio la pulsación y no se desplazó
        return;
    }
    if (impl_->UpdateMouseButtons(point, toOcctButtons(navigationButtons(event->buttons())),
                                  toOcctModifiers(event->modifiers()), false)) {
        update();
    }
}

void Viewport::mouseDoubleClickEvent(QMouseEvent* event)
{
    // Doble clic sobre un sketch terminado: volver a editarlo.
    if (event->button() == Qt::LeftButton && !isSketching() && impl_->mode == Impl::Mode::Model) {
        const qreal ratio = devicePixelRatioF();
        impl_->context->MoveTo(int(event->position().x() * ratio), int(event->position().y() * ratio), impl_->view,
                               false);
        if (impl_->context->HasDetected()) {
            if (const auto owner = impl_->finishedOwner(impl_->context->DetectedInteractive())) {
                emit finishedSketchActivated(owner->first);
                return;
            }
        }
    }
    if (event->button() == Qt::LeftButton && isSketching()) {
        impl_->leftPressed = true;
        impl_->pressPosition = event->position();
        impl_->ignoreNextRelease = true;
        const qreal ratio = devicePixelRatioF();
        if (const auto p = impl_->sketchPointAt(
                Vec2i(int(event->position().x() * ratio), int(event->position().y() * ratio)))) {
            emit sketchDoubleClicked(p->x, p->y);
        }
        return;
    }
    QOpenGLWidget::mouseDoubleClickEvent(event);
}

void Viewport::mouseMoveEvent(QMouseEvent* event)
{
    const qreal ratio = devicePixelRatioF();
    const Vec2i point(int(event->position().x() * ratio), int(event->position().y() * ratio));
    impl_->gizmoCursor = event->position();
    if (impl_->gizmoActive >= 0) {
        if (event->modifiers() & Qt::AltModifier) {
            impl_->dragUsedAlt = true;  // Alt desactiva el ajuste a otros cuerpos: al soltarlo no debe abrirse el menú de Windows
        }
        if (impl_->gizmoValueLabel != nullptr && impl_->gizmoValueLabel->isVisible()) {
            placeGizmoValueLabel(impl_->gizmoValueLabel, this, impl_->gizmoCursor);  // el valor sigue al cursor
        }
        // GZ1: un cuadrado de plano da dos valores; lo demás, uno.
        std::optional<double> amount;
        if (impl_->gizmoActive >= 3 && impl_->gizmoActive <= 5) {
            if (const auto both = impl_->gizmoPlaneAmount(point)) {
                amount = both->first;
                impl_->gizmoPending2 = both->second;
            }
        } else {
            amount = impl_->gizmoDragAmount(point);
        }
        if (amount) {
            // El ratón manda eventos más deprisa de lo que se dibuja: se agrupan (a unos 40 por segundo) y vale el último.
            impl_->gizmoPending = *amount;
            impl_->gizmoHasPending = true;
            constexpr qint64 kInterval = 25;
            if (!impl_->gizmoClock.isValid() || impl_->gizmoClock.elapsed() >= kInterval) {
                flushGizmoDrag();
            } else if (impl_->gizmoFlush == nullptr || !impl_->gizmoFlush->isActive()) {
                if (impl_->gizmoFlush == nullptr) {
                    impl_->gizmoFlush = new QTimer(this);
                    impl_->gizmoFlush->setSingleShot(true);
                    connect(impl_->gizmoFlush, &QTimer::timeout, this, [this] { flushGizmoDrag(); });
                }
                impl_->gizmoFlush->start(int(kInterval - impl_->gizmoClock.elapsed()));
            }
        }
        return;
    }
    const auto beyondDragDistance = [&] {
        const QPointF d = event->position() - impl_->dragPress;
        return std::hypot(d.x(), d.y()) > QApplication::startDragDistance();
    };
    if (impl_->bodyRefused && (event->buttons() & Qt::LeftButton) && beyondDragDistance()) {
        impl_->bodyRefused = false;
        emit bodyDragRefused(QString::fromStdString(impl_->dragKey));
    }
    if (impl_->bodyPressed || impl_->bodyDragging) {
        if (!(event->buttons() & Qt::LeftButton)) {
            // El botón se soltó fuera del visor y no llegó el aviso: se cierra lo que hubiera.
            impl_->bodyPressed = false;
            if (impl_->bodyDragging) {
                impl_->bodyDragging = false;
                emit bodyDragFinished(QString::fromStdString(impl_->dragKey), impl_->dragMoved);
            }
            return;
        }
        if (!impl_->dragMoved && beyondDragDistance()) {
            impl_->dragMoved = true;
            impl_->bodyDragging = true;
            impl_->bodyPressed = false;
            emit bodyDragStarted(QString::fromStdString(impl_->dragKey),
                                 {impl_->dragGrab.X(), impl_->dragGrab.Y(), impl_->dragGrab.Z()});
        }
        if (impl_->dragMoved) {
            if (const auto delta = impl_->bodyDragDelta(point, bool(event->modifiers() & Qt::ShiftModifier),
                                                        bool(event->modifiers() & Qt::AltModifier))) {
                emit bodyDragged(QString::fromStdString(impl_->dragKey), {delta->X(), delta->Y(), delta->Z()},
                                 bool(event->modifiers() & Qt::ControlModifier));
            }
        }
        return;
    }
    if (impl_->handleDragging) {
        if (const auto t = impl_->handleParameterAt(point)) {
            emit distanceHandleDragged(*t - impl_->handleGrab);
        }
        return;
    }
    if (impl_->rightDeferred) {
        if (!(event->buttons() & Qt::RightButton)) {
            impl_->rightDeferred = false;
        } else if ((event->position() - impl_->rightPressPos).manhattanLength() < 6.0) {
            return;  // todavía puede ser un clic (menú radial): la vista no se mueve
        } else {
            // Ya es un arrastre: OpenCASCADE empieza a desplazar desde donde se pulsó.
            impl_->rightDeferred = false;
            impl_->UpdateMouseButtons(impl_->rightPressPoint, toOcctButtons(Qt::RightButton),
                                      toOcctModifiers(event->modifiers()), false);
        }
    }
    if (impl_->UpdateMousePosition(point, toOcctButtons(navigationButtons(event->buttons())),
                                   toOcctModifiers(event->modifiers()), false)) {
        update();
    }
    if (isSketching()) {
        const auto p = impl_->sketchPointAt(point);
        emit sketchCursorMoved(p.has_value(), p ? p->x : 0.0, p ? p->y : 0.0);
        const bool moved = (event->position() - impl_->pressPosition).manhattanLength() > 5.0;
        if (impl_->sketchDragging && p && moved) {
            emit sketchDragged(p->x, p->y);
        }
        if (impl_->sketchToolActive && impl_->leftPressed && impl_->pressSketchPoint && p && moved) {
            emit sketchToolDragged(impl_->pressSketchPoint->x, impl_->pressSketchPoint->y, p->x, p->y);
        }
    }
}

void Viewport::keyPressEvent(QKeyEvent* event)
{
    if (isSketching() && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)) {
        emit sketchEnterPressed();
        return;
    }
    const QString text = event->text();
    if (isSketching() && text.size() == 1
        && (text.front().isDigit() || text == QLatin1String(".") || text == QLatin1String(",")
            || text == QLatin1String("-"))) {
        emit sketchTyped(text);
        return;
    }
    QOpenGLWidget::keyPressEvent(event);
}

void Viewport::keyReleaseEvent(QKeyEvent* event)
{
    // Soltar Alt tras subir o bajar una pieza con él no debe activar la barra de menús de Windows: el evento se queda aquí.
    if (event->key() == Qt::Key_Alt && impl_->dragUsedAlt) {
        impl_->dragUsedAlt = false;
        event->accept();
        return;
    }
    QOpenGLWidget::keyReleaseEvent(event);
}

void Viewport::resetNavigationInput()
{
    if (impl_->UpdateMouseButtons(Vec2i(0, 0), Aspect_VKeyMouse_NONE, Aspect_VKeyFlags_NONE, false)) {
        update();
    }
}

void Viewport::focusOutEvent(QFocusEvent* event)
{
    QOpenGLWidget::focusOutEvent(event);
    // Al perder el foco (se abre un menú, una ventana, otro panel) no llegarán las sueltas de lo que estuviera pulsado.
    impl_->rightDeferred = false;
    resetNavigationInput();
}

void Viewport::leaveEvent(QEvent* event)
{
    QOpenGLWidget::leaveEvent(event);
    if (isSketching()) {
        emit sketchCursorMoved(false, 0.0, 0.0);
    }
}

void Viewport::wheelEvent(QWheelEvent* event)
{
    const qreal ratio = devicePixelRatioF();
    const Vec2i point(int(event->position().x() * ratio), int(event->position().y() * ratio));
    // angleDelta viene en octavos de grado (120 por paso de rueda).
    if (impl_->UpdateZoom(Aspect_ScrollDelta(point, event->angleDelta().y() / 8.0))) {
        update();
    }
}

} // namespace nuf::render
