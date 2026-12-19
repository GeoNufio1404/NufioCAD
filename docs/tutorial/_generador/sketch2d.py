"""Dibuja sketches con cotas en SVG (al estilo de la vista de sketch de NufioCAD) para el tutorial."""

from __future__ import annotations

import math

BLUE = "#1f5fa8"      # geometría
DIM = "#0e8a8a"       # cotas (turquesa, como las flechas del programa)
CONS = "#8a8f98"      # construcción y ejes
TEXT = "#1d2733"
FILL = "#cfe0f5"
HOLE = "#ffffff"


class Sketch:
    def __init__(self, x0, y0, x1, y1, scale=6.0, margin=46, grid=10, title=None, show_axes=True):
        """Ventana en mm: [x0, x1] × [y0, y1]. scale: píxeles por mm."""
        self.x0, self.y0, self.x1, self.y1 = x0, y0, x1, y1
        self.s = scale
        self.m = margin
        self.w = (x1 - x0) * scale + 2 * margin
        self.h = (y1 - y0) * scale + 2 * margin
        self.body: list[str] = []
        self.grid = grid
        self.title = title
        self.axes = show_axes
        self._defs = ('<defs><marker id="a" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" '
                      f'orient="auto-start-reverse"><path d="M0,1 L10,5 L0,9 z" fill="{DIM}"/></marker></defs>')

    # coordenadas
    def X(self, x):
        return self.m + (x - self.x0) * self.s

    def Y(self, y):
        return self.m + (self.y1 - y) * self.s

    def P(self, p):
        return f"{self.X(p[0]):.1f},{self.Y(p[1]):.1f}"

    # elementos
    def region(self, pts, holes=(), fill=FILL):
        """Perfil relleno (con agujeros dados como listas de puntos o ('c', cx, cy, r))."""
        d = "M" + " L".join(self.P(p) for p in pts) + " Z"
        for h in holes:
            if h[0] == "c":
                _, cx, cy, r = h
                d += self._circle_path(cx, cy, r)
        self.body.append(f'<path d="{d}" fill="{fill}" fill-rule="evenodd" stroke="none"/>')

    def fill_sdf(self, f2, color=FILL, step_px=1.6):
        """Rellena la región donde el campo f2(x, y) es negativo (por franjas horizontales)."""
        import numpy as np

        nx = int((self.x1 - self.x0) * self.s / step_px)
        ny = int((self.y1 - self.y0) * self.s / step_px)
        xs = np.linspace(self.x0, self.x1, nx)
        ys = np.linspace(self.y0, self.y1, ny)
        X, Y = np.meshgrid(xs, ys)
        inside = f2(X, Y) < 0
        for j in range(ny):
            row = list(inside[j]) + [False]
            run = None
            for i, v in enumerate(row):
                if v and run is None:
                    run = i
                if not v and run is not None:
                    x_a, x_b = self.X(xs[run]), self.X(xs[i - 1])
                    self.body.append(f'<rect x="{x_a:.1f}" y="{self.Y(ys[j]) - step_px * 0.6:.1f}" '
                                     f'width="{x_b - x_a + step_px:.1f}" height="{step_px * 1.25:.1f}" fill="{color}"/>')
                    run = None

    def _circle_path(self, cx, cy, r):
        X, Y, R = self.X(cx), self.Y(cy), r * self.s
        return f" M{X - R:.1f},{Y:.1f} a{R:.1f},{R:.1f} 0 1,0 {2 * R:.1f},0 a{R:.1f},{R:.1f} 0 1,0 {-2 * R:.1f},0 Z"

    def poly(self, pts, closed=True, color=BLUE, width=2.2, dash=None):
        d = "M" + " L".join(self.P(p) for p in pts) + (" Z" if closed else "")
        extra = f' stroke-dasharray="{dash}"' if dash else ""
        self.body.append(f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{width}" stroke-linejoin="round"{extra}/>')

    def circle(self, cx, cy, r, color=BLUE, width=2.2, fill="none", dash=None):
        extra = f' stroke-dasharray="{dash}"' if dash else ""
        self.body.append(f'<circle cx="{self.X(cx):.1f}" cy="{self.Y(cy):.1f}" r="{r * self.s:.1f}" fill="{fill}" '
                         f'stroke="{color}" stroke-width="{width}"{extra}/>')

    def arc(self, cx, cy, r, a0, a1, color=BLUE, width=2.2, dash=None):
        """Arco antihorario de a0 a a1 (grados)."""
        p0 = (cx + r * math.cos(math.radians(a0)), cy + r * math.sin(math.radians(a0)))
        p1 = (cx + r * math.cos(math.radians(a1)), cy + r * math.sin(math.radians(a1)))
        large = 1 if ((a1 - a0) % 360) > 180 else 0
        extra = f' stroke-dasharray="{dash}"' if dash else ""
        self.body.append(f'<path d="M{self.P(p0)} A{r * self.s:.1f},{r * self.s:.1f} 0 {large},0 {self.P(p1)}" fill="none" '
                         f'stroke="{color}" stroke-width="{width}"{extra}/>')

    def line(self, a, b, color=BLUE, width=2.2, dash=None):
        extra = f' stroke-dasharray="{dash}"' if dash else ""
        self.body.append(f'<line x1="{self.X(a[0]):.1f}" y1="{self.Y(a[1]):.1f}" x2="{self.X(b[0]):.1f}" y2="{self.Y(b[1]):.1f}" '
                         f'stroke="{color}" stroke-width="{width}"{extra}/>')

    def construction(self, a, b):
        self.line(a, b, CONS, 1.4, "7 4")

    def point(self, p, color=BLUE, r=3.2):
        self.body.append(f'<circle cx="{self.X(p[0]):.1f}" cy="{self.Y(p[1]):.1f}" r="{r}" fill="{color}"/>')

    def label(self, p, text, size=14, color=TEXT, anchor="middle", weight="600", dy=0):
        self.body.append(f'<text x="{self.X(p[0]):.1f}" y="{self.Y(p[1]) + dy:.1f}" font-family="Segoe UI, Arial, sans-serif" '
                         f'font-size="{size}" font-weight="{weight}" fill="{color}" text-anchor="{anchor}" '
                         f'dominant-baseline="middle">{text}</text>')

    def _dim_text(self, x, y, text, rot=0):
        t = f'<text x="{x:.1f}" y="{y:.1f}" font-family="Segoe UI, Arial, sans-serif" font-size="14" font-weight="700" ' \
            f'fill="{DIM}" text-anchor="middle" dominant-baseline="middle" stroke="#ffffff" stroke-width="4" ' \
            f'paint-order="stroke"'
        if rot:
            t += f' transform="rotate({rot:.1f} {x:.1f} {y:.1f})"'
        self.body.append(t + f">{text}</text>")

    def dim(self, a, b, offset, text=None, side=1):
        """Cota lineal entre dos puntos, con la línea de cota desplazada «offset» mm (a un lado)."""
        ax, ay, bx, by = self.X(a[0]), self.Y(a[1]), self.X(b[0]), self.Y(b[1])
        dx, dy = bx - ax, by - ay
        L = math.hypot(dx, dy) or 1
        nx, ny = -dy / L * side, dx / L * side
        o = offset * self.s
        a2, b2 = (ax + nx * o, ay + ny * o), (bx + nx * o, by + ny * o)
        ext = 5
        for p, q in ((( ax, ay), a2), ((bx, by), b2)):
            ux, uy = (q[0] - p[0]), (q[1] - p[1])
            Lq = math.hypot(ux, uy) or 1
            self.body.append(f'<line x1="{p[0] + ux / Lq * 3:.1f}" y1="{p[1] + uy / Lq * 3:.1f}" x2="{q[0] + ux / Lq * ext:.1f}" '
                             f'y2="{q[1] + uy / Lq * ext:.1f}" stroke="{DIM}" stroke-width="1.1"/>')
        self.body.append(f'<line x1="{a2[0]:.1f}" y1="{a2[1]:.1f}" x2="{b2[0]:.1f}" y2="{b2[1]:.1f}" stroke="{DIM}" '
                         f'stroke-width="1.4" marker-start="url(#a)" marker-end="url(#a)"/>')
        length = math.hypot(b[0] - a[0], b[1] - a[1])
        text = text if text is not None else f"{length:g}"
        ang = math.degrees(math.atan2(dy, dx))
        if ang > 90 or ang < -90:
            ang += 180
        mx, my = (a2[0] + b2[0]) / 2, (a2[1] + b2[1]) / 2
        self._dim_text(mx + nx * 2, my + ny * 2, text, ang)

    def dim_diameter(self, cx, cy, r, angle_deg=45, text=None):
        """Cota de diámetro: flecha desde el borde hacia fuera con el texto «Ø…»."""
        text = text or f"Ø{2 * r:g}"
        a = math.radians(angle_deg)
        p = (cx + r * math.cos(a), cy + r * math.sin(a))
        q = (cx + (r + 5) * math.cos(a), cy + (r + 5) * math.sin(a))
        self.body.append(f'<line x1="{self.X(q[0]):.1f}" y1="{self.Y(q[1]):.1f}" x2="{self.X(p[0]):.1f}" y2="{self.Y(p[1]):.1f}" '
                         f'stroke="{DIM}" stroke-width="1.4" marker-end="url(#a)"/>')
        tx, ty = self.X(q[0]) + (14 if math.cos(a) >= 0 else -14), self.Y(q[1]) - (8 if math.sin(a) >= 0 else -8)
        self._dim_text(tx, ty, text)

    def dim_radius(self, cx, cy, r, angle_deg=45, text=None):
        text = text or f"R{r:g}"
        a = math.radians(angle_deg)
        p = (cx + r * math.cos(a), cy + r * math.sin(a))
        q = (cx + (r + 5) * math.cos(a), cy + (r + 5) * math.sin(a))
        self.body.append(f'<line x1="{self.X(q[0]):.1f}" y1="{self.Y(q[1]):.1f}" x2="{self.X(p[0]):.1f}" y2="{self.Y(p[1]):.1f}" '
                         f'stroke="{DIM}" stroke-width="1.4" marker-end="url(#a)"/>')
        tx, ty = self.X(q[0]) + (14 if math.cos(a) >= 0 else -14), self.Y(q[1]) - (8 if math.sin(a) >= 0 else -8)
        self._dim_text(tx, ty, text)

    def dim_angle(self, v, a0, a1, r, text):
        """Cota angular en el vértice v entre las direcciones a0 y a1 (grados), con un arco de radio r (mm)."""
        p0 = (v[0] + r * math.cos(math.radians(a0)), v[1] + r * math.sin(math.radians(a0)))
        p1 = (v[0] + r * math.cos(math.radians(a1)), v[1] + r * math.sin(math.radians(a1)))
        large = 1 if ((a1 - a0) % 360) > 180 else 0
        self.body.append(f'<path d="M{self.P(p0)} A{r * self.s:.1f},{r * self.s:.1f} 0 {large},0 {self.P(p1)}" fill="none" '
                         f'stroke="{DIM}" stroke-width="1.4" marker-start="url(#a)" marker-end="url(#a)"/>')
        am = math.radians((a0 + (a1 if a1 > a0 else a1 + 360)) / 2)
        self._dim_text(self.X(v[0] + (r + 4) * math.cos(am)), self.Y(v[1] + (r + 4) * math.sin(am)), text)

    def origin(self):
        self.point((0, 0), "#d04040", 4)
        self.label((0, 0), "origen", 11, "#d04040", "start", "500", dy=-9)
        # desplaza el texto un poco
    def svg(self, path):
        g = []
        if self.grid:
            gx = math.ceil(self.x0 / self.grid) * self.grid
            while gx <= self.x1:
                g.append(f'<line x1="{self.X(gx):.1f}" y1="{self.Y(self.y0):.1f}" x2="{self.X(gx):.1f}" y2="{self.Y(self.y1):.1f}" stroke="#e3e8ee" stroke-width="1"/>')
                gx += self.grid
            gy = math.ceil(self.y0 / self.grid) * self.grid
            while gy <= self.y1:
                g.append(f'<line x1="{self.X(self.x0):.1f}" y1="{self.Y(gy):.1f}" x2="{self.X(self.x1):.1f}" y2="{self.Y(gy):.1f}" stroke="#e3e8ee" stroke-width="1"/>')
                gy += self.grid
        if self.axes:
            if self.x0 <= 0 <= self.x1:
                g.append(f'<line x1="{self.X(0):.1f}" y1="{self.Y(self.y0):.1f}" x2="{self.X(0):.1f}" y2="{self.Y(self.y1):.1f}" stroke="#7bc47f" stroke-width="1.4"/>')
            if self.y0 <= 0 <= self.y1:
                g.append(f'<line x1="{self.X(self.x0):.1f}" y1="{self.Y(0):.1f}" x2="{self.X(self.x1):.1f}" y2="{self.Y(0):.1f}" stroke="#e08a8a" stroke-width="1.4"/>')
        title = ""
        if self.title:
            title = (f'<text x="12" y="20" font-family="Segoe UI, Arial, sans-serif" font-size="13" font-weight="600" '
                     f'fill="#5b6675">{self.title}</text>')
        out = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w:.0f}" height="{self.h:.0f}" viewBox="0 0 {self.w:.0f} {self.h:.0f}">'
               f'{self._defs}<rect width="100%" height="100%" rx="10" fill="#ffffff" stroke="#d5dbe3"/>'
               + "".join(g) + "".join(self.body) + title + "</svg>")
        with open(path, "w", encoding="utf-8") as fh:
            fh.write(out)
