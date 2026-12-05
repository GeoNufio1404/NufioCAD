#pragma once

// GZ1: la matemática pura del arrastre del gizmo (sin Qt ni OpenCASCADE, para probarla sin ventana).
//  - rayPlaneHit: dónde corta un rayo del cursor a un plano (arrastrar en un plano, girar en pantalla);
//  - wrapAngle: la diferencia de dos ángulos envuelta a ±180° (seguir un giro de más de una vuelta);
//  - rotationMatrix: giro de un ángulo alrededor de un eje cualquiera (Rodrigues), como matriz 3×3 por filas.

#include <array>
#include <cmath>
#include <numbers>
#include <optional>

namespace nuf::render::gizmo {

using Triple = std::array<double, 3>;
using Matrix3 = std::array<double, 9>;  // por filas, como Mat3 de las herramientas

inline double dotProduct(const Triple& a, const Triple& b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

// El punto donde el rayo («from» + t·«direction») corta el plano que pasa por «planePoint» con normal «normal»; nada si el
// plano se ve casi de canto (el cociente entre el rayo y la normal baja de «minFacing») o el rayo es nulo.
inline std::optional<Triple> rayPlaneHit(const Triple& from, const Triple& direction, const Triple& planePoint,
                                         const Triple& normal, double minFacing = 0.05)
{
    const double length = std::sqrt(dotProduct(direction, direction));
    const double normalLength = std::sqrt(dotProduct(normal, normal));
    if (length < 1e-12 || normalLength < 1e-12) {
        return std::nullopt;
    }
    const double facing = dotProduct(direction, normal);
    if (std::abs(facing) / (length * normalLength) < minFacing) {
        return std::nullopt;
    }
    const Triple toPlane{planePoint[0] - from[0], planePoint[1] - from[1], planePoint[2] - from[2]};
    const double t = dotProduct(toPlane, normal) / facing;
    return Triple{from[0] + direction[0] * t, from[1] + direction[1] * t, from[2] + direction[2] * t};
}

// «delta» (rad) envuelto al intervalo [-π, π].
inline double wrapAngle(double delta)
{
    constexpr double kTwoPi = 2.0 * std::numbers::pi;
    while (delta > std::numbers::pi) {
        delta -= kTwoPi;
    }
    while (delta < -std::numbers::pi) {
        delta += kTwoPi;
    }
    return delta;
}

// Giro de «angle» (rad) alrededor del eje de dirección «axis» (no hace falta que sea unitaria) que pasa por el origen.
// Con un eje nulo devuelve la identidad.
inline Matrix3 rotationMatrix(const Triple& axis, double angle)
{
    const double length = std::sqrt(dotProduct(axis, axis));
    if (length < 1e-12) {
        return {1, 0, 0, 0, 1, 0, 0, 0, 1};
    }
    const double x = axis[0] / length, y = axis[1] / length, z = axis[2] / length;
    const double c = std::cos(angle), s = std::sin(angle), t = 1.0 - c;
    return {t * x * x + c,     t * x * y - s * z, t * x * z + s * y,
            t * x * y + s * z, t * y * y + c,     t * y * z - s * x,
            t * x * z - s * y, t * y * z + s * x, t * z * z + c};
}

} // namespace nuf::render::gizmo
