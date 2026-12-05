// Pasos extra de la prueba de interfaz de MD6 (ver InterfaceCheckExtras.hpp):
//  - dos cortes de la sección se encadenan: la caja pierde un «cuarto» y la sección no toca el modelo ni el historial, pero deja el
//    diseño con cambios sin guardar;
//  - la sección (activa, con sus dos cortes) se guarda en el archivo y vuelve al abrirlo.

#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/io/DocumentFile.hpp>
#include <nuf/render/Viewport.hpp>

#include <QAction>
#include <QImage>
#include <QPushButton>
#include <QTemporaryDir>

#include <filesystem>
#include <memory>

namespace nuf::app {

namespace {

// Cuántos píxeles de la vista son distintos de los de otra imagen (de la misma vista, con la misma cámara).
long differingPixels(const QImage& a, const QImage& b)
{
    if (a.size() != b.size()) {
        return -1;
    }
    long different = 0;
    for (int y = 0; y < a.height(); ++y) {
        for (int x = 0; x < a.width(); ++x) {
            different += a.pixel(x, y) != b.pixel(x, y);
        }
    }
    return different;
}

} // namespace

NUF_EXTRA_STEP(SectionTwoCuts, "Sección (MD6): dos cortes quitan un cuarto, no tocan el modelo y dejan cambios sin guardar")
{
    MainWindow& w = check.window_;
    render::Viewport* viewport = w.viewport_;
    // (Lambdas y no funciones sueltas: solo el cuerpo de un paso es «friend» de MainWindow.)
    const auto addBox = [&](double size) {
        auto box = std::make_unique<document::BoxFeature>();
        box->base.origin = document::OriginPlane::XY;
        box->x = 0.0;
        box->width = size;
        box->depth = size;
        box->height = size;
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(box)));
    };
    // Deja la ventana como estaba: sin sección, sin diseño y sin cambios pendientes.
    const auto resetWindow = [&] {
        if (w.sectionAction_->isChecked()) {
            w.sectionAction_->setChecked(false);
            w.toggleSection(false);
        }
        w.sectionFromView(io::ViewState{});
        w.viewDirty_ = false;
        w.commands_.markSaved();
        w.newDocument();
    };
    addBox(40.0);
    check.waitIdle();
    check.blocking(QStringLiteral("vista estándar"), [&] { viewport->resetView(); });
    viewport->fitAll();
    check.settle(300);
    const std::uint64_t revision = w.document_.revision();
    const std::size_t features = w.document_.featureCount();
    w.viewDirty_ = false;
    check.expect(!w.hasUnsavedWork() || !w.commands_.isClean(), QStringLiteral("partida: solo el historial debía tener cambios"));
    const QImage plain = viewport->grabFramebuffer();

    check.blocking(QStringLiteral("activar la sección"), [&] { w.sectionAction_->trigger(); });
    check.waitIdle();
    check.expect(w.sectionAction_->isChecked(), QStringLiteral("la sección no se activó"));
    check.expect(viewport->sectionPlaneCount() == 1, QStringLiteral("con un corte debía haber 1 plano (hay %1)").arg(viewport->sectionPlaneCount()));
    check.expect(w.viewDirty_, QStringLiteral("activar la sección no dejó el diseño con cambios sin guardar"));
    check.settle(200);
    const long oneCut = differingPixels(plain, viewport->grabFramebuffer());
    check.expect(oneCut > 0, QStringLiteral("un corte no cambió lo que se ve (%1 px distintos)").arg(oneCut));

    check.expect(w.sectionAdd_ != nullptr && w.sectionAdd_->isEnabled(), QStringLiteral("falta el botón para añadir un corte"));
    if (w.sectionAdd_ == nullptr) {
        return;
    }
    check.blocking(QStringLiteral("añadir un corte"), [&] { w.sectionAdd_->click(); });
    check.settle(200);
    check.expect(viewport->sectionPlaneCount() == 2, QStringLiteral("con dos cortes debía haber 2 planos (hay %1)").arg(viewport->sectionPlaneCount()));
    check.expect(w.sectionCuts_.size() == 2 && w.sectionCuts_[0].kind != w.sectionCuts_[1].kind,
                 QStringLiteral("los dos cortes debían ser de ejes distintos"));
    const long twoCuts = differingPixels(plain, viewport->grabFramebuffer());
    check.expect(twoCuts > 0 && twoCuts != oneCut,
                 QStringLiteral("el segundo corte no cambió la vista (un corte %1 px, dos cortes %2 px)").arg(oneCut).arg(twoCuts));
    // Los cortes se encadenan: la caja pierde solo lo que cae del lado quitado de los DOS planos (un «cuarto»).
    const auto planeA = io::sectionPlaneOf(w.sectionCuts_[0]);
    const auto planeB = io::sectionPlaneOf(w.sectionCuts_[1]);
    check.expect(planeA && planeB, QStringLiteral("un corte no tiene plano"));
    if (planeA && planeB) {
        const auto removed = [](const io::SectionPlane& p, double x, double y, double z) {
            return (x - p.origin[0]) * p.normal[0] + (y - p.origin[1]) * p.normal[1] + (z - p.origin[2]) * p.normal[2] > 0.0;
        };
        // El centro de la caja es el punto de los dos planos (cada uno pasa por el centro): las esquinas dicen cuánto se quita.
        int kept = 0;
        for (const double x : {1.0, 39.0}) {
            for (const double y : {1.0, 39.0}) {
                for (const double z : {1.0, 39.0}) {
                    kept += !(removed(*planeA, x, y, z) && removed(*planeB, x, y, z));
                }
            }
        }
        check.expect(kept == 6, QStringLiteral("de las 8 esquinas de la caja debían quedar 6 (se quita un «cuarto»), quedan %1").arg(kept));
    }
    // El modelo no cambió: ni revisión, ni operaciones, ni el historial (la sección no se deshace como una operación).
    check.expect(w.document_.revision() == revision && w.document_.featureCount() == features,
                 QStringLiteral("la sección cambió el documento"));
    check.expect(w.hasUnsavedWork(), QStringLiteral("con la sección puesta el diseño debía figurar con cambios sin guardar"));

    // Quitar el segundo corte vuelve a un plano.
    check.blocking(QStringLiteral("quitar un corte"), [&] { w.sectionRemove_->click(); });
    check.settle(100);
    check.expect(viewport->sectionPlaneCount() == 1, QStringLiteral("al quitar un corte debía quedar 1 plano (hay %1)").arg(viewport->sectionPlaneCount()));
    check.blocking(QStringLiteral("apagar la sección"), [&] { w.sectionAction_->trigger(); });
    check.expect(viewport->sectionPlaneCount() == 0, QStringLiteral("al apagar la sección quedaron planos puestos"));
    resetWindow();
}

NUF_EXTRA_STEP(SectionSavedInFile, "Sección (MD6): se guarda en el archivo y vuelve al abrirlo")
{
    MainWindow& w = check.window_;
    render::Viewport* viewport = w.viewport_;
    // (Lambdas y no funciones sueltas: solo el cuerpo de un paso es «friend» de MainWindow.)
    const auto addBox = [&](double size) {
        auto box = std::make_unique<document::BoxFeature>();
        box->base.origin = document::OriginPlane::XY;
        box->x = 0.0;
        box->width = size;
        box->depth = size;
        box->height = size;
        w.commands_.push(std::make_unique<commands::AddFeature>(std::move(box)));
    };
    // Deja la ventana como estaba: sin sección, sin diseño y sin cambios pendientes.
    const auto resetWindow = [&] {
        if (w.sectionAction_->isChecked()) {
            w.sectionAction_->setChecked(false);
            w.toggleSection(false);
        }
        w.sectionFromView(io::ViewState{});
        w.viewDirty_ = false;
        w.commands_.markSaved();
        w.newDocument();
    };
    QTemporaryDir dir;
    check.expect(dir.isValid(), QStringLiteral("no hay carpeta temporal"));
    const std::filesystem::path file = std::filesystem::path((dir.path() + QStringLiteral("/seccion.nuf")).toStdU16String());
    addBox(40.0);
    check.waitIdle();
    check.blocking(QStringLiteral("activar la sección"), [&] { w.sectionAction_->trigger(); });
    check.blocking(QStringLiteral("añadir un corte"), [&] { w.sectionAdd_->click(); });
    check.settle(200);
    const std::vector<io::SectionCut> cuts = w.sectionCuts_;
    check.expect(cuts.size() == 2, QStringLiteral("no se llegó a dos cortes"));

    // Lo que la ventana guardaría: la sección activa con sus dos cortes.
    const io::ViewState view = w.currentView();
    check.expect(view.sectionActive && view.sections == cuts, QStringLiteral("la vista a guardar no lleva la sección"));
    io::saveDocument(file, w.document_, view);

    // Se cierra todo y se abre el archivo: la sección vuelve activa y con los mismos cortes.
    resetWindow();
    check.waitIdle();
    check.expect(!w.sectionAction_->isChecked() && viewport->sectionPlaneCount() == 0, QStringLiteral("tras cerrar quedó la sección puesta"));
    check.blocking(QStringLiteral("abrir el archivo"), [&] { w.openPath(file); });
    check.waitIdle();
    check.settle(300);
    check.expect(w.sectionAction_->isChecked(), QStringLiteral("al abrir, la sección no volvió activa"));
    check.expect(viewport->sectionPlaneCount() == 2, QStringLiteral("al abrir debía haber 2 planos (hay %1)").arg(viewport->sectionPlaneCount()));
    check.expect(w.sectionCuts_ == cuts, QStringLiteral("los cortes que volvieron no son los guardados"));
    check.expect(!w.hasUnsavedWork(), QStringLiteral("abrir el archivo lo dejó con cambios sin guardar"));

    resetWindow();
    check.waitIdle();
}

} // namespace nuf::app
