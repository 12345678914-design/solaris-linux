# Novedades de Inti OS

Cada cambio del sistema tiene su versión: **INTI_VERSION.N**, donde
`INTI_VERSION` sale del archivo [VERSION](VERSION) y `N` es el número de
commits del repositorio (`git rev-list --count HEAD`). Es la misma versión
que llevan los paquetes del repositorio [inti] (`make publicar-inti`), así que
un equipo con `inti-os 2.0.N` tiene todo lo de esta lista hasta la 2.0.N.

Los saltos grandes (escritorio nuevo, cambios que se notan mucho) suben
`INTI_VERSION` (2.0 → 2.1 → 3.0); el resto solo sube N.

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
