#pragma once

#include <QJsonObject>
#include <QObject>
#include <QRect>
#include <QVariantList>

class DockModel;
class TitanPrefs;
class QTimer;

// Asistente de acople (como Windows y deepin): al acoplar una ventana a media
// pantalla o a un cuarto, en el hueco que queda se ofrecen las demás ventanas
// del escritorio para ponerlas al lado con un clic.
//
// Para no molestar:
// - solo si queda un hueco libre de verdad y hay otras ventanas que poner;
// - se va solo al pulsar otra ventana, al mover la acoplada, con Esc, con el
//   botón de cerrar (que no hace nada más) o a los 30 s;
// - se puede apagar en Ajustes > Ventanas (Ventanas/sugerirAcople).
// Los datos llegan del IPC de Wayfire (evento view-tiled del plugin grid).
class AsistenteAcople : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool visible READ visible NOTIFY cambiado)
    Q_PROPERTY(QRect zona READ zona NOTIFY cambiado)
    Q_PROPERTY(QVariantList sugerencias READ sugerencias NOTIFY cambiado)

public:
    AsistenteAcople(TitanPrefs *prefs, DockModel *dock, QObject *padre = nullptr);

    bool visible() const { return m_visible; }
    QRect zona() const { return m_zona; }
    QVariantList sugerencias() const { return m_sugerencias; }

    Q_INVOKABLE void elegir(int idVista);
    Q_INVOKABLE void cerrar();

signals:
    void cambiado();

private:
    void alAcoplar(const QJsonObject &vista);
    void alEnfocar(int idVista);
    void alMover(const QJsonObject &vista);

    TitanPrefs *m_prefs;
    DockModel *m_dock;
    QTimer *m_caduca;
    bool m_visible = false;
    QRect m_zona;
    QRect m_acoplada;           // dónde quedó la ventana acoplada
    int m_idAcoplada = -1;
    QVariantList m_sugerencias;
};
