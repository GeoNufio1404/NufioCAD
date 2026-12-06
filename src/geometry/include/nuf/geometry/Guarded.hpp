#pragma once

#include <exception>
#include <utility>

namespace nuf::geometry {

// Ejecuta «fn(context)» y devuelve false si dentro hubo un fallo de memoria de OpenCASCADE (violación de acceso, división
// entera por cero…) en vez de cerrar el programa. Algunas operaciones de OCCT (p. ej. el chaflán en ciertas esquinas,
// ChFi3d_Builder::PerformOneCorner) leen un puntero nulo con entradas que no saben resolver: así salen como un error normal.
// «fn» no debe dejar escapar excepciones de C++ (usa guarded(), que las guarda y las relanza fuera).
// Tras un fallo, el estado de los objetos de OCCT que se usaban dentro no es fiable: no los reutilices ni los destruyas.
bool runGuarded(void (*fn)(void*), void* context);

// Ejecuta «work()» protegido: las excepciones de C++ salen tal cual; un fallo de memoria devuelve false.
template <typename Work>
bool guarded(Work&& work)
{
    struct GuardedCall {  // (no «Box»: GCC avisa de que tapa el Box global de X11)
        Work* work;
        std::exception_ptr error;
    } box{&work, nullptr};
    const bool ok = runGuarded(
        [](void* raw) {
            auto* b = static_cast<GuardedCall*>(raw);
            try {
                (*b->work)();
            } catch (...) {
                b->error = std::current_exception();
            }
        },
        &box);
    if (box.error) {
        std::rethrow_exception(box.error);
    }
    return ok;
}

} // namespace nuf::geometry
