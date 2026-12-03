#include <nuf/geometry/Guarded.hpp>

#ifdef _WIN32
#include <windows.h>
#endif

namespace nuf::geometry {

#ifdef _WIN32

namespace {

// Solo los fallos de hardware que deja OCCT con entradas raras; las excepciones de C++ (0xE06D7363) siguen su camino.
int pick(unsigned long code)
{
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_IN_PAGE_ERROR:
        return EXCEPTION_EXECUTE_HANDLER;
    default:
        return EXCEPTION_CONTINUE_SEARCH;
    }
}

} // namespace

// Sin objetos con destructor en esta función: es lo que permite __try con /EHsc.
bool runGuarded(void (*fn)(void*), void* context)
{
    __try {
        fn(context);
        return true;
    } __except (pick(GetExceptionCode())) {
        return false;
    }
}

#else

bool runGuarded(void (*fn)(void*), void* context)
{
    fn(context);
    return true;
}

#endif

} // namespace nuf::geometry
