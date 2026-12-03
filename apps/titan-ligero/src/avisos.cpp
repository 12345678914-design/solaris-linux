#include "IntiVersion.h"
#include "avisos.h"

#include "capa.h"
#include "iconos.h"
#include "tema.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDir>
#include <QFileInfo>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QTimer>
#include <QUrl>

namespace {
constexpr int Ancho = 340;
constexpr int Alto = 74;
constexpr int Hueco = 8;
constexpr int Maximo = 3;

QSettings prefs()
{
    return QSettings(QDir::homePath() + QStringLiteral("/.config/titan/shell.conf"), QSettings::IniFormat);
}

// Valor de GKeyFile (lo lee el módulo de gtklock con g_key_file)
QString valorClave(QString t)
{
    t.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    t.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
    t.replace(QLatin1Char('\r'), QStringLiteral("\\r"));
    t.replace(QLatin1Char('\t'), QStringLiteral("\\t"));
    if (t.startsWith(QLatin1Char(' ')))
        t = QStringLiteral("\\s") + t.mid(1);
    return t;
}

QString sinMarcas(QString t)
{
    // El cuerpo puede traer <b>, <i>, <a>: se enseña como texto
    t.remove(QRegularExpression(QStringLiteral("<[^>]*>")));
    t.replace(QStringLiteral("&amp;"), QStringLiteral("&")).replace(QStringLiteral("&lt;"), QStringLiteral("<"))
     .replace(QStringLiteral("&gt;"), QStringLiteral(">")).replace(QStringLiteral("&quot;"), QStringLiteral("\""));
    return t;
}
} // namespace

Avisos::Avisos(ThemeManager *tema)
    : QWidget(nullptr, Qt::FramelessWindowHint)
    , m_tema(tema)
    , m_reloj(new QTimer(this))
{
    setAttribute(Qt::WA_TranslucentBackground);
    resize(Ancho, Alto);
    m_reloj->setInterval(250);
    connect(m_reloj, &QTimer::timeout, this, [this] {
        for (int i = m_vista.size() - 1; i >= 0; --i) {
            m_vista[i].quedan -= 250;
            if (m_vista[i].quedan <= 0)
                cerrar(m_vista[i].id, 1);
        }
    });
}

bool Avisos::registrar()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return false;
    if (!bus.registerService(QStringLiteral("org.freedesktop.Notifications")))
        return false;
    return bus.registerObject(QStringLiteral("/org/freedesktop/Notifications"), this,
                              QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals);
}

uint Avisos::Notify(const QString &app_name, uint replaces_id, const QString &app_icon, const QString &summary,
                    const QString &body, const QStringList &actions, const QVariantMap &hints, int expire_timeout)
{
    Aviso a;
    a.id = replaces_id ? replaces_id : m_siguiente++;
    a.app = app_name.isEmpty() ? QStringLiteral("Sistema") : app_name;
    a.icono = app_icon;
    if (a.icono.isEmpty())
        a.icono = hints.value(QStringLiteral("image-path")).toString();
    if (a.icono.startsWith(QStringLiteral("file://")))
        a.icono = QUrl(a.icono).toLocalFile();
    a.titulo = summary;
    a.texto = sinMarcas(body);
    a.hora = QDateTime::currentDateTime();
    a.acciones = actions;
    const bool urgente = hints.value(QStringLiteral("urgency")).toInt() == 2;
    a.quedan = expire_timeout > 0 ? qBound(2000, expire_timeout, 15000) : (urgente ? 12000 : 5000);

    // Historial (reemplaza si es el mismo id)
    for (int i = 0; i < m_historial.size(); ++i)
        if (m_historial[i].id == a.id) { m_historial.removeAt(i); break; }
    m_historial.prepend(a);
    while (m_historial.size() > 30)
        m_historial.removeLast();
    emit historialCambiado();
    escribirBloqueo();

    // No molestar: solo al historial, salvo las urgentes
    if (prefs().value(QStringLiteral("Notificaciones/noMolestar")).toBool() && !urgente)
        return a.id;

    for (int i = 0; i < m_vista.size(); ++i)
        if (m_vista[i].id == a.id) { m_vista.removeAt(i); break; }
    m_vista.prepend(a);
    while (m_vista.size() > Maximo)
        m_vista.removeLast();
    recolocar();
    return a.id;
}

void Avisos::CloseNotification(uint id) { cerrar(id, 3); }

QStringList Avisos::GetCapabilities()
{
    return {QStringLiteral("body"), QStringLiteral("actions"), QStringLiteral("icon-static")};
}

QString Avisos::GetServerInformation(QString &vendor, QString &version, QString &spec_version)
{
    vendor = inti::nombre();
    version = inti::version();
    spec_version = QStringLiteral("1.2");
    return QStringLiteral("titan-ligero");
}

void Avisos::cerrar(uint id, uint motivo)
{
    for (int i = 0; i < m_vista.size(); ++i) {
        if (m_vista[i].id == id) {
            m_vista.removeAt(i);
            emit NotificationClosed(id, motivo);
            recolocar();
            return;
        }
    }
}

void Avisos::borrarHistorial()
{
    m_historial.clear();
    emit historialCambiado();
    escribirBloqueo();
}

void Avisos::recolocar()
{
    if (m_vista.isEmpty()) {
        m_reloj->stop();
        hide();
        return;
    }
    const int alto = m_vista.size() * (Alto + Hueco) - Hueco;
    setFixedSize(Ancho, alto);
    if (!m_capaPuesta) {
        // Arriba a la derecha, bajo la barra (30) con un margen
        Capa::aplicar(this, Capa::Encima, Capa::ArribaA | Capa::Derecha, -1,
                      QStringLiteral("titan-ligero-avisos"), QMargins(0, 40, 12, 0));
        m_capaPuesta = true;
    }
    show();
    update();
    m_reloj->start();
}

QRect Avisos::rectTarjeta(int i) const { return QRect(0, i * (Alto + Hueco), Ancho, Alto); }

void Avisos::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Colores c = colores(m_tema);
    QFont f = font();
    for (int i = 0; i < m_vista.size(); ++i) {
        const Aviso &a = m_vista[i];
        const QRect r = rectTarjeta(i);
        p.setPen(c.panelBorde);
        p.setBrush(QColor(c.panel.red(), c.panel.green(), c.panel.blue(), 245));
        p.drawRoundedRect(QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5), 16, 16);
        QPixmap ic = Iconos::pixmap(a.icono, 32, devicePixelRatioF());
        if (ic.isNull())
            ic = Iconos::pixmap(QStringLiteral("qrc:/icons/solaris-logo.png"), 32, devicePixelRatioF());
        p.drawPixmap(QRect(r.left() + 14, r.center().y() - 16, 32, 32), ic);
        const QRect t = r.adjusted(58, 10, -14, -10);
        f.setPixelSize(11);
        f.setWeight(QFont::Normal);
        p.setFont(f);
        p.setPen(c.textoSuave);
        p.drawText(QRect(t.left(), t.top(), t.width(), 14), Qt::AlignLeft | Qt::AlignVCenter, a.app);
        p.drawText(QRect(t.left(), t.top(), t.width(), 14), Qt::AlignRight | Qt::AlignVCenter, a.hora.toString(QStringLiteral("HH:mm")));
        f.setPixelSize(13);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(c.texto);
        p.drawText(QRect(t.left(), t.top() + 16, t.width(), 18), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(a.titulo, Qt::ElideRight, t.width()));
        f.setPixelSize(12);
        f.setWeight(QFont::Normal);
        p.setFont(f);
        p.setPen(c.textoSuave);
        p.drawText(QRect(t.left(), t.top() + 35, t.width(), 18), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(a.texto.simplified(), Qt::ElideRight, t.width()));
    }
}

void Avisos::mousePressEvent(QMouseEvent *e)
{
    for (int i = 0; i < m_vista.size(); ++i) {
        if (!rectTarjeta(i).contains(e->position().toPoint()))
            continue;
        const Aviso a = m_vista[i];
        // Clic: la acción por defecto si la hay; si no, se descarta
        if (e->button() == Qt::LeftButton && a.acciones.contains(QStringLiteral("default")))
            emit ActionInvoked(a.id, QStringLiteral("default"));
        cerrar(a.id, 2);
        return;
    }
}

void Avisos::escribirBloqueo()
{
    // Para la pantalla de bloqueo segura (gtklock, módulo titan-avisos): en
    // XDG_RUNTIME_DIR, que solo lee este usuario y se borra al cerrar sesión.
    const QString dir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (dir.isEmpty() || !QFileInfo(dir).isDir())
        return;
    const QString modo = prefs().value(QStringLiteral("Notificaciones/bloqueo"), QStringLiteral("todo")).toString();
    QSaveFile f(dir + QStringLiteral("/titan-avisos-bloqueo"));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return;
    f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    QString out = QStringLiteral("# Inti OS - avisos para la pantalla de bloqueo (titan-ligero)\n");
    if (modo != QLatin1String("nada")) {
        // Como titan-shell: todo, sin contenido (app y hora) o nada; el
        // texto solo si la vista previa está activada.
        const bool sinContenido = modo == QLatin1String("sinContenido");
        const bool vistaPrevia = prefs().value(QStringLiteral("Notificaciones/vistaPrevia"), true).toBool();
        int i = 0;
        for (const Aviso &a : m_historial) {
            if (i >= 10)
                break;
            out += QStringLiteral("\n[aviso %1]\n").arg(i++);
            out += QStringLiteral("app=") + valorClave(a.app) + QLatin1Char('\n');
            out += QStringLiteral("titulo=") + valorClave(sinContenido ? QStringLiteral("Contenido oculto") : a.titulo) + QLatin1Char('\n');
            out += QStringLiteral("texto=") + valorClave(sinContenido || !vistaPrevia ? QString() : a.texto) + QLatin1Char('\n');
            out += QStringLiteral("icono=") + valorClave(a.icono.startsWith(QLatin1Char('/')) ? a.icono : QString()) + QLatin1Char('\n');
            out += QStringLiteral("hora=") + valorClave(a.hora.toString(QStringLiteral("HH:mm"))) + QLatin1Char('\n');
        }
    }
    f.write(out.toUtf8());
    f.commit();
}
