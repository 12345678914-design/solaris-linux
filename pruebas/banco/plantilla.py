"""NOMBRE: describe aquí en una línea qué comprueba esta prueba."""
# Se ejecuta con:  pruebas/banco/banco ejecutar NOMBRE
# Resultados en:   build/banco/resultados/ultimo/
#
# Consejo: la primera vez deja solo abrir() y foto(), ejecuta la prueba, abre
# la captura y mide ahí dónde están los botones. clic_en(app, x, y) cuenta
# desde la esquina superior izquierda de la ventana, así que las medidas no
# cambian aunque la ventana se abra en otro sitio.
import os
from banco import *

app = abrir("titan-calc")          # cambia por la app que quieras probar
foto("1-al-abrir", app)            # captura solo de la ventana

# Ejemplos de lo que puedes hacer:
# clic_en(app, 40, 60)             # clic dentro de la ventana
# escribir("12+3")                 # teclear (solo ASCII)
# tecla("enter")                   # una tecla
# atajo("ctrl", "q")               # una combinación
# esperar(1)                       # dar tiempo a que se dibuje
# foto("2-despues")                # captura de toda la pantalla

comprobar(app.vivo(), "la app sigue abierta")
# comprobar("brightnessctl set 5%+" in falsos(), "pidió subir el brillo")
# comprobar(os.path.exists(archivo_casa(".config/titan/algo.conf")), "guardó el ajuste")
