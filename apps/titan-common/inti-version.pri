# Versión de Inti OS desde el archivo VERSION de la raíz (única fuente):
# define INTI_VERSION para IntiVersion.h. Cambiar VERSION pide volver a
# pasar qmake (make apps lo hace).
INTI_VERSION_LINEAS = $$cat($$PWD/../../VERSION, lines)
INTI_VERSION_NUM = 2.0
for(linea, INTI_VERSION_LINEAS) {
    contains(linea, ^INTI_VERSION=.*): INTI_VERSION_NUM = $$replace(linea, ^INTI_VERSION=, )
}
DEFINES += INTI_VERSION=\\\"$$INTI_VERSION_NUM\\\"
INCLUDEPATH += $$PWD
HEADERS += $$PWD/IntiVersion.h
