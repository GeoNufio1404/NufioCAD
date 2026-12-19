"""Figuras de los ejercicios 1 a 6."""

import math
import os

from sdf import *
from sketch2d import Sketch

IMG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "img")


def out(name):
    return os.path.join(IMG, name)


# ------------------------------------------------------------------ 01 · Placa de montaje
def e01():
    holes = [(sx * 20, sy * 10) for sx in (-1, 1) for sy in (-1, 1)]
    s = Sketch(-38, -28, 38, 28, scale=9, title="Sketch en el plano XY")
    s.region([(-30, -20), (30, -20), (30, 20), (-30, 20)], [("c", x, y, 2.5) for x, y in holes])
    s.poly([(-30, -20), (30, -20), (30, 20), (-30, 20)])
    for x, y in holes:
        s.circle(x, y, 2.5)
    s.origin()
    s.dim((-30, -20), (30, -20), 5, "60")
    s.dim((-30, -20), (-30, 20), 5, "40", side=-1)
    s.dim_diameter(20, 10, 2.5, 40, "Ø5")
    s.dim((0, 10), (20, 10), 5.5, "20", side=-1)
    s.dim((20, 0), (20, 10), 5, "10", side=1)
    s.svg(out("e01-sketch.svg"))

    prof = cut2d(rect2d(0, 0, 60, 40), *[circle2d(x, y, 2.5) for x, y in holes])
    b = ((-30, -20, 0), (30, 20, 5))
    render(out("e01-extruida.png"), [(extrude(prof, 0, 5), "azul")], bounds=b, zoom=1.35)
    prof2 = cut2d(rect2d(0, 0, 60, 40, r=5), *[circle2d(x, y, 2.5) for x, y in holes])
    render(out("e01-final.png"), [(extrude(prof2, 0, 5), "azul")], bounds=b, zoom=1.35)


# ------------------------------------------------------------------ 02 · Escuadra en L
def e02():
    pts = [(-5, -5), (35, -5), (35, 0), (0, 0), (0, 25), (-5, 25)]
    s = Sketch(-12, -12, 44, 32, scale=11, grid=5, title="Sketch en el plano XY")
    s.region(pts)
    s.poly(pts)
    s.origin()
    s.dim((-5, -5), (35, -5), 5, "40")
    s.dim((35, -5), (35, 0), 5, "5", side=1)
    s.dim((-5, -5), (-5, 25), 4, "30", side=-1)
    s.dim((-5, 25), (0, 25), 3.5, "5", side=-1)
    s.svg(out("e02-sketch.svg"))

    inner = cut2d(rect2d(1.5, 1.5, 3, 3), circle2d(3, 3, 3))          # acuerdo interior R3
    outer = cut2d(rect2d(-1, -1, 8, 8), circle2d(3, 3, 8))            # esquina exterior R8 (lo que sobra)
    L = poly2d(pts)
    prof = cut2d(union2d(L, inner), outer)
    bounds = ((-5, -5, -12.5), (35, 25, 12.5))
    V = dict(view=(1.0, 1.2, 0.8), zoom=1.3)
    body0 = extrude_plane("XY", L, -12.5, 12.5)
    render(out("e02-extruida.png"), [(body0, "azul")], bounds=bounds, **V)
    body1 = extrude_plane("XY", prof, -12.5, 12.5)
    render(out("e02-redondeos.png"), [(body1, "azul")], bounds=bounds, **V)

    def hole_base(x, y, z):          # desde el plano XZ (y = 0) hacia -Y; cabeza abocardada Ø9 x 3
        r = np.hypot(x - 20, z)
        thru = np.maximum(r - 2.5, np.maximum(-y - 7, y - 1))
        cbore = np.maximum(r - 4.5, np.maximum(-y - 3.0, y - 1))
        return np.minimum(thru, cbore)

    def hole_wall(x, y, z):          # desde el plano YZ (x = 0) hacia -X; cabeza avellanada Ø9 a 90 grados
        r = np.hypot(y - 10, z)
        t = -x
        thru = np.maximum(r - 2.5, np.maximum(-t - 1, t - 7))
        cone = np.maximum((r - (4.5 - t)) * 0.7071, np.maximum(-t - 1, t - 2))
        return np.minimum(thru, cone)

    body2 = cut(body1, hole_base, hole_wall)
    render(out("e02-final.png"), [(body2, "azul")], bounds=bounds, **V)


# ------------------------------------------------------------------ 03 · Organizador
def e03():
    s = Sketch(-50, -34, 50, 34, scale=7.5, title="Sketch en el plano XY")
    r = [(-40, -25), (40, -25), (40, 25), (-40, 25)]
    s.region(r)
    s.poly(r)
    s.origin()
    s.dim((-40, -25), (40, -25), 5, "80")
    s.dim((-40, -25), (-40, 25), 5, "50", side=-1)
    s.svg(out("e03-sketch.svg"))

    b = ((-40, -25, 0), (40, 25, 30))
    outer = extrude(rect2d(0, 0, 80, 50), 0, 30)
    render(out("e03-bloque.png"), [(outer, "azul")], bounds=b, zoom=1.2)
    rounded = extrude(rect2d(0, 0, 80, 50, r=6), 0, 30)
    render(out("e03-redondeo.png"), [(rounded, "azul")], bounds=b, zoom=1.2)
    cavity = extrude(rect2d(0, 0, 76, 46, r=4), 2, 31)
    box_ = cut(rounded, cavity)
    render(out("e03-vaciado.png"), [(box_, "azul")], bounds=b, zoom=1.2)
    dividers = [box(x, 0, 13, 2, 47, 22) for x in (-13, 13)]
    final = union(box_, *dividers)
    render(out("e03-final.png"), [(final, "azul")], bounds=b, zoom=1.2)


# ------------------------------------------------------------------ 04 · Pomo (revolución)
def e04():
    pts = [(0, 0), (16, 0), (16, 4), (8, 4), (8, 14), (15, 14), (15, 24), (0, 24)]
    s = Sketch(-4, -4, 28, 30, scale=13, grid=5, title="Sketch en el plano XZ  (x = radio, y = altura)")
    s.region(pts)
    s.poly(pts)
    s.line((0, -3), (0, 29), "#e08a8a", 1.6, "7 4")
    s.label((0.2, 28.3), "eje de giro (Z)", 11, "#c06060", "start", "500")
    s.origin()
    s.dim((0, 0), (16, 0), 4, "16", side=1)
    s.dim((8, 4), (8, 14), 3.5, "10", side=-1)
    s.dim((16, 0), (16, 4), 4, "4", side=1)
    s.dim((0, 4), (8, 4), 3, "8", side=1)
    s.dim((15, 14), (15, 24), 3.5, "10", side=1)
    s.dim((0, 24), (15, 24), 3, "15", side=-1)
    s.svg(out("e04-sketch.svg"))

    def knob(r=0.0, hole=False):
        prof = union2d(rect2d(0, 2, 32, 4, r=min(r, 1.9)), rect2d(0, 9, 16, 10), rect2d(0, 19, 30, 10, r=r))
        body = revolve(lambda rr, z: prof(rr, z))
        if hole:
            body = cut(body, cylinder(0, 0, -1, 10, 2))
        return body

    b = ((-16, -16, 0), (16, 16, 24))
    render(out("e04-revolucion.png"), [(knob(0.0), "azul")], bounds=b, zoom=1.2)
    render(out("e04-final.png"), [(knob(3.0, True), "azul")], bounds=b, zoom=1.2)
    render(out("e04-seccion.png"), [(knob(3.0, True), "azul")], bounds=b, zoom=1.2, section=(1, 0.0, 1))


# ------------------------------------------------------------------ 05 · Soporte de celular
def _obb(p0, n, u, a, b, c, hy, r=5.0):
    """Caja orientada: de p0, a a lo largo de n (espesor), b a lo largo de u (largo) y ±hy en Y."""

    def f(x, y, z):
        px, pz = x - p0[0], z - p0[1]
        la = px * n[0] + pz * n[1]
        lb = px * u[0] + pz * u[1]
        qa = np.abs(la - a / 2) - a / 2 + r
        qb = np.abs(lb - b / 2) - b / 2 + r
        qc = np.abs(y) - hy + r
        return (np.sqrt(np.maximum(qa, 0) ** 2 + np.maximum(qb, 0) ** 2 + np.maximum(qc, 0) ** 2)
                + np.minimum(np.maximum(qa, np.maximum(qb, qc)), 0) - r)

    return f


def e05():
    ca = math.cos(math.radians(70))
    sa = math.sin(math.radians(70))
    P = [(0, 0), (80, 0), (80, 8), (37, 8), (37 + 55 * ca, 8 + 55 * sa), (28 + 55 * ca, 8 + 55 * sa), (28, 8), (8, 8),
         (8, 20), (0, 20)]
    s = Sketch(-8, -8, 94, 72, scale=8.2, grid=10, title="Sketch en el plano XZ  (x = hacia delante, y = arriba)")
    s.region(P)
    s.poly(P)
    s.origin()
    s.dim((0, 0), (80, 0), 5, "80")
    s.dim((80, 0), (80, 8), 4, "8", side=1)
    s.dim((80, 8), (37, 8), 4, "43", side=-1)
    s.dim((37, 8), P[4], 5, "55", side=1)
    s.dim(P[5], P[4], 5, "9", side=1)
    s.dim((8, 8), (28, 8), 3.5, "20", side=-1)
    s.dim((0, 0), (0, 20), 4, "20", side=-1)
    s.dim((8, 8), (8, 20), 4, "12", side=1)
    s.dim_angle((37, 8), 0, 70, 12, "70°")
    s.svg(out("e05-sketch.svg"))

    prof = poly2d(P)
    stand = extrude_plane("XZ", prof, -35, 35, rtop=2.0, rbot=2.0)
    slot = box(18, 0, 4, 14, 20, 12)
    stand_cut = cut(stand, slot)
    b = ((0, -35, 0), (80, 35, 68))
    render(out("e05-extruida.png"), [(extrude_plane("XZ", prof, -35, 35), "azul")], bounds=b, zoom=1.15)
    n = (-sa, ca)
    u = (ca, sa)
    phone = _obb((28, 8), n, u, 9, 115, 0, 36, r=5.0)
    gris = (0.22, 0.24, 0.29)
    bb = ((0, -35, 0), (80, 35, 120))
    render(out("e05-final.png"), [(stand_cut, "azul"), (phone, gris)], bounds=bb, zoom=0.95, view=(-1.0, -1.1, 0.55))
    render(out("e05-sin-telefono.png"), [(stand_cut, "azul")], bounds=((0, -35, 0), (80, 35, 68)), zoom=1.2, view=(1.0, -1.1, 0.8))
    render(out("e05-lateral.png"), [(stand_cut, "azul"), (phone, gris)], bounds=bb, zoom=1.2,
           view=(0.0, -1.0, 0.0001), ground=False)


# ------------------------------------------------------------------ 06 · Clip para cables
def e06():
    # antes de recortar
    s = Sketch(-18, -16, 18, 14, scale=15, grid=5, title="Sketch en el plano XY: antes de Recortar")
    s.circle(0, 0, 7)
    s.circle(0, 0, 3.5)
    s.poly([(-12, -8.5), (12, -8.5), (12, -5.5), (-12, -5.5)])
    s.origin()
    s.dim_diameter(0, 0, 7, 50, "Ø14")
    s.dim_diameter(0, 0, 3.5, 130, "Ø7")
    s.dim((-12, -8.5), (12, -8.5), 3.5, "24")
    s.dim((12, -8.5), (12, -5.5), 3, "3", side=1)
    s.svg(out("e06-antes.svg"))

    # después
    s = Sketch(-18, -16, 18, 14, scale=15, grid=5, title="Sketch en el plano XY: después de Recortar")
    ring = union2d(circle2d(0, 0, 7), rect2d(0, -7, 24, 3))
    prof2 = cut2d(ring, circle2d(0, 0, 3.5))
    # contorno aproximado para dibujar la región
    import numpy as _np
    xs = _np.linspace(-18, 18, 400)
    ys = _np.linspace(-16, 14, 340)
    X, Y = _np.meshgrid(xs, ys)
    inside = prof2(X, Y) < 0
    for j in range(0, len(ys)):
        row = inside[j]
        run = None
        for i, v in enumerate(list(row) + [False]):
            if v and run is None:
                run = i
            if not v and run is not None:
                s.body.append(f'<rect x="{s.X(xs[run]):.1f}" y="{s.Y(ys[j]) - 0.5:.1f}" width="{s.X(xs[i - 1]) - s.X(xs[run]) + 1:.1f}" height="1.8" fill="{"#cfe0f5"}"/>')
                run = None
    # contorno: arcos y líneas a mano
    a = math.degrees(math.asin(2.5 / 7))
    ai = math.degrees(math.asin(2.5 / 3.5))
    cut_angle = math.degrees(math.atan2(-5.5, -math.sqrt(49 - 5.5 ** 2))) % 360   # donde la brida corta al círculo
    s.arc(0, 0, 7, 540 - cut_angle, cut_angle + 360)
    s.circle(0, 0, 3.5)
    s.poly([(-4.33, -5.5), (-12, -5.5), (-12, -8.5), (12, -8.5), (12, -5.5), (4.33, -5.5)], closed=False)
    s.origin()
    s.dim((-12, -8.5), (12, -8.5), 3.5, "24")
    s.svg(out("e06-despues.svg"))

    prof3 = cut2d(union2d(circle2d(0, 0, 7), rect2d(0, -7, 24, 3)), circle2d(0, 0, 3.5))
    clip0 = extrude(prof3, 0, 10)
    b = ((-12, -9, 0), (12, 7, 10))
    render(out("e06-extruida.png"), [(clip0, "azul")], bounds=b, zoom=1.25)
    clip1 = cut(clip0, box(0, 5, 5, 5, 8, 12))
    holes = [lambda x, y, z, sx=sx: np.maximum(np.hypot(x - sx * 8.5, z - 5) - 1.75, np.maximum(-y - 10, y + 4)) for sx in (-1, 1)]
    clip2 = cut(clip1, *holes)
    render(out("e06-final.png"), [(clip2, "azul")], bounds=b, zoom=1.25)
    cable = cylinder(0, 0, -3, 13, 3.0)
    render(out("e06-con-cable.png"), [(clip2, "azul"), (cable, (0.2, 0.2, 0.22))], bounds=b, zoom=1.25)
