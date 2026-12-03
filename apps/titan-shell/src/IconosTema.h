#pragma once
// Iconos de las apps de Inti según el tema: en claro, «Gota de cristal»
// (icons/<nombre>.png); en oscuro, «Tinte oscuro» (icons/oscuro/<nombre>.png).
// Se cambia al cargar cada imagen, así que vale para el Dock, el lanzador, el
// escritorio y cualquier QML que pida qrc:/icons/... o /usr/share/titan/icons/...
// Diseños: disenos/iconos/generar.py (--exportar los pone en el proyecto).
#include "ThemeManager.h"

#include <QFile>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QQmlAbstractUrlInterceptor>
#include <QUrl>

class IconosTema : public QQmlAbstractUrlInterceptor
{
public:
    QUrl intercept(const QUrl &url, DataType tipo) override
    {
        if (tipo != UrlString || !ThemeManager::instance()->isDark())
            return url;
        const QString ruta = url.path();
        const int barra = ruta.lastIndexOf(QLatin1Char('/'));
        const QString dir = ruta.left(barra + 1);
        if (dir != QLatin1String("/icons/") && dir != QLatin1String("/usr/share/titan/icons/"))
            return url;
        QUrl oscuro(url);
        oscuro.setPath(dir + QStringLiteral("oscuro/") + ruta.mid(barra + 1));
        const QString fichero = url.scheme() == QLatin1String("qrc")
                                    ? QLatin1Char(':') + oscuro.path()
                                    : oscuro.path();
        return QFile::exists(fichero) ? oscuro : url;
    }

    // Al cambiar de tema: las imágenes solo se recargan si cambia su ruta, así
    // que se vacía y se vuelve a poner la de cada icono de Inti a la vista.
    static void recargar(QQmlApplicationEngine &motor)
    {
        QList<QQuickWindow *> ventanas;
        for (QObject *raiz : motor.rootObjects()) {
            if (auto *v = qobject_cast<QQuickWindow *>(raiz))
                ventanas << v;
            ventanas << raiz->findChildren<QQuickWindow *>();
        }
        for (QQuickWindow *v : ventanas)
            recorrer(v->contentItem());
    }

private:
    static bool esIcono(const QUrl &url)
    {
        const QString p = url.path();
        return p.startsWith(QLatin1String("/icons/")) || p.startsWith(QLatin1String("/usr/share/titan/icons/"));
    }
    static void recorrer(QQuickItem *item)
    {
        if (!item)
            return;
        if (item->inherits("QQuickImageBase")) {
            const QUrl fuente = item->property("source").toUrl();
            if (esIcono(fuente)) {
                item->setProperty("source", QUrl());
                item->setProperty("source", fuente);
            }
        }
        const auto hijos = item->childItems();
        for (QQuickItem *h : hijos)
            recorrer(h);
    }
};
