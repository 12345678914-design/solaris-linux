#include "iconos.h"

#include "TitanDesktopEntry.h"
#include "TitanIconoApp.h"

#include <QHash>
#include <QIcon>
#include <QPainter>
#include <QUrl>

namespace Iconos {

static QString aLocal(const QString &ruta)
{
    if (ruta.startsWith(QStringLiteral("qrc:/")))
        return ruta.mid(3);                       // ":/icons/x.png"
    if (ruta.startsWith(QStringLiteral("file:")))
        return QUrl(ruta).toLocalFile();
    return ruta;
}

QPixmap pixmap(const QString &ruta, int lado, qreal escala)
{
    static QHash<QString, QPixmap> cache;
    const int px = qRound(lado * escala);
    const QString clave = ruta + QLatin1Char('@') + QString::number(px);
    auto it = cache.constFind(clave);
    if (it != cache.constEnd())
        return *it;

    QString local = aLocal(ruta);
    if (!local.isEmpty() && !local.startsWith(QLatin1Char(':')) && !local.startsWith(QLatin1Char('/')))
        local = titan::iconoApp(local, QString()).isEmpty() ? QString() : aLocal(titan::iconoApp(local, QString()));
    QIcon icono(local.isEmpty() ? QStringLiteral(":/icons/apps-folder.png") : local);
    QPixmap p = icono.pixmap(px, px);
    if (p.isNull())
        p = QIcon(QStringLiteral(":/icons/apps-folder.png")).pixmap(px, px);
    if (p.width() != px)
        p = p.scaled(px, px, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    p.setDevicePixelRatio(escala);
    cache.insert(clave, p);
    return p;
}

QString deAppId(const QString &appId, QString *nombre, QString *exec)
{
    const QString desktop = titan::desktopDeAppId(appId);
    QString icono, ex, nom;
    if (!desktop.isEmpty()) {
        const auto d = titan::leerDesktop(desktop);
        icono = d.value(QStringLiteral("Icon"));
        ex = d.value(QStringLiteral("Exec"));
        nom = d.value(QStringLiteral("Name"));
    }
    if (nombre) *nombre = nom.isEmpty() ? appId : nom;
    if (exec) *exec = ex;
    const QString r = titan::iconoApp(icono.isEmpty() ? appId : icono, ex);
    return r.isEmpty() ? QStringLiteral("qrc:/icons/apps-folder.png") : r;
}

} // namespace Iconos
