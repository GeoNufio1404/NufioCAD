"""Figuras de los ejercicios 13 a 25 (mecanismos). Son ilustraciones, no capturas de NufioCAD."""

import math
import os

from sdf import *
from sketch2d import Sketch, BLUE, CONS

IMG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "img")
GRIS = (0.62, 0.64, 0.68)


def out(name):
    return os.path.join(IMG, name)


# ------------------------------------------------------------------ ayudas: engranajes, cremallera, hélice
def gear2d(m, z, pa=20.0, add=1.0, ded=1.25):
    """Perfil 2D de un engranaje recto de involuta (aproximado, rápido): diente centrado en el ángulo 0."""
    rp = m * z / 2
    rb = rp * math.cos(math.radians(pa))
    ra, rf = rp + add * m, rp - ded * m
    inv0 = math.tan(math.radians(pa)) - math.radians(pa)
    rs = np.linspace(max(rb, rf) + 1e-6, ra, 60)
    al = np.arccos(np.minimum(rb / rs, 1.0))
    half = math.pi / (2 * z) + inv0 - (np.tan(al) - al)
    th_tab, r_tab = half[::-1], rs[::-1]
    P = 2 * math.pi / z

    def f(x, y):
        r = np.hypot(x, y)
        t = np.arctan2(y, x)
        ph = np.abs(((t + P / 2) % P) - P / 2)
        R = np.interp(ph, th_tab, r_tab, left=ra, right=rf)
        return (r - R) * 0.8

    return f


def rack2d(m, n, base=5.0, pa=20.0, x0=None):
    """Barra dentada de n dientes (dientes hacia +Y, línea primitiva en Y = 0), con el primer hueco bajo X = 0."""
    p = math.pi * m
    t = math.tan(math.radians(pa))
    w_tip, w_root = p / 4 - m * t, p / 4 + 1.25 * m * t
    if x0 is None:
        x0 = -(n // 2) * p
    L = n * p

    def prof(x):
        u = ((x + p / 2) % p) - p / 2          # distancia con signo al centro de diente más cercano (diente en X = k·p)
        a = np.abs(u)
        k = np.clip((a - w_tip) / (w_root - w_tip), 0, 1)
        return m - k * 2.25 * m

    def f(x, y):
        # los dientes de la barra van en X = p/2 + k·p (hueco bajo X = 0)
        top = prof(x - p / 2)
        d = np.maximum((y - top) * 0.55, -(y + 1.25 * m + base))
        return np.maximum(d, np.maximum(x0 - x, x - (x0 + L)))

    return f


def worm3d(r_root, depth, lead, z0, z1, starts=1):
    """Tornillo sin fin (hélice) con el eje a lo largo de Z."""
    zc, hz = (z0 + z1) / 2, (z1 - z0) / 2

    def f(x, y, z):
        r = np.hypot(x, y)
        t = np.arctan2(y, x)
        ph = (z / lead * starts - t / (2 * math.pi)) % 1.0
        tri = 1 - np.abs(2 * ph - 1)
        h = depth * np.clip(tri * 2.0 - 0.35, 0, 1)
        d = (r - (r_root + h)) * 0.6
        return np.maximum(d, np.abs(z - zc) - hz)

    return f


def seg_capsule(pts, r):
    """Unión de cápsulas 2D a lo largo de una poligonal (para dibujar una ranura de ancho 2r)."""
    return union2d(*[slot2d(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], r) for i in range(len(pts) - 1)])


# ------------------------------------------------------------------ 13 · Bisagra con pasador
def _bisagra(angle):
    plateA = extrude(rect2d(-17.5, 0, 25, 3), 0, 40)
    webA = union(extrude(rect2d(-2.5, 0, 5, 3), 0, 12), extrude(rect2d(-2.5, 0, 5, 3), 28, 40))
    knA = union(cylinder(0, 0, 0, 12, 4), cylinder(0, 0, 28, 40, 4))
    holesA = [extrude_plane("XZ", circle2d(-17.5, z, 2), -5, 5) for z in (10, 30)]
    A = cut(union(plateA, webA, knA), *holesA)
    plateB = extrude(rect2d(17.5, 0, 25, 3), 0, 40)
    webB = extrude(rect2d(2.5, 0, 5, 3), 12.4, 27.6)
    knB = cylinder(0, 0, 12.4, 27.6, 4)
    holesB = [extrude_plane("XZ", circle2d(17.5, z, 2), -5, 5) for z in (10, 30)]
    B = cut(union(plateB, webB, knB), *holesB)
    pin = cylinder(0, 0, -0.5, 40.5, 1.6)
    return A, rotz(B, angle, 0, 0), pin


def e13():
    bb = ((-30, -30, 0), (30, 30, 40))
    for nombre, ang in (("e13-plana", 0), ("e13-abierta", 100)):
        A, B, pin = _bisagra(ang)
        render(out(nombre + ".png"), [(A, "azul"), (B, "verde"), (pin, "gris")], bounds=bb, zoom=1.1,
               view=(1.0, -1.15, 0.8))
    # vista en planta con las medidas
    s = Sketch(-34, -12, 34, 12, scale=11, grid=10, title="Vista desde arriba (plano XY)")
    s.region([(-30, -1.5), (-5, -1.5), (-5, 1.5), (-30, 1.5)])
    s.region([(5, -1.5), (30, -1.5), (30, 1.5), (5, 1.5)], fill="#cfeedd")
    s.region([(-5, -1.5), (0, -1.5), (0, 1.5), (-5, 1.5)])
    s.region([(0, -1.5), (5, -1.5), (5, 1.5), (0, 1.5)], fill="#cfeedd")
    s.circle(0, 0, 4, fill="#e8eef8")
    s.point((0, 0))
    s.dim((-30, -1.5), (-5, -1.5), 5, "25")
    s.dim((5, -1.5), (30, -1.5), 5, "25")
    s.dim_diameter(0, 0, 4, 60, "Ø8")
    s.label((-17.5, 5), "Hoja A (fija)", 13)
    s.label((17.5, 5), "Hoja B (gira)", 13)
    s.origin()
    s.svg(out("e13-planta.svg"))


# ------------------------------------------------------------------ 14 · Corredera de cola de milano
RIEL = [(-15, 0), (15, 0), (15, 6), (5, 6), (9.6, 14), (-9.6, 14), (-5, 6), (-15, 6)]
CARRO = [(-14, 6.3), (-5.5, 6.3), (-10.1, 14.3), (10.1, 14.3), (5.5, 6.3), (14, 6.3), (14, 22), (-14, 22)]


def e14():
    s = Sketch(-20, -3, 20, 26, scale=14, grid=10, title="Perfil en el plano YZ: riel (azul) y carro (verde)")
    s.region(RIEL)
    s.poly(RIEL)
    s.region(CARRO, fill="#cfeedd")
    s.poly(CARRO, color="#2c8a54")
    s.dim((-15, 0), (15, 0), -1.8, "30")
    s.dim((15, 0), (15, 6), 2.2, "6", side=1)
    s.dim((15, 6), (15, 14), 2.2, "8", side=1)
    s.dim((-5, 6), (5, 6), -1.0, "10")
    s.dim((-9.6, 14), (9.6, 14), 1.8, "19,2")
    s.label((0, 3), "RIEL", 13)
    s.label((0, 19), "CARRO", 13)
    s.label((12.5, 10.5), "60°", 12, color="#0e8a8a")
    s.origin()
    s.svg(out("e14-perfil.svg"))
    riel = extrude_plane("YZ", poly2d(RIEL), 0, 80)
    carro = extrude_plane("YZ", poly2d(CARRO), 30, 70)
    render(out("e14-final.png"), [(riel, "azul"), (carro, "verde")], bounds=((0, -15, 0), (80, 15, 22)), zoom=1.15,
           view=(1.0, -1.1, 0.7))
    render(out("e14-carro.png"), [(riel, "azul"), (move(carro, -20), "verde")], bounds=((0, -15, 0), (80, 15, 22)),
           zoom=1.15, view=(1.0, -1.1, 0.7))


# ------------------------------------------------------------------ 15 · Par de engranajes
def _par(rot1=0.0):
    a = 36.15
    g1 = extrude(cut2d(rot2d(gear2d(2, 12), rot1), circle2d(0, 0, 2.5)), 0, 8)
    g2 = extrude(cut2d(shift2d(rot2d(gear2d(2, 24), 7.5 - rot1 * 0.5), a, 0), circle2d(a, 0, 2.5)), 0, 8)
    base = extrude(rect2d(a / 2, 0, 76, 44, 3), -4, 0)
    pins = [union(cylinder(x, 0, -4, 8.4, 2.3), cylinder(x, 0, 8.4, 10.4, 4.5)) for x in (0, a)]
    return base, g1, g2, pins


def e15():
    base, g1, g2, pins = _par()
    render(out("e15-final.png"), [(base, "gris"), (g1, "azul"), (g2, "verde")] + [(p, "naranja") for p in pins],
           bounds=((-20, -22, -4), (58, 22, 10)), zoom=1.15, view=(0.7, -1.0, 1.0))
    s = Sketch(-30, -30, 66, 30, scale=7.5, grid=10, title="Círculos primitivos (vista desde arriba)")
    s.circle(0, 0, 12, fill="#cfe0f5")
    s.circle(36.15, 0, 24, fill="#cfeedd", color="#2c8a54")
    s.circle(0, 0, 14, color=CONS, width=1.2, dash="4 3")
    s.circle(0, 0, 10, color=CONS, width=1.2, dash="4 3")
    s.line((0, 0), (36.15, 0), color=CONS, dash="5 4", width=1.5)
    s.point((0, 0))
    s.point((36.15, 0))
    s.dim((0, 0), (36.15, 0), 3, "36,15 (distancia entre ejes)")
    s.label((0, 17), "z = 12 · Ø24", 13)
    s.label((36.15, 27), "z = 24 · Ø48", 13)
    s.label((18, -7), "relación 1 : 2", 14, color="#0e8a8a")
    s.svg(out("e15-esquema.svg"))


# ------------------------------------------------------------------ 16 · Cremallera y piñón
def _cremallera(s_mm):
    m, z = 2, 20
    rp = m * z / 2
    ang = -math.degrees(s_mm / rp)
    pin = extrude(cut2d(rot2d(gear2d(m, z), ang), circle2d(0, 0, 2.5)), 0, 8)
    rack = extrude(shift2d(rack2d(m, 10), s_mm, -(rp + 0.15)), 0, 8)
    base = extrude(rect2d(0, -8, 150, 64, 3), -4.4, -0.4)
    guia = extrude(rect2d(0, -29.95, 140, 4), 0, 8)
    eje = union(cylinder(0, 0, -4, 8.4, 2.3), cylinder(0, 0, 8.4, 10.4, 4.5))
    return base, guia, pin, rack, eje


def e16():
    for nombre, s_mm in (("e16-final", 0.0), ("e16-avance", 31.4)):
        base, guia, pin, rack, eje = _cremallera(s_mm)
        render(out(nombre + ".png"), [(base, "gris"), (guia, (0.50, 0.55, 0.62)), (pin, "verde"), (rack, "azul"),
                                       (eje, "naranja")], bounds=((-75, -34, -4), (75, 22, 10)), zoom=1.0,
               view=(0.6, -1.0, 1.0))


# ------------------------------------------------------------------ 17 · Trinquete
def _rueda_trinquete():
    tri = poly2d([(25, 0), (21, 0), (21 * math.cos(math.radians(30)), 21 * math.sin(math.radians(30)))])
    return union2d(circle2d(0, 0, 21), circular_pattern2d(tri, 12))


def _gatillo2d():
    T = np.array([1.5, 21.2])
    u = np.array([0.707, 0.707])
    n = np.array([-0.707, 0.707])
    P = np.array([16.0, 35.7])
    pts = [T, T + u * 5 + n * 2.5, P + n * 2.5, P - n * 2.5, T + u * 5 - n * 2.5]
    return union2d(poly2d([tuple(p) for p in pts]), circle2d(16, 35.7, 6))


def e17():
    tri = [(0, 0), (25, 0), (21 * math.cos(math.radians(30)), 21 * math.sin(math.radians(30)))]
    s = Sketch(-4, -4, 30, 16, scale=18, grid=10, title="Un diente de la rueda (plano XY): triángulo desde el origen")
    s.circle(0, 0, 21, color=CONS, width=1.4, dash="5 4")
    s.region(tri)
    s.poly(tri)
    s.line((0, 0), (25, 0), color=CONS, dash="5 4", width=1.2)
    s.line((0, 0), tuple(np.array(tri[2]) * 1.2), color=CONS, dash="5 4", width=1.2)
    s.dim((0, 0), (25, 0), -1.5, "25")
    s.dim_angle((0, 0), 0, 30, 9, "30°")
    s.label((22.5, 3.3), "cara radial (el gatillo se apoya aquí)", 11, anchor="start")
    s.label((13, 8.6), "rampa", 12)
    s.origin()
    s.svg(out("e17-diente.svg"))

    rueda = extrude(cut2d(_rueda_trinquete(), circle2d(0, 0, 2.5)), 0, 6)
    gat = union(extrude(cut2d(_gatillo2d(), circle2d(16, 35.7, 2.5)), 0, 6),
                cylinder(16, 35.7, 6, 8, 5.5))
    base = extrude(rect2d(8, 14, 70, 66, 3), -4, 0)
    eje1 = union(cylinder(0, 0, -4, 6.4, 2.3), cylinder(0, 0, 6.4, 8.4, 4.5))
    eje2 = union(cylinder(16, 35.7, -4, 8.4, 2.3), cylinder(16, 35.7, 8.4, 10.4, 4.5))
    render(out("e17-final.png"), [(base, "gris"), (rueda, "azul"), (gat, "verde"), (eje1, "naranja"),
                                   (eje2, "naranja")], bounds=((-30, -20, -4), (40, 50, 10)), zoom=1.25,
           view=(0.5, -0.9, 1.5))


# ------------------------------------------------------------------ 18 · Leva y seguidor
def _leva(theta):
    cam = extrude(cut2d(rot2d(circle2d(-5, 0, 20), theta), circle2d(0, 0, 2.5)), 0, 6)
    boss = extrude(cut2d(circle2d(0, 0, 6), circle2d(0, 0, 2.5)), 6, 8)
    return cam, boss


def e18():
    base = extrude(rect2d(40, 0, 140, 60, 3), -4, 0)
    rails = [extrude(rect2d(40, y, 30, 4), 0, 10) for y in (7.8, -7.8)]
    eje = union(cylinder(0, 0, -4, 8.4, 2.3), cylinder(0, 0, 8.4, 10.4, 4.5))
    for nombre, th, lift in (("e18-reposo", 0, 0.0), ("e18-alzado", 180, 10.0)):
        cam, boss = _leva(th)
        seg = move(extrude(rect2d(40, 0, 50, 10), 0.3, 8.3), lift, 0, 0)
        render(out(nombre + ".png"), [(base, "gris"), (rails[0], (0.5, 0.55, 0.62)), (rails[1], (0.5, 0.55, 0.62)),
                                       (cam, "azul"), (boss, "azul"), (seg, "verde"), (eje, "naranja")],
               bounds=((-30, -30, -4), (100, 30, 10)), zoom=1.1, view=(0.5, -0.9, 1.3))
    # diagrama de desplazamiento
    s = Sketch(-30, -3, 380, 14, scale=2.0, margin=50, grid=90, title="Desplazamiento del seguidor s(θ) = 5·(1 − cos θ)",
               show_axes=False)
    pts = [(a, 5 * (1 - math.cos(math.radians(a)))) for a in range(0, 361, 5)]
    s.line((0, 0), (360, 0), color=CONS, width=1.5)
    s.line((0, 0), (0, 12), color=CONS, width=1.5)
    s.poly(pts, closed=False, color=BLUE, width=3)
    for a in (0, 90, 180, 270, 360):
        s.line((a, 0), (a, -0.7), color=CONS, width=1.5)
        s.label((a, -2.2), f"{a}°", 12)
    for v in (0, 5, 10):
        s.label((-12, v - 0.2), f"{v}", 12)
    s.label((200, 10.6), "alzado máximo 10 mm (θ = 180°)", 12, anchor="start")
    s.label((8, 1.2), "reposo (θ = 0°)", 12, anchor="start")
    s.svg(out("e18-desplazamiento.svg"))


# ------------------------------------------------------------------ 19 · Biela-manivela
def _biela(theta, r=12.0, L=50.0):
    th = math.radians(theta)
    cx, cy = r * math.cos(th), r * math.sin(th)
    xs = cx + math.sqrt(L * L - cy * cy)
    phi = math.degrees(math.atan2(-cy, xs - cx))  # ángulo de la biela
    disco = union(extrude(cut2d(circle2d(0, 0, 14), circle2d(0, 0, 2.5)), 4.4, 10.4),
                  cylinder(cx, cy, 10.4, 17.2, 2.3), cylinder(cx, cy, 17.2, 19.2, 4.5))
    disco = rotz(disco, 0)
    bar = extrude(cut2d(slot2d(0, 0, L, 0, 6), circle2d(0, 0, 2.5), circle2d(L, 0, 2.5)), 10.8, 16.8)
    bar = rotz(move(bar, 0, 0, 0), phi, 0, 0)
    bar = move(bar, cx, cy, 0)
    carro = union(extrude(rect2d(xs, 0, 24, 16), 0.4, 10.4), cylinder(xs, 0, 10.4, 17.2, 2.3),
                  cylinder(xs, 0, 17.2, 19.2, 4.5))
    return disco, bar, carro, xs


def e19():
    base = extrude(rect2d(50, 0, 140, 50, 3), -4, 0)
    rails = [extrude(rect2d(50, y, 60, 4), 0, 12) for y in (10.4, -10.4)]
    casq = cylinder(0, 0, 0, 4, 7)
    eje = cylinder(0, 0, -4, 10.4, 2.3)
    for nombre, th in (("e19-final", 0), ("e19-giro", 90)):
        disco, bar, carro, xs = _biela(th)
        render(out(nombre + ".png"), [(base, "gris"), (rails[0], (0.5, 0.55, 0.62)), (rails[1], (0.5, 0.55, 0.62)),
                                       (casq, "gris"), (eje, "naranja"), (disco, "azul"), (bar, "verde"),
                                       (carro, "amarillo")],
               bounds=((-20, -25, -4), (120, 25, 19)), zoom=1.0, view=(0.5, -0.9, 1.3))
    s = Sketch(-22, -22, 78, 22, scale=8, grid=10, title="Manivela r = 12, biela L = 50 (θ = 60°)")
    th = math.radians(60)
    cx, cy = 12 * math.cos(th), 12 * math.sin(th)
    xs = cx + math.sqrt(50 ** 2 - cy ** 2)
    s.circle(0, 0, 12, color=CONS, width=1.3, dash="4 3")
    s.line((0, 0), (cx, cy), color="#2c8a54", width=3.5)
    s.line((cx, cy), (xs, 0), color=BLUE, width=3.5)
    s.poly([(xs - 12, -8), (xs + 12, -8), (xs + 12, 8), (xs - 12, 8)], color="#b8860b")
    s.line((-18, 0), (78, 0), color=CONS, dash="6 4", width=1.2)
    s.point((0, 0))
    s.point((cx, cy))
    s.point((xs, 0))
    s.label((cx / 2 - 3, cy / 2 + 2), "r = 12", 12)
    s.label(((cx + xs) / 2, cy / 2 + 3), "L = 50", 12)
    s.label((xs, -12), "x = r·cosθ + √(L² − r²·sin²θ)", 12)
    s.dim_angle((0, 0), 0, 60, 6, "θ")
    s.svg(out("e19-esquema.svg"))


# ------------------------------------------------------------------ 20 · Tornillo sin fin y rueda
def e20():
    rueda = extrude(cut2d(gear2d(2, 20), circle2d(0, 0, 3)), -4, 4)
    sin_fin = worm3d(5.5, 4.5, 6.28, -22, 22)
    sin_fin = move(roty(sin_fin, 90), 0, -28, 0)
    base = extrude(rect2d(0, -14, 70, 62, 3), -12, -8)
    eje_r = cylinder(0, 0, -12, 8, 2.8)
    eje_s = move(roty(cylinder(0, 0, -24, 24, 2.8), 90), 0, -28, 0)
    manivela = union(move(roty(cylinder(0, 0, 22, 30, 3.5), 90), 0, -28, 0),
                     move(cylinder(31, -28, -9, 9, 2.5), 0, 0, 0))
    render(out("e20-final.png"), [(base, "gris"), (eje_r, "naranja"), (rueda, "verde"), (sin_fin, "azul"),
                                   (eje_s, "naranja")], bounds=((-30, -42, -12), (30, 22, 8)), zoom=1.1,
           view=(0.8, -1.0, 0.9))


# ------------------------------------------------------------------ 21 · Tren planetario
def e21():
    m = 2
    sol = extrude(cut2d(gear2d(m, 12), circle2d(0, 0, 3)), 0, 8)
    planetas = []
    for tp in (90, 210, 330):
        cx, cy = 24 * math.cos(math.radians(tp)), 24 * math.sin(math.radians(tp))
        planetas.append(extrude(cut2d(shift2d(rot2d(gear2d(m, 12), 15), cx, cy), circle2d(cx, cy, 2.5)), 0, 8))
    hole = rot2d(gear2d(m, 36, add=1.25, ded=1.0), 5)
    corona = extrude(cut2d(circle2d(0, 0, 44.5), hole), 0, 8)
    portas = extrude(cut2d(union2d(*[slot2d(0, 0, 24 * math.cos(math.radians(a)), 24 * math.sin(math.radians(a)), 5)
                                     for a in (90, 210, 330)]), circle2d(0, 0, 3)), -3, -1)
    ejes = union(*[cylinder(24 * math.cos(math.radians(a)), 24 * math.sin(math.radians(a)), -3, 9, 2.3)
                   for a in (90, 210, 330)], cylinder(0, 0, -3, 9, 2.6))
    render(out("e21-final.png"), [(corona, "gris"), (sol, "azul")] + [(p, "verde") for p in planetas] +
           [(portas, "amarillo"), (ejes, "naranja")], bounds=((-46, -46, -3), (46, 46, 9)), zoom=1.15,
           view=(0.35, -0.7, 1.5))
    render(out("e21-seccion.png"), [(corona, "gris"), (sol, "azul")] + [(p, "verde") for p in planetas] +
           [(portas, "amarillo"), (ejes, "naranja")], bounds=((-46, -46, -3), (46, 46, 9)), zoom=1.15,
           view=(0.0, -1.0, 0.2), section=(1, 0, 1))


# ------------------------------------------------------------------ 22 · Caja con bisagra y clips
def e22():
    caja = cut(box(0, 0, 20, 100, 60, 40, 3), box(0, 0, 22, 96, 56, 40))
    clips = [extrude(rect2d(x, -6, 1.6, 10), 34, 40.2) for x in ()]

    def eje_x(x0, x1):
        return extrude_plane("YZ", circle2d(32.5, 36.5, 3.5), x0, x1)

    nud_caja = [eje_x(-20, -6.93), eje_x(6.93, 20)]
    nud_tapa = eje_x(-6.53, 6.53)
    puente = box(0, 31.5, 39.5, 13.1, 2, 6)
    tapa = union(box(0, 0, 41.2, 100, 60, 2, 3), box(0, 0, 38.7, 95.6, 55.6, 3), puente)
    tapa = cut(tapa, box(0, 0, 39.7, 93.2, 53.2, 4))
    # las dos lengüetas de los clips (lados cortos)
    leng = [extrude(rect2d(sx * 51, 0, 2, 10), 24, 42) for sx in (-1, 1)]
    for nombre, ang in (("e22-cerrada", 0), ("e22-abierta", -100)):
        tp = rotx(union(tapa, nud_tapa, *leng), ang, 32.5, 36.5)
        render(out(nombre + ".png"), [(caja, "azul"), (tp, "verde"), (nud_caja[0], "azul"), (nud_caja[1], "azul")],
               bounds=((-52, -33, 0), (52, 36, 80)), zoom=1.05, view=(1.0, -1.1, 0.8))


# ------------------------------------------------------------------ 23 · Cajón con cremallera y manivela
def _cajon(s_mm, corte=False):
    m, z = 1.5, 12
    rp = m * z / 2
    carcasa = cut(box(-1.5, -23.45, 12, 71.8, 75.9, 30), box(5, -23.45, 12, 80, 69.9, 24))
    carcasa = union(carcasa, extrude(circle2d(0, 0, 7), 27, 29))
    carcasa = cut(carcasa, cylinder(0, 0, 20, 30, 2.7))
    riel = extrude(rect2d(0, -36, 80, 40), 0, 1)
    cajon = cut(box(s_mm, -36, 11.3, 66, 44, 20), box(s_mm, -36, 13.7, 61.2, 39.2, 20))
    rack = extrude(shift2d(rack2d(m, 14, base=3), s_mm, -(rp + 0.15)), 13.3, 21.3)
    ang = -math.degrees(s_mm / rp)
    pin = extrude(cut2d(rot2d(gear2d(m, z), ang), circle2d(0, 0, 2.5)), 13.3, 21.3)
    eje = union(cylinder(0, 0, 13.3, 29.4, 2.5), cylinder(0, 0, 29.4, 35, 12))
    mango = rotz(cylinder(8, 0, 35, 43, 3), ang, 0, 0)
    return carcasa, riel, cajon, rack, union(pin, eje), mango


def e23():
    bb = ((-40, -63, 0), (65, 16, 44))
    for nombre, s_mm, sec in (("e23-cerrado", 0, None), ("e23-abierto", 30, None),
                               ("e23-planta-cerrado", 0, (2, 22, -1)), ("e23-planta-abierto", 30, (2, 22, -1))):
        carcasa, riel, cajon, rack, pin, mango = _cajon(s_mm)
        bodies = [(carcasa, "gris"), (riel, (0.5, 0.55, 0.62)), (cajon, "azul"), (rack, "azul"), (pin, "verde"),
                  (mango, "naranja")]
        kw = {"section": sec} if sec else {}
        vista = (0.35, -0.8, 1.5) if sec else (0.9, -1.1, 0.9)
        render(out(nombre + ".png"), bodies, bounds=bb, zoom=1.0, view=vista, **kw)


# ------------------------------------------------------------------ 24 · El corazón del push-push
import pushpush as pp   # el mismo dibujo y la misma simulación que usa la prueba [t24]

ISLA = pp.CORAZON
EXTERIOR = pp.CONTORNO


def _camino():
    """El camino del centro del pasador en un ciclo completo (la simulación de pushpush.py, a pasos de 0,05 mm; se dibuja cada 6.º)."""
    u, v = pp.mover(-4.3, 1.0, pp.SUELTO, 0.875)
    pts = [(u, v)]
    for destino in (pp.V_TOPE, pp.SUELTO, pp.V_TOPE, pp.SUELTO):
        n = 0
        while abs(v - destino) > 1e-6 and n < 600:
            nu, nv = pp.mover(u, v, v + max(-0.05, min(0.05, destino - v)), 0.875)
            n += 1
            if (nu, nv) == (u, v):
                break
            u, v = nu, nv
            if n % 6 == 0:
                pts.append((u, v))
        pts.append((u, v))
    return pts


def e24():
    s = Sketch(-8, -3, 9, 15, scale=30, grid=5, title="Ranura del corazón (coordenadas: lateral u, recorrido v)",
               show_axes=False)
    s.region(EXTERIOR, fill="#f6d9b0")
    s.poly(EXTERIOR, color="#c26a00")
    s.region(ISLA, fill="#ffffff")
    s.poly(ISLA)
    s.poly(_camino(), closed=False, color="#c2185b", width=1.6, dash="6 4")
    marks = [((-4.3, -0.1), "①", (-6.9, -0.1)), ((-1.8, 12.4), "②", (-3.4, 12.9)), ((0, 8.15), "③", (0.9, 8.15)),
             ((4.05, 12.4), "④", (5.0, 12.9)), ((0.5, 2.4), "⑤", (1.6, 2.1))]
    for p, t, lp in marks:
        s.point(p, color="#c2185b", r=4.5)
        s.label(lp, t, 16, color="#c2185b")
    s.label((0, 5.0), "isla", 12, color="#1f5fa8")
    s.dim((-7.0, -0.1), (-7.0, 12.4), 0, "12,5", side=1)
    s.dim((7.0, 8.15), (7.0, 12.4), 0, "4,25", side=1)
    s.svg(out("e24-corazon.svg"))
    # bloque 3D: ranura cortada en una placa; X = recorrido (v), Y = lateral (u)
    ran = cut2d(poly2d([(v, u) for (u, v) in EXTERIOR]), poly2d([(v, u) for (u, v) in ISLA]))
    bloque = cut(extrude(rect2d(5, 0, 26, 24), 0, 6), extrude(ran, 4.4, 6.5))
    pin = cylinder(-0.1, -4.3, 4.6, 9, 0.875)
    render(out("e24-bloque.png"), [(bloque, "azul"), (pin, "naranja")], bounds=((-8, -12, 0), (18, 12, 9)), zoom=1.1,
           view=(0.3, -0.8, 1.7))


# ------------------------------------------------------------------ 25 · Caja push-push
TIP_X = 8.0   # X de la punta del pasador (v = X − 8,1)


def _push(d, u):
    """d = lo que se ha empujado el cajón desde el reposo (0 = fuera, 8,25 = enganchado, 12,5 = a tope); u = Y de la punta."""
    carcasa = cut(box(0, 0, 10, 70, 50, 26), box(4, 0, 10, 72, 44, 20))
    carcasa = cut(carcasa, box(TIP_X, 0.1, -1.5, 2.8, 10.6, 3.0))      # la ranura del pasador, a través del suelo
    cx = 10.5 - d
    cajon = cut(box(cx, 0, 10.0, 60, 43.2, 19.4), box(cx, 0, 13, 55.2, 38.4, 19.4))
    ran = cut2d(poly2d([(TIP_X + 0.1 + v - d, u2) for (u2, v) in EXTERIOR]), poly2d([(TIP_X + 0.1 + v - d, u2) for (u2, v) in ISLA]))
    cajon = cut(cajon, extrude(ran, 0.2, 1.9))
    pin = cylinder(TIP_X, u, -2, 1.7, 0.875)
    return carcasa, cajon, pin


def e25():
    bb = ((-37, -27, 0), (65, 27, 26))
    for nombre, d, u, sec in (("e25-abierta", 0.0, -4.3, None), ("e25-cerrada", 8.25, 0.0, None),
                              ("e25-planta-abierta", 0.0, -4.3, (2, 12, -1)), ("e25-planta-cerrada", 8.25, 0.0, (2, 12, -1))):
        carcasa, cajon, pin = _push(d, u)
        kw = {"section": sec} if sec else {}
        vista = (0.2, -0.7, 1.7) if sec else (0.9, -1.1, 0.8)
        render(out(nombre + ".png"), [(carcasa, "gris"), (cajon, "azul"), (pin, "naranja")], bounds=bb, zoom=1.1,
               view=vista, **kw)
    # los cinco estados, esquema (vista desde arriba)
    s = Sketch(-2, -8, 158, 26, scale=5.2, grid=10, title="Los estados del cajón (vista desde arriba)", show_axes=False)
    est = [(0.0, "① suelto"), (12.5, "② a tope"), (8.25, "③ cerrado"), (12.5, "④ a tope"), (0.0, "⑤ suelto")]
    for i, (d, t) in enumerate(est):
        ox = i * 31
        s.poly([(ox, 0), (ox + 28, 0), (ox + 28, 20), (ox, 20)], color="#8a8f98", width=2)
        sh = 10 - d * 0.8
        s.region([(ox + 3 + sh, 2), (ox + 28 + sh - 2, 2), (ox + 28 + sh - 2, 18), (ox + 3 + sh, 18)], fill="#cfe0f5")
        s.label((ox + 14, -4.5), t, 12)
    s.svg(out("e25-estados.svg"))


if __name__ == "__main__":
    import sys
    for n in (sys.argv[1:] or ["e13", "e14", "e15", "e16", "e17", "e18", "e19", "e20", "e21", "e22", "e23", "e24", "e25"]):
        globals()[n]()
