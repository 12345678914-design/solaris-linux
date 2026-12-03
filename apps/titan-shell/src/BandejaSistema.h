#pragma once
// Bandeja del escritorio «islas»: iconos de las apps que siguen en segundo
// plano (Steam, Discord, Nextcloud...) por el protocolo StatusNotifierItem.
// Hace de «watcher» (org.kde.StatusNotifierWatcher) si nadie lo es todavía, y
// de «host» que muestra los iconos. Clic: Activate; clic derecho: ContextMenu
// (si la app solo trae menú por dbusmenu, se hace SecondaryActivate).
#include <QDBusConnection>
#include <QDBusContext>
#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVariantList>

class QDBusServiceWatcher;
class BandejaSistema;

// Objeto /StatusNotifierWatcher que ven las apps
class VigilanteBandeja : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ registrados)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ hayHost)
    Q_PROPERTY(int ProtocolVersion READ version)
public:
    explicit VigilanteBandeja(BandejaSistema *bandeja);
    QStringList registrados() const;
    bool hayHost() const { return true; }
    int version() const { return 0; }

public slots:
    void RegisterStatusNotifierItem(const QString &servicio);
    void RegisterStatusNotifierHost(const QString &) {}

signals:
    void StatusNotifierItemRegistered(const QString &servicio);
    void StatusNotifierItemUnregistered(const QString &servicio);
    void StatusNotifierHostRegistered();

private:
    BandejaSistema *m_bandeja;
};

class BandejaSistema : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList elementos READ elementos NOTIFY cambiado)
public:
    explicit BandejaSistema(QObject *padre = nullptr);
    QVariantList elementos() const;
    QStringList servicios() const { return m_orden; }

    Q_INVOKABLE void activar(const QString &id, int x, int y);
    Q_INVOKABLE void menu(const QString &id, int x, int y);

    void agregar(const QString &servicioCompleto);   // "bus/ruta"
    void quitar(const QString &servicioCompleto);

signals:
    void cambiado();
    void registrado(const QString &servicio);
    void desregistrado(const QString &servicio);

private slots:
    void leer(const QString &id);
    void alCambiarAlgo();
    void alIrseServicio(const QString &bus);
    void alRegistrarFuera(const QString &servicio) { agregar(servicio); }
    void alQuitarFuera(const QString &servicio) { quitar(servicio); }

private:
    struct Elemento {
        QString bus, ruta, titulo, icono;
        bool pasivo = false;
    };
    QString iconoDe(const QVariantMap &props, const QString &id) const;

    QHash<QString, Elemento> m_elementos;
    QStringList m_orden;
    QDBusServiceWatcher *m_vigilaBuses = nullptr;
};
