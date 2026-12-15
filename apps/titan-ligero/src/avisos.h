#ifndef LIGERO_AVISOS_H
#define LIGERO_AVISOS_H

#include <QDateTime>
#include <QList>
#include <QStringList>
#include <QVariantMap>
#include <QWidget>

class ThemeManager;
class QTimer;

// Notificaciones (org.freedesktop.Notifications) del escritorio ligero:
// tarjetas arriba a la derecha que se van solas, un historial para el centro
// de control y el fichero de la pantalla de bloqueo (el mismo formato que
// titan-shell; Ajustes > Notificaciones decide qué se enseña allí).
// Todo se queda en este equipo y en la carpeta de ejecución del usuario.
class Avisos : public QWidget
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
public:
    struct Aviso {
        uint id = 0;
        QString app, icono, titulo, texto;
        QDateTime hora;
        QStringList acciones;
        int quedan = 0;    // ms en pantalla
    };
    explicit Avisos(ThemeManager *tema);
    bool registrar();                    // false si ya hay otro servidor
    const QList<Aviso> &historial() const { return m_historial; }
    void borrarHistorial();

public slots:
    // Interfaz D-Bus
    uint Notify(const QString &app_name, uint replaces_id, const QString &app_icon, const QString &summary,
                const QString &body, const QStringList &actions, const QVariantMap &hints, int expire_timeout);
    void CloseNotification(uint id);
    QStringList GetCapabilities();
    QString GetServerInformation(QString &vendor, QString &version, QString &spec_version);

signals:
    void NotificationClosed(uint id, uint reason);
    void ActionInvoked(uint id, const QString &action_key);
    void historialCambiado();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;

private:
    void recolocar();
    void cerrar(uint id, uint motivo);
    void escribirBloqueo();
    QRect rectTarjeta(int i) const;

    ThemeManager *m_tema;
    QList<Aviso> m_vista;        // en pantalla (la última arriba)
    QList<Aviso> m_historial;    // para el centro de control (máx. 30)
    QTimer *m_reloj;
    uint m_siguiente = 1;
    bool m_capaPuesta = false;
};

#endif
