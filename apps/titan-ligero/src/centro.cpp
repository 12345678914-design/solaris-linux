#include "centro.h"

#include "avisos.h"
#include "capa.h"
#include "iconos.h"
#include "sistema.h"
#include "tema.h"

#include <QDir>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QSettings>

namespace {
constexpr int Ancho = 360;
QString rutaPrefs() { return QDir::homePath() + QStringLiteral("/.config/titan/shell.conf"); }
}

Centro::Centro(ThemeManager *tema, Avisos *avisos)
    : QWidget(nullptr, Qt::FramelessWindowHint)
    , m_tema(tema)
    , m_avisos(avisos)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    resize(1280, 720);
    if (m_avisos)
        connect(m_avisos, &Avisos::historialCambiado, this, [this] { if (isVisible()) update(); });
}

void Centro::alternar()
{
    if (isVisible()) {
        hide();
        return;
    }
    m_wifi = Sistema::wifiEncendido();
    m_hayBrillo = Sistema::hayBrillo() && Sistema::brillo(QString(), &m_brillo);
    if (!Sistema::volumen(QString(), &m_volumen, &m_mudo))
        m_volumen = -1;   // sin sonido (sin PipeWire)
    m_noMolestar = QSettings(rutaPrefs(), QSettings::IniFormat).value(QStringLiteral("Notificaciones/noMolestar")).toBool();
    if (!m_capaPuesta) {
        Capa::aplicar(this, Capa::Encima, Capa::Todas, -1, QStringLiteral("titan-ligero-centro"), {}, true);
        m_capaPuesta = true;
    }
    show();
    activateWindow();
    setFocus();
}

QRect Centro::panel() const
{
    const int avisos = m_avisos ? qMin(4, int(m_avisos->historial().size())) : 0;
    const int alto = 16 + 76 + 14 + 2 * 46 + 18 + 30 + qMax(1, avisos) * 46 + 14 + 40 + 16;
    return QRect(width() - Ancho - 10, 38, Ancho, alto);
}

QRect Centro::baldosa(int i) const
{
    const QRect p = panel();
    const int ancho = (p.width() - 32 - 16) / 3;
    return QRect(p.left() + 16 + i * (ancho + 8), p.top() + 16, ancho, 76);
}

QRect Centro::deslizador(int i) const
{
    const QRect p = panel();
    return QRect(p.left() + 52, p.top() + 16 + 76 + 14 + i * 46, p.width() - 52 - 60, 36);
}

QRect Centro::botonBorrar() const
{
    const QRect p = panel();
    return QRect(p.right() - 110, deslizador(1).bottom() + 18, 94, 26);
}

QRect Centro::botonAjustes() const
{
    const QRect p = panel();
    return QRect(p.left() + 16, p.bottom() - 16 - 40, p.width() - 32, 40);
}

Centro::Zona Centro::zonaEn(const QPoint &pt) const
{
    if (!panel().contains(pt))
        return Nada;
    for (int i = 0; i < 3; ++i)
        if (baldosa(i).contains(pt)) return Zona(Wifi + i);
    if (m_volumen >= 0 && deslizador(0).contains(pt)) return Volumen;
    if (m_volumen >= 0 && QRect(panel().left() + 12, deslizador(0).top(), 36, 36).contains(pt)) return Silenciar;
    if (m_hayBrillo && deslizador(1).contains(pt)) return Brillo;
    if (botonBorrar().contains(pt)) return Borrar;
    if (botonAjustes().contains(pt)) return Ajustes;
    return Panel;
}

void Centro::arrastrar(int cual, int x)
{
    const QRect d = deslizador(cual);
    const double v = qBound(0.0, double(x - d.left()) / d.width(), 1.0);
    if (cual == 0) {
        m_volumen = v;
        bool mudo = false;
        Sistema::volumen(QString::number(v, 'f', 2), &m_volumen, &mudo);
        m_mudo = mudo;
    } else {
        Sistema::brillo(QString::number(qMax(1, qRound(v * 100))) + QLatin1Char('%'), &m_brillo);
    }
    update();
}

void Centro::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Colores c = colores(m_tema);
    const bool oscuro = !m_tema || m_tema->isDark();
    const QRect pn = panel();
    p.setPen(c.panelBorde);
    p.setBrush(oscuro ? QColor(24, 25, 31, 246) : QColor(246, 246, 249, 248));
    p.drawRoundedRect(QRectF(pn).adjusted(0.5, 0.5, -0.5, -0.5), 20, 20);
    QFont f = font();

    // Baldosas
    const QString nombres[] = {QStringLiteral("Wi-Fi"), QStringLiteral("Modo oscuro"), QStringLiteral("No molestar")};
    const bool activas[] = {m_wifi, oscuro, m_noMolestar};
    for (int i = 0; i < 3; ++i) {
        const QRect b = baldosa(i);
        p.setPen(Qt::NoPen);
        p.setBrush(activas[i] ? c.acento : (m_sobre == Zona(Wifi + i) ? c.resalte : QColor(c.texto.red(), c.texto.green(), c.texto.blue(), 18)));
        p.drawRoundedRect(b, 14, 14);
        const QColor tinta = activas[i] ? c.sobreAcento : c.texto;
        p.setPen(QPen(tinta, 1.8, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        const QPointF m(b.center().x(), b.top() + 26);
        if (i == 0) {
            for (int k = 0; k < 3; ++k)
                p.drawArc(QRectF(m.x() - 4 - k * 4, m.y() - 2 - k * 4, 8 + k * 8, 8 + k * 8), 45 * 16, 90 * 16);
            p.setBrush(tinta);
            p.drawEllipse(QPointF(m.x(), m.y() + 3), 1.6, 1.6);
        } else if (i == 1) {
            QPainterPath luna;
            luna.addEllipse(QRectF(m.x() - 8, m.y() - 8, 16, 16));
            QPainterPath mordisco;
            mordisco.addEllipse(QRectF(m.x() - 3, m.y() - 11, 14, 14));
            p.setPen(Qt::NoPen);
            p.setBrush(tinta);
            p.drawPath(luna.subtracted(mordisco));
        } else {
            p.drawEllipse(QRectF(m.x() - 8, m.y() - 8, 16, 16));
            p.drawLine(QPointF(m.x() - 5, m.y() + 5), QPointF(m.x() + 5, m.y() - 5));
        }
        f.setPixelSize(12);
        f.setWeight(QFont::Medium);
        p.setFont(f);
        p.setPen(tinta);
        p.drawText(QRect(b.left(), b.top() + 44, b.width(), 22), Qt::AlignCenter, nombres[i]);
    }

    // Deslizadores
    const double valores[] = {m_volumen, m_brillo};
    for (int i = 0; i < 2; ++i) {
        const QRect d = deslizador(i);
        const bool hay = i == 0 ? m_volumen >= 0 : m_hayBrillo;
        // Icono dibujado: altavoz (tachado si está en silencio) o sol
        const QColor tinta = hay ? c.texto : c.textoSuave;
        p.save();
        p.translate(pn.left() + 18, d.center().y() - 12);
        p.setPen(QPen(tinta, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        if (i == 0) {
            p.setBrush(tinta);
            p.drawPolygon(QPolygonF({QPointF(3, 9), QPointF(8, 9), QPointF(13, 4), QPointF(13, 20), QPointF(8, 15), QPointF(3, 15)}));
            p.setBrush(Qt::NoBrush);
            if (m_mudo) {
                p.setPen(QPen(QColor(0xff, 0x45, 0x3a), 2, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(QPointF(2, 2), QPointF(22, 22));
            } else {
                p.drawArc(QRectF(10, 7, 8, 10), -50 * 16, 100 * 16);
            }
        } else {
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(12, 12), 4.5, 4.5);
            for (int k = 0; k < 8; ++k) {
                p.save();
                p.translate(12, 12);
                p.rotate(k * 45);
                p.drawLine(QPointF(0, -7.5), QPointF(0, -10));
                p.restore();
            }
        }
        p.restore();
        const QRectF pista(d.left(), d.center().y() - 3, d.width(), 6);
        p.setPen(Qt::NoPen);
        p.setBrush(c.resalte);
        p.drawRoundedRect(pista, 3, 3);
        if (!hay) {
            f.setPixelSize(11);
            p.setFont(f);
            p.setPen(c.textoSuave);
            p.drawText(QRect(d.right() + 6, d.top(), 54, 36), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("No hay"));
            continue;
        }
        const double v = (i == 0 && m_mudo) ? 0 : valores[i];
        p.setBrush(c.acento);
        p.drawRoundedRect(QRectF(pista.left(), pista.top(), pista.width() * v, pista.height()), 3, 3);
        p.setBrush(Qt::white);
        p.setPen(QPen(QColor(0, 0, 0, 40), 1));
        p.drawEllipse(QPointF(pista.left() + pista.width() * v, pista.center().y()), 9, 9);
        f.setPixelSize(12);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(c.texto);
        p.drawText(QRect(d.right() + 6, d.top(), 50, 36), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(qRound(v * 100)) + QLatin1Char('%'));
    }

    // Notificaciones
    const int yN = deslizador(1).bottom() + 18;
    f.setPixelSize(13);
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    p.setPen(c.texto);
    p.drawText(QRect(pn.left() + 18, yN, 200, 26), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Notificaciones"));
    const auto &h = m_avisos ? m_avisos->historial() : QList<Avisos::Aviso>();
    if (!h.isEmpty()) {
        f.setPixelSize(12);
        f.setWeight(QFont::Normal);
        p.setFont(f);
        p.setPen(m_sobre == Borrar ? c.acento : c.textoSuave);
        p.drawText(botonBorrar(), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("Borrar todo"));
    }
    int y = yN + 30;
    if (h.isEmpty()) {
        f.setPixelSize(12);
        f.setWeight(QFont::Normal);
        p.setFont(f);
        p.setPen(c.textoSuave);
        p.drawText(QRect(pn.left() + 18, y, pn.width() - 36, 46), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("No hay notificaciones"));
    }
    for (int i = 0; i < qMin(4, int(h.size())); ++i, y += 46) {
        const Avisos::Aviso &a = h[i];
        const QRect r(pn.left() + 12, y, pn.width() - 24, 42);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(c.texto.red(), c.texto.green(), c.texto.blue(), 14));
        p.drawRoundedRect(r, 10, 10);
        QPixmap ic = Iconos::pixmap(a.icono, 24, devicePixelRatioF());
        if (ic.isNull())
            ic = Iconos::pixmap(QStringLiteral("qrc:/icons/solaris-logo.png"), 24, devicePixelRatioF());
        p.drawPixmap(QRect(r.left() + 10, r.center().y() - 12, 24, 24), ic);
        f.setPixelSize(12);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(c.texto);
        p.drawText(QRect(r.left() + 44, r.top() + 4, r.width() - 100, 18), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(a.titulo, Qt::ElideRight, r.width() - 100));
        f.setWeight(QFont::Normal);
        f.setPixelSize(11);
        p.setFont(f);
        p.setPen(c.textoSuave);
        p.drawText(QRect(r.left() + 44, r.top() + 21, r.width() - 56, 16), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(a.app + QStringLiteral(" · ") + a.texto.simplified(), Qt::ElideRight, r.width() - 56));
        p.drawText(QRect(r.right() - 54, r.top() + 4, 46, 18), Qt::AlignRight | Qt::AlignVCenter, a.hora.toString(QStringLiteral("HH:mm")));
    }

    // Ajustes
    const QRect aj = botonAjustes();
    p.setPen(Qt::NoPen);
    p.setBrush(m_sobre == Ajustes ? c.resalte : QColor(c.texto.red(), c.texto.green(), c.texto.blue(), 18));
    p.drawRoundedRect(aj, 12, 12);
    f.setPixelSize(13);
    f.setWeight(QFont::Medium);
    p.setFont(f);
    p.setPen(c.texto);
    p.drawText(aj, Qt::AlignCenter, QStringLiteral("Ajustes del sistema"));
}

void Centro::enterEvent(QEnterEvent *e)
{
    QMouseEvent mov(QEvent::MouseMove, e->position(), e->globalPosition(), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    mouseMoveEvent(&mov);
}

void Centro::mouseMoveEvent(QMouseEvent *e)
{
    if (m_arrastrando >= 0) {
        arrastrar(m_arrastrando, int(e->position().x()));
        return;
    }
    const Zona z = zonaEn(e->position().toPoint());
    if (z != m_sobre) {
        m_sobre = z;
        update();
    }
}

void Centro::mouseReleaseEvent(QMouseEvent *) { m_arrastrando = -1; }

void Centro::mousePressEvent(QMouseEvent *e)
{
    const Zona z = zonaEn(e->position().toPoint());
    switch (z) {
    case Nada: hide(); return;
    case Wifi: m_wifi = !m_wifi; Sistema::ponerWifi(m_wifi); break;
    case Oscuro: if (m_tema) m_tema->setIsDark(!m_tema->isDark()); break;
    case NoMolestar: {
        m_noMolestar = !m_noMolestar;
        QSettings s(rutaPrefs(), QSettings::IniFormat);
        s.setValue(QStringLiteral("Notificaciones/noMolestar"), m_noMolestar);
        break;
    }
    case Volumen: m_arrastrando = 0; arrastrar(0, int(e->position().x())); return;
    case Brillo: m_arrastrando = 1; arrastrar(1, int(e->position().x())); return;
    case Silenciar: { bool mudo = false; Sistema::silenciar(false, &m_volumen, &mudo); m_mudo = mudo; break; }
    case Borrar: if (m_avisos) m_avisos->borrarHistorial(); break;
    case Ajustes: hide(); QProcess::startDetached(QStringLiteral("titan-settings"), {}); return;
    case Panel: return;
    }
    update();
}

void Centro::keyPressEvent(QKeyEvent *e)
{
    if (e->key() == Qt::Key_Escape)
        hide();
}
