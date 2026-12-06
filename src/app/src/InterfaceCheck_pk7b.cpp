// Paso extra de la prueba de interfaz del paquete PK7b (ver InterfaceCheckExtras.hpp): copiar cuerpos en un diseño y
// pegarlos en otro por el portapapeles del sistema (A7). Copia con Ctrl+C (copyBodies), abre un diseño nuevo como lo hace
// Archivo › Nuevo (newDocument) y pega con Ctrl+V (pasteBodies).

#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"
#include "ModelPanels.hpp"

#include <nuf/commands/FeatureCommands.hpp>
#include <nuf/commands/SetBodyInfo.hpp>

#include <QApplication>
#include <QClipboard>
#include <QMimeData>
#include <QStatusBar>
#include <QTreeWidgetItemIterator>

#include <cmath>

namespace nuf::app {

NUF_EXTRA_STEP(CopyPasteBodies, "Copiar y pegar cuerpos entre diseños: copiar, diseño nuevo, pegar, deshacer")
{
    MainWindow& w = check.window_;
    check.undoAll();
    auto box = std::make_unique<document::BoxFeature>();
    box->base.origin = document::OriginPlane::XY;
    box->width = 20.0;
    box->depth = 15.0;
    box->height = 7.0;
    w.commands_.push(std::make_unique<commands::AddFeature>(std::move(box)));
    check.waitIdle();
    if (w.document_.result().bodies.size() != 1) {
        check.expect(false, QStringLiteral("no hay un cuerpo para copiar"));
        return;
    }
    const std::string key = w.document_.result().bodies[0].key;
    const double volume = w.document_.result().bodies[0].shape.volume();
    std::map<std::string, document::BodyInfo> info = w.document_.bodyInfo();
    info[key].name = "Pieza copiada";
    info[key].color = "#cc3300";
    w.commands_.push(std::make_unique<commands::SetBodyInfo>(info));
    check.waitIdle();

    // Elegir el cuerpo en el navegador (como un clic) y copiar.
    bool selected = false;
    for (QTreeWidgetItemIterator it(w.navigator_); *it != nullptr; ++it) {
        if ((*it)->data(0, Qt::UserRole).toInt() == 2 && (*it)->data(0, Qt::UserRole + 1).toString().toStdString() == key) {
            w.navigator_->clearSelection();
            (*it)->setSelected(true);
            selected = true;
            break;
        }
    }
    check.expect(selected, QStringLiteral("no se encontró el cuerpo en el navegador"));
    QApplication::clipboard()->clear();
    w.copyBodies();
    check.waitIdle();
    const QMimeData* mime = QApplication::clipboard()->mimeData();
    check.expect(mime != nullptr && mime->hasFormat(QStringLiteral("application/x-nufiocad-cuerpos")),
                 QStringLiteral("Ctrl+C no dejó los cuerpos en el portapapeles del sistema"));

    // Diseño nuevo (como Archivo › Nuevo): sin cuerpos y con otra sesión del diseño.
    w.commands_.markSaved();
    w.setViewDirty(false);  // los pasos anteriores pueden dejar cambios de vista (cuerpos ocultos, sección…): sin esto, Nuevo pregunta si guardar
    w.newDocument();
    check.waitIdle();
    check.expect(w.document_.result().bodies.empty(), QStringLiteral("el diseño nuevo no está vacío"));
    w.pasteBodies();
    check.waitIdle();
    check.expect(w.document_.result().bodies.size() == 1, QStringLiteral("Ctrl+V no pegó el cuerpo en el diseño nuevo"));
    if (w.document_.result().bodies.size() == 1) {
        const document::Body& pasted = w.document_.result().bodies[0];
        check.expect(std::abs(pasted.shape.volume() - volume) < volume * 1e-6,
                     QStringLiteral("el cuerpo pegado no tiene el mismo volumen (%1 en vez de %2)").arg(pasted.shape.volume()).arg(volume));
        check.expect(pasted.name == "Pieza copiada", QStringLiteral("el cuerpo pegado no conserva el nombre"));
        const auto found = w.document_.bodyInfo().find(pasted.key);
        check.expect(found != w.document_.bodyInfo().end() && found->second.color == "#cc3300",
                     QStringLiteral("el cuerpo pegado no conserva el color"));
    }
    const std::size_t pastedFeatures = w.document_.featureCount();
    // Un solo paso de deshacer lo quita, y rehacer lo devuelve.
    w.commands_.undo();
    check.waitIdle();
    check.expect(w.document_.result().bodies.empty() && w.document_.featureCount() == 0, QStringLiteral("un deshacer no quitó lo pegado"));
    w.commands_.redo();
    check.waitIdle();
    check.expect(w.document_.result().bodies.size() == 1 && w.document_.featureCount() == pastedFeatures,
                 QStringLiteral("rehacer no devolvió lo pegado"));
    check.undoAll();

    // Datos ajenos o rotos: no pasa nada y avisa.
    QApplication::clipboard()->setText(QStringLiteral("hola"));
    w.pasteBodies();
    check.waitIdle();
    check.expect(w.document_.featureCount() == 0 && w.statusBar()->currentMessage().contains(QStringLiteral("no trae cuerpos")),
                 QStringLiteral("pegar texto ajeno cambió el diseño o no avisó"));
    auto* broken = new QMimeData;
    broken->setData(QStringLiteral("application/x-nufiocad-cuerpos"), QByteArray("NUFCUERPOS1\nbasura"));
    QApplication::clipboard()->setMimeData(broken);
    w.pasteBodies();
    check.waitIdle();
    check.expect(w.document_.featureCount() == 0, QStringLiteral("pegar datos rotos cambió el diseño"));
    QApplication::clipboard()->clear();
}

} // namespace nuf::app
