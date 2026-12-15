#!/usr/bin/env python3
"""El sol de Inti en vectorial (SVG), redibujado a partir del logo
(apps/titan-shell/icons/solaris-logo.png): cara dorada con trazos de circuito,
rayos largos alternos (dorados con terminal en aro, oscuros con terminal en
punto, algunos con un codo como una pista de circuito) y rayos cortos en punta.

  python3 scripts/sol-inti.py salida.svg [lado]

Como módulo: sol(cx, cy, escala) devuelve el SVG del sol (caja de 200x200
unidades centrada en cx, cy, multiplicada por escala).
"""
import math
import sys

ORO_CLARO, ORO, ORO_OSC, TINTA = "#ffd36b", "#f6ad3b", "#e08e1c", "#15120e"


def _pol(r, a):
    return r * math.cos(a), r * math.sin(a)


def sol(cx=100, cy=100, escala=1.0, tinta=TINTA, id_="sol"):
    s = [f'<g transform="translate({cx},{cy}) scale({escala}) translate(-100,-100)">',
         f'<defs><radialGradient id="{id_}-cara" cx="0.42" cy="0.38" r="0.7">'
         f'<stop offset="0" stop-color="{ORO_CLARO}"/><stop offset="0.7" stop-color="{ORO}"/>'
         f'<stop offset="1" stop-color="{ORO_OSC}"/></radialGradient></defs>']
    # Rayos cortos en punta (entre los largos)
    n = 32
    for i in range(n):
        a = math.radians(i * 360 / n + 360 / n / 2 - 90)
        largo = 60 if i % 2 == 0 else 52
        ancho = math.radians(4.6)
        p1, p2 = _pol(36, a - ancho), _pol(36, a + ancho)
        p3 = _pol(largo, a)
        s.append(f'<path d="M {100+p1[0]:.2f} {100+p1[1]:.2f} L {100+p3[0]:.2f} {100+p3[1]:.2f} '
                 f'L {100+p2[0]:.2f} {100+p2[1]:.2f} Z" fill="{ORO}"/>')
    # Rayos largos de circuito
    for i in range(n):
        th = i * 360 / n
        a = math.radians(th - 90)
        largo = 68 + 20 * math.cos(math.radians(2 * th)) ** 2
        dorado = i % 2 == 0
        col = ORO if dorado else tinta
        grosor = 3.4 if dorado else 3.0
        r0 = 37
        if i % 3 == 1:          # con codo, como una pista de circuito
            codo = 50
            desvio = math.radians(4 if i % 6 == 1 else -4)
            q0, q1 = _pol(r0, a), _pol(codo, a)
            q2 = _pol(codo + 6, a + desvio)
            q3 = _pol(largo, a + desvio)
            d = (f"M {100+q0[0]:.2f} {100+q0[1]:.2f} L {100+q1[0]:.2f} {100+q1[1]:.2f} "
                 f"L {100+q2[0]:.2f} {100+q2[1]:.2f} L {100+q3[0]:.2f} {100+q3[1]:.2f}")
            fin = q3
        else:
            q0, fin = _pol(r0, a), _pol(largo, a)
            d = f"M {100+q0[0]:.2f} {100+q0[1]:.2f} L {100+fin[0]:.2f} {100+fin[1]:.2f}"
        s.append(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{grosor}" stroke-linecap="round" stroke-linejoin="round"/>')
        fx, fy = 100 + fin[0] + 4.8 * math.cos(a), 100 + fin[1] + 4.8 * math.sin(a)
        if dorado:
            s.append(f'<circle cx="{fx:.2f}" cy="{fy:.2f}" r="4.6" fill="none" stroke="{ORO}" stroke-width="3"/>')
        else:
            s.append(f'<circle cx="{fx:.2f}" cy="{fy:.2f}" r="4" fill="{tinta}"/>')
    # Cara
    s.append(f'<circle cx="100" cy="100" r="36" fill="url(#{id_}-cara)" stroke="{tinta}" stroke-width="3.4"/>')
    linea = f'fill="none" stroke="{tinta}" stroke-width="3.3" stroke-linecap="round" stroke-linejoin="round"'
    # frente: pista central con dos nodos y dos pistas laterales con codo
    s.append(f'<path d="M 100 64.5 L 100 74" {linea}/>')
    s.append(f'<circle cx="100" cy="77.5" r="3.2" fill="none" stroke="{tinta}" stroke-width="2.6"/>')
    s.append(f'<circle cx="100" cy="85.5" r="2.8" fill="{tinta}"/>')
    s.append(f'<path d="M 85 68 L 90 74 L 90 80.5" {linea}/>')
    s.append(f'<path d="M 115 68 L 110 74 L 110 80.5" {linea}/>')
    # ojos almendrados
    for x in (86, 114):
        s.append(f'<path d="M {x-11.5} 96.5 Q {x} 85.5 {x+11.5} 96.5 Q {x} 106 {x-11.5} 96.5 Z" fill="{ORO_CLARO}" {linea[12:]}/>')
    # nariz en T y boca
    s.append(f'<path d="M 95.5 90 L 95.5 112.5 L 107 112.5" {linea}/>')
    s.append(f'<path d="M 90.5 122.5 L 109.5 122.5" {linea}/>')
    s.append("</g>")
    return "\n".join(s)


if __name__ == "__main__":
    salida = sys.argv[1] if len(sys.argv) > 1 else "sol-inti.svg"
    lado = int(sys.argv[2]) if len(sys.argv) > 2 else 512
    with open(salida, "w") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{lado}" height="{lado}" viewBox="0 0 200 200">'
                + sol() + "</svg>")
    print(salida)
