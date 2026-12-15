#include "indicador.h"

#include "capa.h"
#include "tema.h"

#include <QPainter>
#include <QPainterPath>
#include <QTimer>

Indicador::Indicador(ThemeManager *tema)
    : QWidget(nullptr, Qt::FramelessWindowHint)
    , m_tema(tema)
    , m_ocultar(new QTimer(this))
{
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setFixedSize(300, 58);
    m_ocultar->setSingleShot(true);
    m_ocultar->setInterval(1600);
    connect(m_ocultar, &QTimer::timeout, this, &QWidget::hide);
}

void Indicador::mostrar(const QString &tipo, double valor, bool mudo)
{
    m_tipo = tipo;
    m_valor = valor;
    m_mudo = mudo;
    if (!m_capaPuesta) {
        // Encima del Dock (64 + 8 de margen)
        Capa::aplicar(this, Capa::Encima, Capa::AbajoA, -1, QStringLiteral("titan-ligero-indicador"), QMargins(0, 0, 0, 96));
        m_capaPuesta = true;
    }
    show();
    update();
    m_ocultar->start();
}

void Indicador::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Colores c = colores(m_tema);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(c.panelBorde);
    p.setBrush(QColor(c.panel.red(), c.panel.green(), c.panel.blue(), 245));
    p.drawRoundedRect(r, 29, 29);

    // Icono sencillo dibujado: altavoz, sol o micrófono
    p.save();
    p.translate(22, 17);
    p.setPen(QPen(c.texto, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    if (m_tipo == QLatin1String("brillo")) {
        p.drawEllipse(QPointF(12, 12), 4.5, 4.5);
        for (int i = 0; i < 8; ++i) {
            p.save();
            p.translate(12, 12);
            p.rotate(i * 45);
            p.drawLine(QPointF(0, -7.5), QPointF(0, -10));
            p.restore();
        }
    } else if (m_tipo == QLatin1String("micro")) {
        p.drawRoundedRect(QRectF(8, 2, 8, 13), 4, 4);
        p.drawArc(QRectF(4, 6, 16, 13), 180 * 16, 180 * 16);
        p.drawLine(QPointF(12, 19), QPointF(12, 22));
    } else {
        p.setBrush(c.texto);
        p.drawPolygon(QPolygonF({QPointF(3, 9), QPointF(8, 9), QPointF(13, 4), QPointF(13, 20), QPointF(8, 15), QPointF(3, 15)}));
        p.setBrush(Qt::NoBrush);
        if (!m_mudo) {
            p.drawArc(QRectF(10, 7, 8, 10), -50 * 16, 100 * 16);
            if (m_valor > 0.5)
                p.drawArc(QRectF(10, 3, 14, 18), -50 * 16, 100 * 16);
        }
    }
    if (m_mudo) {
        p.setPen(QPen(QColor(0xff, 0x45, 0x3a), 2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(2, 2), QPointF(22, 22));
    }
    p.restore();

    // Barra
    const QRectF barra(62, 26, width() - 120, 6);
    p.setPen(Qt::NoPen);
    p.setBrush(c.resalte);
    p.drawRoundedRect(barra, 3, 3);
    p.setBrush(m_mudo ? c.textoSuave : c.acento);
    p.drawRoundedRect(QRectF(barra.left(), barra.top(), barra.width() * (m_mudo ? 0 : m_valor), barra.height()), 3, 3);
    p.setPen(c.texto);
    QFont f = font();
    f.setPixelSize(12);
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    p.drawText(QRectF(width() - 52, 0, 40, height()), Qt::AlignRight | Qt::AlignVCenter,
               m_mudo ? QStringLiteral("—") : QString::number(qRound(m_valor * 100)) + QLatin1Char('%'));
}
