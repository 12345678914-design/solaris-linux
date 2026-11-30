#ifndef LIGERO_ICONOS_H
#define LIGERO_ICONOS_H

#include <QPixmap>
#include <QString>

// Iconos con caché: se escalan una sola vez a cada tamaño (escalar en cada
// repintado es lo que más gasta al dibujar por software).
namespace Iconos {

// 'ruta' como las guarda titan-shell: qrc:/icons/x.png, file:///..., /ruta o
// un nombre del tema de iconos.
QPixmap pixmap(const QString &ruta, int lado, qreal escala);
// Icono de una app por su app_id (ventanas abiertas que no están en el Dock)
QString deAppId(const QString &appId, QString *nombre = nullptr, QString *exec = nullptr);

} // namespace Iconos

#endif
