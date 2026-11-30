#include "fondo.h"

#include "capa.h"
#include "ThemeManager.h"

#include <QGuiApplication>
#include <QImageReader>
#include <QPainter>
#include <QScreen>

Fondo::Fondo(ThemeManager *tema, QWidget *padre)
    : QWidget(padre), m_tema(tema)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setWindowTitle(QStringLiteral("Inti - fondo"));
    connect(m_tema, &ThemeManager::wallpaperChanged, this, [this] { m_cargada.clear(); cargar(); update(); });
}

void Fondo::mostrar()
{
    if (QScreen *s = QGuiApplication::primaryScreen())
        resize(s->size());
    Capa::aplicar(this, Capa::Fondo, Capa::Todas, -1, QStringLiteral("titan-ligero-fondo"));
    show();
}

void Fondo::cargar()
{
    const QString ruta = m_tema->wallpaper();
    const QSize destino = size() * devicePixelRatioF();
    if (destino.isEmpty() || (ruta == m_cargada && m_imagen.size() == destino))
        return;
    QImageReader lector(ruta);
    lector.setAutoTransform(true);
    const QSize orig = lector.size();
    QImage img;
    if (orig.isValid()) {
        // Cubrir la pantalla recortando lo que sobre (como "cover")
        const QSize cubre = orig.scaled(destino, Qt::KeepAspectRatioByExpanding);
        lector.setScaledSize(cubre);
        img = lector.read();
        if (!img.isNull()) {
            const QPoint o((img.width() - destino.width()) / 2, (img.height() - destino.height()) / 2);
            img = img.copy(QRect(o, destino)).convertToFormat(QImage::Format_RGB32);
        }
    }
    if (img.isNull()) {                       // sin foto: degradado de Inti
        img = QImage(destino, QImage::Format_RGB32);
        QPainter p(&img);
        QLinearGradient g(0, 0, 0, destino.height());
        g.setColorAt(0, QColor(0x1d, 0x15, 0x45));
        g.setColorAt(0.7, QColor(0x5a, 0x25, 0x52));
        g.setColorAt(1, QColor(0xf0, 0x8a, 0x3c));
        p.fillRect(img.rect(), g);
    }
    img.setDevicePixelRatio(devicePixelRatioF());
    m_imagen = img;
    m_cargada = ruta;
}

void Fondo::resizeEvent(QResizeEvent *)
{
    cargar();
}

void Fondo::paintEvent(QPaintEvent *e)
{
    QPainter p(this);
    if (m_imagen.isNull())
        cargar();
    p.drawImage(QPointF(0, 0), m_imagen);
    Q_UNUSED(e);
}
