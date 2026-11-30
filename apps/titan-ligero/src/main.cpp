// titan-ligero: el escritorio de Inti para equipos sin aceleración gráfica.
// Ver titan-ligero.pro.
#include "avisos.h"
#include "barra.h"
#include "canal.h"
#include "centro.h"
#include "dock.h"
#include "fondo.h"
#include "indicador.h"
#include "menu.h"
#include "sistema.h"
#include "tareas.h"
#include "ThemeManager.h"

#include <QApplication>
#include <QFont>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
#include <iostream>

int main(int argc, char *argv[])
{
    // Siempre por software: este escritorio no usa OpenGL para nada
    qputenv("QT_QUICK_BACKEND", "software");
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("titan-ligero"));
    app.setDesktopFileName(QStringLiteral("titan-ligero"));
    app.setQuitOnLastWindowClosed(false);

    if (app.arguments().contains(QStringLiteral("--comprobar"))) {
        std::cout << "titan-ligero=ok" << std::endl;
        return 0;
    }

    QFont fuente(QStringLiteral("Inter"));
    fuente.setPixelSize(13);
    app.setFont(fuente);

    ThemeManager tema;
    MonitorTareas tareas;
    QString error;
    const bool hayTareas = tareas.iniciar(&error);
    if (!hayTareas)
        std::cerr << "titan-ligero: sin lista de ventanas (" << error.toStdString() << ")" << std::endl;

    Fondo fondo(&tema);
    fondo.mostrar();
    Barra barra(&tema);
    barra.mostrar();
    Dock dock(&tema, hayTareas ? &tareas : nullptr);
    dock.mostrar();

    Menu menu(&tema);
    QObject::connect(&barra, &Barra::inicioPulsado, &menu, &Menu::alternar);
    if (app.arguments().contains(QStringLiteral("--menu")))
        QTimer::singleShot(300, &menu, &Menu::alternar);   // para probar

    // Fase 3: notificaciones, centro de control y teclas de volumen y brillo
    Avisos avisos(&tema);
    if (!avisos.registrar())
        std::cerr << "titan-ligero: ya hay otro servidor de notificaciones" << std::endl;
    Indicador indicador(&tema);
    Centro centro(&tema, &avisos);
    QObject::connect(&barra, &Barra::centroPulsado, &centro, &Centro::alternar);
    if (app.arguments().contains(QStringLiteral("--centro")))
        QTimer::singleShot(300, &centro, &Centro::alternar);   // para probar

    Canal canal;
    if (!canal.escuchar())
        std::cerr << "titan-ligero: el canal de atajos ya lo usa titan-shell" << std::endl;
    QObject::connect(&canal, &Canal::orden, &app, [&](const QString &o) {
        double v = 0;
        bool mudo = false;
        if (o == QLatin1String("toggle-launcher")) {
            menu.alternar();
        } else if (o == QLatin1String("toggle-control-center") || o == QLatin1String("toggle-notifications")) {
            centro.alternar();
        } else if (o == QLatin1String("lock")) {
            QProcess::startDetached(QStringLiteral("titan-bloquear"), {});
        } else if (o == QLatin1String("tecla volumen-subir") || o == QLatin1String("tecla volumen-bajar")) {
            if (Sistema::volumen(o.endsWith(QLatin1String("subir")) ? QStringLiteral("5%+") : QStringLiteral("5%-"), &v, &mudo))
                indicador.mostrar(QStringLiteral("volumen"), v, mudo);
        } else if (o == QLatin1String("tecla silenciar") || o == QLatin1String("tecla micro-silenciar")) {
            const bool micro = o.contains(QLatin1String("micro"));
            if (Sistema::silenciar(micro, &v, &mudo))
                indicador.mostrar(micro ? QStringLiteral("micro") : QStringLiteral("volumen"), v, mudo);
        } else if (o == QLatin1String("tecla brillo-subir") || o == QLatin1String("tecla brillo-bajar")) {
            if (Sistema::brillo(o.endsWith(QLatin1String("subir")) ? QStringLiteral("5%+") : QStringLiteral("5%-"), &v))
                indicador.mostrar(QStringLiteral("brillo"), v, false);
        } else if (o.startsWith(QLatin1String("notify "))) {
            const QStringList partes = o.mid(7).split(QLatin1Char('|'));
            avisos.Notify(QStringLiteral("Inti OS"), 0, QString(), partes.value(0), partes.value(1), {}, {}, -1);
        }
        // El resto (vista de escritorios, Alt+Tab...) son de titan-shell
    });
    return app.exec();
}
