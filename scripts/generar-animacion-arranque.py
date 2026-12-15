#!/usr/bin/env python3
"""Genera la animacion de carga de Inti OS (Plymouth, tema "titan"), diseno
«Orbita» (disenos/pantalla-carga/02-orbita.png): el sol de Inti con un brillo
dorado y cinco puntos dorados que giran A SU ALREDEDOR con el ritmo de los
puntos de Windows (lentos abajo, rapidos arriba).

  python3 scripts/generar-animacion-arranque.py

Escribe en iso/titan/airootfs/usr/share/titan/plymouth/:
  watermark.png        el sol (vectorial, scripts/sol-inti.py), su brillo y el aro
  throbber-NNNN.png    solo los puntos, del MISMO tamano que watermark.png
Plymouth (two-step) pinta el watermark y encima los throbber-* en bucle; con
el mismo tamano y la misma alineacion quedan uno sobre otro, centrados.
Necesita rsvg-convert y Pillow.
"""
import importlib.util
import math
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw

RAIZ = Path(__file__).resolve().parent.parent
DEST = RAIZ / "iso/titan/airootfs/usr/share/titan/plymouth"

spec = importlib.util.spec_from_file_location("sol", RAIZ / "scripts/sol-inti.py")
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)

FOTOGRAMAS = 60          # 2 s de bucle
LIENZO = 440             # px (a 1080p; Plymouth escala en HiDPI)
SOL = 1.30               # escala del sol (caja de 200 unidades -> 260 px)
ORBITA = 190             # radio de la orbita de los puntos
PUNTO = 6.5              # radio de cada punto
PUNTOS = 5
RETRASO = 0.075          # desfase entre puntos (fraccion del bucle)
SUPER = 4                # sobremuestreo para bordes suaves
ORO = (246, 173, 59, 255)


def avance(u: float) -> float:
    """Vuelta completa con el ritmo de Windows: lento abajo, rapido arriba."""
    u %= 1.0
    return u - 0.85 * math.sin(2 * math.pi * u) / (2 * math.pi)


def fotograma(t: float) -> Image.Image:
    g = LIENZO * SUPER
    im = Image.new("RGBA", (g, g), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    c = g / 2
    for i in range(PUNTOS):
        a = 2 * math.pi * avance(t - i * RETRASO) + math.pi / 2   # empieza abajo
        x = c + ORBITA * SUPER * math.cos(a)
        y = c + ORBITA * SUPER * math.sin(a)
        r = PUNTO * SUPER
        d.ellipse((x - r, y - r, x + r, y + r), fill=ORO)
    return im.resize((LIENZO, LIENZO), Image.LANCZOS)


def watermark(destino: Path) -> None:
    c = LIENZO / 2
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{LIENZO}" height="{LIENZO}" viewBox="0 0 {LIENZO} {LIENZO}">'
           f'<defs><radialGradient id="b" cx="{c}" cy="{c}" r="{c}" gradientUnits="userSpaceOnUse">'
           '<stop offset="0" stop-color="#ffc35a" stop-opacity="0.42"/>'
           '<stop offset="0.55" stop-color="#f08a3c" stop-opacity="0.14"/>'
           '<stop offset="1" stop-color="#f08a3c" stop-opacity="0"/></radialGradient></defs>'
           f'<circle cx="{c}" cy="{c}" r="{c}" fill="url(#b)"/>'
           f'<circle cx="{c}" cy="{c}" r="{ORBITA}" fill="none" stroke="#ffffff" stroke-opacity="0.07" stroke-width="2"/>'
           + m.sol(c, c, SOL, id_="p") + "</svg>")
    with tempfile.TemporaryDirectory() as tmp:
        ruta = Path(tmp) / "w.svg"
        ruta.write_text(svg)
        subprocess.run(["rsvg-convert", str(ruta), "-o", str(destino)], check=True)


def main() -> None:
    DEST.mkdir(parents=True, exist_ok=True)
    for viejo in DEST.glob("throbber-*.png"):
        viejo.unlink()
    for n in range(FOTOGRAMAS):
        fotograma(n / FOTOGRAMAS).save(DEST / f"throbber-{n + 1:04d}.png", optimize=True)
    watermark(DEST / "watermark.png")
    total = sum(f.stat().st_size for f in DEST.glob("*.png")) // 1024
    print(f"{FOTOGRAMAS} fotogramas y watermark.png en {DEST} ({total} KB)")


if __name__ == "__main__":
    main()
