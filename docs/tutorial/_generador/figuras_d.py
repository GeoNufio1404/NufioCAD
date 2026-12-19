"""Figuras de los ejercicios 26 a 34 (mecanismos). Son ilustraciones, no capturas de NufioCAD."""

import math
import os

from sdf import *

IMG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "img")


def out(name):
    return os.path.join(IMG, name)


# ------------------------------------------------------------------ 26 · Gancho a presión
def e26():
    viga = extrude(poly2d([(0, 0), (2, 0), (2, 10), (3.2, 10), (3.2, 11), (2, 13), (0, 13)]), 0, 6)
    placa = box(12.1, 9.25, 3, 20, 1.5, 8)           # la cara de arriba de la placa a Y = 10: el gancho ya pasó
    render(out("e26-gancho.png"), [(viga, "verde"), (placa, "azul")], bounds=((-1, -1, -2), (24, 15, 8)),
           view=(0.15, -0.5, 1.6))


# ------------------------------------------------------------------ 27 · Caja con tapa deslizante
def e27():
    caja = box(0, 0, 10, 60, 40, 20)
    caja = cut(caja, box(3, 0, 11, 60, 34, 20), box(3, 0, 16.2, 60, 37, 2.4))
    for nombre, s in (("e27-cerrada", 0), ("e27-media", 25)):
        tapa = box(-27 + 28.5 + s, 0, 16.2, 57, 36.4, 2)
        render(out(nombre + ".png"), [(caja, "azul"), (tapa, "verde")], bounds=((-30, -20, 0), (60, 20, 20)),
               view=(0.8, -1.1, 0.8))


# ------------------------------------------------------------------ 28 · Bisagra flexible
def e28():
    izq = cut(box(-15.75, 20, 1.5, 28.5, 40, 3), box(-15.75, 20, -9.5, 29, 41, 1))   # (se deja la placa entera)
    izq = box(-15.75, 20, 1.5, 28.5, 40, 3)
    der = box(15.75, 20, 1.5, 28.5, 40, 3)
    banda = box(0, 20, 0.25, 3.2, 40, 0.5)
    render(out("e28-plana.png"), [(izq, "azul"), (der, "azul"), (banda, "verde")], bounds=((-30, 0, 0), (30, 40, 3)),
           view=(0.7, -1.1, 0.9))
    der2 = roty(der, 55, 0, 0.5)
    render(out("e28-doblada.png"), [(izq, "azul"), (der2, "azul"), (banda, "verde")], bounds=((-30, 0, 0), (30, 40, 20)),
           view=(0.7, -1.1, 0.7))


# ------------------------------------------------------------------ 29 · Bisagra con pasador cónico
def e29():
    def r_pin(z):
        return 2.5 + (3.3 - 2.5) * (z - 3.0) / 5.8

    def cono(radio_extra, z0, z1):
        return revolve(lambda r, z: np.maximum(r - (2.5 + (3.3 - 2.5) * (z - 3.0) / 5.8 + radio_extra), np.maximum(z0 - z, z - z1)))

    hoja_a = union(box(-10, 0, 2, 30, 20, 4), cono(0, 3, 8.8))
    hoja_b = cut(box(10, 0, 6.4, 30, 20, 4), cono(0.4, 4.3, 8.5))
    render(out("e29-bisagra.png"), [(hoja_a, "azul"), (hoja_b, "verde")], bounds=((-25, -10, 0), (25, 10, 9)),
           view=(0.7, -1.1, 0.9), section=(1, 0, 1))


# ------------------------------------------------------------------ 30 y 31 · Cuatro barras
def _cierra(a, b, c, d, th, cerca):
    t = math.radians(th)
    A = (a * math.cos(t), a * math.sin(t))
    dx, dy = d - A[0], -A[1]
    dist = math.hypot(dx, dy)
    l = (b * b - c * c + dist * dist) / (2 * dist)
    h = math.sqrt(max(0.0, b * b - l * l))
    m = (A[0] + l * dx / dist, A[1] + l * dy / dist)
    s1 = (m[0] - h * dy / dist, m[1] + h * dx / dist)
    s2 = (m[0] + h * dy / dist, m[1] - h * dx / dist)
    return A, (s1 if math.dist(s1, cerca) <= math.dist(s2, cerca) else s2)


def _barra(p, q, z0, z1, ancho=8):
    return extrude(slot2d(p[0], p[1], q[0], q[1], ancho / 2), z0, z1)


def _cuatro_barras(nombre, a, b, c, d, th, cerca, bounds):
    A, B = _cierra(a, b, c, d, th, cerca)
    base = box(d / 2, 10, -3, d + 40, 80, 2)
    manivela = cut(_barra((0, 0), A, 0, 6), cylinder(0, 0, -1, 7, 2.5), cylinder(A[0], A[1], -1, 7, 2.5))
    balancin = cut(_barra((d, 0), B, 0, 6), cylinder(d, 0, -1, 7, 2.5), cylinder(B[0], B[1], -1, 7, 2.5))
    acoplador = cut(_barra(A, B, 8.4, 12.4), cylinder(A[0], A[1], 8, 13, 2.5), cylinder(B[0], B[1], 8, 13, 2.5))
    pasadores = union(*[cylinder(p[0], p[1], -3, 12.4 if p in (A, B) else 6, 2.3) for p in ((0, 0), (d, 0), A, B)])
    render(out(nombre), [(base, "gris"), (manivela, "naranja"), (balancin, "azul"), (acoplador, "verde"), (pasadores, (0.8, 0.8, 0.82))],
           bounds=bounds, view=(0.6, -1.0, 1.4))


def e30():
    _cuatro_barras("e30-cuatro-barras.png", 15, 40, 30, 40, 60, (43, 30), ((-20, -10, -3), (60, 50, 13)))


def e31():
    _cuatro_barras("e31-pinza.png", 25, 20, 25, 40, 60, (40, 20), ((-20, -10, -3), (60, 50, 13)))


# ------------------------------------------------------------------ 32 · Engranajes cónicos
def _diente_conico(m, z, mate, largo):
    """Rueda cónica aproximada: el dentado recto de la cara grande, recortado por el cono hasta el vértice."""
    from figuras_c import gear2d
    rp = m * z / 2
    delta = math.atan2(z, mate)
    ap = rp / math.tan(delta)                    # el vértice, sobre el eje
    prisma = extrude(gear2d(m, z), 0, largo)
    cono = revolve(lambda r, zz: np.maximum(r - (rp + m) * (ap - zz) / ap, zz - largo))
    return inter(prisma, cono), ap


def e32():
    m = 2
    pinon, ap = _diente_conico(m, 15, 30, 9)
    corona, _ = _diente_conico(m, 30, 15, 9)
    # el piñón sobre el eje Z con la cara grande abajo; la corona sobre el eje X con la cara grande a la izquierda
    corona = roty(corona, 90, 0, 0)
    corona = move(corona, dx=-ap * 0 + 0.0, dz=0.0)
    # vértice común en (0, 0, ap): la corona se coloca para que su vértice caiga ahí
    _, ap2 = _diente_conico(m, 30, 15, 9)
    corona = move(corona, dx=-ap2, dz=ap)
    render(out("e32-conicos.png"), [(pinon, "azul"), (corona, "verde")], bounds=((-40, -20, 0), (15, 20, 35)), view=(0.9, -1.1, 0.7))


# ------------------------------------------------------------------ 33 · Muelles impresos
def e33():
    zig = union(*[box(3.6, y + 0.6, 3, 7.2, 1.2, 6) for y in (0, 3.2, 6.4, 9.6)],
                box(6.6, 2.2, 3, 1.2, 4.4, 6), box(0.6, 5.4, 3, 1.2, 4.4, 6), box(6.6, 8.6, 3, 1.2, 4.4, 6))

    def helice(x, y, z):
        r = np.hypot(x, y)
        th = np.arctan2(y, x)
        d = (z - 5.0 * th / (2 * math.pi) + 2.5) % 5.0 - 2.5
        perfil = np.maximum(np.abs(r - 5.0) - 1.0, np.abs(d) - 1.0)
        return np.maximum(perfil, np.maximum(-z, z - 30.0))

    render(out("e33-zigzag.png"), [(zig, "verde")], bounds=((0, 0, 0), (8, 11, 6)), view=(0.8, -1.1, 0.9))
    render(out("e33-helicoidal.png"), [(helice, "azul")], bounds=((-6, -6, 0), (6, 6, 30)), view=(1.0, -1.1, 0.5))


# ------------------------------------------------------------------ 34 · Rueda de Ginebra
def e34():
    r, a, rho, gap, pin_r = 14.0, 14.0 / math.sin(math.pi / 4), 11.0, 0.3, 1.5
    fondo = (a - r) - pin_r - 0.2
    h = a * math.sqrt(0.5)
    rueda = cylinder(a, 0, 0, 4, r)
    for cx, cy in ((a - h, h), (a + h, h), (a - h, -h), (a + h, -h)):
        rueda = cut(rueda, cylinder(cx, cy, -0.5, 5, rho + gap))
    largo = 16 - fondo
    rueda = cut(rueda, box(a - 16 + largo / 2, 0, 2, largo, 3.4, 5), box(a + fondo + largo / 2, 0, 2, largo, 3.4, 5),
                box(a, fondo + largo / 2, 2, 3.4, largo, 5), box(a, -16 + largo / 2, 2, 3.4, largo, 5), cylinder(a, 0, -0.5, 5, 2.5))
    disco = cut(cylinder(0, 0, 0, 4, rho), box(rho, 0, 2, 2 * rho * 0.7, 2 * rho * 0.7 * math.tan(math.radians(45)), 5))
    brazo = box((r + 2.5 - 3) / 2, 0, 6.2, r + 5.5, 5, 4)
    conductor = union(disco, brazo, cylinder(0, 0, 0, 8.4, 4), cylinder(r, 0, 0.6, 8.4, pin_r))
    render(out("e34-ginebra.png"), [(rueda, "azul"), (conductor, "verde")], bounds=((-12, -16, 0), (36, 16, 9)),
           view=(0.4, -0.9, 1.5))
