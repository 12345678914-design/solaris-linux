#ifndef LIGERO_CAPA_H
#define LIGERO_CAPA_H

#include <QMargins>
#include <QString>

class QWidget;

// Convierte una ventana en una superficie layer-shell (fondo, barra, Dock...).
// Devuelve false fuera de Wayland: entonces queda como ventana normal (útil
// para probar con QT_QPA_PLATFORM=offscreen).
namespace Capa {

enum Nivel { Fondo, Abajo, Arriba, Encima };
enum Ancla { Ninguna = 0, ArribaA = 1, AbajoA = 2, Izquierda = 4, Derecha = 8, Todas = 15 };

bool aplicar(QWidget *w, Nivel nivel, int anclas, int zonaExclusiva, const QString &ambito,
             const QMargins &margenes = QMargins(), bool teclado = false);

} // namespace Capa

#endif
