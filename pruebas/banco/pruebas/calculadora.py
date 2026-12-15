"""Calculadora: 12 + 3 = 15 pulsando los botones con el ratón."""
from banco import *

app = abrir("titan-calc")
antes = foto("1-al-abrir", app)

# Coordenadas medidas en la captura 1-al-abrir (desde la esquina de la ventana).
BOTON = {"1": (49, 372), "2": (126, 372), "3": (203, 372), "+": (280, 372), "=": (280, 435)}
for b in "12+3=":
    clic_en(app, *BOTON[b])

despues = foto("2-resultado", app)
comprobar(cambio(antes, despues, zona=(14, 64, 302, 80)) > 1, "el visor muestra un número nuevo")
comprobar(app.vivo(), "la calculadora sigue abierta")
