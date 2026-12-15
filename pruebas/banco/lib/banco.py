"""Biblioteca de las pruebas del banco aislado de Inti OS.

Una prueba es un archivo .py que empieza con ``from banco import *`` y usa
estas funciones. Se ejecuta DENTRO de la burbuja que abre ``pruebas/banco/banco``;
no la ejecutes directamente con python.

Resumen:
    app = abrir("titan-calc")          lanza una app y espera su ventana
    v = app.ventana                    {"x", "y", "ancho", "alto", "titulo"}
    clic(x, y)  /  clic_en(app, x, y)  clic en la pantalla / dentro de la ventana
    doble_clic, clic_derecho, mover, arrastrar
    escribir("12+3")                   teclea texto (teclado estadounidense)
    tecla("enter")  /  atajo("super", "tab")
    foto("nombre")  /  foto("nombre", app)   captura de pantalla / de la ventana
    comprobar(condicion, "qué se comprueba")
    esperar(segundos)  /  esperar_hasta(funcion, segundos)
    falsos()                           órdenes que recibieron los programas falsos
    cpu(app)                           tiempo de procesador gastado (en ticks)
    archivo_casa("ruta")               ruta dentro de la carpeta personal falsa
    cambio(foto_a, foto_b, zona)       % de píxeles distintos entre dos capturas
"""
import atexit
import json
import os
import socket
import struct
import subprocess
import sys
import time

__all__ = [
    "abrir", "clic", "clic_en", "doble_clic", "clic_derecho", "mover", "arrastrar",
    "escribir", "tecla", "atajo", "foto", "comprobar", "esperar", "esperar_hasta",
    "falsos", "cpu", "archivo_casa", "cambio", "ventanas", "registrar", "RESULTADOS", "ANCHO", "ALTO",
]

if "BANCO_RESULTADOS" not in os.environ:
    sys.exit("Esta prueba se ejecuta con el banco:  pruebas/banco/banco ejecutar <prueba>")

RESULTADOS = os.environ["BANCO_RESULTADOS"]
COMPOSITOR = os.environ.get("BANCO_COMPOSITOR", "wayfire")
ANCHO, ALTO = (int(n) for n in os.environ.get("BANCO_RES", "1366x768").split("x"))
_APPS = os.environ.get("BANCO_APPS", "")
_RAIZ = os.environ.get("BANCO_RAIZ", "")

_resultados = {"ok": 0, "fallo": 0}
_abiertas = []


def registrar(texto):
    """Escribe una línea en resumen.txt (y en la salida de la prueba)."""
    print(texto, flush=True)
    with open(os.path.join(RESULTADOS, "resumen.txt"), "a", encoding="utf-8") as f:
        f.write(texto + "\n")


# ------------------------------------------------------------------ Wayfire IPC
def _ipc(metodo, datos=None):
    if COMPOSITOR != "wayfire":
        raise RuntimeError("labwc no permite simular el ratón ni el teclado: usa solo foto() y esperar()")
    s = socket.socket(socket.AF_UNIX)
    s.connect(os.environ["WAYFIRE_SOCKET"])
    m = json.dumps({"method": metodo, "data": datos or {}}).encode()
    s.sendall(struct.pack("<I", len(m)) + m)
    n = struct.unpack("<I", _leer(s, 4))[0]
    r = json.loads(_leer(s, n))
    s.close()
    if isinstance(r, dict) and r.get("result") == "error":
        raise RuntimeError(f"Wayfire rechazó {metodo}: {r.get('error')}")
    return r


def _leer(s, n):
    b = b""
    while len(b) < n:
        trozo = s.recv(n - len(b))
        if not trozo:
            raise RuntimeError("Wayfire cerró la conexión")
        b += trozo
    return b


def ventanas():
    """Lista de ventanas abiertas: [{"pid", "app_id", "titulo", "x", "y", "ancho", "alto"}]."""
    if COMPOSITOR != "wayfire":
        return []
    vistas = _ipc("window-rules/list-views")
    out = []
    for v in vistas:
        if v.get("role") not in (None, "toplevel") or not v.get("mapped", True):
            continue
        g = v.get("geometry", {})
        out.append({"pid": v.get("pid"), "app_id": v.get("app-id", ""), "titulo": v.get("title", ""),
                    "x": round(g.get("x", 0)), "y": round(g.get("y", 0)),
                    "ancho": round(g.get("width", 0)), "alto": round(g.get("height", 0))})
    return out


# ------------------------------------------------------------------ apps
class App:
    def __init__(self, nombre, proc):
        self.nombre, self.proc, self.ventana = nombre, proc, None

    @property
    def pid(self):
        return self.proc.pid

    def vivo(self):
        return self.proc.poll() is None

    def actualizar(self):
        """Vuelve a leer la posición y el tamaño de su ventana."""
        for v in ventanas():
            if v["pid"] == self.pid:
                self.ventana = v
        return self.ventana

    def cerrar(self):
        if self.vivo():
            self.proc.terminate()
            try:
                self.proc.wait(3)
            except subprocess.TimeoutExpired:
                self.proc.kill()


def abrir(nombre, *argumentos, esperar_ventana=True, tiempo=30):
    """Lanza una app y espera a que aparezca su ventana.

    Si ``nombre`` es una app de apps/ (p. ej. "titan-calc") se usa la versión
    compilada para el banco; si no, se busca como programa normal.
    """
    ruta = os.path.join(_APPS, nombre, nombre)
    if not os.path.exists(ruta):
        ruta = nombre
    log = open(os.path.join(RESULTADOS, f"{nombre}.log"), "a")
    proc = subprocess.Popen([ruta, *argumentos], stdout=log, stderr=subprocess.STDOUT)
    app = App(nombre, proc)
    _abiertas.append(app)
    if esperar_ventana and COMPOSITOR == "wayfire":
        if not esperar_hasta(app.actualizar, tiempo):
            registrar(f"FALLO: {nombre} no abrió ninguna ventana en {tiempo} s (mira {nombre}.log)")
            _resultados["fallo"] += 1
            raise SystemExit(1)
        esperar(0.8)  # que termine de dibujarse
        app.actualizar()
    elif esperar_ventana:
        esperar(4)
    return app


@atexit.register
def _final():
    for a in _abiertas:
        a.cerrar()
    if _resultados["ok"] or _resultados["fallo"]:
        registrar(f"-- {_resultados['ok']} correctas, {_resultados['fallo']} fallos")
    if _resultados["fallo"]:
        sys.stdout.flush()
        os._exit(1)  # código de salida 1 si hubo algún FALLO


# ------------------------------------------------------------------ ratón
_BOTONES = {"izquierdo": "BTN_LEFT", "derecho": "BTN_RIGHT", "medio": "BTN_MIDDLE"}


def mover(x, y):
    _ipc("stipc/move_cursor", {"x": x, "y": y})
    time.sleep(0.05)


def _boton(b, pulsado):
    _ipc("stipc/feed_button", {"combo": _BOTONES.get(b, b), "mode": "press" if pulsado else "release"})
    time.sleep(0.05)


def clic(x, y, boton="izquierdo"):
    mover(x, y)
    _boton(boton, True)
    _boton(boton, False)
    time.sleep(0.25)


def clic_derecho(x, y):
    clic(x, y, "derecho")


def doble_clic(x, y):
    mover(x, y)
    for _ in range(2):
        _boton("izquierdo", True)
        _boton("izquierdo", False)
    time.sleep(0.25)


def clic_en(app, x, y, boton="izquierdo"):
    """Clic en (x, y) medido desde la esquina superior izquierda de la ventana."""
    v = app.actualizar() if isinstance(app, App) else app
    clic(v["x"] + x, v["y"] + y, boton)


def arrastrar(x0, y0, x1, y1, pasos=15, soltar=True):
    mover(x0, y0)
    _boton("izquierdo", True)
    for i in range(1, pasos + 1):
        mover(x0 + (x1 - x0) * i / pasos, y0 + (y1 - y0) * i / pasos)
    if soltar:
        _boton("izquierdo", False)
    time.sleep(0.25)


# ------------------------------------------------------------------ teclado
_NOMBRES = {
    "super": "KEY_LEFTMETA", "win": "KEY_LEFTMETA", "ctrl": "KEY_LEFTCTRL", "control": "KEY_LEFTCTRL",
    "alt": "KEY_LEFTALT", "altgr": "KEY_RIGHTALT", "shift": "KEY_LEFTSHIFT", "mayus": "KEY_LEFTSHIFT",
    "enter": "KEY_ENTER", "intro": "KEY_ENTER", "esc": "KEY_ESC", "tab": "KEY_TAB", "espacio": "KEY_SPACE",
    "borrar": "KEY_BACKSPACE", "supr": "KEY_DELETE", "arriba": "KEY_UP", "abajo": "KEY_DOWN",
    "izquierda": "KEY_LEFT", "derecha": "KEY_RIGHT", "inicio": "KEY_HOME", "fin": "KEY_END",
    "repag": "KEY_PAGEUP", "avpag": "KEY_PAGEDOWN", "imprpant": "KEY_SYSRQ",
}
_SIMBOLOS = {  # carácter -> (tecla, con mayúsculas) en teclado estadounidense
    " ": ("KEY_SPACE", 0), "\n": ("KEY_ENTER", 0), "\t": ("KEY_TAB", 0), ".": ("KEY_DOT", 0),
    ",": ("KEY_COMMA", 0), "-": ("KEY_MINUS", 0), "_": ("KEY_MINUS", 1), "=": ("KEY_EQUAL", 0),
    "+": ("KEY_EQUAL", 1), "/": ("KEY_SLASH", 0), "?": ("KEY_SLASH", 1), ";": ("KEY_SEMICOLON", 0),
    ":": ("KEY_SEMICOLON", 1), "'": ("KEY_APOSTROPHE", 0), '"': ("KEY_APOSTROPHE", 1),
    "*": ("KEY_8", 1), "(": ("KEY_9", 1), ")": ("KEY_0", 1), "!": ("KEY_1", 1), "@": ("KEY_2", 1),
    "#": ("KEY_3", 1), "%": ("KEY_5", 1), "&": ("KEY_7", 1), "[": ("KEY_LEFTBRACE", 0),
    "]": ("KEY_RIGHTBRACE", 0), "\\": ("KEY_BACKSLASH", 0),
}


def _codigo(nombre):
    n = nombre.lower()
    if n in _NOMBRES:
        return _NOMBRES[n]
    if len(n) == 1 and n.isalnum():
        return "KEY_" + n.upper()
    if n.startswith("f") and n[1:].isdigit():
        return "KEY_" + n.upper()
    if nombre.startswith("KEY_"):
        return nombre
    raise ValueError(f"tecla desconocida: {nombre!r}")


def _pulsar(codigo, pulsada):
    _ipc("stipc/feed_key", {"key": codigo, "state": pulsada})
    time.sleep(0.03)


def tecla(nombre):
    """Pulsa y suelta una tecla: tecla("enter"), tecla("f5"), tecla("a")."""
    c = _codigo(nombre)
    _pulsar(c, True)
    _pulsar(c, False)
    time.sleep(0.1)


def atajo(*teclas):
    """Combinación de teclas: atajo("super", "tab"), atajo("ctrl", "shift", "esc")."""
    codigos = [_codigo(t) for t in teclas]
    for c in codigos:
        _pulsar(c, True)
    for c in reversed(codigos):
        _pulsar(c, False)
    time.sleep(0.3)


def escribir(texto):
    """Teclea texto ASCII (letras, números y símbolos comunes; sin tildes ni ñ)."""
    for ch in texto:
        if ch.isascii() and ch.isalnum():
            mayus = ch.isupper()
            codigo = "KEY_" + ch.upper()
        elif ch in _SIMBOLOS:
            codigo, mayus = _SIMBOLOS[ch]
        else:
            raise ValueError(f"escribir() no sabe teclear {ch!r}; usa solo ASCII")
        if mayus:
            _pulsar("KEY_LEFTSHIFT", True)
        _pulsar(codigo, True)
        _pulsar(codigo, False)
        if mayus:
            _pulsar("KEY_LEFTSHIFT", False)
    time.sleep(0.1)


# ------------------------------------------------------------------ capturas y comprobaciones
def foto(nombre, app=None):
    """Guarda una captura en resultados/<prueba>/<nombre>.png (de la ventana si se da app)."""
    ruta = os.path.join(RESULTADOS, f"{nombre}.png")
    orden = ["grim"]
    if app is not None:
        v = app.actualizar() if isinstance(app, App) else app
        orden += ["-g", f"{v['x']},{v['y']} {v['ancho']}x{v['alto']}"]
    subprocess.run(orden + [ruta], check=False)
    registrar(f"foto: {nombre}.png")
    return ruta


def comprobar(condicion, descripcion):
    """Anota OK o FALLO en resumen.txt. La prueba falla si hay algún FALLO."""
    if callable(condicion):
        condicion = condicion()
    if condicion:
        _resultados["ok"] += 1
        registrar(f"OK:    {descripcion}")
    else:
        _resultados["fallo"] += 1
        registrar(f"FALLO: {descripcion}")
    return bool(condicion)


def cambio(a, b, zona=None):
    """Porcentaje de píxeles distintos entre dos capturas (0 = idénticas).

    ``zona`` = (x, y, ancho, alto) para comparar solo una parte. Útil para
    comprobar que algo cambió en pantalla después de un clic.
    """
    try:
        from PIL import Image, ImageChops
    except ImportError:
        registrar("aviso: cambio() necesita Pillow (python-pillow); se da por cambiado")
        return 100.0
    ia, ib = Image.open(a).convert("RGB"), Image.open(b).convert("RGB")
    if zona:
        x, y, w, h = zona
        ia, ib = ia.crop((x, y, x + w, y + h)), ib.crop((x, y, x + w, y + h))
    if ia.size != ib.size:
        return 100.0
    dif = ImageChops.difference(ia, ib).convert("L").point(lambda p: 255 if p > 16 else 0)
    return 100.0 * dif.histogram()[255] / (ia.size[0] * ia.size[1])


def esperar(segundos):
    time.sleep(segundos)


def esperar_hasta(funcion, segundos=10, cada=0.25):
    """Repite funcion() hasta que devuelva algo verdadero o pase el tiempo."""
    limite = time.time() + segundos
    while time.time() < limite:
        r = funcion()
        if r:
            return r
        time.sleep(cada)
    return None


def falsos():
    """Líneas de falsos.log: qué órdenes recibieron brightnessctl, pactl, etc."""
    try:
        with open(os.path.join(os.environ["XDG_RUNTIME_DIR"], "falsos.log"), encoding="utf-8") as f:
            return [l.rstrip("\n") for l in f]
    except FileNotFoundError:
        return []


def cpu(app):
    """Ticks de procesador (1 tick = 1/100 s de un núcleo) gastados por la app."""
    with open(f"/proc/{app.pid}/stat") as f:
        campos = f.read().rsplit(")", 1)[1].split()
    return int(campos[11]) + int(campos[12])


def archivo_casa(ruta):
    """Ruta dentro de la carpeta personal falsa de la prueba."""
    return os.path.join(os.environ["HOME"], ruta)


# Si la prueba lanza una excepción, que quede anotada como fallo.
_gancho_original = sys.excepthook


def _gancho(tipo, valor, tb):
    if tipo is not SystemExit:
        _resultados["fallo"] += 1
        registrar(f"FALLO: la prueba se detuvo por un error: {tipo.__name__}: {valor}")
    _gancho_original(tipo, valor, tb)


sys.excepthook = _gancho

