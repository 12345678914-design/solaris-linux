"""Explorador de archivos: etiquetas de colores (user.xdg.tags)."""
import os
from banco import *

# Unos archivos de ejemplo en la carpeta personal falsa
docs = archivo_casa("Documentos")
os.makedirs(docs, exist_ok=True)
for n in ("informe.txt", "notas.txt", "lista.txt"):
    open(os.path.join(docs, n), "w").write("hola\n")
# Uno ya marcado en verde «desde otra app» (como haría Dolphin)
os.setxattr(os.path.join(docs, "notas.txt"), "user.xdg.tags", b"Verde")

app = abrir("titan-finder", docs)
esperar(1.5)
foto("1-documentos", app)

# Clic derecho en «informe.txt» → menú con «Etiqueta ›»
clic_en(app, 279, 200, boton="derecho")
esperar(0.6)
foto("2-menu", app)
mover(app.ventana["x"] + 344, app.ventana["y"] + 368)
esperar(0.6)
foto("3-submenu", app)

def etiquetas(nombre):
    try:
        return os.getxattr(os.path.join(docs, nombre), "user.xdg.tags").decode()
    except OSError:
        return ""

# Rojo a «informe.txt»
clic_en(app, 580, 368)
esperar_hasta(lambda: etiquetas("informe.txt") == "Rojo", 5)
comprobar(etiquetas("informe.txt") == "Rojo", "informe.txt queda marcado en Rojo (user.xdg.tags)")
foto("4-rojo", app)

# Todo seleccionado → Azul a los tres (se suma a lo que ya tenían)
clic_en(app, 600, 450)          # fondo vacío
atajo("ctrl", "a")
esperar(0.3)
clic_en(app, 402, 200, boton="derecho")
esperar(0.6)
foto("5-menu-varios", app)
mover(app.ventana["x"] + 467, app.ventana["y"] + 303)
esperar(0.6)
foto("6-submenu-varios", app)
clic_en(app, 700, 415)          # Azul
esperar_hasta(lambda: "Azul" in etiquetas("lista.txt"), 5)
comprobar(etiquetas("informe.txt") == "Rojo,Azul", "informe.txt: Rojo y Azul")
comprobar(etiquetas("lista.txt") == "Azul", "lista.txt: Azul")
comprobar(etiquetas("notas.txt") == "Verde,Azul", "notas.txt: conserva Verde y suma Azul")

# Rojo otra vez en «informe.txt»: como ya lo tiene, se quita
clic_en(app, 600, 450)
clic_en(app, 279, 200, boton="derecho")
esperar(0.6)
mover(app.ventana["x"] + 344, app.ventana["y"] + 368)
esperar(0.6)
foto("7-submenu-con-marca", app)
clic_en(app, 580, 368)
esperar_hasta(lambda: etiquetas("informe.txt") == "Azul", 5)
comprobar(etiquetas("informe.txt") == "Azul", "pulsar Rojo otra vez lo quita")

# Vista de la etiqueta Azul (lo que hace el clic en el panel lateral)
atajo("ctrl", "l")
esperar(0.3)
escribir("tag:blue")
tecla("enter")
esperar(2)
foto("8-vista-azul", app)
clic_en(app, 279, 200)
esperar(0.5)
foto("9-detalles", app)
comprobar(app.vivo(), "el Explorador sigue abierto")

# Vista de lista: los puntos van tras el nombre
clic_en(app, 936, 607)
esperar(0.6)
foto("10-lista", app)
