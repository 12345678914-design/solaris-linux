#pragma once
// Nombre y versión de Inti OS para «Acerca de», Ajustes, la pantalla de
// arranque y los avisos. El número sale del archivo VERSION de la raíz
// (inti-version.pri); no escribirlo a mano en ningún otro sitio.
#include <QString>

#ifndef INTI_VERSION
#define INTI_VERSION "2.0"
#endif

namespace inti {
inline QString nombre() { return QStringLiteral("Inti OS"); }
inline QString version() { return QStringLiteral(INTI_VERSION); }
// «2.0 · Fácil, rápido y privado»
inline QString versionLarga() { return version() + QStringLiteral(" · Fácil, rápido y privado"); }
}
