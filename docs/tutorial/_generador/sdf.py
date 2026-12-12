"""Mini modelador por campos de distancia (SDF) y visor isométrico, solo con numpy.

Sirve para dibujar las figuras del tutorial: cada operación del CAD (extruir, revolución, cortar, redondear,
patrón…) tiene su equivalente aquí, de modo que la imagen enseña la pieza que sale al seguir los pasos.
No es el kernel de NufioCAD (OpenCASCADE): son ilustraciones, no capturas de pantalla.
"""

from __future__ import annotations

import math
import struct
import zlib

import numpy as np

# Un campo es una función f(x, y, z) -> distancia con signo (negativa dentro). x, y, z son arreglos de numpy.


# ---------------------------------------------------------------- 2D (perfiles de sketch)
def circle2d(cx, cy, r):
    return lambda x, y: np.hypot(x - cx, y - cy) - r


def rect2d(cx, cy, w, h, r=0.0):
    """Rectángulo centrado en (cx, cy) de w × h, con esquinas redondeadas de radio r."""

    def f(x, y):
        qx = np.abs(x - cx) - (w / 2 - r)
        qy = np.abs(y - cy) - (h / 2 - r)
        return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r

    return f


def slot2d(x0, y0, x1, y1, r):
    """Ranura (cápsula) entre dos centros."""

    def f(x, y):
        px, py = x - x0, y - y0
        bx, by = x1 - x0, y1 - y0
        h = np.clip((px * bx + py * by) / (bx * bx + by * by), 0, 1)
        return np.hypot(px - bx * h, py - by * h) - r

    return f


def poly2d(points):
    """Polígono cerrado por sus vértices (distancia exacta con signo)."""
    pts = [(float(a), float(b)) for a, b in points]
    n = len(pts)

    def f(x, y):
        d = np.full(x.shape, 1e30)
        s = np.ones(x.shape)
        for i in range(n):
            ax, ay = pts[i]
            bx, by = pts[(i + 1) % n]
            ex, ey = bx - ax, by - ay
            wx, wy = x - ax, y - ay
            t = np.clip((wx * ex + wy * ey) / (ex * ex + ey * ey), 0, 1)
            dx, dy = wx - ex * t, wy - ey * t
            d = np.minimum(d, dx * dx + dy * dy)
            c1 = y >= ay
            c2 = y < by
            c3 = ex * wy > ey * wx
            flip = (c1 & c2 & c3) | (~c1 & ~c2 & ~c3)
            s = np.where(flip, -s, s)
        return s * np.sqrt(d)

    return f


def union2d(*fs):
    return lambda x, y: np.minimum.reduce([f(x, y) for f in fs])


def cut2d(a, *bs):
    def f(x, y):
        d = a(x, y)
        for b in bs:
            d = np.maximum(d, -b(x, y))
        return d

    return f


def inter2d(a, b):
    return lambda x, y: np.maximum(a(x, y), b(x, y))


def offset2d(a, r):
    """Desfase: r > 0 hacia fuera, r < 0 hacia dentro (válido junto a la forma)."""
    return lambda x, y: a(x, y) - r


def shift2d(f, dx, dy):
    return lambda x, y: f(x - dx, y - dy)


def rot2d(f, deg, cx=0.0, cy=0.0):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))

    def g(x, y):
        px, py = x - cx, y - cy
        return f(c * px + s * py + cx, -s * px + c * py + cy)

    return g


def circular_pattern2d(f, n, cx=0.0, cy=0.0, total=360.0):
    """Repite una forma n veces alrededor de (cx, cy) (unión de las copias)."""
    step = total / n if abs(total - 360.0) < 1e-9 else total / (n - 1)
    return union2d(*[rot2d(f, step * i, cx, cy) for i in range(n)])


def linear_pattern2d(f, n, dx, dy):
    return union2d(*[shift2d(f, dx * i, dy * i) for i in range(n)])


# ---------------------------------------------------------------- 3D
def extrude(f2, z0, z1, rtop=0.0, rbot=0.0):
    """Extrusión de un perfil entre z0 y z1. rtop/rbot redondean el borde de arriba/abajo."""
    zc, hz = (z0 + z1) / 2, abs(z1 - z0) / 2

    def f(x, y, z):
        d = f2(x, y)
        w = np.abs(z - zc) - hz
        # r = radio del redondeo del borde de arriba o de abajo (0: arista viva)
        r = np.where(z > zc, rtop, rbot) if (rtop or rbot) else 0.0
        dd, ww = d + r, w + r
        return np.hypot(np.maximum(dd, 0), np.maximum(ww, 0)) + np.minimum(np.maximum(dd, ww), 0) - r

    return f


def box(cx, cy, cz, w, d, h, r=0.0):
    hw, hd, hh = w / 2, d / 2, h / 2

    def f(x, y, z):
        qx, qy, qz = np.abs(x - cx) - hw + r, np.abs(y - cy) - hd + r, np.abs(z - cz) - hh + r
        return (np.sqrt(np.maximum(qx, 0) ** 2 + np.maximum(qy, 0) ** 2 + np.maximum(qz, 0) ** 2)
                + np.minimum(np.maximum(qx, np.maximum(qy, qz)), 0) - r)

    return f


def cylinder(cx, cy, z0, z1, r, rtop=0.0):
    return extrude(circle2d(cx, cy, r), z0, z1, rtop=rtop)


def sphere(cx, cy, cz, r):
    return lambda x, y, z: np.sqrt((x - cx) ** 2 + (y - cy) ** 2 + (z - cz) ** 2) - r


def revolve(profile2d_rz):
    """Revolución alrededor del eje Z de un perfil dado en (r, z) (r >= 0)."""
    return lambda x, y, z: profile2d_rz(np.hypot(x, y), z)


def union(*fs):
    return lambda x, y, z: np.minimum.reduce([f(x, y, z) for f in fs])


def cut(a, *bs):
    def f(x, y, z):
        d = a(x, y, z)
        for b in bs:
            d = np.maximum(d, -b(x, y, z))
        return d

    return f


def inter(a, b):
    return lambda x, y, z: np.maximum(a(x, y, z), b(x, y, z))


def shell(f, t):
    """Vaciado: solo la piel de espesor t por dentro (sin abrir caras)."""
    return lambda x, y, z: np.maximum(f(x, y, z), -(f(x, y, z) + t))


def move(f, dx=0.0, dy=0.0, dz=0.0):
    return lambda x, y, z: f(x - dx, y - dy, z - dz)


def rotz(f, deg, cx=0.0, cy=0.0):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))

    def g(x, y, z):
        px, py = x - cx, y - cy
        return f(c * px + s * py + cx, -s * px + c * py + cy, z)

    return g


def rotx(f, deg, cy=0.0, cz=0.0):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))

    def g(x, y, z):
        py, pz = y - cy, z - cz
        return f(x, c * py + s * pz + cy, -s * py + c * pz + cz)

    return g


def roty(f, deg, cx=0.0, cz=0.0):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))

    def g(x, y, z):
        px, pz = x - cx, z - cz
        return f(c * px + s * pz + cx, y, -s * px + c * pz + cz)

    return g


def mirror_x(f, x0=0.0):
    return lambda x, y, z: f(2 * x0 - x, y, z)


def mirror_y(f, y0=0.0):
    return lambda x, y, z: f(x, 2 * y0 - y, z)


def smooth_union(a, b, k):
    def f(x, y, z):
        da, db = a(x, y, z), b(x, y, z)
        h = np.clip(0.5 + 0.5 * (db - da) / k, 0, 1)
        return db * (1 - h) + da * h - k * h * (1 - h)

    return f


def fillet_union(a, b, r):
    """Unión con un redondeo cóncavo (acuerdo) de radio aproximado r en la juntura."""
    return smooth_union(a, b, r * 0.9)


def extrude_plane(plane, f2, a, b, **kw):
    """Extrusión de un perfil dibujado en un plano de origen.
    XY: (x, y) extruido en z de a a b.   XZ: (x, z) extruido en y de a a b.   YZ: (y, z) extruido en x de a a b.
    kw: rtop / rbot (redondeo del borde de cada cara extrema)."""
    if plane == "XY":
        return extrude(f2, a, b, **kw)
    base = extrude(f2, a, b, **kw)
    if plane == "XZ":
        # perfil (x, z) → en el campo base el perfil usa (x, y) y la altura z; se intercambian y y z
        return lambda x, y, z: base(x, z, y)
    if plane == "YZ":
        return lambda x, y, z: base(y, z, x)
    raise ValueError(plane)


# ---------------------------------------------------------------- visor
def _normalize(v):
    v = np.asarray(v, float)
    return v / np.linalg.norm(v)


def _write_png(path, rgb):
    h, w, _ = rgb.shape
    raw = b"".join(b"\x00" + rgb[i].tobytes() for i in range(h))

    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b"")
    with open(path, "wb") as fh:
        fh.write(png)


PALETTE = {
    "azul": (0.36, 0.55, 0.80),
    "gris": (0.62, 0.66, 0.72),
    "naranja": (0.93, 0.55, 0.20),
    "verde": (0.35, 0.70, 0.45),
    "rojo": (0.82, 0.30, 0.30),
    "amarillo": (0.95, 0.80, 0.30),
    "morado": (0.60, 0.45, 0.78),
}


def render(path, bodies, width=900, height=675, view=(1.0, -1.15, 0.85), zoom=1.0, supersample=1.6,
           center=None, radius=None, bounds=None, up_z=True, ground=True, section=None):
    """Dibuja los cuerpos [(campo, color)] en perspectiva ortográfica isométrica y guarda un PNG.

    bounds: ((x0, y0, z0), (x1, y1, z1)) caja que contiene la pieza (para encuadrar).
    section: (eje 0/1/2, posición, lado ±1) corta la vista con un plano (para ver el interior).
    """
    if isinstance(bodies, tuple) and callable(bodies[0]):
        bodies = [bodies]
    (x0, y0, z0), (x1, y1, z1) = bounds
    c = np.array([(x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2]) if center is None else np.array(center, float)
    R = 0.5 * math.sqrt((x1 - x0) ** 2 + (y1 - y0) ** 2 + (z1 - z0) ** 2) if radius is None else radius

    W, H = int(width * supersample), int(height * supersample)
    fwd = _normalize([-view[0], -view[1], -view[2]])
    right = _normalize(np.cross(fwd, [0, 0, 1]))
    up = np.cross(right, fwd)
    scale = (2.15 * R / zoom) / min(W, H)  # mm por píxel
    xs = (np.arange(W) - W / 2 + 0.5) * scale
    ys = (H / 2 - np.arange(H) - 0.5) * scale
    U, V = np.meshgrid(xs, ys)
    origin = c[None, None, :] - fwd * (3.0 * R) + right * U[..., None] + up * V[..., None]
    origin = origin.reshape(-1, 3)
    n = origin.shape[0]
    t = np.zeros(n)
    hit = np.zeros(n, bool)
    alive = np.ones(n, bool)
    body_id = np.zeros(n, int)
    eps = scale * 0.5

    def scene(p):
        x, y, z = p[:, 0], p[:, 1], p[:, 2]
        ds = [f(x, y, z) for f, _ in bodies]
        d = np.minimum.reduce(ds) if len(ds) > 1 else ds[0]
        if section is not None:
            ax, pos, side = section
            cut_d = side * (p[:, ax] - pos)  # > 0 : se quita
            d = np.maximum(d, -cut_d)
        return d, ds

    idx = np.arange(n)
    for _ in range(140):
        if idx.size == 0:
            break
        p = origin[idx] + fwd[None, :] * t[idx, None]
        d, _ = scene(p)
        close = d < eps
        hit[idx[close]] = True
        t[idx] = t[idx] + np.maximum(d, eps * 0.4)
        out = t[idx] > 6.0 * R
        keep = ~(close | out)
        idx = idx[keep]

    p = origin + fwd[None, :] * t[:, None]
    nrm = np.zeros((n, 3))
    hi = np.nonzero(hit)[0]
    if hi.size:
        ph = p[hi]
        h = scale * 1.0
        grads = []
        for axis in range(3):
            e = np.zeros(3)
            e[axis] = h
            dp, _ = scene(ph + e)
            dm, _ = scene(ph - e)
            grads.append(dp - dm)
        g = np.stack(grads, axis=1)
        g /= np.linalg.norm(g, axis=1, keepdims=True) + 1e-12
        nrm[hi] = g
        _, ds = scene(ph)
        body_id[hi] = np.argmin(np.stack(ds, axis=0), axis=0)

    light = _normalize([-0.45, -0.7, 0.9])
    fill = _normalize([0.8, 0.3, 0.35])
    base = np.zeros((n, 3))
    for k, (_, col) in enumerate(bodies):
        rgb = PALETTE.get(col, col) if isinstance(col, str) else col
        base[body_id == k] = rgb
    lam = np.clip((nrm * light).sum(1), 0, 1)
    fil = np.clip((nrm * fill).sum(1), 0, 1)
    top = np.clip(nrm[:, 2], 0, 1)
    shade = 0.38 + 0.52 * lam + 0.16 * fil + 0.06 * top
    spec = np.clip(((nrm * _normalize(light - fwd)).sum(1)), 0, 1) ** 40 * 0.18
    col = base * shade[:, None] + spec[:, None]
    col = np.clip(col, 0, 1)

    img = np.zeros((n, 3))
    # fondo con degradado
    vy = (np.arange(H)[:, None] / H) * np.ones((1, W))
    bg = np.stack([0.95 - 0.07 * vy, 0.96 - 0.07 * vy, 0.98 - 0.05 * vy], axis=-1).reshape(-1, 3)
    img[:] = bg

    if ground:
        # suelo: plano horizontal bajo la pieza, con sombra de contacto suave
        zg = z0 - 0.0
        with np.errstate(divide="ignore", invalid="ignore"):
            tg = (zg - origin[:, 2]) / fwd[2]
        gp = origin + fwd[None, :] * tg[:, None]
        mask_g = (~hit) | (tg < t)
        mask_g &= np.isfinite(tg) & (tg > 0)
        gi = np.nonzero(mask_g)[0]
        if gi.size:
            q = gp[gi]
            # a la mayor altura sobre el suelo: distancia del punto del suelo a la pieza
            qp = q + np.array([0, 0, 0.0])
            dd, _ = scene(qp + np.array([0, 0, 0.001]))
            occ = np.exp(-np.maximum(dd, 0) / (0.16 * R)) * 0.55
            # a distancia grande, se funde con el fondo
            fade = np.clip(1.0 - np.hypot(q[:, 0] - c[0], q[:, 1] - c[1]) / (2.6 * R), 0, 1) ** 1.5
            gcol = np.array([0.86, 0.88, 0.91])
            val = gcol[None, :] * (1 - occ[:, None]) * 0.98 + 0.0
            img[gi] = bg[gi] * (1 - fade[:, None]) + val * fade[:, None]
            # una cuadrícula tenue
            gx = (q[:, 0] / 10.0) % 1.0
            gy = (q[:, 1] / 10.0) % 1.0
            line = ((gx < 0.03) | (gy < 0.03)).astype(float) * 0.05 * fade
            img[gi] -= line[:, None]
    img[hi] = col[hi]

    img = img.reshape(H, W, 3)
    depth = np.where(hit, t, np.nan).reshape(H, W)
    nr = nrm.reshape(H, W, 3)
    # contorno: saltos de profundidad y de normal
    edge = np.zeros((H, W))
    hh = hit.reshape(H, W)
    dz = np.nan_to_num(depth, nan=0.0)
    thr = 0.012 * R
    for ax in (0, 1):
        a = np.roll(dz, 1, axis=ax)
        b = np.roll(hh, 1, axis=ax)
        edge = np.maximum(edge, (np.abs(dz - a) > 4 * thr) | (hh != b))
        dn = 1 - (nr * np.roll(nr, 1, axis=ax)).sum(-1)
        edge = np.maximum(edge, ((dn > 0.18) & hh & b).astype(float))
    ink = np.array([0.13, 0.17, 0.24])
    img = img * (1 - 0.8 * edge[..., None]) + ink * 0.8 * edge[..., None]

    # reducción del supermuestreo
    s = int(round(supersample))
    if supersample != 1.0:
        Hs, Ws = int(height), int(width)
        yy = np.linspace(0, H - 1, Hs * 2).astype(int)
        xx = np.linspace(0, W - 1, Ws * 2).astype(int)
        img = img[yy][:, xx]
        img = img.reshape(Hs, 2, Ws, 2, 3).mean(axis=(1, 3))
    _write_png(path, (np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8))
