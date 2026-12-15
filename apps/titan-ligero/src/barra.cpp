#include "barra.h"

#include "capa.h"
#include "tema.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QLocale>
#include <QEnterEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QTimer>

static QString leer(const QString &ruta)
{
    QFile f(ruta);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).trimmed() : QString();
}

Barra::Barra(ThemeManager *tema, QWidget *padre)
    : QWidget(padre), m_tema(tema), m_reloj(new QTimer(this))
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setWindowTitle(QStringLiteral("Inti - barra"));
    setFixedHeight(Alto);
    m_reloj->setSingleShot(true);
    connect(m_reloj, &QTimer::timeout, this, [this] { update(); programarReloj(); });
    programarReloj();
    auto *estado = new QTimer(this);
    connect(estado, &QTimer::timeout, this, &Barra::leerEstado);
    estado->start(15000);
    leerEstado();
    connect(m_tema, &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void Barra::mostrar()
{
    if (QScreen *s = QGuiApplication::primaryScreen())
        resize(s->size().width(), Alto);
    Capa::aplicar(this, Capa::Arriba, Capa::ArribaA | Capa::Izquierda | Capa::Derecha, Alto,
                  QStringLiteral("titan-ligero-barra"));
    show();
}

void Barra::programarReloj()
{
    // Despertar justo al cambiar el minuto, no cada segundo
    const QTime ahora = QTime::currentTime();
    m_reloj->start((60 - ahora.second()) * 1000 - ahora.msec() + 50);
}

void Barra::leerEstado()
{
    int bat = -1;
    bool carga = false;
    const QDir ps(QStringLiteral("/sys/class/power_supply"));
    for (const QString &n : ps.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (leer(ps.filePath(n) + QStringLiteral("/type")) == QStringLiteral("Battery")) {
            bool ok = false;
            const int c = leer(ps.filePath(n) + QStringLiteral("/capacity")).toInt(&ok);
            if (ok) {
                bat = c;
                carga = leer(ps.filePath(n) + QStringLiteral("/status")) == QStringLiteral("Charging");
                break;
            }
        }
    }
    Red red = SinRed;
    const QDir net(QStringLiteral("/sys/class/net"));
    for (const QString &n : net.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::System)) {
        if (n == QStringLiteral("lo"))
            continue;
        if (leer(net.filePath(n) + QStringLiteral("/operstate")) != QStringLiteral("up"))
            continue;
        if (QFile::exists(net.filePath(n) + QStringLiteral("/wireless"))) {
            red = Wifi;
            break;
        }
        if (!QFile::exists(net.filePath(n) + QStringLiteral("/device")))
            continue;                          // puentes, docker, vpn...
        red = Cable;
    }
    if (bat != m_bateria || carga != m_cargando || red != m_red) {
        m_bateria = bat;
        m_cargando = carga;
        m_red = red;
        update();
    }
}

static void dibujarWifi(QPainter &p, QPointF c, const QColor &col)
{
    QPen pen(col, 1.8, Qt::SolidLine, Qt::RoundCap);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    for (int r : {4, 8, 12})
        p.drawArc(QRectF(c.x() - r, c.y() - r, 2 * r, 2 * r), 45 * 16, 90 * 16);
    p.setPen(Qt::NoPen);
    p.setBrush(col);
    p.drawEllipse(c, 1.6, 1.6);
}

static void dibujarCable(QPainter &p, QPointF c, const QColor &col)
{
    p.setPen(QPen(col, 1.6));
    p.setBrush(Qt::NoBrush);
    p.drawRect(QRectF(c.x() - 3, c.y() - 9, 6, 5));
    p.drawRect(QRectF(c.x() - 10, c.y() + 2, 6, 5));
    p.drawRect(QRectF(c.x() + 4, c.y() + 2, 6, 5));
    p.drawLine(QPointF(c.x(), c.y() - 4), QPointF(c.x(), c.y() - 1));
    p.drawLine(QPointF(c.x() - 7, c.y() - 1), QPointF(c.x() + 7, c.y() - 1));
    p.drawLine(QPointF(c.x() - 7, c.y() - 1), QPointF(c.x() - 7, c.y() + 2));
    p.drawLine(QPointF(c.x() + 7, c.y() - 1), QPointF(c.x() + 7, c.y() + 2));
}

static void dibujarBateria(QPainter &p, QRectF r, int nivel, bool carga, const Colores &c)
{
    p.setPen(QPen(c.texto, 1.3));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r, 3, 3);
    p.setPen(Qt::NoPen);
    p.setBrush(c.texto);
    p.drawRoundedRect(QRectF(r.right() + 1.2, r.center().y() - 2.5, 2, 5), 1, 1);
    const QColor relleno = nivel <= 15 && !carga ? QColor(255, 69, 58) : (carga ? QColor(48, 209, 88) : c.texto);
    p.setBrush(relleno);
    p.drawRoundedRect(QRectF(r.x() + 2, r.y() + 2, (r.width() - 4) * qBound(0, nivel, 100) / 100.0, r.height() - 4), 1.5, 1.5);
}

void Barra::paintEvent(QPaintEvent *)
{
    const Colores c = colores(m_tema);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.fillRect(rect(), c.panel);
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    p.fillRect(QRect(0, height() - 1, width(), 1), c.panelBorde);

    QFont f = font();
    f.setPixelSize(13);
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    const QFontMetrics fm(f);

    // Inicio: sol de Inti + texto
    const QString inicio = QStringLiteral("Inicio");
    m_zonaInicio = QRect(4, 3, 12 + 20 + 6 + fm.horizontalAdvance(inicio) + 10, height() - 6);
    if (m_sobreInicio) {
        p.setPen(Qt::NoPen);
        p.setBrush(c.resalte);
        p.drawRoundedRect(m_zonaInicio, 7, 7);
    }
    const qreal dpr = devicePixelRatioF();
    static QPixmap sol;
    if (sol.isNull() || !qFuzzyCompare(sol.devicePixelRatio(), dpr)) {
        sol = QPixmap(QStringLiteral(":/icons/solaris-logo.png")).scaled(QSize(20, 20) * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        sol.setDevicePixelRatio(dpr);
    }
    p.drawPixmap(QPointF(14, (height() - 20) / 2.0), sol);
    p.setPen(c.texto);
    p.drawText(QRect(40, 0, 200, height()), Qt::AlignVCenter | Qt::AlignLeft, inicio);

    // Derecha: reloj, batería, red
    const QLocale es(QStringLiteral("es_ES"));
    const QDateTime ahora = QDateTime::currentDateTime();
    QString fecha = es.toString(ahora.date(), QStringLiteral("ddd d MMM")).remove(QLatin1Char('.'));
    const QString hora = ahora.toString(QStringLiteral("HH:mm"));
    int x = width() - 14;
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    const int wHora = fm.horizontalAdvance(hora);
    x -= wHora;
    p.drawText(QRect(x, 0, wHora, height()), Qt::AlignVCenter, hora);
    f.setWeight(QFont::Medium);
    p.setFont(f);
    const QFontMetrics fm2(f);
    const int wFecha = fm2.horizontalAdvance(fecha);
    x -= 8 + wFecha;
    p.drawText(QRect(x, 0, wFecha, height()), Qt::AlignVCenter, fecha);
    x -= 18;
    if (m_bateria >= 0) {
        const QString pct = QString::number(m_bateria) + QStringLiteral(" %");
        const int wp = fm2.horizontalAdvance(pct);
        x -= wp;
        p.setPen(c.texto);
        p.drawText(QRect(x, 0, wp, height()), Qt::AlignVCenter, pct);
        x -= 6 + 26;
        dibujarBateria(p, QRectF(x, height() / 2.0 - 6, 23, 12), m_bateria, m_cargando, c);
        x -= 16;
    }
    if (m_red == Wifi) {
        dibujarWifi(p, QPointF(x - 10, height() / 2.0 + 5), c.texto);
        x -= 28;
    } else if (m_red == Cable) {
        dibujarCable(p, QPointF(x - 10, height() / 2.0), c.texto);
        x -= 28;
    }
}

void Barra::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton)
        return;
    if (m_zonaInicio.contains(e->position().toPoint()))
        emit inicioPulsado();
    else if (e->position().x() > width() - 320)
        emit centroPulsado();
}

void Barra::mouseMoveEvent(QMouseEvent *e)
{
    const bool sobre = m_zonaInicio.contains(e->position().toPoint());
    if (sobre != m_sobreInicio) {
        m_sobreInicio = sobre;
        update(m_zonaInicio.adjusted(-2, -2, 2, 2));
    }
}

void Barra::leaveEvent(QEvent *)
{
    if (m_sobreInicio) {
        m_sobreInicio = false;
        update();
    }
}

// Al entrar el ratón Qt no manda un "mover": se trata igual, para que el
// resaltado salga ya con el primer evento.
void Barra::enterEvent(QEnterEvent *e)
{
    QMouseEvent m(QEvent::MouseMove, e->position(), e->globalPosition(), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    mouseMoveEvent(&m);
}
