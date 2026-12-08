"""Escritorio: ya no crea la carpeta de ejemplo «Planning» y quita la antigua si nadie la tocó."""
import os
from banco import *

esc = archivo_casa("Escritorio")
os.makedirs(esc, exist_ok=True)
# La que dejaban las versiones anteriores, tal cual
os.makedirs(os.path.join(esc, "Planning"))
open(os.path.join(esc, "Planning", "Proyectos 2026.txt"), "w").write(
    "Plan de desarrollo y diseño TITAN Linux estilo macOS\n")
# Una carpeta del usuario con otro nombre no se toca
os.makedirs(os.path.join(esc, "Tareas"))

shell = abrir("titan-shell")
esperar(8)
foto("escritorio")
registrar("Escritorio: " + ", ".join(sorted(os.listdir(esc))))
comprobar(not os.path.exists(os.path.join(esc, "Planning")), "la carpeta Planning de ejemplo desaparece")
comprobar(os.path.isdir(os.path.join(esc, "Tareas")), "las carpetas del usuario siguen")
comprobar(shell.vivo(), "el escritorio sigue en marcha")
