#include "emergente.h"

#include "capa.h"
#include "tema.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QEnterEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>

namespace {
constexpr int AltoOpcion = 32;
constexpr int AltoTitulo = 28;
constexpr int AltoSep = 9;
constexpr int Relleno = 6;
}

Emergente::Emergente(ThemeManager *tema)
    : m_tema(tema)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setWindowTitle(QStringLiteral("Inti - menú"));
}

QRect Emergente::rectOpcion(int i) const
{
    int y = m_caja.y() + Relleno;
    for (int k = 0; k < i; ++k) {
        if (m_opciones.at(k).separadorAntes) y += AltoSep;
        y += m_opciones.at(k).accion ? AltoOpcion : AltoTitulo;
    }
    if (m_opciones.at(i).separadorAntes) y += AltoSep;
    return QRect(m_caja.x() + Relleno, y, m_caja.width() - 2 * Relleno,
                 m_opciones.at(i).accion ? AltoOpcion : AltoTitulo);
}

void Emergente::abrir(const QVector<Opcion> &opciones, const QPoint &anclaAbajo)
{
    m_opciones = opciones;
    m_sobre = -1;
    QFont f = font();
    f.setPixelSize(13);
    f.setWeight(QFont::DemiBold);
    const QFontMetrics fm(f);
    int ancho = 170, alto = 2 * Relleno;
    for (const Opcion &o : opciones) {
        ancho = qMax(ancho, fm.horizontalAdvance(o.texto) + 48);
        alto += (o.accion ? AltoOpcion : AltoTitulo) + (o.separadorAntes ? AltoSep : 0);
    }
    const QSize pantalla = QGuiApplication::primaryScreen() ? QGuiApplication::primaryScreen()->size() : QSize(1280, 720);
    int x = qBound(6, anclaAbajo.x() - ancho / 2, pantalla.width() - ancho - 6);
    int y = qMax(6, anclaAbajo.y() - alto);
    m_caja = QRect(x, y, ancho, alto);
    resize(pantalla);
    if (!m_capaPuesta) {
        m_capaPuesta = Capa::aplicar(this, Capa::Encima, Capa::Todas, -1, QStringLiteral("titan-ligero-menu"),
                                     QMargins(), true);
    }
    show();
    raise();
    activateWindow();
    setFocus();
    update();
}

void Emergente::cerrar()
{
    hide();
}

int Emergente::opcionEn(const QPoint &p) const
{
    for (int i = 0; i < m_opciones.size(); ++i)
        if (m_opciones.at(i).accion && rectOpcion(i).contains(p))
            return i;
    return -1;
}

void Emergente::paintEvent(QPaintEvent *)
{
    const Colores c = colores(m_tema);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.fillRect(rect(), Qt::transparent);
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    QColor fondo = c.panel;
    fondo.setAlpha(248);
    p.setPen(QPen(c.panelBorde, 1));
    p.setBrush(fondo);
    p.drawRoundedRect(QRectF(m_caja).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
    QFont f = font();
    f.setPixelSize(13);
    for (int i = 0; i < m_opciones.size(); ++i) {
        const Opcion &o = m_opciones.at(i);
        const QRect r = rectOpcion(i);
        if (o.separadorAntes)
            p.fillRect(QRect(r.x() + 6, r.y() - AltoSep / 2 - 1, r.width() - 12, 1), c.panelBorde);
        if (!o.accion) {
            f.setWeight(QFont::DemiBold);
            p.setFont(f);
            p.setPen(c.textoSuave);
            p.drawText(r.adjusted(10, 0, -10, 0), Qt::AlignVCenter | Qt::AlignLeft, o.texto);
            continue;
        }
        if (i == m_sobre) {
            p.setPen(Qt::NoPen);
            p.setBrush(c.acento);
            p.drawRoundedRect(r, 7, 7);
        }
        f.setWeight(QFont::Medium);
        p.setFont(f);
        p.setPen(i == m_sobre ? c.sobreAcento : c.texto);
        p.drawText(r.adjusted(10, 0, -10, 0), Qt::AlignVCenter | Qt::AlignLeft, o.texto);
    }
}

void Emergente::mouseMoveEvent(QMouseEvent *e)
{
    const int i = opcionEn(e->position().toPoint());
    if (i != m_sobre) {
        m_sobre = i;
        update(m_caja);
    }
}

void Emergente::mousePressEvent(QMouseEvent *e)
{
    const QPoint pos = e->position().toPoint();
    const int i = opcionEn(pos);
    if (i >= 0) {
        const auto accion = m_opciones.at(i).accion;
        cerrar();
        accion();
    } else if (!m_caja.contains(pos)) {
        cerrar();
    }
}

void Emergente::keyPressEvent(QKeyEvent *e)
{
    const int n = m_opciones.size();
    auto mover = [&](int paso) {
        for (int k = 1; k <= n; ++k) {
            const int i = ((m_sobre < 0 ? (paso > 0 ? -1 : 0) : m_sobre) + paso * k + n) % n;
            if (m_opciones.at(i).accion) { m_sobre = i; update(m_caja); return; }
        }
    };
    switch (e->key()) {
    case Qt::Key_Escape: cerrar(); break;
    case Qt::Key_Down: mover(1); break;
    case Qt::Key_Up: mover(-1); break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (m_sobre >= 0) { const auto a = m_opciones.at(m_sobre).accion; cerrar(); a(); }
        break;
    default: break;
    }
}

// Al entrar el ratón Qt no manda un "mover": se trata igual, para que el
// resaltado salga ya con el primer evento.
void Emergente::enterEvent(QEnterEvent *e)
{
    QMouseEvent m(QEvent::MouseMove, e->position(), e->globalPosition(), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    mouseMoveEvent(&m);
}
