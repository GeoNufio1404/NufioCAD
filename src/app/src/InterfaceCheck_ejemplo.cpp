// Ejemplo de un archivo de pasos extra de la prueba de interfaz (ver InterfaceCheckExtras.hpp). Aquí vive el paso
// «Coste de dibujar la vista vacía», que antes estaba en InterfaceCheck.cpp.

#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"

#include <nuf/render/Viewport.hpp>

#include <QCoreApplication>
#include <QElapsedTimer>

namespace nuf::app {

// Lo que cuesta dibujar un cuadro de la vista vacía (el coste de base de la vista, sin pieza ni herramienta).
NUF_EXTRA_STEP(EmptyViewCost, "Coste de dibujar la vista vacía")
{
    check.waitIdle();
    long total = 0;
    constexpr int kFrames = 30;
    for (int i = 0; i < kFrames; ++i) {
        QElapsedTimer frame;
        frame.start();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        check.window_.viewport_->update();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        total += frame.elapsed();
    }
    if (check.current_ != nullptr) {
        check.current_->detail += QStringLiteral(" cuadro de la vista vacía: %1 ms").arg(total / kFrames);
    }
}

} // namespace nuf::app
