#!/usr/bin/env python3
"""Fondos de pantalla de Inti OS con el sol de Inti (vectorial, scripts/sol-inti.py).

  python3 scripts/generar-fondo-sol.py

Escribe en iso/titan/airootfs/usr/share/titan/wallpapers/:
  05-sol-de-inti.jpg         amanecer andino: el sol sobre las montañas
  06-sol-de-inti-noche.jpg   oscuro y sobrio: el sol con un halo de circuitos
y sus miniaturas (thumbnails/, 232x160 como las demás).
Necesita rsvg-convert y magick.
"""
import importlib.util
import math
import os
import random
import subprocess
import tempfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEST = os.path.join(RAIZ, "iso/titan/airootfs/usr/share/titan/wallpapers")
spec = importlib.util.spec_from_file_location("sol", os.path.join(RAIZ, "scripts/sol-inti.py"))
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
sol = m.sol

W, H = 3200, 1800


def estrellas(n, y_max, semilla, op_max=0.8):
    r = random.Random(semilla)
    s = []
    for _ in range(n):
        x, y = r.uniform(0, W), r.uniform(0, y_max) ** 1.0
        op = r.uniform(0.15, op_max) * (1 - y / y_max) ** 0.7
        s.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r.uniform(0.8, 2.4):.1f}" fill="#fff" fill-opacity="{op:.2f}"/>')
    return "".join(s)


def cordillera(base, alto, picos, semilla, color, op=1.0, dentado=0.35):
    """Silueta de montañas andinas: picos irregulares con laderas quebradas."""
    r = random.Random(semilla)
    pts = [(0, H), (0, base)]
    x = 0
    paso = W / picos
    while x < W:
        cima = base - alto * r.uniform(0.35, 1.0)
        xc = x + paso * r.uniform(0.35, 0.65)
        # ladera de subida con quiebres
        for k in range(1, 4):
            pts.append((x + (xc - x) * k / 4, base - (base - cima) * (k / 4) ** 0.9 + r.uniform(-1, 1) * alto * dentado * 0.15))
        pts.append((xc, cima))
        for k in range(1, 4):
            pts.append((xc + (x + paso - xc) * k / 4, cima + (base - cima) * (k / 4) ** 1.1 * r.uniform(0.6, 0.95)))
        x += paso
    pts += [(W, base), (W, H)]
    d = "M " + " L ".join(f"{px:.1f} {py:.1f}" for px, py in pts) + " Z"
    return f'<path d="{d}" fill="{color}" fill-opacity="{op}"/>'


def halo_circuitos(cx, cy, r_ini, r_fin, n, semilla, op):
    """Pistas de circuito enormes y tenues saliendo del sol (como sus rayos)."""
    rnd = random.Random(semilla)
    s = []
    for i in range(n):
        a = 2 * math.pi * i / n + rnd.uniform(-0.02, 0.02)
        r1 = r_ini + rnd.uniform(0, 60)
        r2 = r1 + rnd.uniform(0.35, 1.0) * (r_fin - r_ini)
        codo = r1 + (r2 - r1) * rnd.uniform(0.3, 0.6)
        da = rnd.choice([-1, 1]) * rnd.uniform(0.015, 0.035)
        p = [(cx + r1 * math.cos(a), cy + r1 * math.sin(a)), (cx + codo * math.cos(a), cy + codo * math.sin(a)),
             (cx + (codo + 40) * math.cos(a + da), cy + (codo + 40) * math.sin(a + da)),
             (cx + r2 * math.cos(a + da), cy + r2 * math.sin(a + da))]
        d = "M " + " L ".join(f"{x:.1f} {y:.1f}" for x, y in p)
        s.append(f'<path d="{d}" fill="none" stroke="#ffc760" stroke-opacity="{op:.3f}" stroke-width="3" stroke-linejoin="round"/>')
        ex, ey = p[-1]
        if i % 2:
            s.append(f'<circle cx="{ex:.1f}" cy="{ey:.1f}" r="7" fill="none" stroke="#ffc760" stroke-opacity="{op:.3f}" stroke-width="3"/>')
        else:
            s.append(f'<circle cx="{ex:.1f}" cy="{ey:.1f}" r="5.5" fill="#ffc760" fill-opacity="{op:.3f}"/>')
    return "".join(s)


def amanecer():
    cx, cy = W / 2, 760
    s = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}"><defs>',
         '<linearGradient id="cielo" x1="0" y1="0" x2="0" y2="1">'
         '<stop offset="0" stop-color="#070b24"/><stop offset="0.30" stop-color="#1d1545"/>'
         '<stop offset="0.52" stop-color="#5a2552"/><stop offset="0.68" stop-color="#b8484a"/>'
         '<stop offset="0.80" stop-color="#f08a3c"/><stop offset="1" stop-color="#ffc35a"/></linearGradient>',
         f'<radialGradient id="brillo" cx="{cx}" cy="{cy}" r="1150" gradientUnits="userSpaceOnUse">'
         '<stop offset="0" stop-color="#ffe7a3" stop-opacity="0.85"/><stop offset="0.18" stop-color="#ffc35a" stop-opacity="0.55"/>'
         '<stop offset="0.45" stop-color="#f08a3c" stop-opacity="0.18"/><stop offset="1" stop-color="#f08a3c" stop-opacity="0"/></radialGradient>',
         '<linearGradient id="niebla" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffb35a" stop-opacity="0"/>'
         '<stop offset="1" stop-color="#ffb35a" stop-opacity="0.35"/></linearGradient>',
         '</defs>',
         f'<rect width="{W}" height="{H}" fill="url(#cielo)"/>',
         estrellas(260, 700, 7),
         f'<rect width="{W}" height="{H}" fill="url(#brillo)"/>',
         halo_circuitos(cx, cy, 420, 1250, 72, 3, 0.10),
         f'<circle cx="{cx}" cy="{cy}" r="470" fill="none" stroke="#ffd98a" stroke-opacity="0.10" stroke-width="2"/>',
         f'<circle cx="{cx}" cy="{cy}" r="560" fill="none" stroke="#ffd98a" stroke-opacity="0.06" stroke-width="2"/>',
         sol(cx, cy, 3.6, id_="s1"),
         # cordilleras (de lejos a cerca)
         cordillera(1440, 250, 7, 11, "#8a3d52", 0.80),
         f'<rect y="1250" width="{W}" height="260" fill="url(#niebla)"/>',
         cordillera(1540, 230, 9, 23, "#3a1838"),
         cordillera(1640, 190, 6, 31, "#1c0d22"),
         cordillera(1740, 110, 11, 47, "#0c0610"),
         "</svg>"]
    return "".join(s)


def noche():
    cx, cy = W / 2, H / 2 - 30
    s = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}"><defs>',
         f'<radialGradient id="fondo" cx="{cx}" cy="{cy}" r="1900" gradientUnits="userSpaceOnUse">'
         '<stop offset="0" stop-color="#2a2016"/><stop offset="0.35" stop-color="#15121a"/>'
         '<stop offset="1" stop-color="#08080c"/></radialGradient>',
         f'<radialGradient id="brillo" cx="{cx}" cy="{cy}" r="760" gradientUnits="userSpaceOnUse">'
         '<stop offset="0" stop-color="#ffc35a" stop-opacity="0.45"/><stop offset="0.5" stop-color="#f08a3c" stop-opacity="0.10"/>'
         '<stop offset="1" stop-color="#f08a3c" stop-opacity="0"/></radialGradient>',
         '</defs>',
         f'<rect width="{W}" height="{H}" fill="url(#fondo)"/>',
         estrellas(180, H, 5, 0.35),
         halo_circuitos(cx, cy, 380, 1500, 96, 9, 0.13),
         f'<rect width="{W}" height="{H}" fill="url(#brillo)"/>',
         *[f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="#ffd98a" stroke-opacity="{o}" stroke-width="2"/>'
           for r, o in [(430, 0.12), (520, 0.07), (640, 0.04)]],
         sol(cx, cy, 3.3, tinta="#120f0c", id_="s2"),
         "</svg>"]
    return "".join(s)


def guardar(nombre, svg):
    tmp = tempfile.mkdtemp()
    ruta_svg, ruta_png = os.path.join(tmp, "f.svg"), os.path.join(tmp, "f.png")
    open(ruta_svg, "w").write(svg)
    subprocess.run(["rsvg-convert", ruta_svg, "-o", ruta_png], check=True)
    jpg = os.path.join(DEST, nombre)
    # Un poco de grano evita las bandas del degradado en pantallas de 8 bits
    subprocess.run(["magick", ruta_png, "-attenuate", "0.35", "+noise", "Uniform", "-strip",
                    "-quality", "88", "-sampling-factor", "4:2:0", jpg], check=True)
    subprocess.run(["magick", jpg, "-resize", "232x160^", "-gravity", "center", "-extent", "232x160",
                    "-strip", "-quality", "85", os.path.join(DEST, "thumbnails", nombre)], check=True)
    print(jpg, os.path.getsize(jpg) // 1024, "KB")


if __name__ == "__main__":
    guardar("05-sol-de-inti.jpg", amanecer())
    guardar("06-sol-de-inti-noche.jpg", noche())
