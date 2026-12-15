"""Puente del banco para «banco ver»: el navegador habla con wayvnc.

En UN puerto (solo 127.0.0.1):
  - GET normal       -> archivos de noVNC (el visor web)
  - GET con Upgrade  -> WebSocket que pasa los bytes tal cual al VNC de wayvnc

Existe porque el WebSocket propio de wayvnc (--websocket) se cae con
violación de segmento al llegar el primer cliente (wayvnc 0.10.2 / neatvnc
1.0.3); con VNC normal funciona. Solo usa la biblioteca estándar de Python.

    python3 puente_vnc.py PUERTO_WEB CARPETA_NOVNC PUERTO_VNC
"""
import base64
import functools
import hashlib
import http.server
import socket
import socketserver
import struct
import sys
import threading

GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"


def leer_exacto(s, n):
    datos = b""
    while len(datos) < n:
        b = s.recv(n - len(datos))
        if not b:
            raise ConnectionError("cerrado")
        datos += b
    return datos


def enviar_marco(s, cod, datos, cerrojo):
    n = len(datos)
    if n < 126:
        cab = struct.pack(">BB", 0x80 | cod, n)
    elif n < 65536:
        cab = struct.pack(">BBH", 0x80 | cod, 126, n)
    else:
        cab = struct.pack(">BBQ", 0x80 | cod, 127, n)
    with cerrojo:
        s.sendall(cab + datos)


class Manejador(http.server.SimpleHTTPRequestHandler):
    puerto_vnc = 5900

    def log_message(self, *args):  # sin ruido en la terminal
        pass

    def do_GET(self):
        if self.headers.get("Upgrade", "").lower() != "websocket":
            return super().do_GET()
        clave = self.headers.get("Sec-WebSocket-Key", "")
        acepta = base64.b64encode(hashlib.sha1((clave + GUID).encode()).digest()).decode()
        # El 101 tiene que ir como HTTP/1.1: Firefox rechaza «HTTP/1.0 101»
        # (Chrome lo acepta). Solo aquí; los archivos siguen en HTTP/1.0.
        self.protocol_version = "HTTP/1.1"
        self.send_response(101, "Switching Protocols")
        self.send_header("Upgrade", "websocket")
        self.send_header("Connection", "Upgrade")
        self.send_header("Sec-WebSocket-Accept", acepta)
        protocolos = [p.strip() for p in self.headers.get("Sec-WebSocket-Protocol", "").split(",") if p.strip()]
        if "binary" in protocolos:
            self.send_header("Sec-WebSocket-Protocol", "binary")
        self.end_headers()
        self.wfile.flush()
        self.close_connection = True
        self.puente(self.connection)

    def puente(self, nav):
        try:
            vnc = socket.create_connection(("127.0.0.1", self.puerto_vnc), timeout=10)
        except OSError:
            return
        vnc.settimeout(None)
        nav.settimeout(None)
        cerrojo = threading.Lock()
        fin = threading.Event()

        def de_vnc_a_nav():
            try:
                while not fin.is_set():
                    b = vnc.recv(65536)
                    if not b:
                        break
                    enviar_marco(nav, 0x2, b, cerrojo)
            except OSError:
                pass
            fin.set()

        hilo = threading.Thread(target=de_vnc_a_nav, daemon=True)
        hilo.start()
        try:
            while not fin.is_set():
                b0, b1 = leer_exacto(nav, 2)
                cod = b0 & 0x0F
                n = b1 & 0x7F
                if n == 126:
                    n = struct.unpack(">H", leer_exacto(nav, 2))[0]
                elif n == 127:
                    n = struct.unpack(">Q", leer_exacto(nav, 8))[0]
                mascara = leer_exacto(nav, 4) if b1 & 0x80 else b"\0\0\0\0"
                datos = bytearray(leer_exacto(nav, n))
                for i in range(n):
                    datos[i] ^= mascara[i & 3]
                if cod == 0x8:  # cerrar
                    break
                if cod == 0x9:  # ping -> pong
                    enviar_marco(nav, 0xA, bytes(datos), cerrojo)
                    continue
                if cod in (0x0, 0x1, 0x2):
                    vnc.sendall(datos)
        except (OSError, ConnectionError):
            pass
        fin.set()
        for s in (vnc, nav):
            try:
                s.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
        vnc.close()


class Servidor(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def main():
    puerto_web, carpeta, puerto_vnc = int(sys.argv[1]), sys.argv[2], int(sys.argv[3])
    Manejador.puerto_vnc = puerto_vnc
    manejador = functools.partial(Manejador, directory=carpeta)
    with Servidor(("127.0.0.1", puerto_web), manejador) as srv:
        srv.serve_forever()


if __name__ == "__main__":
    main()
