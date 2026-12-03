#!/usr/bin/env python3
"""Inti OS - propuestas de iconos para las apps propias.

Cuatro familias, todas con la misma forma (cuadrado redondeado tipo
«squircle») y los mismos símbolos dibujados, para que se vean como un juego:
  02 Gota de cristal  - color vivo con cristal líquido encima (brillo y borde)
  03 Andino           - colores de tejido andino y una franja en zigzag
  04 Tinte oscuro     - cristal oscuro con el símbolo en color
  05 Claro            - blanco con el símbolo en color (tipo Windows 11)
01 muestra los iconos de ahora. Necesita numpy y Pillow. Uso: python3 generar.py"""
import math, os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.join(AQUI, "../..")
ICONOS = os.path.join(RAIZ, "apps/titan-shell/icons")
FONDO = os.path.join(RAIZ, "iso/titan/airootfs/usr/share/titan/wallpapers/01-machu-picchu.jpg")
FUENTES = "/usr/share/fonts/noto/"
G = 1024                     # lienzo del símbolo (se reduce después)

# nombre visible, símbolo, degradado (arriba, abajo), color andino, icono actual
APPS = [
    ("Explorador", "carpeta", ("#5ac8fa", "#0a6cff"), "#1f7a8c", "finder"),
    ("Ajustes", "engranaje", ("#a3abb8", "#4b525e"), "#5c4b51", "system"),
    ("Terminal", "terminal", ("#454b58", "#111419"), "#2b2d42", "terminal"),
    ("Fotos", "foto", ("#ffc15e", "#ff5e62"), "#d1495b", "pictures"),
    ("Música", "nota", ("#ff6b8b", "#d6195c"), "#b5179e", "music"),
    ("Vídeo", "play", ("#7b86ff", "#3b2fc4"), "#3a0ca3", "video"),
    ("Calendario", "calendario", ("#ff7a6b", "#e5383b"), "#c1121f", "calendar"),
    ("Calculadora", "calculadora", ("#ffb347", "#f77f00"), "#e36414", "calculator"),
    ("Reloj", "reloj", ("#3b4252", "#0d1017"), "#283618", "clock"),
    ("Monitor", "pulso", ("#4ade80", "#0f9d58"), "#2a9d8f", "monitor"),
    ("App Store", "bolsa", ("#38bdf8", "#4338ca"), "#0077b6", "apps-folder"),
    ("Bienvenida", "sol", ("#ffd166", "#f77f00"), "#e9a400", None),
    ("Acerca de", "info", ("#22d3ee", "#0e7490"), "#118ab2", "about"),
    ("Manual", "libro", ("#c084fc", "#7e22ce"), "#7209b7", "about"),
    ("Atajos", "atajos", ("#94a3b8", "#475569"), "#6c584c", "system"),
    ("Teclado", "teclado", ("#7c8aa3", "#334155"), "#386641", None),
    ("Informe", "informe", ("#2dd4bf", "#0f766e"), "#0b6e4f", "system"),
    ("Grabar", "grabar", ("#ff8a80", "#c62828"), "#9d0208", None),
    ("Instalar Inti", "instalar", ("#fdba74", "#ea580c"), "#dc2f02", None),
    ("Papelera", "papelera", ("#d5dbe3", "#6b7686"), "#495057", "trash"),
]


def rgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


# ------------------------------------------------------------ forma
def squircle(lado, n=5.0, margen=0.0):
    k = 4
    t = (np.arange(lado * k) + 0.5) / (lado * k) * 2 - 1
    xx, yy = np.meshgrid(t, t)
    r = 1 - margen
    m = (np.abs(xx / r) ** n + np.abs(yy / r) ** n) <= 1
    im = Image.fromarray((m * 255).astype(np.uint8)).resize((lado, lado), Image.LANCZOS)
    return im


def degradado(lado, a, b, angulo=90):
    a, b = np.array(rgb(a), np.float32), np.array(rgb(b), np.float32)
    t = np.linspace(0, 1, lado, dtype=np.float32)
    tt = np.tile(t[:, None], (1, lado))
    if angulo == 45:
        tt = (tt + np.tile(t[None, :], (lado, 1))) / 2
    arr = a * (1 - tt[..., None]) + b * tt[..., None]
    return Image.fromarray(arr.astype(np.uint8), "RGB")


# ------------------------------------------------------------ símbolos (blanco sobre negro, 1024)
def simbolo(nombre):
    im = Image.new("L", (G, G), 0)
    d = ImageDraw.Draw(im)
    c = G / 2
    B = 255

    def rr(x0, y0, x1, y1, r, fill=B, outline=None, w=0):
        d.rounded_rectangle([x0, y0, x1, y1], r, fill=fill, outline=outline, width=w)

    def linea(pts, w):
        d.line(pts, fill=B, width=w, joint="curve")
        for x, y in (pts[0], pts[-1]):
            d.ellipse([x - w / 2, y - w / 2, x + w / 2, y + w / 2], fill=B)

    if nombre == "carpeta":
        rr(230, 300, 520, 420, 40)
        rr(230, 360, 794, 720, 56)
        d.rounded_rectangle([230, 440, 794, 470], 10, fill=0)
    elif nombre == "engranaje":
        for i in range(8):
            a = i * math.pi / 4
            p = [(c + math.cos(a + s) * r, c + math.sin(a + s) * r)
                 for s, r in ((-0.2, 230), (-0.13, 300), (0.13, 300), (0.2, 230))]
            d.polygon(p, fill=B)
        d.ellipse([c - 240, c - 240, c + 240, c + 240], fill=B)
        d.ellipse([c - 105, c - 105, c + 105, c + 105], fill=0)
    elif nombre == "terminal":
        linea([(300, 380), (430, 500), (300, 620)], 64)
        linea([(500, 640), (720, 640)], 64)
    elif nombre == "foto":
        rr(220, 260, 804, 764, 70, fill=None, outline=B, w=52)
        d.ellipse([570, 340, 690, 460], fill=B)
        d.polygon([(250, 740), (440, 470), (620, 740)], fill=B)
        d.polygon([(500, 740), (640, 560), (780, 740)], fill=B)
    elif nombre == "nota":
        d.polygon([(420, 300), (740, 240), (740, 330), (420, 390)], fill=B)
        rr(400, 300, 450, 680, 20)
        rr(700, 250, 750, 620, 20)
        d.ellipse([290, 610, 450, 740], fill=B)
        d.ellipse([590, 550, 750, 680], fill=B)
    elif nombre == "play":
        d.polygon([(400, 290), (760, 512), (400, 734)], fill=B)
        im = im.filter(ImageFilter.GaussianBlur(14)).point(lambda v: 255 if v > 120 else 0)
        d = ImageDraw.Draw(im)
    elif nombre == "calendario":
        rr(240, 260, 784, 780, 70, fill=None, outline=B, w=48)
        rr(240, 260, 784, 400, 70)
        d.rectangle([240, 340, 784, 400], fill=B)
        f = ImageFont.truetype(FUENTES + "NotoSans-Bold.ttf", 300)
        d.text((c, 600), "2", font=f, fill=B, anchor="mm")
        for x in (380, 644):
            rr(x - 22, 210, x + 22, 320, 22)
    elif nombre == "calculadora":
        w = 58
        linea([(330, 300), (330, 440)], w); linea([(260, 370), (400, 370)], w)
        linea([(630, 370), (770, 370)], w)
        linea([(275, 590), (385, 700)], w); linea([(385, 590), (275, 700)], w)
        linea([(630, 610), (770, 610)], w); linea([(630, 690), (770, 690)], w)
    elif nombre == "reloj":
        d.ellipse([220, 220, 804, 804], outline=B, width=48)
        for i in range(12):
            a = i * math.pi / 6
            r0 = 230 if i % 3 else 210
            linea([(c + math.cos(a) * r0, c + math.sin(a) * r0), (c + math.cos(a) * 250, c + math.sin(a) * 250)], 22)
        linea([(c, c), (c, 340)], 44)
        linea([(c, c), (c + 130, c + 70)], 44)
        d.ellipse([c - 34, c - 34, c + 34, c + 34], fill=B)
    elif nombre == "pulso":
        linea([(220, 540), (380, 540), (450, 380), (560, 700), (630, 470), (680, 540), (804, 540)], 56)
    elif nombre == "bolsa":
        rr(260, 380, 764, 780, 60)
        d.arc([380, 220, 644, 500], 180, 360, fill=B, width=48)
        d.ellipse([370, 440, 420, 490], fill=0); d.ellipse([604, 440, 654, 490], fill=0)
    elif nombre == "sol":
        d.ellipse([c - 150, c - 150, c + 150, c + 150], fill=B)
        for i in range(12):
            a = i * math.pi / 6
            linea([(c + math.cos(a) * 210, c + math.sin(a) * 210), (c + math.cos(a) * 310, c + math.sin(a) * 310)], 44)
    elif nombre == "info":
        d.ellipse([c - 40, 270, c + 40, 350], fill=B)
        rr(c - 42, 410, c + 42, 760, 42)
    elif nombre == "libro":
        d.polygon([(220, 320), (500, 360), (500, 760), (220, 720)], fill=B)
        d.polygon([(524, 360), (804, 320), (804, 720), (524, 760)], fill=B)
        for y in (450, 530, 610):
            d.line([(560, y), (760, y - 22)], fill=0, width=22)
    elif nombre == "atajos":
        rr(200, 380, 440, 620, 50, fill=None, outline=B, w=40)
        rr(584, 380, 824, 620, 50, fill=None, outline=B, w=40)
        linea([(512, 450), (512, 550)], 36); linea([(462, 500), (562, 500)], 36)
        f = ImageFont.truetype(FUENTES + "NotoSans-Bold.ttf", 120)
        d.text((320, 500), "Ctrl"[0], font=f, fill=B, anchor="mm")
        d.text((704, 500), "C", font=f, fill=B, anchor="mm")
    elif nombre == "teclado":
        rr(190, 330, 834, 700, 60, fill=None, outline=B, w=40)
        for fila, (y, n) in enumerate(((400, 7), (480, 7))):
            for i in range(n):
                x = 262 + i * 83
                rr(x, y, x + 52, y + 46, 12)
        rr(350, 580, 674, 626, 16)
    elif nombre == "informe":
        rr(280, 240, 744, 800, 60, fill=None, outline=B, w=44)
        rr(420, 200, 604, 290, 30)
        for y in (420, 520):
            linea([(370, y), (650, y)], 40)
        linea([(370, 640), (450, 700), (640, 590)], 44)
    elif nombre == "grabar":
        d.ellipse([220, 220, 804, 804], outline=B, width=48)
        d.ellipse([c - 160, c - 160, c + 160, c + 160], fill=B)
    elif nombre == "instalar":
        linea([(c, 220), (c, 560)], 64)
        linea([(370, 430), (c, 570), (654, 430)], 64)
        linea([(250, 620), (250, 760), (774, 760), (774, 620)], 56)
    elif nombre == "papelera":
        rr(230, 270, 794, 340, 30)
        rr(420, 210, 604, 290, 30)
        d.polygon([(290, 370), (734, 370), (690, 790), (334, 790)], fill=B)
        for x in (420, 512, 604):
            d.line([(x, 440), (x, 720)], fill=0, width=30)
    return im


# ------------------------------------------------------------ estilos
def reducir_simbolo(nombre, lado, escala=0.84):
    s = simbolo(nombre).resize((round(lado * escala), round(lado * escala)), Image.LANCZOS)
    m = Image.new("L", (lado, lado), 0)
    o = (lado - s.width) // 2
    m.paste(s, (o, o))
    return m


def brillo_cristal(lado, forma, fuerza=1.0):
    """Borde de luz arriba-izquierda, sombra suave abajo y reflejo en gota."""
    f = np.asarray(forma, np.float32) / 255
    interior = np.asarray(forma.filter(ImageFilter.MinFilter(5)), np.float32) / 255
    borde = np.clip(f - interior, 0, 1)
    yy = np.linspace(-1, 1, lado, dtype=np.float32)[:, None]
    xx = np.linspace(-1, 1, lado, dtype=np.float32)[None, :]
    luz = np.clip(-(yy * 0.85 + xx * 0.5), 0, 1)
    capa = np.zeros((lado, lado, 4), np.float32)
    capa[..., :3] = 1
    a = borde * (0.25 + 0.75 * luz) * 0.9
    # reflejo de gota: elipse suave arriba
    gota = np.exp(-(((xx + 0.05) / 0.75) ** 2 + ((yy + 0.62) / 0.32) ** 2) * 2.2) * 0.38
    a = np.maximum(a, gota * f)
    # luz que entra por abajo (cáustica)
    a = np.maximum(a, np.exp(-(((xx) / 0.6) ** 2 + ((yy - 0.92) / 0.12) ** 2) * 2) * 0.22 * f)
    capa[..., 3] = np.clip(a * fuerza, 0, 1)
    return Image.fromarray((capa * 255).astype(np.uint8), "RGBA")


def sombra_simbolo(m, lado, desp=0.012, op=70):
    s = m.filter(ImageFilter.GaussianBlur(lado * 0.02)).point(lambda v: v * op // 255)
    out = Image.new("L", m.size, 0)
    out.paste(s, (0, round(lado * desp)))
    return out


def estilo_cristal(app, lado):
    nombre, sim, (a, b), _, _ = app
    forma = squircle(lado, margen=0.04)
    fondo = degradado(lado, a, b, 45).convert("RGBA")
    # leve «refracción»: el color se aclara hacia el centro como en una gota
    yy = np.linspace(-1, 1, lado)[:, None]; xx = np.linspace(-1, 1, lado)[None, :]
    centro = (np.exp(-(xx ** 2 + (yy + 0.1) ** 2) * 1.6) * 60).astype(np.uint8)
    fondo.alpha_composite(Image.merge("RGBA", [Image.new("L", (lado, lado), 255)] * 3 + [Image.fromarray(centro)]))
    m = reducir_simbolo(sim, lado)
    negro = Image.new("RGBA", (lado, lado), (0, 0, 0, 255))
    fondo.paste(negro, (0, 0), sombra_simbolo(m, lado))
    blanco = Image.new("RGBA", (lado, lado), (255, 255, 255, 255))
    fondo.paste(blanco, (0, 0), m)
    fondo.alpha_composite(brillo_cristal(lado, forma))
    fondo.putalpha(forma)
    return fondo


def estilo_andino(app, lado):
    nombre, sim, _, col, _ = app
    forma = squircle(lado, margen=0.04)
    c = np.array(rgb(col), np.float32)
    claro = tuple(np.clip(c * 1.25 + 20, 0, 255).astype(int))
    oscuro = tuple(np.clip(c * 0.75, 0, 255).astype(int))
    fondo = degradado(lado, "#%02x%02x%02x" % claro, "#%02x%02x%02x" % oscuro).convert("RGBA")
    d = ImageDraw.Draw(fondo)
    # franja de tejido: zigzag y rombos (chakana simplificada)
    y0, h = lado * 0.80, lado * 0.09
    d.rectangle([0, y0 - lado * 0.015, lado, y0 + h + lado * 0.015], fill=(255, 255, 255, 60))
    paso = lado / 8
    for i in range(9):
        x = i * paso
        d.polygon([(x, y0 + h), (x + paso / 2, y0), (x + paso, y0 + h)], fill=(255, 214, 102, 255))
        d.polygon([(x + paso / 2, y0 + h * 0.45), (x + paso * 0.62, y0 + h * 0.72),
                   (x + paso / 2, y0 + h * 0.99), (x + paso * 0.38, y0 + h * 0.72)], fill=(200, 30, 60, 255))
    m = reducir_simbolo(sim, lado, 0.72)
    m2 = Image.new("L", (lado, lado), 0)
    m2.paste(m, (0, -round(lado * 0.06)))
    fondo.paste(Image.new("RGBA", (lado, lado), (0, 0, 0, 255)), (0, 0), sombra_simbolo(m2, lado, op=60))
    fondo.paste(Image.new("RGBA", (lado, lado), (255, 255, 255, 255)), (0, 0), m2)
    fondo.alpha_composite(brillo_cristal(lado, forma, 0.45))
    fondo.putalpha(forma)
    return fondo


def estilo_tinte(app, lado):
    nombre, sim, (a, b), _, _ = app
    forma = squircle(lado, margen=0.04)
    fondo = degradado(lado, "#2a2f39", "#111318").convert("RGBA")
    m = reducir_simbolo(sim, lado)
    if sum(rgb(a)) < 3 * 110:          # apps de color oscuro: símbolo claro
        a, b = "#ffffff", "#aeb6c4"
    color = degradado(lado, a, b, 45).convert("RGBA")
    brillo = m.filter(ImageFilter.GaussianBlur(lado * 0.05)).point(lambda v: v * 90 // 255)
    fondo.paste(color, (0, 0), brillo)            # el símbolo ilumina el cristal
    fondo.paste(color, (0, 0), m)
    fondo.alpha_composite(brillo_cristal(lado, forma, 0.8))
    fondo.putalpha(forma)
    return fondo


def estilo_claro(app, lado):
    nombre, sim, (a, b), _, _ = app
    forma = squircle(lado, margen=0.04)
    fondo = degradado(lado, "#ffffff", "#e9edf2").convert("RGBA")
    m = reducir_simbolo(sim, lado)
    fondo.paste(Image.new("RGBA", (lado, lado), (0, 0, 0, 255)), (0, 0), sombra_simbolo(m, lado, op=35))
    fondo.paste(degradado(lado, a, b, 45).convert("RGBA"), (0, 0), m)
    fondo.alpha_composite(brillo_cristal(lado, forma, 0.5))
    fondo.putalpha(forma)
    return fondo


def estilo_actual(app, lado):
    ruta = os.path.join(ICONOS, (app[4] or "") + ".png")
    if not app[4] or not os.path.exists(ruta):
        im = Image.new("RGBA", (lado, lado), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        d.rounded_rectangle([lado * 0.1, lado * 0.1, lado * 0.9, lado * 0.9], lado * 0.2,
                            outline=(255, 255, 255, 120), width=max(2, lado // 50))
        f = ImageFont.truetype(FUENTES + "NotoSans-Regular.ttf", lado // 7)
        d.text((lado / 2, lado / 2), "del sistema", font=f, fill=(255, 255, 255, 170), anchor="mm")
        return im
    return Image.open(ruta).convert("RGBA").resize((lado, lado), Image.LANCZOS)


ESTILOS = [
    ("01-actual", "Iconos de ahora", estilo_actual),
    ("02-gota-de-cristal", "Gota de cristal", estilo_cristal),
    ("03-andino", "Andino", estilo_andino),
    ("04-tinte-oscuro", "Tinte oscuro", estilo_tinte),
    ("05-claro", "Claro", estilo_claro),
]


# ------------------------------------------------------------ hojas
def fondo_hoja(w, h, oscuro=0.45):
    im = Image.open(FONDO).convert("RGB")
    esc = max(w / im.width, h / im.height)
    im = im.resize((round(im.width * esc), round(im.height * esc)), Image.LANCZOS)
    im = im.crop(((im.width - w) // 2, (im.height - h) // 2, (im.width - w) // 2 + w, (im.height - h) // 2 + h))
    im = im.filter(ImageFilter.GaussianBlur(30))
    return Image.blend(im, Image.new("RGB", (w, h), (10, 12, 16)), oscuro).convert("RGBA")


def sombra_icono(hoja, icono, x, y):
    m = round(icono.width * 0.25)
    a = Image.new("L", (icono.width + 2 * m, icono.height + 2 * m), 0)
    a.paste(icono.split()[3], (m, m))
    a = a.filter(ImageFilter.GaussianBlur(icono.width * 0.06)).point(lambda v: v * 110 // 255)
    s = Image.new("RGBA", a.size, (0, 0, 0, 255)); s.putalpha(a)
    hoja.alpha_composite(s, (x - m, y - m + round(icono.width * 0.05)))
    hoja.alpha_composite(icono, (x, y))


def hoja_estilo(nombre, titulo, fn):
    cols, lado, cw, ch = 5, 150, 260, 230
    filas = math.ceil(len(APPS) / cols)
    w, h = cols * cw + 80, filas * ch + 150
    hoja = fondo_hoja(w, h)
    d = ImageDraw.Draw(hoja)
    d.text((50, 50), titulo, font=ImageFont.truetype(FUENTES + "NotoSans-Bold.ttf", 40), fill=(255, 255, 255))
    f = ImageFont.truetype(FUENTES + "NotoSans-Medium.ttf", 22)
    for i, app in enumerate(APPS):
        x = 40 + (i % cols) * cw + (cw - lado) // 2
        y = 130 + (i // cols) * ch
        sombra_icono(hoja, fn(app, lado * 2).resize((lado, lado), Image.LANCZOS), x, y)
        d.text((x + lado / 2, y + lado + 30), app[0], font=f, fill=(255, 255, 255), anchor="mm")
    ruta = os.path.join(AQUI, nombre + ".png")
    hoja.convert("RGB").save(ruta, optimize=True)
    print(ruta)


def comparativa():
    muestra = [a for a in APPS if a[0] in ("Explorador", "Ajustes", "Terminal", "Fotos", "Música", "Vídeo",
                                           "Calendario", "Calculadora", "Reloj", "Monitor", "App Store")]
    lado, paso = 104, 120
    w = 330 + len(muestra) * paso + 30
    h = 60 + len(ESTILOS) * 150
    hoja = fondo_hoja(w, h, 0.35)
    d = ImageDraw.Draw(hoja)
    f = ImageFont.truetype(FUENTES + "NotoSans-Bold.ttf", 28)
    for j, (n, titulo, fn) in enumerate(ESTILOS):
        y = 40 + j * 150
        d.text((40, y + lado / 2), f"{n[:2]}  {titulo}", font=f, fill=(255, 255, 255), anchor="lm")
        for i, app in enumerate(muestra):
            sombra_icono(hoja, fn(app, lado * 2).resize((lado, lado), Image.LANCZOS), 330 + i * paso, y)
    hoja.convert("RGB").save(os.path.join(AQUI, "00-comparativa.png"), optimize=True)


def dock_muestra():
    """Cómo quedaría el Dock de cristal líquido con la «Gota de cristal»."""
    w, h = 1100, 220
    hoja = fondo_hoja(w, h, 0.1)
    apps = [a for a in APPS if a[0] in ("Explorador", "Fotos", "Música", "Vídeo", "Terminal",
                                        "Ajustes", "App Store", "Calendario", "Papelera")]
    lado, paso = 72, 92
    x0 = (w - len(apps) * paso) // 2
    caja = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(caja).rounded_rectangle([x0 - 18, 60, x0 + len(apps) * paso - 2, 160], 50,
                                           fill=(255, 255, 255, 46), outline=(255, 255, 255, 110), width=2)
    hoja.alpha_composite(caja)
    for i, app in enumerate(apps):
        sombra_icono(hoja, estilo_cristal(app, lado * 2).resize((lado, lado), Image.LANCZOS),
                     x0 + i * paso, 74)
    hoja.convert("RGB").save(os.path.join(AQUI, "06-dock-gota-de-cristal.png"), optimize=True)


if __name__ == "__main__" and "--exportar" not in os.sys.argv:
    for n, t, fn in ESTILOS:
        hoja_estilo(n, t, fn)
    comparativa()
    dock_muestra()


# ------------------------------------------------------------ exportar a Inti
# Nombre de fichero de cada app. Los que ya existían conservan su nombre (los
# usa el código); los nuevos dan icono propio a apps que compartían uno.
ARCHIVOS = {
    "Explorador": ["finder"], "Ajustes": ["system"], "Terminal": ["terminal"],
    "Fotos": ["pictures"], "Música": ["music-app", "music"], "Vídeo": ["video"],
    "Calendario": ["calendar"], "Calculadora": ["calculator"], "Reloj": ["clock"],
    "Monitor": ["monitor"], "App Store": ["tienda"], "Bienvenida": ["bienvenida"],
    "Acerca de": ["about"], "Manual": ["manual"], "Atajos": ["atajos"],
    "Teclado": ["teclado"], "Informe": ["informe"], "Grabar": ["grabar"],
    "Instalar Inti": ["instalar"], "Papelera": ["trash"],
}


def exportar(lado=256):
    """Claro (Gota de cristal) en icons/ y oscuro (Tinte oscuro) en icons/oscuro/,
    en el perfil de la ISO y en titan-shell; las copias de las demás apps se ponen
    al día si ya tenían ese fichero."""
    import glob
    perfil = os.path.join(RAIZ, "iso/titan/airootfs/usr/share/titan/icons")
    shell = os.path.join(RAIZ, "apps/titan-shell/icons")
    for app in APPS:
        claro = estilo_cristal(app, lado * 2).resize((lado, lado), Image.LANCZOS)
        oscuro = estilo_tinte(app, lado * 2).resize((lado, lado), Image.LANCZOS)
        for n in ARCHIVOS[app[0]]:
            for base in (perfil, shell):
                os.makedirs(os.path.join(base, "oscuro"), exist_ok=True)
                claro.save(os.path.join(base, n + ".png"), optimize=True)
                oscuro.save(os.path.join(base, "oscuro", n + ".png"), optimize=True)
            for copia in glob.glob(os.path.join(RAIZ, "apps/*/icons", n + ".png")):
                if not copia.startswith(shell):
                    claro.save(copia, optimize=True)
    print("iconos exportados")


if __name__ == "__main__" and "--exportar" in os.sys.argv:
    exportar()
