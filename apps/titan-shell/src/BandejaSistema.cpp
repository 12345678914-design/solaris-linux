#include "BandejaSistema.h"
#include "TitanIconoApp.h"
#include "TitanIconoSvg.h"

#include <QCoreApplication>

#include <QCryptographicHash>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QUrl>
#include <QtEndian>

namespace {
const QString kItem = QStringLiteral("org.kde.StatusNotifierItem");
const QString kWatcher = QStringLiteral("org.kde.StatusNotifierWatcher");

struct Pixmap {
    int ancho = 0, alto = 0;
    QByteArray datos;
};
}
Q_DECLARE_METATYPE(Pixmap)
Q_DECLARE_METATYPE(QList<Pixmap>)

static const QDBusArgument &operator>>(const QDBusArgument &a, Pixmap &p)
{
    a.beginStructure();
    a >> p.ancho >> p.alto >> p.datos;
    a.endStructure();
    return a;
}
static QDBusArgument &operator<<(QDBusArgument &a, const Pixmap &p)
{
    a.beginStructure();
    a << p.ancho << p.alto << p.datos;
    a.endStructure();
    return a;
}

// ---------------------------------------------------------------- vigilante
VigilanteBandeja::VigilanteBandeja(BandejaSistema *bandeja)
    : QObject(bandeja), m_bandeja(bandeja)
{
    connect(bandeja, &BandejaSistema::registrado, this, &VigilanteBandeja::StatusNotifierItemRegistered);
    connect(bandeja, &BandejaSistema::desregistrado, this, &VigilanteBandeja::StatusNotifierItemUnregistered);
}

QStringList VigilanteBandeja::registrados() const { return m_bandeja->servicios(); }

void VigilanteBandeja::RegisterStatusNotifierItem(const QString &servicio)
{
    // Las apps mandan el nombre de bus o solo la ruta del objeto
    QString completo = servicio;
    if (servicio.startsWith(QLatin1Char('/')))
        completo = message().service() + servicio;
    else if (!servicio.contains(QLatin1Char('/')))
        completo = servicio + QStringLiteral("/StatusNotifierItem");
    m_bandeja->agregar(completo);
}

// ---------------------------------------------------------------- bandeja
BandejaSistema::BandejaSistema(QObject *padre) : QObject(padre)
{
    qDBusRegisterMetaType<Pixmap>();
    qDBusRegisterMetaType<QList<Pixmap>>();
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;

    m_vigilaBuses = new QDBusServiceWatcher(this);
    m_vigilaBuses->setConnection(bus);
    m_vigilaBuses->setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(m_vigilaBuses, &QDBusServiceWatcher::serviceUnregistered, this, &BandejaSistema::alIrseServicio);

    auto *vigilante = new VigilanteBandeja(this);
    if (bus.registerObject(QStringLiteral("/StatusNotifierWatcher"), vigilante,
                           QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals
                               | QDBusConnection::ExportAllProperties)
        && bus.registerService(kWatcher)) {
        emit vigilante->StatusNotifierHostRegistered();
        return;
    }
    // Ya hay otro vigilante (otro escritorio o un programa aparte): se usa ese
    bus.unregisterObject(QStringLiteral("/StatusNotifierWatcher"));
    bus.connect(kWatcher, QStringLiteral("/StatusNotifierWatcher"), kWatcher,
                QStringLiteral("StatusNotifierItemRegistered"), this, SLOT(alRegistrarFuera(QString)));
    bus.connect(kWatcher, QStringLiteral("/StatusNotifierWatcher"), kWatcher,
                QStringLiteral("StatusNotifierItemUnregistered"), this, SLOT(alQuitarFuera(QString)));
    QDBusMessage m = QDBusMessage::createMethodCall(kWatcher, QStringLiteral("/StatusNotifierWatcher"),
                                                    QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("Get"));
    m << kWatcher << QStringLiteral("RegisteredStatusNotifierItems");
    const QDBusMessage r = bus.call(m, QDBus::Block, 2000);
    if (r.type() == QDBusMessage::ReplyMessage && !r.arguments().isEmpty()) {
        const QStringList lista = qdbus_cast<QStringList>(r.arguments().first().value<QDBusVariant>().variant());
        for (const QString &s : lista)
            agregar(s);
    }
    QDBusMessage h = QDBusMessage::createMethodCall(kWatcher, QStringLiteral("/StatusNotifierWatcher"), kWatcher,
                                                    QStringLiteral("RegisterStatusNotifierHost"));
    h << QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid());
    bus.asyncCall(h);
}

void BandejaSistema::agregar(const QString &servicioCompleto)
{
    const int barra = servicioCompleto.indexOf(QLatin1Char('/'));
    if (barra <= 0 || m_elementos.contains(servicioCompleto))
        return;
    Elemento e;
    e.bus = servicioCompleto.left(barra);
    e.ruta = servicioCompleto.mid(barra);
    m_elementos.insert(servicioCompleto, e);
    m_orden << servicioCompleto;
    if (m_vigilaBuses)
        m_vigilaBuses->addWatchedService(e.bus);

    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *senal : {"NewIcon", "NewTitle", "NewStatus", "NewToolTip"})
        bus.connect(e.bus, e.ruta, kItem, QLatin1String(senal), this, SLOT(alCambiarAlgo()));
    emit registrado(servicioCompleto);
    leer(servicioCompleto);
}

void BandejaSistema::quitar(const QString &servicioCompleto)
{
    if (!m_elementos.remove(servicioCompleto))
        return;
    m_orden.removeAll(servicioCompleto);
    emit desregistrado(servicioCompleto);
    emit cambiado();
}

void BandejaSistema::alIrseServicio(const QString &bus)
{
    const QStringList copia = m_orden;
    for (const QString &id : copia) {
        if (m_elementos.value(id).bus == bus)
            quitar(id);
    }
    if (m_vigilaBuses)
        m_vigilaBuses->removeWatchedService(bus);
}

void BandejaSistema::alCambiarAlgo()
{
    // La señal no dice de qué objeto viene si la app usa varias rutas: se
    // vuelven a leer los de ese bus
    const QDBusMessage *m = nullptr;
    Q_UNUSED(m)
    for (const QString &id : std::as_const(m_orden))
        leer(id);
}

void BandejaSistema::leer(const QString &id)
{
    if (!m_elementos.contains(id))
        return;
    const Elemento e = m_elementos.value(id);
    QDBusMessage m = QDBusMessage::createMethodCall(e.bus, e.ruta, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("GetAll"));
    m << kItem;
    auto *espera = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(m, 3000), this);
    connect(espera, &QDBusPendingCallWatcher::finished, this, [this, id](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage r = w->reply();
        if (r.type() != QDBusMessage::ReplyMessage || r.arguments().isEmpty() || !m_elementos.contains(id))
            return;
        const QVariantMap props = qdbus_cast<QVariantMap>(r.arguments().first());
        Elemento &e = m_elementos[id];
        e.titulo = props.value(QStringLiteral("Title")).toString();
        if (e.titulo.isEmpty())
            e.titulo = props.value(QStringLiteral("Id")).toString();
        e.pasivo = props.value(QStringLiteral("Status")).toString() == QLatin1String("Passive");
        e.icono = iconoDe(props, id);
        emit cambiado();
    });
}

QString BandejaSistema::iconoDe(const QVariantMap &props, const QString &id) const
{
    const QString nombre = props.value(QStringLiteral("IconName")).toString();
    if (!nombre.isEmpty()) {
        if (nombre.startsWith(QLatin1Char('/')) && QFile::exists(nombre))
            return QUrl::fromLocalFile(nombre).toString();
        const QString ruta = props.value(QStringLiteral("IconThemePath")).toString();
        if (!ruta.isEmpty()) {
            for (const char *ext : {".png", ".svg"}) {
                const QString f = ruta + QLatin1Char('/') + nombre + QLatin1String(ext);
                if (QFile::exists(f))
                    return QUrl::fromLocalFile(f).toString();
            }
        }
        const QString tema = titan::buscarIconoTema(nombre);
        if (!tema.isEmpty())
            return QUrl::fromLocalFile(tema).toString();
    }
    // Icono en píxeles (ARGB32 en orden de red): se guarda en un PNG del usuario
    const QVariant pix = props.value(QStringLiteral("IconPixmap"));
    if (pix.canConvert<QDBusArgument>()) {
        QList<Pixmap> lista;
        pix.value<QDBusArgument>() >> lista;
        Pixmap mejor;
        for (const Pixmap &p : std::as_const(lista)) {
            if (p.ancho * p.alto > mejor.ancho * mejor.alto && p.datos.size() >= p.ancho * p.alto * 4)
                mejor = p;
        }
        if (mejor.ancho > 0) {
            QImage img(mejor.ancho, mejor.alto, QImage::Format_ARGB32);
            const auto *src = reinterpret_cast<const quint32 *>(mejor.datos.constData());
            for (int y = 0; y < mejor.alto; ++y) {
                auto *dst = reinterpret_cast<quint32 *>(img.scanLine(y));
                for (int x = 0; x < mejor.ancho; ++x)
                    dst[x] = qFromBigEndian(src[y * mejor.ancho + x]);
            }
            const QString dir = qEnvironmentVariable("XDG_RUNTIME_DIR", QDir::tempPath()) + QStringLiteral("/titan-bandeja");
            QDir().mkpath(dir);
            const QByteArray h = QCryptographicHash::hash(mejor.datos, QCryptographicHash::Md5).toHex().left(12);
            const QString f = dir + QLatin1Char('/') + QString::fromLatin1(h) + QStringLiteral(".png");
            if (!QFile::exists(f))
                img.save(f);
            return QUrl::fromLocalFile(f).toString();
        }
    }
    Q_UNUSED(id)
    return titan::iconoGenerado(props.value(QStringLiteral("Title")).toString(),
                                props.value(QStringLiteral("Id")).toString());
}

QVariantList BandejaSistema::elementos() const
{
    QVariantList l;
    for (const QString &id : m_orden) {
        const Elemento &e = m_elementos[id];
        if (e.pasivo || e.icono.isEmpty())
            continue;
        l << QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("titulo"), e.titulo},
                         {QStringLiteral("icono"), e.icono}};
    }
    return l;
}

void BandejaSistema::activar(const QString &id, int x, int y)
{
    if (!m_elementos.contains(id))
        return;
    const Elemento &e = m_elementos[id];
    QDBusMessage m = QDBusMessage::createMethodCall(e.bus, e.ruta, kItem, QStringLiteral("Activate"));
    m << x << y;
    QDBusConnection::sessionBus().asyncCall(m);
}

void BandejaSistema::menu(const QString &id, int x, int y)
{
    if (!m_elementos.contains(id))
        return;
    const Elemento e = m_elementos.value(id);
    QDBusMessage m = QDBusMessage::createMethodCall(e.bus, e.ruta, kItem, QStringLiteral("ContextMenu"));
    m << x << y;
    auto *espera = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(m, 2000), this);
    connect(espera, &QDBusPendingCallWatcher::finished, this, [e, x, y](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (!w->isError())
            return;
        // Sin ContextMenu (menú solo por dbusmenu): lo que la app haga con el clic secundario
        QDBusMessage s = QDBusMessage::createMethodCall(e.bus, e.ruta, kItem, QStringLiteral("SecondaryActivate"));
        s << x << y;
        QDBusConnection::sessionBus().asyncCall(s);
    });
}
