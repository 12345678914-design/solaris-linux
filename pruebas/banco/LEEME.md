# Banco de pruebas aislado

Sirve para probar las apps y el escritorio de Inti OS **en minutos y sin
riesgo**, sin construir la ISO y sin tocar tu sesión, tus archivos ni tu
hardware.

Abre un Wayfire sin pantalla dentro de una «burbuja», lanza ahí la app, la
maneja con un ratón y un teclado simulados y guarda capturas y resultados.

## Empezar

```bash
make pacman                             # una sola vez: dependencias (pide contraseña)
pruebas/banco/banco preparar            # una sola vez, sin sudo: descarga Wayfire (sin instalar nada)
pruebas/banco/banco abrir titan-calc    # abre una app y saca una captura
pruebas/banco/banco ultimo              # dónde quedó la captura
```

`abrir` compila la app si hace falta, así que sirve para ver al momento cómo
queda un cambio en el QML o en el C++.

## Manejarla en directo (`ver`)

```bash
pruebas/banco/banco ver titan-finder
pruebas/banco/banco ver titan-musica --casa build/mi-casa   # con tus canciones de prueba
```

Abre la app en la burbuja y la muestra **en tu navegador**, ya conectada: la
manejas con tu ratón y tu teclado como si estuviera en tu escritorio. Termina
al cerrar la app o con **Ctrl+C** en la terminal.

Funciona igual en cualquier escritorio (Hyprland, GNOME, KDE, X11...), porque
solo necesita un navegador: la burbuja no abre ninguna ventana en tu sesión.

| Opción | Para qué |
|---|---|
| `--vnc` | Sin navegador: conecta tu cliente VNC (TigerVNC, Remmina, RealVNC) al puerto que indica |
| `--sin-navegador` | Solo imprime el enlace (para abrirlo tú) |
| `--teclado latam` | Distribución del teclado; por defecto, la de tu equipo |
| `--res 1920x1080` | Pantalla más grande |

Desde **otro equipo** (por ejemplo, programas en un servidor): ejecuta `ver`
allí con `--sin-navegador`, abre un túnel `ssh -L 6080:127.0.0.1:6080 servidor`
y abre el enlace en tu navegador. Todo escucha solo en `127.0.0.1`: nadie de la
red puede conectarse.

Por dentro: `wayvnc` comparte la pantalla de la burbuja y
[lib/puente_vnc.py](lib/puente_vnc.py) sirve el visor web noVNC y lo une con
`wayvnc` (el WebSocket propio de `wayvnc` se cae al conectar). `banco preparar`
descarga noVNC con su suma SHA-256 fijada en `banco`.

## Escribir una prueba

```bash
pruebas/banco/banco nueva mi-prueba     # crea pruebas/banco/pruebas/mi-prueba.py
pruebas/banco/banco ejecutar mi-prueba
```

Una prueba es un archivo Python corto. Ejemplo real
([pruebas/calculadora.py](pruebas/calculadora.py)):

```python
"""Calculadora: 12 + 3 = 15 pulsando los botones con el ratón."""
from banco import *

app = abrir("titan-calc")
antes = foto("1-al-abrir", app)

BOTON = {"1": (49, 372), "2": (126, 372), "3": (203, 372), "+": (280, 372), "=": (280, 435)}
for b in "12+3=":
    clic_en(app, *BOTON[b])

despues = foto("2-resultado", app)
comprobar(cambio(antes, despues, zona=(14, 64, 302, 80)) > 1, "el visor muestra un número nuevo")
```

**Cómo saber dónde hacer clic.** Primero ejecuta la prueba solo con `abrir()`
y `foto("algo", app)`. Abre la captura en un visor de imágenes y mira las
coordenadas del botón: como la captura es solo de la ventana, esas mismas
coordenadas valen para `clic_en(app, x, y)` aunque la ventana se abra en otro
sitio.

### Lo que puedes usar

| Función | Qué hace |
|---|---|
| `app = abrir("titan-settings", "--seccion", "Pantallas")` | Lanza una app de `apps/` (o cualquier programa) y espera su ventana |
| `app.vivo()`, `app.ventana`, `app.cerrar()` | ¿Sigue abierta?, posición y tamaño, cerrarla |
| `clic(x, y)`, `doble_clic`, `clic_derecho`, `mover` | Ratón en coordenadas de la pantalla |
| `clic_en(app, x, y)` | Clic dentro de la ventana (desde su esquina) |
| `arrastrar(x0, y0, x1, y1)` | Arrastrar y soltar |
| `escribir("hola 123")` | Teclear texto (solo ASCII: sin tildes ni ñ) |
| `tecla("enter")`, `atajo("super", "tab")` | Teclas y combinaciones (`super`, `ctrl`, `alt`, `shift`, `esc`, `f1`…) |
| `foto("nombre")`, `foto("nombre", app)` | Captura de la pantalla o solo de la ventana |
| `comprobar(condición, "qué compruebo")` | Anota OK o FALLO; un FALLO hace fallar la prueba |
| `cambio(foto_a, foto_b, zona)` | % de píxeles distintos: ¿cambió algo tras el clic? |
| `esperar(1)`, `esperar_hasta(función, 10)` | Dar tiempo / esperar una condición |
| `falsos()` | Órdenes que recibieron los programas falsos (brillo, volumen…) |
| `archivo_casa(".config/titan/x.conf")` | Ruta en la carpeta personal falsa |
| `cpu(app)` | Tiempo de procesador gastado (para medir rendimiento) |
| `ventanas()` | Todas las ventanas abiertas |

## Resultados

Cada ejecución deja una carpeta en `build/banco/resultados/<fecha>-<prueba>/`
(y el enlace `build/banco/resultados/ultimo`):

- `*.png`: las capturas.
- `resumen.txt`: las líneas OK / FALLO.
- `prueba.log`: lo que imprimió la prueba; `<app>.log`: lo que imprimió cada app.
- `falsos.log`: qué órdenes recibieron los programas falsos.
- `compositor.log`: el registro de Wayfire o labwc.

`banco` termina con **PASÓ**, **FALLÓ** o **SIN TERMINAR** (se cortó por
tiempo), y con código de salida 0 solo si pasó.

## Opciones

```bash
banco ejecutar mi-prueba --res 1920x1080   # otra resolución (por defecto 1366x768)
banco ejecutar mi-prueba --tiempo 300      # más tiempo (por defecto 120 s)
banco ejecutar mi-prueba --casa build/mi-casa   # carpeta personal que se conserva
banco abrir titan-ligero --labwc           # sesión sin aceleración (solo capturas)
banco ejecutar mi-prueba --bus-sistema     # dejar ver batería, red… (ver abajo)
banco todas                                # todas las pruebas (también: make banco)
banco lista | banco limpiar | banco ayuda
```

## Qué aísla la burbuja

| Pared | Cómo |
|---|---|
| Pantalla | Wayfire sin pantalla (`headless`) que dibuja en memoria con el procesador |
| Variables | `env -i`: no hereda nada de tu sesión (`WAYLAND_DISPLAY`, `XDG_*`…) |
| Carpeta personal | Una nueva y vacía en cada prueba (salvo con `--casa`) |
| D-Bus de sesión | Uno propio (`dbus-run-session`) |
| D-Bus del sistema | **Cortado** por defecto: nada puede pedir a logind, NetworkManager o UPower que apague, suspenda o cambie la red. `--bus-sistema` lo abre para leer la batería o la red; úsalo solo si hace falta |
| Hardware | Programas falsos en [falsos/](falsos/), que van primero en el `PATH` |

Los programas falsos:

- **Imitaciones** (`brightnessctl`, `ddcutil`, `amixer`, `pactl`, `wpctl`,
  `bluetoothctl`, `wlr-randr`): responden como el real y anotan la orden en
  `falsos.log`, sin tocar nada. `wlr-randr` imita un portátil de 1366x768.
- **Bloqueados** (`sudo`, `pkexec`, `doas`, `su`, `reboot`, `poweroff`,
  `shutdown`, `halt`, `rfkill`, `mount`, `umount`, `udisksctl`): anotan y
  fallan.
- **Solo lectura** (`systemctl`, `loginctl`, `nmcli`, `pacman`): dejan pasar al
  programa real solo las consultas (`status`, `-Q`, `device status`…).

La prueba [pruebas/aislamiento.py](pruebas/aislamiento.py) comprueba todo esto;
ejecútala si cambias el banco.

### Si tu app llama a otro programa del sistema

Antes de probarla, añade su imitación en `falsos/`. Plantilla:

```bash
#!/bin/bash
# FALSO para el banco: no toca <qué>.
echo "programa $*" >> "${XDG_RUNTIME_DIR:-/tmp}/falsos.log"
echo "respuesta con el mismo formato que el programa real"
```

Esto no es teórico: una prueba antigua bajó el brillo real del portátil, otra
encendió su Bluetooth y otra escribió en la carpeta personal real. Cada
incidente añadió una de estas paredes.

## Trucos

- **titan-shell** se puede abrir en el banco como cualquier app
  (`banco abrir titan-shell --espera 8`, para que pase la animación de bienvenida). El banco define `TITAN_DESDE_GREETD=1` para que
  no muestre la pantalla de bloqueo al arrancar, y carga `foreign-toplevel`
  para que el Dock vea las ventanas.
- Los mensajes de Qt (`console.log`, avisos de QML) quedan en `<app>.log`
  gracias a `QT_FORCE_STDERR_LOGGING=1`.
- Para medir rendimiento: `a = cpu(app)`, haz la acción, `cpu(app) - a`
  (1 tick = 1/100 s de un núcleo).

## Lo que el banco no puede probar

- Ventanas X11 (Wine, algunos instaladores): no hay XWayland.
- Lo que necesita root: Plymouth, el instalador escribiendo en un disco,
  instalar idiomas o paquetes de verdad.
- Rendimiento con GPU y animaciones (las capturas son fijas).
- En labwc no hay ratón ni teclado simulados, y la pantalla es siempre 1280x720
  (por eso `ver` solo funciona con Wayfire).
- El sonido no sale de la burbuja: en `ver` ves Música reproducir, pero no la
  oyes.

Para eso: la ISO en QEMU (`make iso`, `make qemu` y `verify/`) o un equipo real.

## Requisitos

Arch Linux o derivado (CachyOS). `make pacman` instala todo lo necesario
(lista `BANCO_DEPS` del Makefile: `grim`, `python`, `curl`, `libarchive` y las
bibliotecas con las que se ejecutan Wayfire, labwc y wayvnc). Para `ver`, un
navegador cualquiera. `python-pillow` es opcional (lo usa `cambio()`). `banco preparar`
descarga Wayfire, wf-config, wlroots, labwc y wayvnc de los repositorios que tenga
configurados pacman, comprueba sus firmas con el anillo de claves de pacman y
los extrae en `build/banco/wf/`. **No instala nada en el sistema ni usa root.**

Todo lo generado (Wayfire, apps compiladas, resultados) queda en
`build/banco/`, fuera de git. Para empezar de cero: `rm -rf build/banco`.
