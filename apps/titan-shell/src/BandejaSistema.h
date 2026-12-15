#pragma once
// Bandeja del escritorio «islas»: iconos de las apps que siguen en segundo
// plano (Steam, Discord, Nextcloud...) por el protocolo StatusNotifierItem.
// Hace de «watcher» (org.kde.StatusNotifierWatcher) si nadie lo es todavía, y
// de «host» que muestra los iconos. Clic: Activate; clic derecho: el menú de
// la app (com.canonical.dbusmenu, el de Steam, Discord, Nextcloud...) dibujado
// por el escritorio; sin menú, ContextMenu o SecondaryActivate.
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
    // Desglose abierto (⌃) y, si se pidió, el menú de una app en vez de los iconos
    Q_PROPERTY(bool abierta READ abierta NOTIFY abiertaCambiada)
    Q_PROPERTY(QVariantList menuEntradas READ menuEntradas NOTIFY abiertaCambiada)
    Q_PROPERTY(QString menuTitulo READ menuTitulo NOTIFY abiertaCambiada)
public:
    explicit BandejaSistema(QObject *padre = nullptr);
    QVariantList elementos() const;
    QStringList servicios() const { return m_orden; }

    Q_INVOKABLE void activar(const QString &id, int x, int y);
    Q_INVOKABLE void menu(const QString &id, int x, int y);
    Q_INVOKABLE void alternar();
    Q_INVOKABLE void cerrar();
    Q_INVOKABLE void pulsarMenu(int entrada);

    bool abierta() const { return m_abierta; }
    QVariantList menuEntradas() const { return m_menu; }
    QString menuTitulo() const { return m_menuTitulo; }

    void agregar(const QString &servicioCompleto);   // "bus/ruta"
    void quitar(const QString &servicioCompleto);

signals:
    void cambiado();
    void abiertaCambiada();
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
        QString bus, ruta, titulo, icono, rutaMenu;
        bool pasivo = false;
        bool soloMenu = false;   // ItemIsMenu: el clic izquierdo también abre el menú
    };
    QString iconoDe(const QVariantMap &props, const QString &id) const;
    void abrirMenu(const QString &id);

    QHash<QString, Elemento> m_elementos;
    QStringList m_orden;
    QDBusServiceWatcher *m_vigilaBuses = nullptr;
    QString m_dirIconos;

    bool m_abierta = false;
    QVariantList m_menu;
    QString m_menuTitulo, m_menuDe;
};
