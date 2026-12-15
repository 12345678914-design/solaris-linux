#include "capa.h"

#include <LayerShellQt/window.h>

#include <QGuiApplication>
#include <QWidget>
#include <QWindow>

namespace Capa {

bool aplicar(QWidget *w, Nivel nivel, int anclas, int zonaExclusiva, const QString &ambito,
             const QMargins &margenes, bool teclado)
{
    if (!w || !QGuiApplication::platformName().startsWith(QStringLiteral("wayland")))
        return false;
    // La superficie nativa debe existir (sin mostrarse) antes de convertirla
    w->setAttribute(Qt::WA_NativeWindow);
    w->winId();
    QWindow *qw = w->windowHandle();
    LayerShellQt::Window *ls = qw ? LayerShellQt::Window::get(qw) : nullptr;
    if (!ls)
        return false;

    switch (nivel) {
    case Fondo:  ls->setLayer(LayerShellQt::Window::LayerBackground); break;
    case Abajo:  ls->setLayer(LayerShellQt::Window::LayerBottom); break;
    case Arriba: ls->setLayer(LayerShellQt::Window::LayerTop); break;
    case Encima: ls->setLayer(LayerShellQt::Window::LayerOverlay); break;
    }
    LayerShellQt::Window::Anchors a;
    if (anclas & ArribaA)   a |= LayerShellQt::Window::AnchorTop;
    if (anclas & AbajoA)    a |= LayerShellQt::Window::AnchorBottom;
    if (anclas & Izquierda) a |= LayerShellQt::Window::AnchorLeft;
    if (anclas & Derecha)   a |= LayerShellQt::Window::AnchorRight;
    ls->setAnchors(a);
    ls->setExclusiveZone(zonaExclusiva);
    ls->setMargins(margenes);
    ls->setKeyboardInteractivity(teclado ? LayerShellQt::Window::KeyboardInteractivityOnDemand
                                         : LayerShellQt::Window::KeyboardInteractivityNone);
    ls->setScope(ambito);
    return true;
}

} // namespace Capa
