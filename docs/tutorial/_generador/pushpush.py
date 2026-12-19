"""Simulación plana del corazón push-push de los ejercicios 24 y 25 (solo biblioteca estándar).

Coordenadas (u, v): v = recorrido del émbolo (la X del dibujo), u = lado (la Y del dibujo). El pasador es un disco que **solo se
mueve de lado** (u) cuando el émbolo manda su v: sube al pulsar, baja al soltar. Si en el v siguiente su sitio actual choca con una
pared, el pasador **resbala** al u libre más cercano (sin rozamiento); si no hay ninguno, el émbolo se atasca (se «bloquea»).

Uso:  python pushpush.py          (imprime los ciclos y la tabla de tolerancias; sale con código 1 si el mecanismo falla)
"""
import math
import sys

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

# Contorno exterior (la ranura es el contorno menos la isla) y el corazón, en (u, v). La ranura es la «huella» del pasador: el
# contorno es el camino de los centros del pasador desplazado 1,0 mm hacia fuera (para un pasador Ø1,75 a 1,8, 0,1 mm de holgura).
CONTORNO = [(-5.75, -1.0), (-4.06, -1.0), (5.75, 4.1), (5.75, 13.4), (4.1, 13.4), (-0.6, 11.43), (-0.6, 13.4), (-1.88, 13.4),
            (-5.75, 11.08)]
CORAZON = [(0, 3.6), (3.0, 6.0), (2.9, 7.6), (2.0, 8.6), (0, 7.0), (-2.0, 8.6), (-2.9, 7.6), (-3.0, 6.0)]
V_TOPE = 12.4            # recorrido total del émbolo (centro del pasador, de reposo a tope)
SUELTO = -5.0            # «soltar»: el muelle empuja el émbolo hasta que el pasador topa con el suelo de la ranura (tope natural)
BRAZO = None             # largo de la varilla que pivota (mm); None = el pasador se mueve en línea recta de lado


def _arco(u):
    """Cuánto «se queda atrás» la punta (en v) al desviarse u de lado cuando la varilla pivota: el brazo recorre un arco."""
    return 0.0 if BRAZO is None else math.sqrt(BRAZO * BRAZO - u * u) - BRAZO




def _dentro(p, poly):
    x, y = p
    c = False
    for i in range(len(poly)):
        (x1, y1), (x2, y2) = poly[i], poly[(i + 1) % len(poly)]
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1) + x1:
            c = not c
    return c


def _dist_seg(p, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    t = max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / (dx * dx + dy * dy)))
    return math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy)


def _dist(p, poly):
    return min(_dist_seg(p, poly[i], poly[(i + 1) % len(poly)]) for i in range(len(poly)))


def libre(u, v, r, contorno=CONTORNO, corazon=CORAZON):
    """¿Cabe el pasador (radio r) con el centro en (u, v)?"""
    v = v + _arco(u)
    return (_dentro((u, v), contorno) and _dist((u, v), contorno) >= r - 1e-9
            and not _dentro((u, v), corazon) and _dist((u, v), corazon) >= r - 1e-9)


def mover(u, v, destino, r, paso=0.02, **kw):
    """Mueve el émbolo hasta v = destino; devuelve (u, v) donde se detiene (atasco o tope)."""
    sg = 1 if destino > v else -1
    while (v < destino - 1e-9) if sg > 0 else (v > destino + 1e-9):
        nv = min(destino, v + paso) if sg > 0 else max(destino, v - paso)
        if libre(u, nv, r, **kw):
            v = nv
            continue
        for i in range(1, 16):                      # resbala hasta 0,15 de lado
            for s in (-1, 1):
                nu = u + s * i * 0.01
                if libre(nu, nv, r, **kw):
                    u, v = nu, nv
                    break
            else:
                continue
            break
        else:
            break                                    # atascado
    return u, v


def ciclo(r, vueltas=3, **kw):
    """Pulsa (hasta el tope) y suelta (hasta que se atasque o topen el suelo), `vueltas` veces dos veces."""
    u, v = mover(-4.3, 1.0, SUELTO, r, **kw)           # el pasador se asienta en el reposo
    estados = [("① reposo", round(u, 2), round(v, 2))]
    for _ in range(vueltas):
        for nombre in ("②", "③", "④", "⑤→①"):
            u, v = mover(u, v, V_TOPE if nombre in ("②", "④") else SUELTO, r, **kw)
            estados.append((nombre, round(u, 2), round(v, 2)))
    return estados


def funciona(estados):
    """Tras la primera vuelta, cada vuelta repite a la anterior; ③ queda en la hendidura (u ≈ 0), ④ en el carril de la derecha
    (u > 3) y ⑤→① en el de la izquierda (u < −3)."""
    n = len(estados)
    if (n - 1) // 4 < 3:
        return False
    ult, pen = estados[-4:], estados[-8:-4]
    _, u3, v3 = ult[1]
    _, u4, _ = ult[2]
    _, u5, _ = ult[3]
    return ult == pen and abs(u3) < 0.1 and 7.0 < v3 < 9.5 and u4 > 3.0 and u5 < -3.0


if __name__ == "__main__":
    global_ok = True
    print("Ciclo (pasador Ø1,8, r = 0,9; la varilla se mueve en línea recta de lado):")
    for e in ciclo(0.9):
        print("  ", e)
    print("\nRadio del pasador × largo de la varilla que pivota (Y = funciona, el ciclo se repite sin atascarse):")
    largos = (None, 60, 40, 34, 28)
    print("   largo ->  " + "  ".join(f"{'recta' if l is None else l:>5}" for l in largos))
    for r in (0.8, 0.85, 0.875, 0.9, 0.95, 1.0, 1.15, 1.3):
        fila = []
        for l in largos:
            BRAZO = l
            bien = funciona(ciclo(r))
            fila.append("    Y " if bien else "    . ")
            if 0.85 <= r <= 1.0 and not bien:
                global_ok = False
        print(f"   r = {r:5.3f} (Ø{2 * r:4.2f})  " + " ".join(fila))
    BRAZO = None
    sys.exit(0 if global_ok else 1)
