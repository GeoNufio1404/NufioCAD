#pragma once

// Pasos extra de la prueba de interfaz (--prueba-interfaz) en archivos propios.
//
// Cada paquete de mejoras añade sus pasos en un archivo nuevo «InterfaceCheck_<paquete>.cpp» (y lo lista en
// src/app/CMakeLists.txt) sin tocar InterfaceCheck.cpp. Un paso se declara con NUF_EXTRA_STEP; se registra solo, y
// InterfaceCheck::run() los ejecuta antes del paso final «Al final todo está limpio», en orden alfabético por nombre,
// con el mismo informe, la misma medición de paradas y el filtro NUF_PRUEBA_SOLO que los pasos de siempre.
//
// El cuerpo es un miembro de InterfaceCheckSteps, que es «friend» de InterfaceCheck y de MainWindow: dentro se usan
// «check.window_.tool_», «check.expect(…)», «check.settle(…)», «check.waitIdle()», «check.current_->detail»…

#include <QString>

#include <algorithm>
#include <vector>

namespace nuf::app {

class InterfaceCheck;

using ExtraStepFn = void (*)(InterfaceCheck&);

struct ExtraStep {
    QString name;
    ExtraStepFn run;
};

// La lista se crea al usarla por primera vez, así que no depende del orden de inicialización de los archivos.
inline std::vector<ExtraStep>& extraSteps()
{
    static std::vector<ExtraStep> steps;
    return steps;
}

struct ExtraStepRegistrar {
    ExtraStepRegistrar(QString name, ExtraStepFn run) { extraSteps().push_back({std::move(name), run}); }
};

// Los pasos extra en un orden fijo (por nombre), sea cual sea el orden en que se enlazaron los archivos.
inline std::vector<ExtraStep> sortedExtraSteps()
{
    std::vector<ExtraStep> steps = extraSteps();
    std::stable_sort(steps.begin(), steps.end(), [](const ExtraStep& a, const ExtraStep& b) { return a.name < b.name; });
    return steps;
}

// Con acceso a los miembros privados de InterfaceCheck y de MainWindow. Cada paso es una especialización de «body».
struct InterfaceCheckSteps {
    template <class Tag>
    static void body(InterfaceCheck& check);
};

} // namespace nuf::app

// Uso (dentro de «namespace nuf::app», en un .cpp):
//   NUF_EXTRA_STEP(MiPaso, "Nombre que sale en el informe") { check.expect(…); }
#define NUF_EXTRA_STEP(Tag, Name)                                                                             \
    struct Tag;                                                                                               \
    template <>                                                                                               \
    void InterfaceCheckSteps::body<Tag>(InterfaceCheck&);                                                     \
    namespace {                                                                                               \
    const ExtraStepRegistrar registrar_##Tag{QString::fromUtf8(Name), &InterfaceCheckSteps::body<Tag>};      \
    }                                                                                                         \
    template <>                                                                                               \
    void InterfaceCheckSteps::body<Tag>(InterfaceCheck & check)
