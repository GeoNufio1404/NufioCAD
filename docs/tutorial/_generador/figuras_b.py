"""Figuras de los ejercicios 7 a 12."""

import math
import os

from sdf import *
from sketch2d import Sketch, BLUE, CONS

IMG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "img")


def out(name):
    return os.path.join(IMG, name)


def hole_z(x, y, d, z0, z1):
    return cylinder(x, y, z0, z1, d / 2)


# ------------------------------------------------------------------ 07 · Brida parametrizada
def e07():
    s = Sketch(-48, -48, 48, 48, scale=7.5, grid=10, title="Sketch en el plano XY")
    s.fill_sdf(cut2d(circle2d(0, 0, 40), circle2d(0, 0, 15)))
    s.circle(0, 0, 40)
    s.circle(0, 0, 15)
    s.circle(0, 0, 30, CONS, 1.4, fill="none", dash="7 4")
    s.origin()
    s.dim_diameter(0, 0, 40, 40, "Ø80  (D)")
    s.dim_diameter(0, 0, 15, 135, "Ø30  (d)")
    s.svg(out("e07-sketch.svg"))

    bounds = ((-40, -40, 0), (40, 40, 14))
    ring = extrude(cut2d(circle2d(0, 0, 40), circle2d(0, 0, 15)), 0, 8)
    render(out("e07-disco.png"), [(ring, "azul")], bounds=bounds, zoom=1.25)
    hub = extrude(cut2d(circle2d(0, 0, 22), circle2d(0, 0, 15)), 8, 14)
    base = union(ring, hub)
    render(out("e07-cubo.png"), [(base, "azul")], bounds=bounds, zoom=1.25)

    def flange(D=80.0, n=6):
        R = D / 2
        ring = extrude(cut2d(circle2d(0, 0, R), circle2d(0, 0, 15)), 0, 8)
        body = union(ring, hub)
        holes = [hole_z(30 * math.cos(2 * math.pi * i / n), 30 * math.sin(2 * math.pi * i / n), 6.5, -1, 9) for i in range(n)]
        return cut(body, *holes)

    render(out("e07-final.png"), [(flange(), "azul")], bounds=bounds, zoom=1.25)
    big = ((-50, -50, 0), (50, 50, 14))
    render(out("e07-variante.png"), [(flange(100.0, 8), "azul")], bounds=big, zoom=1.25)


# ------------------------------------------------------------------ 08 · Abrazadera de tubo (dos mitades)
def e08():
    half2d = cut2d(rect2d(0, -10, 60, 20), circle2d(0, 0, 12.5))
    s = Sketch(-38, -28, 38, 12, scale=10, grid=10, title="Sketch en el plano XY (después de Recortar)")
    s.fill_sdf(half2d)
    s.line((-30, -20), (30, -20))
    s.line((-30, -20), (-30, 0))
    s.line((30, -20), (30, 0))
    s.line((-30, 0), (-12.5, 0))
    s.line((12.5, 0), (30, 0))
    s.arc(0, 0, 12.5, 180, 360)
    s.origin()
    s.dim((-30, -20), (30, -20), 5, "60")
    s.dim((30, -20), (30, 0), 5, "20", side=1)
    s.dim_diameter(0, 0, 12.5, 235, "Ø25  (tubo)")
    s.svg(out("e08-sketch.svg"))

    L = 15
    half = extrude(half2d, 0, L)
    holes = [lambda x, y, z, sx=sx: np.maximum(np.hypot(x - sx * 22, z - L / 2) - 2.2, np.maximum(-y - 25, y - 1)) for sx in (-1, 1)]
    half_h = cut(half, *holes)
    render(out("e08-mitad.png"), [(half, "azul")], bounds=((-30, -20, 0), (30, 20, L)), zoom=1.2)
    top = mirror_y(half_h)
    tube = cylinder(0, 0, -6, L + 6, 12.5)
    bb = ((-30, -20, 0), (30, 20, L))
    render(out("e08-final.png"), [(half_h, "azul"), (top, "verde"), (tube, (0.62, 0.64, 0.68))], bounds=bb, zoom=1.2,
           view=(1.0, -1.15, 0.7))
    top_up = move(top, 0, 26, 0)
    render(out("e08-abierta.png"), [(half_h, "azul"), (top_up, "verde"), (tube, (0.62, 0.64, 0.68))],
           bounds=((-30, -20, 0), (30, 46, L)), zoom=1.15, view=(1.0, -1.15, 0.8))


# ------------------------------------------------------------------ 09 · Gancho con barrido
def _seg(a, b, r):
    a = np.array(a, float)
    b = np.array(b, float)
    ab = b - a

    def f(x, y, z):
        px, py, pz = x - a[0], y - a[1], z - a[2]
        h = np.clip((px * ab[0] + py * ab[1] + pz * ab[2]) / (ab @ ab), 0, 1)
        return np.sqrt((px - ab[0] * h) ** 2 + (py - ab[1] * h) ** 2 + (pz - ab[2] * h) ** 2) - r

    return f


def e09():
    s = Sketch(-6, -6, 46, 28, scale=13, grid=10, title="Sketch A (trayectoria) en el plano XZ")
    s.line((0, 0), (30, 0), "#1f5fa8", 2.6)
    s.arc(30, 10, 10, -90, 90, "#1f5fa8", 2.6)
    s.line((30, 20), (20, 20), "#1f5fa8", 2.6)
    for p in ((0, 0), (30, 0), (30, 20), (20, 20)):
        s.point(p)
    s.point((30, 10), CONS, 3)
    s.origin()
    s.dim((0, 0), (30, 0), 4, "30")
    s.dim((30, 20), (20, 20), 3, "10", side=-1)
    s.dim_radius(30, 10, 10, 20, "R10")
    s.svg(out("e09-trayectoria.svg"))

    s = Sketch(-8, -8, 8, 8, scale=24, grid=2, title="Sketch B (perfil) en el plano YZ")
    s.fill_sdf(circle2d(0, 0, 4))
    s.circle(0, 0, 4)
    s.origin()
    s.dim_diameter(0, 0, 4, 45, "Ø8")
    s.svg(out("e09-perfil.svg"))

    r = 4.0
    tube = union(_seg((0, 0, 0), (30, 0, 0), r),
                 lambda x, y, z: np.where(x >= 30, np.hypot(np.hypot(x - 30, z - 10) - 10, y) - r, 1e9),
                 _seg((30, 0, 20), (20, 0, 20), r),
                 sphere(20, 0, 20, r))
    bounds = ((-4, -17, 0), (42, 17, 24))
    render(out("e09-barrido.png"), [(tube, "azul")], bounds=bounds, zoom=1.2, view=(1.0, -1.2, 0.5))
    plate = extrude_plane("YZ", circle2d(0, 0, 17), -4, 4, rtop=0.6, rbot=0.6)

    def csk(zc):
        def f(x, y, z):
            rr = np.hypot(y, z - zc)
            t = 4 - x  # profundidad desde la cara frontal (x = 4)
            thru = np.maximum(rr - 2, np.maximum(-t - 1, t - 9))
            cone = np.maximum((rr - (4.0 - t)) * 0.7071, np.maximum(-t - 1, t - 2))
            return np.minimum(thru, cone)

        return f

    hook = cut(union(plate, tube), csk(10), csk(-10))
    render(out("e09-final.png"), [(hook, "azul")], bounds=bounds, zoom=1.2, view=(1.0, -1.2, 0.5))


# ------------------------------------------------------------------ 10 · Jarrón (loft) con vaciado
def _R(z):
    # parábola por (0, 18), (30, 26), (70, 14): base Ø36, barriga Ø52 y cuello Ø28
    z0, z1, z2 = 0.0, 30.0, 70.0
    r0, r1, r2 = 18.0, 26.0, 14.0
    return (r0 * (z - z1) * (z - z2) / ((z0 - z1) * (z0 - z2)) + r1 * (z - z0) * (z - z2) / ((z1 - z0) * (z1 - z2))
            + r2 * (z - z0) * (z - z1) / ((z2 - z0) * (z2 - z1)))


def e10():
    b = ((-26, -26, 0), (26, 26, 70))
    # los tres perfiles en sus planos
    discs = [(cylinder(0, 0, z - 0.4, z + 0.4, r), "azul") for z, r in ((0.4, 18), (30, 26), (69.6, 14))]
    render(out("e10-perfiles.png"), discs, bounds=b, zoom=1.0, view=(1.0, -1.3, 0.55))

    def loft(smooth=True):
        def f(x, y, z):
            rr = np.hypot(x, y)
            if smooth:
                R = _R(z)
            else:
                R = np.where(z < 30, 18 + (26 - 18) * z / 30, 26 + (14 - 26) * (z - 30) / 40)
            return np.maximum(0.8 * (rr - R), np.maximum(-z, z - 70))

        return f

    render(out("e10-loft.png"), [(loft(True), "azul")], bounds=b, zoom=1.0, view=(1.0, -1.3, 0.55))
    render(out("e10-recto.png"), [(loft(False), "azul")], bounds=b, zoom=1.0, view=(1.0, -1.3, 0.55))
    inner = lambda x, y, z: np.maximum(0.8 * (np.hypot(x, y) - (_R(z) - 2)), 2 - z)
    vase = cut(loft(True), inner)
    render(out("e10-final.png"), [(vase, "azul")], bounds=b, zoom=1.0, view=(1.0, -1.3, 0.55))
    render(out("e10-seccion.png"), [(vase, "azul")], bounds=b, zoom=1.0, view=(0.6, -1.3, 0.55), section=(1, 0.0, 1))


# ------------------------------------------------------------------ 11 · Tornillo y tuerca
PITCH = 1.25
RMAJ = 4.0
DEPTH = 0.8


def _thread_r(x, y, z):
    th = np.arctan2(y, x)
    phase = 2 * math.pi * z / PITCH - th
    return RMAJ - DEPTH * (0.5 - 0.5 * np.cos(phase))


def _hex(circum_r=7.5):
    return poly2d([(circum_r * math.cos(math.radians(a)), circum_r * math.sin(math.radians(a))) for a in range(0, 360, 60)])


def e11():
    s = Sketch(-12, -12, 12, 12, scale=26, grid=5, title="Sketch en el plano XY")
    hexp = [(7.5 * math.cos(math.radians(a)), 7.5 * math.sin(math.radians(a))) for a in range(0, 360, 60)]
    s.region(hexp, [("c", 0, 0, 3.25)])
    s.poly(hexp)
    s.circle(0, 0, 3.25)
    s.circle(0, 0, 6.5, CONS, 1.4, dash="7 4")
    s.origin()
    s.dim((-6.5, -6.5), (6.5, -6.5), 3.5, "13 (entre caras)", side=1)
    s.dim_diameter(0, 0, 3.25, 70, "Ø6.5")
    s.svg(out("e11-sketch.svg"))

    rod = lambda x, y, z: np.maximum(0.55 * (np.hypot(x, y) - _thread_r(x, y, z)),
                                     np.maximum(-z, z - 25))
    head = extrude(_hex(), 25, 30.3)
    bolt = union(rod, head)
    bb = ((-8, -8, 0), (8, 8, 30.3))
    render(out("e11-tornillo.png"), [(bolt, "azul")], bounds=bb, zoom=1.0, view=(1.0, -1.15, 0.6), supersample=2.0)

    def nut(z0):
        body = extrude(_hex(), z0, z0 + 6.5)
        bore = lambda x, y, z: 0.55 * (np.hypot(x, y) - (_thread_r(x, y, z) + 0.2))
        return cut(body, bore)

    nb = ((-8, -8, 0), (8, 8, 6.5))
    render(out("e11-tuerca.png"), [(nut(0), "naranja")], bounds=nb, zoom=1.0, view=(1.0, -1.15, 0.9), section=(1, 0.0, 1),
           supersample=2.0)
    ab = ((-8, -8, 0), (8, 8, 30.3))
    render(out("e11-montaje.png"), [(bolt, "azul"), (nut(10), "naranja")], bounds=ab, zoom=1.0, view=(1.0, -1.15, 0.6),
           section=(1, 0.0, 1), supersample=2.0)


# ------------------------------------------------------------------ 12 · Caja con tapa para electrónica
def e12():
    box_out = box(0, 0, 20, 100, 60, 40, r=3)
    cav = box(0, 0, 2 + 20, 96, 56, 40, r=0.0)
    base = cut(box_out, cav)
    posts = [cylinder(sx * 44.5, sy * 24.5, 2, 40, 4) for sx in (-1, 1) for sy in (-1, 1)]
    post_holes = [cylinder(sx * 44.5, sy * 24.5, 30, 41, 1.25) for sx in (-1, 1) for sy in (-1, 1)]
    slots = [box(0, sy * 29, 20 + k * 5, 30, 6, 2) for sy in (-1, 1) for k in (-1, 0, 1)]
    box1 = cut(union(base, *posts), *post_holes, *slots)
    lid = box(110, 0, 1, 100, 60, 2, r=3)
    lid_holes = [cylinder(110 + sx * 44.5, sy * 24.5, -1, 3, 1.7) for sx in (-1, 1) for sy in (-1, 1)]
    lid1 = cut(lid, *lid_holes)
    bb = ((-50, -30, 0), (160, 30, 40))
    render(out("e12-base.png"), [(box1, "azul"), (lid1, "naranja")], bounds=bb, zoom=1.3, view=(0.5, -1.2, 1.0))
    usb = box(49, 0, 14, 6, 12, 6)
    box2 = cut(box1, usb)
    render(out("e12-final.png"), [(box2, "azul"), (lid1, "naranja")], bounds=bb, zoom=1.3, view=(0.5, -1.2, 1.0))
    # cerrada (tapa sobre la caja)
    lid_closed = move(lid1, -110, 0, 40)
    render(out("e12-cerrada.png"), [(box2, "azul"), (lid_closed, "naranja")], bounds=((-50, -30, 0), (50, 30, 42)), zoom=1.1,
           view=(1.0, -1.2, 0.8))
