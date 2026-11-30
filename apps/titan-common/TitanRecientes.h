#pragma once
// Menú de inicio «Amanecer» (titan-shell y titan-ligero): carpetas personales
// y «Seguir donde lo dejaste». Todo local y leído al abrir el menú: el
// historial es el que ya guardan las apps en recently-used.xbel; no se
// registra nada nuevo ni hay nada vigilando en segundo plano.
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QList>
#include <QLocale>
#include <QSet>
#include <QStandardPaths>
#include <QString>
#include <QUrl>
#include <QXmlStreamReader>
#include <algorithm>

namespace titan {

struct Carpeta { QString ruta, nombre; };
struct Reciente { QString ruta, nombre, cuando; bool imagen = false; };

// Documentos, Descargas, Imágenes y Música (si existen)
inline QList<Carpeta> carpetasPersonales()
{
    QList<Carpeta> r;
    const QStandardPaths::StandardLocation tipos[] = {
        QStandardPaths::DocumentsLocation, QStandardPaths::DownloadLocation,
        QStandardPaths::PicturesLocation, QStandardPaths::MusicLocation };
    const QString casa = QDir::homePath();
    for (auto t : tipos) {
        const QString ruta = QStandardPaths::writableLocation(t);
        if (ruta.isEmpty() || ruta == casa || !QFileInfo(ruta).isDir())
            continue;
        r.append({ruta, QFileInfo(ruta).fileName()});
    }
    return r;
}

// «hace 12 min», «hace 1 h», «ayer», «hace 3 días», «4 nov»
inline QString haceCuanto(const QDateTime &t)
{
    const qint64 s = t.secsTo(QDateTime::currentDateTime());
    if (s < 60) return QStringLiteral("ahora mismo");
    if (s < 3600) return QStringLiteral("hace %1 min").arg(s / 60);
    if (s < 86400 && t.date() == QDate::currentDate()) return QStringLiteral("hace %1 h").arg(s / 3600);
    const qint64 d = t.date().daysTo(QDate::currentDate());
    if (d <= 1) return QStringLiteral("ayer");
    if (d < 7) return QStringLiteral("hace %1 días").arg(d);
    return QLocale(QLocale::Spanish).toString(t.date(), QStringLiteral("d MMM"));
}

// Los últimos archivos abiertos que siguen existiendo
inline QList<Reciente> archivosRecientes(int cuantos)
{
    QFile f(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
            + QStringLiteral("/recently-used.xbel"));
    if (!f.open(QIODevice::ReadOnly))
        return {};
    struct Uno { QString ruta; QDateTime cuando; };
    QList<Uno> todos;
    QXmlStreamReader x(&f);
    while (!x.atEnd()) {
        if (x.readNext() != QXmlStreamReader::StartElement || x.name() != QLatin1String("bookmark"))
            continue;
        const auto at = x.attributes();
        const QUrl url(at.value(QLatin1String("href")).toString());
        if (!url.isLocalFile())
            continue;
        QDateTime t = QDateTime::fromString(at.value(QLatin1String("visited")).toString(), Qt::ISODateWithMs);
        const QDateTime m = QDateTime::fromString(at.value(QLatin1String("modified")).toString(), Qt::ISODateWithMs);
        if (!t.isValid() || (m.isValid() && m > t))
            t = m;
        todos.append({url.toLocalFile(), t.toLocalTime()});
    }
    std::sort(todos.begin(), todos.end(), [](const Uno &a, const Uno &b) { return a.cuando > b.cuando; });
    QList<Reciente> r;
    QSet<QString> vistos;
    const QList<QByteArray> imagenes = QImageReader::supportedImageFormats();
    for (const Uno &u : todos) {
        if (r.size() >= cuantos)
            break;
        const QFileInfo fi(u.ruta);
        if (vistos.contains(u.ruta) || !fi.isFile())   // borrados o movidos: fuera
            continue;
        vistos.insert(u.ruta);
        r.append({u.ruta, fi.fileName(), haceCuanto(u.cuando),
                  imagenes.contains(fi.suffix().toLower().toLatin1())});
    }
    return r;
}

} // namespace titan
