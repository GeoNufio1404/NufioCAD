#pragma once

// Parámetro de las curvas del sketch y puntos de contacto exactos entre dos
// curvas cualesquiera (rectas, arcos, círculos, elipses y splines).
//
// La polilínea de una curva (polyline() en Sketch.hpp) es la curva muestreada
// en «segments» tramos iguales del parámetro, de «from» a «to»: el punto i de
// la polilínea es evaluate(g, from + (to - from) · i / segments). Así una
// posición en la polilínea (índice del tramo + fracción) se traduce sin
// pérdida al parámetro de la curva y viceversa.

#include <nuf/sketch/Sketch.hpp>

#include <vector>

namespace nuf::sketch::detail {

struct Sampling {
    double from = 0.0;
    double to = 1.0;
    int segments = 1;
};

// Muestreo de la polilínea de la curva (segments = 0 si no es una curva).
Sampling sampling(const Geometry& geometry);

// Punto de la curva en el parámetro t (ángulo en círculos y arcos, ángulo
// paramétrico en elipses, u ∈ [0, 1] en splines y rectas).
Vec2 evaluate(const Geometry& geometry, double t);

// Primera y segunda derivada de la curva en el parámetro t (exactas en
// rectas, arcos y elipses; por diferencias en splines). Dan la dirección con
// la que un tramo sale de un vértice y, si dos tramos salen tangentes, cuál
// gira más hacia la izquierda (su curvatura).
struct Derivatives {
    Vec2 first;
    Vec2 second;
};
Derivatives derivatives(const Geometry& geometry, double t);

// Curvatura con signo (positiva = gira a la izquierda) en el sentido del
// parámetro; 0 si la derivada se anula.
double curvature(const Derivatives& d);

// ½ ∫ (x dy − y dx) a lo largo de la curva de t0 a t1, en «pieces» trozos
// (Gauss-Legendre de 5 puntos en cada uno). La suma a lo largo de un contorno
// cerrado es su área con signo exacta: la del polígono de las polilíneas
// falla en regiones más finas que la flecha de los tramos (hasta 6e-3 en un
// círculo de radio 10), donde salía con el signo cambiado.
double areaIntegral(const Geometry& geometry, double t0, double t1, int pieces);

// Punto donde dos curvas se cruzan o se tocan. «onFirst» está sobre la
// primera curva y «onSecond» sobre la segunda (en un cruce son el mismo punto
// salvo el redondeo; en un contacto casi tangente, los puntos más cercanos de
// cada una). «first» y «second» son las posiciones en sus polilíneas.
struct Contact {
    Vec2 onFirst;
    Vec2 onSecond;
    double first = 0.0;
    double second = 0.0;
};

// Política de tolerancia (ver Profiles.cpp): dos curvas tienen un punto común
// donde la distancia entre ellas es ≤ «tolerance», tanto si se cruzan como si
// solo se tocan (tangencia exacta o casi exacta). Dos puntos comunes entre los
// que las curvas no se separan más de «tolerance» son el mismo contacto (la
// región entre ellas sería más fina que la tolerancia); el punto de ese
// contacto es donde las dos van paralelas (en un solape mínimo, el centro del
// solape), así los tramos salen de él tangentes, como en una tangencia
// exacta, y no como si se cruzaran. Los puntos se afinan
// sobre las curvas exactas (no sobre las polilíneas), así que los tramos que
// salen de ellos empiezan y acaban sobre la curva.
// Dos curvas encimadas a lo largo de un tramo (sin ser una copia de la otra)
// no tienen un punto común definido en ese tramo; la búsqueda tiene un tope de
// trabajo por pareja para no congelarse ahí.
std::vector<Contact> contacts(const Geometry& first, const Geometry& second, double tolerance);

// ¿Está toda la curva «inner» a menos de «tolerance» de «outer»? (una curva
// duplicada, o redibujada encima de otra: no añade nada a las regiones).
bool liesOn(const Geometry& inner, const Geometry& outer, double tolerance);

} // namespace nuf::sketch::detail
