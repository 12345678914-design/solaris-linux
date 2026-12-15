# Novedades de Inti OS

Cada cambio del sistema tiene su versión: **INTI_VERSION.N**, donde
`INTI_VERSION` sale del archivo [VERSION](VERSION) y `N` es el número de
commits del repositorio (`git rev-list --count HEAD`). Es la misma versión
que llevan los paquetes del repositorio [inti] (`make publicar-inti`), así que
un equipo con `inti-os 2.0.N` tiene todo lo de esta lista hasta la 2.0.N.

Los saltos grandes (escritorio nuevo, cambios que se notan mucho) suben
`INTI_VERSION` (2.0 → 2.1 → 3.0); el resto solo sube N.

## 2.0.142 — 2026-12-08
- INSTRUCCIONES.md: pasos `make pacman` y `make banco-preparar`, cómo probar
  una app en el banco (`banco ver`) y dos problemas frecuentes nuevos:
  archivos de root en apps/ tras `sudo make` y «Failed to connect to server»
  en el visor. El LEEME del banco empieza por `make pacman`.

## 2.0.141 — 2026-12-08
- `make pacman` instala también lo que necesita el banco de pruebas (lista
  `BANCO_DEPS`): grim, python, python-pillow, curl, libarchive, gnupg, dbus,
  xdg-utils y las bibliotecas con que se ejecutan Wayfire, labwc y wayvnc
  (cairo, pango, libinput, seatd, libliftoff, gnutls, ffmpeg, mesa...).
  Wayfire, labwc y wayvnc siguen sin instalarse: los descarga
  `make banco-preparar`.

## 2.0.140 — 2026-12-08
- Banco de pruebas: `banco ver` ya conecta en Firefox. noVNC mostraba
  «Failed to connect to server» porque el puente respondía al WebSocket con
  «HTTP/1.0 101», que Firefox rechaza (Chrome y Brave lo aceptaban).

## 2.0.139 — 2026-12-08
- build-iso.sh: al terminar (bien o con error) devuelve al dueño del
  proyecto los archivos que quedaron de root en apps/ al compilar las apps
  con sudo. Antes, después de `make iso` el `make` normal fallaba, por
  ejemplo en titan-ligero con «Failure to open file: .../build/Makefile».

## 2.0.138 — 2026-12-08
- Makefile: `sudo make` (o `sudo make apps`) se detiene con un aviso claro.
  Antes compilaba como root: titan-cli fallaba («rustup could not choose a
  version of cargo») y dejaba archivos de root en apps/ que luego impedían
  compilar sin sudo. `make iso` y `make deps` siguen pidiendo la contraseña
  solos.

## 2.0.137 — 2026-12-08
- Banco de pruebas: nueva orden `pruebas/banco/banco ver <app>`. Abre la app
  en la burbuja aislada y la muestra en directo en el navegador, para
  manejarla con el ratón y el teclado propios, en cualquier escritorio
  (Hyprland, GNOME, KDE, X11) o desde otro equipo por SSH. Con `--vnc` sirve
  cualquier cliente VNC. Todo escucha solo en 127.0.0.1. `banco preparar`
  descarga wayvnc (firma comprobada) y el visor web noVNC 1.7.0 (suma
  SHA-256 fijada).

## 2.0.136 — 2026-12-07
- Actualizaciones de Inti: la ISO del 5 de diciembre salió sin la clave de
  Inti y con el repositorio [inti] desactivado, así que lo instalado con ella
  no recibía las actualizaciones de las apps de Inti (el resto del sistema sí).
  El fallo al instalar la clave quedaba oculto. Ahora:
  - la ISO instala la clave mostrando los errores, tiene un camino de reserva
    y, si la clave no queda registrada, **la ISO no se construye**;
  - el instalador comprueba en el disco nuevo que la clave esté cargada y
    [inti] activo;
  - «Actualizar» (Ajustes > General) repara el registro de la clave si falta
    y reintenta una vez si una descarga se corta (GitHub, donde está [inti],
    a veces se atasca).
- Nuevo `/usr/lib/titan/inti-activar-repo`: carga la clave de Inti y activa
  [inti]; con `--comprobar` dice si está listo.

## 2.0.135 — 2026-12-07
- Instalador: ya no falla en «Desplegando kernel» con «No se ha encontrado
  ningún kernel» al instalar desde una memoria USB. Con RAM de sobra, el
  sistema en vivo se copia a la memoria y suelta el USB; el instalador buscaba
  el kernel en el USB. Ahora lo toma del propio sistema
  (`/usr/lib/modules/<versión>/vmlinuz`), que siempre está.
- Instalador: la memoria USB de arranque (también con Ventoy) ya no aparece
  en la lista de discos donde instalar aunque el sistema se haya copiado a la
  memoria, y se expulsa al reiniciar.

## 2.0.134 — 2026-12-07
- Explorador de archivos: las etiquetas de colores ya funcionan. Clic derecho
  › Etiqueta para marcar uno o varios elementos (Rojo, Naranja, Amarillo,
  Verde, Azul, Morado, Gris); se ven como puntos de color junto al nombre y en
  Detalles. Al pulsar un color en el panel lateral salen todos los elementos
  marcados con él. Se guardan en el propio archivo (`user.xdg.tags`, igual que
  en KDE), así que siguen aunque lo muevas o le cambies el nombre. La búsqueda
  se hace solo al pulsar el color, sin nada trabajando de fondo. Las memorias
  USB en FAT32, exFAT o NTFS no admiten etiquetas y se avisa.
- Escritorio: ya no crea la carpeta de ejemplo «Planning». La que dejaron las
  versiones anteriores se borra si sigue intacta; si la usaste, se queda.

## 2.0.133 — 2026-12-07
- Banco de pruebas: los mensajes de las apps quedan en su registro, el Dock
  ve las ventanas abiertas y el escritorio se abre sin pantalla de bloqueo.

## 2.0.132 — 2026-12-07
- Para quien desarrolla Inti: banco de pruebas aislado en `pruebas/banco/`.
  Abre las apps en un escritorio sin pantalla, las maneja con un ratón y un
  teclado simulados y guarda capturas, sin tocar la sesión, los archivos ni
  el hardware del equipo (`pruebas/banco/banco ayuda`, `make banco`).

## 2.0.131 — 2026-12-04
- La ISO se construye unas 3 veces más rápido: la compresión vuelve a usar
  todos los núcleos (la opción «dedupe» la dejaba en uno solo, más de 3 horas,
  y no reducía el tamaño).

## 2.0.130 — 2026-12-04
- La ISO vuelve a construirse: `titan doctor` aún esperaba el nombre
  «Titan Linux» y fallaba con «Inti OS 2.0». La terminal (`titan`) ya se
  presenta como Inti OS.

## 2.0.129 — 2026-12-04 · ISO ligera
- La ISO solo lleva las apps propias de Inti, las utilidades del sistema y
  todos los controladores. Pasa de 13,7 GB a unos 7,4 GB instalados (la ISO,
  de 7,6 GB a unos 3,5 GB, con compresión mejor: bloques de 256 KiB, fragments
  y dedupe).
- Instalador: paso nuevo «Aplicaciones» antes del resumen. Firefox, ONLYOFFICE
  y Educación vienen marcados; LibreOffice, Thunderbird, Notas y libros,
  Grabar y editar vídeo y Chino, japonés y coreano se pueden marcar. Se
  descargan al instalar, del archivo de Arch del día de la ISO (así las
  versiones casan). Sin Internet, Inti OS se instala igual y avisa al final.
- Controladores según el equipo: si no hay tarjeta NVIDIA, el instalador
  quita sus controladores del sistema nuevo (más de 2 GB libres).
- Ajustes › Aplicaciones predeterminadas: «Añadir aplicaciones» instala
  después lo que no se marcó. Ajustes › Teclado descarga Fcitx 5 y las letras
  asiáticas al activar los métodos de entrada.
- Calculadora, calendario, reloj y vídeo de GNOME salen de la ISO: ya están
  las apps propias de Inti. El Dock y el escritorio solo ponen Firefox y
  ONLYOFFICE si están instalados.

## 2.0.128 — 2026-12-04
- Este archivo de novedades: cada cambio queda apuntado con su versión.

## 2.0.127 — 2026-12-04
- Publicar el repositorio: la contraseña de la clave de firma se pide al
  principio. Antes, si la ventana caducaba con el primer paquete, la
  publicación fallaba a mitad.

## 2.0.126 — 2026-12-03
- Licencia GPL-3.0-or-later en `LICENSE` y en el README.

## 2.0.125 — 2026-12-03 · Inti OS 2.0 «inti-os»
- La versión vive en un solo sitio (`VERSION`) y la leen la ISO, los paquetes
  y las apps (Acerca de, Ajustes, pantalla de arranque).
- El sistema se presenta como «Inti OS 2.0» (antes «Titan Linux»), y lo
  sigue haciendo después de las actualizaciones de Arch.

## 2.0.124 — 2026-12-03
- Bandeja: los menús de las apps en segundo plano (Steam, Discord...) se
  muestran; el desglose se cierra con un clic fuera o Esc.
- Las islas y el Dock responden al clic al momento.
- El reloj respeta «24 horas» y «segundos»; batería con porcentaje al pasar
  el ratón.

## 2.0.123 — 2026-12-02
- Escritorio «islas» de cristal líquido: Buscar y avisos a la izquierda, Dock
  con Inicio y Escritorios en el centro, bandeja, panel de control, reloj y
  mostrar escritorio a la derecha.

## 2.0.122 — 2026-12-02
- Iconos nuevos: «Gota de cristal» en modo claro y «Tinte oscuro» en modo
  oscuro, con cambio al momento.

## Antes de la 2.0
La 1.8 (hasta la 1.8.121) está en el historial de git (`git log`). La última
publicada en el repositorio [inti] fue la 1.8.92.
