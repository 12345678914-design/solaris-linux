# titan-ligero: el escritorio de Inti para equipos SIN aceleración gráfica.
#
# Mismo aspecto, configuración y atajos que titan-shell, pero hecho con Qt
# Widgets (QPainter): se dibuja con el procesador sin pasar por Qt Quick ni
# OpenGL, que en esos equipos los emula llvmpipe (lento, y lo que más falla al
# arrancar). Sin desenfoques ni sombras: cristal plano y dibujos que se
# guardan en memoria y solo se repintan cuando cambian.
#
#   qmake6 && make -j
#   ./titan-ligero --comprobar
#
# Lo arranca titan-sesion cuando la sesión va por software (labwc + pixman).

QT += widgets dbus network
CONFIG += c++17 warn_on release
QMAKE_CXXFLAGS_RELEASE += -O2 -pipe -fno-plt
QMAKE_LFLAGS_RELEASE += -Wl,-O1,--as-needed
TEMPLATE = app
TARGET = titan-ligero

DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000

INCLUDEPATH += src ../titan-common ../titan-panel/src

LIBS += -lwayland-client -lLayerShellQtInterface

SOURCES += \
    src/main.cpp \
    src/capa.cpp \
    src/iconos.cpp \
    src/fondo.cpp \
    src/barra.cpp \
    src/dock.cpp \
    src/emergente.cpp \
    src/menu.cpp \
    src/sistema.cpp \
    src/indicador.cpp \
    src/avisos.cpp \
    src/centro.cpp \
    src/canal.cpp \
    src/vistatareas.cpp \
    ../titan-common/ThemeManager.cpp \
    ../titan-panel/src/tareas.cpp \
    ../titan-panel/src/wlr-foreign-toplevel-management-unstable-v1-protocol.c

HEADERS += \
    src/capa.h \
    src/iconos.h \
    src/tema.h \
    src/fondo.h \
    src/barra.h \
    src/dock.h \
    src/emergente.h \
    src/menu.h \
    src/sistema.h \
    src/indicador.h \
    src/avisos.h \
    src/centro.h \
    src/canal.h \
    src/vistatareas.h \
    ../titan-common/ThemeManager.h \
    ../titan-panel/src/tareas.h

RESOURCES += resources.qrc

include(../titan-common/inti-version.pri)
