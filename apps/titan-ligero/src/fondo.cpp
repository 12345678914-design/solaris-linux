#include "fondo.h"

#include "capa.h"
#include "iconos.h"
#include "ThemeManager.h"
#include "TitanDesktopEntry.h"
#include "TitanIconoApp.h"

#include <QCollator>
#include <QDesktopServices>
#include <QDir>
#include <QFileSystemWatcher>
#include <QMimeDatabase>
#include <QMouseEvent>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>

#include <QGuiApplication>
#include <QImageReader>
#include <QPainter>
#include <QRegularExpression>
#include <QScreen>

Fondo::Fondo(ThemeManager *tema, QWidget *padre)
    : QWidget(padre), m_tema(tema)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setWindowTitle(QStringLiteral("Inti - fondo"));
    connect(m_tema, &ThemeManager::wallpaperChanged, this, [this] { m_cargada.clear(); cargar(); update(); });
    m_vigia = new QFileSystemWatcher(this);
    connect(m_vigia, &QFileSystemWatcher::directoryChanged, this, [this] { leerEscritorio(); update(); });
    leerEscritorio();
}

void Fondo::leerEscritorio()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    m_iconos.clear();
    m_elegido = -1;
    if (dir.isEmpty() || dir == QDir::homePath() || !QFileInfo(dir).isDir())
        return;
    if (!m_vigia->directories().contains(dir))
        m_vigia->addPath(dir);
    QMimeDatabase mime;
    const QFileInfoList lista = QDir(dir).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    for (const QFileInfo &fi : lista) {
        Icono ic;
        ic.ruta = fi.absoluteFilePath();
        ic.nombre = fi.fileName();
        if (fi.suffix() == QLatin1String("desktop")) {
            const auto k = titan::leerDesktop(ic.ruta);
            if (titan::esVerdadero(k.value(QStringLiteral("NoDisplay"))) || titan::esVerdadero(k.value(QStringLiteral("Hidden"))))
                continue;
            ic.nombre = k.value(QStringLiteral("Name[es]"), k.value(QStringLiteral("Name"), fi.completeBaseName()));
            ic.exec = k.value(QStringLiteral("Exec")).remove(QRegularExpression(QStringLiteral("\\s*%[fFuUdDnNickvm]"))).trimmed();
            ic.icono = titan::iconoApp(k.value(QStringLiteral("Icon")), ic.exec);
        } else {
            const QMimeType t = mime.mimeTypeForFile(fi);
            for (const QString &n : {fi.isDir() ? QStringLiteral("folder") : t.iconName(), t.genericIconName(), QStringLiteral("text-x-generic")}) {
                ic.icono = titan::buscarIconoTema(n);
                if (!ic.icono.isEmpty()) break;
            }
            if (ic.icono.isEmpty())
                ic.icono = fi.isDir() ? QStringLiteral("qrc:/icons/finder.png") : QStringLiteral("qrc:/icons/files.png");
        }
        m_iconos.append(ic);
    }
}

// En columnas desde la derecha, bajo la barra; si no caben, se dejan de pintar
QRect Fondo::rectIcono(int i) const
{
    const int ancho = 96, alto = 98, arriba = 42, abajo = 90;
    const int filas = qMax(1, (height() - arriba - abajo) / alto);
    const int col = i / filas, fila = i % filas;
    return QRect(width() - 12 - (col + 1) * ancho, arriba + fila * alto, ancho, alto);
}

int Fondo::iconoEn(const QPoint &p) const
{
    for (int i = 0; i < m_iconos.size(); ++i)
        if (rectIcono(i).adjusted(6, 2, -6, -2).contains(p))
            return i;
    return -1;
}

void Fondo::mousePressEvent(QMouseEvent *e)
{
    const int i = iconoEn(e->position().toPoint());
    if (i != m_elegido) {
        m_elegido = i;
        update();
    }
}

void Fondo::mouseDoubleClickEvent(QMouseEvent *e)
{
    const int i = iconoEn(e->position().toPoint());
    if (i < 0)
        return;
    const Icono &ic = m_iconos[i];
    if (!ic.exec.isEmpty()) {
        QStringList partes = QProcess::splitCommand(ic.exec);
        if (!partes.isEmpty()) {
            const QString prog = partes.takeFirst();
            QProcess::startDetached(prog, partes, QDir::homePath());
        }
    } else {
        QDesktopServices::openUrl(QUrl::fromLocalFile(ic.ruta));
    }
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

    if (m_iconos.isEmpty())
        return;
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QFont f = font();
    f.setPixelSize(12);
    f.setWeight(QFont::Medium);
    p.setFont(f);
    const int filas = qMax(1, (height() - 42 - 90) / 98);
    for (int i = 0; i < m_iconos.size(); ++i) {
        const QRect r = rectIcono(i);
        if (r.left() < width() / 2 && i >= filas * 6)
            break;   // demasiados: no tapar media pantalla
        if (i == m_elegido) {
            p.setPen(QColor(255, 255, 255, 70));
            p.setBrush(QColor(255, 255, 255, 46));
            p.drawRoundedRect(r.adjusted(6, 2, -6, -2), 10, 10);
        }
        p.drawPixmap(QRect(r.center().x() - 24, r.top() + 8, 48, 48), Iconos::pixmap(m_iconos[i].icono, 48, devicePixelRatioF()));
        const QRect t(r.left() + 4, r.top() + 60, r.width() - 8, 34);
        const QString nombre = p.fontMetrics().elidedText(m_iconos[i].nombre, Qt::ElideRight, 2 * t.width() - 8);
        p.setPen(QColor(0, 0, 0, 150));   // sombra para leerse sobre cualquier foto
        p.drawText(t.translated(0, 1), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, nombre);
        p.setPen(Qt::white);
        p.drawText(t, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, nombre);
    }
}
