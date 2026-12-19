"""Genera las imágenes del tutorial: python generar.py [e01 e02 …]  (sin argumentos: todas)."""

import importlib
import sys
import time

sys.path.insert(0, __file__.rsplit("\\", 1)[0] if "\\" in __file__ else __file__.rsplit("/", 1)[0])

MODULOS = {"figuras_a": ["e01", "e02", "e03", "e04", "e05", "e06"],
           "figuras_b": ["e07", "e08", "e09", "e10", "e11", "e12"],
           "figuras_c": ["e13", "e14", "e15", "e16", "e17", "e18", "e19", "e20", "e21", "e22", "e23", "e24", "e25"],
           "figuras_d": ["e26", "e27", "e28", "e29", "e30", "e31", "e32", "e33", "e34"]}

pedidas = sys.argv[1:]
for nombre, funcs in MODULOS.items():
    try:
        mod = importlib.import_module(nombre)
    except ModuleNotFoundError:
        continue
    for f in funcs:
        if pedidas and f not in pedidas:
            continue
        t = time.time()
        getattr(mod, f)()
        print(f"{f}: {time.time() - t:.1f} s", flush=True)
