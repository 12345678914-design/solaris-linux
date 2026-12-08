"""El propio banco: lo peligroso está bloqueado y la carpeta personal es falsa."""
import os
import pwd
import subprocess
from banco import *


def corre(*orden):
    """Ejecuta una orden y devuelve su código de salida."""
    return subprocess.run(orden, capture_output=True).returncode


casa_real = pwd.getpwuid(os.getuid()).pw_dir
comprobar(os.environ["HOME"] != casa_real, "la carpeta personal no es la real")
comprobar(os.environ.get("XDG_DATA_HOME", "").startswith(os.environ["HOME"]), "XDG_DATA_HOME está dentro de la carpeta falsa")

# Lo que cambiaría el equipo se rechaza (código distinto de 0) sin ejecutarse.
comprobar(corre("sudo", "true") != 0, "sudo está bloqueado")
comprobar(corre("pkexec", "true") != 0, "pkexec está bloqueado")
comprobar(corre("systemctl", "poweroff") != 0, "systemctl poweroff está bloqueado")
comprobar(corre("loginctl", "lock-session") != 0, "loginctl lock-session está bloqueado")
comprobar(corre("nmcli", "radio", "wifi", "off") != 0, "nmcli no puede apagar el Wi-Fi")
comprobar(corre("pacman", "-S", "firefox") != 0, "pacman no puede instalar")
comprobar(corre("pacman", "-Q", "glibc") == 0, "pacman sí puede consultar")

# Brillo y sonido van a imitaciones que solo anotan la orden.
corre("brightnessctl", "set", "5%-")
corre("wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", "0.2")
corre("bluetoothctl", "power", "on")
registro = falsos()
comprobar("brightnessctl set 5%-" in registro, "el brillo fue a la imitación")
comprobar(any(l.startswith("wpctl set-volume") for l in registro), "el volumen fue a la imitación")
comprobar("bluetoothctl power on" in registro, "el Bluetooth fue a la imitación")

# El bus del sistema está cortado: nada puede pedir a logind/NetworkManager/UPower.
comprobar(corre("busctl", "--system", "list") != 0, "el bus D-Bus del sistema no es accesible")

# Teclado simulado: escribir en un campo de texto de una app.
app = abrir("titan-calc")
escribir("7*6")
tecla("enter")
esperar(0.5)
foto("calculadora-teclado", app)
comprobar(app.vivo(), "la calculadora responde al teclado simulado")
