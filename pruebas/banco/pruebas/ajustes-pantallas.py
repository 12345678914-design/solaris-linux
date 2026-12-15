"""Ajustes › Pantallas consulta las pantallas al programa falso wlr-randr."""
from banco import *

app = abrir("titan-settings", "--seccion", "Pantallas")
esperar(2)
foto("pantallas", app)

# El banco usa un wlr-randr falso (pruebas/banco/falsos/wlr-randr) que imita un
# portátil de 1366x768 y anota cada orden en falsos.log.
comprobar(any(l.startswith("wlr-randr") for l in falsos()), "Ajustes pidió la lista de pantallas")
comprobar(app.vivo(), "Ajustes sigue abierto")
