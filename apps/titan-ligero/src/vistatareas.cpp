#include "vistatareas.h"

#include "capa.h"
#include "iconos.h"
#include "tema.h"

#include <QKeyEvent>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

VistaTareas::VistaTareas(ThemeManager *tema, MonitorTareas *tareas)
    : QWidget(nullptr, Qt::FramelessWindowHint)
    , m_tema(tema)
    , m_tareas(tareas)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    resize(1280, 720);
    m_buscar = new QLineEdit(this);
    m_buscar->setPlaceholderText(QStringLiteral("Escribe para buscar una ventana"));
    m_buscar->setFrame(false);
    m_buscar->installEventFilter(this);
    m_buscar->setStyleSheet(QStringLiteral(
        "QLineEdit { background: rgba(20,22,30,0.80); color: white; border: 1px solid rgba(255,255,255,0.25);"
        " border-radius: 21px; padding: 0 18px; font-size: 14px; }"));
    connect(m_buscar, &QLineEdit::textChanged, this, [this] { m_sel = 0; filtrar(); update(); });
    if (m_tareas)
        connect(m_tareas, &MonitorTareas::cambiado, this, [this] { if (isVisible()) { filtrar(); update(); } });
}

void VistaTareas::alternar()
{
    if (isVisible()) {
        hide();
        return;
    }
    m_buscar->clear();
    m_sel = 0;
    filtrar();
    if (!m_capaPuesta) {
        Capa::aplicar(this, Capa::Encima, Capa::Todas, -1, QStringLiteral("titan-ligero-tareas"), {}, true);
        m_capaPuesta = true;
    }
    show();
    activateWindow();
    m_buscar->setFocus();
}

void VistaTareas::filtrar()
{
    m_lista.clear();
    if (!m_tareas)
        return;
    const QString q = m_buscar->text().trimmed().toLower();
    for (const Ventana &v : m_tareas->ventanas())
        if (q.isEmpty() || (v.titulo + QLatin1Char(' ') + v.appId).toLower().contains(q))
            m_lista.append(v);
    m_sel = qBound(0, m_sel, qMax(0, int(m_lista.size()) - 1));
}

void VistaTareas::resizeEvent(QResizeEvent *)
{
    const int w = qMin(420, width() - 80);
    m_buscar->setGeometry((width() - w) / 2, height() - 64, w, 42);
}

QRect VistaTareas::celda(int i) const
{
    const int n = m_lista.size();
    const int cols = n <= 1 ? 1 : n <= 4 ? 2 : n <= 9 ? 3 : 4;
    const int filas = qMax(1, (n + cols - 1) / cols);
    const int hueco = 24;
    const QRect zona(60, 70, width() - 120, height() - 70 - 90);
    const int ancho = qMin(560, (zona.width() - (cols - 1) * hueco) / cols);
    const int alto = qMin(ancho * 6 / 10, (zona.height() - (filas - 1) * hueco) / filas);
    const int total = cols * ancho + (cols - 1) * hueco, totalAlto = filas * alto + (filas - 1) * hueco;
    const int x0 = zona.left() + (zona.width() - total) / 2, y0 = zona.top() + (zona.height() - totalAlto) / 2;
    return QRect(x0 + (i % cols) * (ancho + hueco), y0 + (i / cols) * (alto + hueco), ancho, alto);
}

QRect VistaTareas::cerrarDe(int i) const
{
    const QRect c = celda(i);
    return QRect(c.right() - 14, c.top() + 14, 26, 26);
}

void VistaTareas::ir(int i)
{
    if (i < 0 || i >= m_lista.size() || !m_tareas)
        return;
    m_tareas->activar(m_lista[i].id);
    hide();
}

void VistaTareas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Colores c = colores(m_tema);
    p.fillRect(rect(), QColor(8, 9, 14, 200));
    QFont f = font();
    f.setPixelSize(14);
    f.setWeight(QFont::Medium);
    p.setFont(f);
    p.setPen(QColor(255, 255, 255, 215));
    const int n = m_lista.size();
    p.drawText(QRect(0, 30, width(), 24), Qt::AlignCenter,
               !m_buscar->text().isEmpty() ? (n == 1 ? QStringLiteral("1 ventana encontrada") : QStringLiteral("%1 ventanas encontradas").arg(n))
               : n == 0 ? QStringLiteral("No hay ventanas abiertas") : n == 1 ? QStringLiteral("1 ventana") : QStringLiteral("%1 ventanas").arg(n));
    const qreal dpr = devicePixelRatioF();
    for (int i = 0; i < n; ++i) {
        const Ventana &v = m_lista[i];
        const QRect r = celda(i);
        QString nombre;
        const QString icono = Iconos::deAppId(v.appId, &nombre);
        // Cabecera: icono pequeño y título
        p.drawPixmap(QRect(r.left() + 2, r.top(), 18, 18), Iconos::pixmap(icono, 18, dpr));
        f.setPixelSize(13);
        f.setWeight(QFont::Medium);
        p.setFont(f);
        p.setPen(Qt::white);
        const QString titulo = v.titulo.isEmpty() ? (nombre.isEmpty() ? v.appId : nombre) : v.titulo;
        p.drawText(QRect(r.left() + 26, r.top(), r.width() - 30, 18), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(titulo, Qt::ElideRight, r.width() - 30));
        const QRect t = r.adjusted(0, 24, 0, 0);
        const bool elegida = i == m_sel;
        p.setPen(elegida ? QPen(c.acento, 3) : QPen(QColor(255, 255, 255, 40), 1));
        p.setBrush(QColor(30, 32, 40, v.minimizada ? 160 : 235));
        p.drawRoundedRect(QRectF(t).adjusted(1, 1, -1, -1), 12, 12);
        // Tres puntos de ventana
        const QColor puntos[] = {QColor(0xff, 0x5f, 0x57), QColor(0xfe, 0xbc, 0x2e), QColor(0x28, 0xc8, 0x40)};
        p.setPen(Qt::NoPen);
        for (int k = 0; k < 3; ++k) {
            p.setBrush(puntos[k]);
            p.drawEllipse(QPointF(t.left() + 16 + k * 15, t.top() + 16), 4.5, 4.5);
        }
        const int lado = qMin(96, int(t.height() * 0.45));
        p.drawPixmap(QRect(t.center().x() - lado / 2, t.center().y() - lado / 2 + 6, lado, lado), Iconos::pixmap(icono, lado, dpr));
        if (v.minimizada) {
            f.setPixelSize(11);
            f.setWeight(QFont::Normal);
            p.setFont(f);
            p.setPen(QColor(255, 255, 255, 150));
            p.drawText(QRect(t.left(), t.bottom() - 26, t.width(), 18), Qt::AlignCenter, QStringLiteral("Minimizada"));
        }
        if (elegida) {
            const QRect x = cerrarDe(i).translated(0, 24);
            p.setPen(QPen(Qt::white, 2));
            p.setBrush(QColor(0xff, 0x45, 0x3a));
            p.drawEllipse(x);
            p.setPen(QPen(Qt::white, 2, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(x.center() + QPoint(-5, -5), x.center() + QPoint(5, 5));
            p.drawLine(x.center() + QPoint(-5, 5), x.center() + QPoint(5, -5));
        }
    }
}

void VistaTareas::enterEvent(QEnterEvent *e)
{
    QMouseEvent mov(QEvent::MouseMove, e->position(), e->globalPosition(), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    mouseMoveEvent(&mov);
}

void VistaTareas::mouseMoveEvent(QMouseEvent *e)
{
    for (int i = 0; i < m_lista.size(); ++i) {
        if (celda(i).contains(e->position().toPoint()) && i != m_sel) {
            m_sel = i;
            update();
        }
    }
}

void VistaTareas::mousePressEvent(QMouseEvent *e)
{
    const QPoint pt = e->position().toPoint();
    for (int i = 0; i < m_lista.size(); ++i) {
        if (i == m_sel && cerrarDe(i).translated(0, 24).adjusted(-4, -4, 4, 4).contains(pt)) {
            if (m_tareas) m_tareas->cerrar(m_lista[i].id);
            return;
        }
        if (celda(i).contains(pt)) {
            ir(i);
            return;
        }
    }
    hide();
}

bool VistaTareas::eventFilter(QObject *o, QEvent *e)
{
    if (o != m_buscar || e->type() != QEvent::KeyPress)
        return QWidget::eventFilter(o, e);
    auto *k = static_cast<QKeyEvent *>(e);
    const int n = m_lista.size();
    const int cols = n <= 1 ? 1 : n <= 4 ? 2 : n <= 9 ? 3 : 4;
    auto mover = [&](int paso) { if (n) { m_sel = qBound(0, m_sel + paso, n - 1); update(); } };
    switch (k->key()) {
    case Qt::Key_Escape:
        if (!m_buscar->text().isEmpty()) m_buscar->clear(); else hide();
        return true;
    case Qt::Key_Return:
    case Qt::Key_Enter: ir(m_sel); return true;
    case Qt::Key_Tab: mover(m_sel + 1 < n ? 1 : -m_sel); return true;
    case Qt::Key_Up: mover(-cols); return true;
    case Qt::Key_Down: mover(cols); return true;
    case Qt::Key_Left: if (m_buscar->text().isEmpty()) { mover(-1); return true; } break;
    case Qt::Key_Right: if (m_buscar->text().isEmpty()) { mover(1); return true; } break;
    case Qt::Key_Delete:
        if (m_buscar->text().isEmpty() && n && m_tareas) { m_tareas->cerrar(m_lista[m_sel].id); return true; }
        break;
    default: break;
    }
    return QWidget::eventFilter(o, e);
}
