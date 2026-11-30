// titan-ligero: el escritorio de Inti para equipos sin aceleración gráfica.
// Ver titan-ligero.pro.
#include "barra.h"
#include "dock.h"
#include "fondo.h"
#include "menu.h"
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
    return app.exec();
}
