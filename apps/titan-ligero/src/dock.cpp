#include "dock.h"

#include "capa.h"
#include "emergente.h"
#include "iconos.h"
#include "tareas.h"
#include "tema.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QHelpEvent>
#include <LayerShellQt/window.h>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QEnterEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QProcess>
#include <QRegularExpression>
#include <QScreen>
#include <QStandardPaths>
#include <QTimer>
#include <QWindow>

namespace {
constexpr int Lado = 42;        // icono
constexpr int Celda = 54;
constexpr int Relleno = 9;
constexpr int Alto = 64;
constexpr int Margen = 8;       // separación del borde de abajo
constexpr int AnchoSep = 13;

QString rutaFijadas() { return QDir::homePath() + QStringLiteral("/.config/titan/dock_pinned.json"); }

QString norm(QString s)
{
    s = s.trimmed().toLower();
    if (s.endsWith(QStringLiteral(".desktop")))
        s.chop(8);
    return s;
}

QString programa(const QString &exec)
{
    const QStringList partes = QProcess::splitCommand(exec);
    return partes.isEmpty() ? QString() : QFileInfo(partes.first()).fileName().toLower();
}
} // namespace

Dock::Dock(ThemeManager *tema, MonitorTareas *tareas, QWidget *padre)
    : QWidget(padre), m_tema(tema), m_tareas(tareas), m_vigia(new QFileSystemWatcher(this)),
      m_etiqueta(new Etiqueta(tema)), m_retrasoEtiqueta(new QTimer(this))
{
    m_retrasoEtiqueta->setSingleShot(true);
    m_retrasoEtiqueta->setInterval(450);
    connect(m_retrasoEtiqueta, &QTimer::timeout, this, [this] {
        if (m_sobre < 0 || m_sobre >= m_elementos.size())
            return;
        const int pantalla = QGuiApplication::primaryScreen() ? QGuiApplication::primaryScreen()->size().width() : width();
        const int x0 = (pantalla - width()) / 2;   // el Dock va centrado
        m_etiqueta->mostrarEn(m_elementos.at(m_sobre).nombre, x0 + rectIcono(m_sobre).center().x(), Alto + Margen + 6);
    });
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setWindowTitle(QStringLiteral("Inti - Dock"));
    cargarFijadas();
    QDir().mkpath(QFileInfo(rutaFijadas()).path());
    m_vigia->addPath(QFileInfo(rutaFijadas()).path());
    connect(m_vigia, &QFileSystemWatcher::directoryChanged, this, [this] {
        // Ajustes o titan-shell pueden cambiar el fichero: releerlo
        static QDateTime visto;
        const QDateTime m = QFileInfo(rutaFijadas()).lastModified();
        if (m != visto) { visto = m; cargarFijadas(); recomponer(); }
    });
    if (m_tareas)
        connect(m_tareas, &MonitorTareas::cambiado, this, &Dock::recomponer);
    connect(m_tema, &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
    recomponer();
}

void Dock::mostrar()
{
    ajustarTamano();
    Capa::aplicar(this, Capa::Arriba, Capa::AbajoA, Alto + Margen, QStringLiteral("titan-ligero-dock"),
                  QMargins(0, 0, 0, Margen));
    show();
}

void Dock::cargarFijadas()
{
    m_fijadas.clear();
    QFile f(rutaFijadas());
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonArray arr = QJsonDocument::fromJson(f.readAll()).array();
        for (const auto &v : arr) {
            const QJsonObject o = v.toObject();
            Elemento e;
            e.appId = o.value(QStringLiteral("appId")).toString();
            e.nombre = o.value(QStringLiteral("name")).toString();
            e.icono = o.value(QStringLiteral("icon")).toString();
            e.exec = o.value(QStringLiteral("exec")).toString();
            e.fijada = true;
            if (e.appId == QStringLiteral("org.gnome.Software")) {   // la tienda pasó a Discover
                e.appId = QStringLiteral("org.kde.discover");
                e.exec = QStringLiteral("plasma-discover");
            }
            if (!e.appId.isEmpty())
                m_fijadas << e;
        }
    }
    if (!m_fijadas.isEmpty())
        return;
    // Las mismas que titan-shell la primera vez (DockModel::initDefaultPinnedApps)
    const struct { const char *id, *nombre, *icono, *exec; } base[] = {
        {"titan-finder", "Explorador de archivos", "qrc:/icons/finder.png", "titan-finder"},
        {"firefox", "Firefox", "qrc:/icons/firefox.png", "firefox"},
        {"onlyoffice-desktopeditors", "ONLYOFFICE", "qrc:/icons/onlyoffice.png", "onlyoffice-desktopeditors"},
        {"titan-fotos", "Fotos", "qrc:/icons/pictures.png", "titan-fotos"},
        {"titan-musica", "Música", "qrc:/icons/music-app.png", "titan-musica"},
        {"titan-terminal", "Terminal", "qrc:/icons/terminal.png", "titan-terminal"},
        {"titan-settings", "Ajustes", "qrc:/icons/system.png", "titan-settings"},
    };
    for (const auto &b : base) {
        // Firefox y ONLYOFFICE ya no van en la ISO: solo si están instalados
        const QString ex = QString::fromUtf8(b.exec);
        if (ex == QStringLiteral("firefox") && QStandardPaths::findExecutable(ex).isEmpty())
            continue;
        if (ex == QStringLiteral("onlyoffice-desktopeditors") && !QFile::exists(QStringLiteral("/opt/onlyoffice/DesktopEditors.AppImage")))
            continue;
        Elemento e;
        e.appId = QString::fromUtf8(b.id);
        e.nombre = QString::fromUtf8(b.nombre);
        e.icono = QString::fromUtf8(b.icono);
        e.exec = QString::fromUtf8(b.exec);
        e.fijada = true;
        m_fijadas << e;
    }
}

void Dock::guardarFijadas()
{
    QJsonArray arr;
    for (const Elemento &e : m_fijadas) {
        QJsonObject o;
        o[QStringLiteral("appId")] = e.appId;
        o[QStringLiteral("name")] = e.nombre;
        o[QStringLiteral("icon")] = e.icono;
        o[QStringLiteral("exec")] = e.exec;
        arr.append(o);
    }
    QFile f(rutaFijadas());
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

void Dock::recomponer()
{
    QVector<Elemento> nuevos = m_fijadas;
    for (Elemento &e : nuevos) { e.ventanas.clear(); e.activa = false; }
    // conservar el "abriéndose" de las fijadas
    for (const Elemento &v : std::as_const(m_elementos))
        for (Elemento &e : nuevos)
            if (e.appId == v.appId) e.lanzadaEn = v.lanzadaEn;

    QVector<Elemento> sueltas;
    if (m_tareas) {
        for (const Ventana &w : m_tareas->ventanas()) {
            const QString id = norm(w.appId);
            if (id.isEmpty() || id.startsWith(QStringLiteral("titan-ligero")))
                continue;
            if (w.activa)
                m_ultimaActiva = w.id;
            Elemento *destino = nullptr;
            for (Elemento &e : nuevos) {
                if (norm(e.appId) == id || programa(e.exec) == id) { destino = &e; break; }
            }
            if (!destino) {
                for (Elemento &e : sueltas)
                    if (norm(e.appId) == id) { destino = &e; break; }
            }
            if (!destino) {
                Elemento e;
                e.appId = w.appId;
                e.icono = Iconos::deAppId(w.appId, &e.nombre, &e.exec);
                sueltas << e;
                destino = &sueltas.last();
            }
            destino->ventanas << w.id;
            destino->activa = destino->activa || w.activa;
            destino->lanzadaEn = 0;
        }
    }
    m_separador = sueltas.isEmpty() ? -1 : nuevos.size();
    nuevos += sueltas;
    m_elementos = nuevos;
    ajustarTamano();
    update();
}

void Dock::ajustarTamano()
{
    const int ancho = Relleno * 2 + m_elementos.size() * Celda + (m_separador >= 0 ? AnchoSep : 0);
    if (ancho != width() || height() != Alto)
        resize(ancho, Alto);
}

QRect Dock::rectIcono(int i) const
{
    int x = Relleno + i * Celda + ((m_separador >= 0 && i >= m_separador) ? AnchoSep : 0);
    return QRect(x, 0, Celda, Alto);
}

int Dock::indiceEn(const QPoint &p) const
{
    for (int i = 0; i < m_elementos.size(); ++i)
        if (rectIcono(i).contains(p))
            return i;
    return -1;
}

void Dock::paintEvent(QPaintEvent *)
{
    const Colores c = colores(m_tema);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.fillRect(rect(), Qt::transparent);
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    p.setPen(QPen(c.panelBorde, 1));
    p.setBrush(c.panel);
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 18, 18);

    const qreal dpr = devicePixelRatioF();
    const qint64 ahora = QDateTime::currentMSecsSinceEpoch();
    for (int i = 0; i < m_elementos.size(); ++i) {
        const Elemento &e = m_elementos.at(i);
        const QRect r = rectIcono(i);
        const QRect ri(r.center().x() - Lado / 2 + 1, (Alto - Lado) / 2 - 2, Lado, Lado);
        if (i == m_sobre) {
            p.setPen(Qt::NoPen);
            p.setBrush(c.resalte);
            p.drawRoundedRect(ri.adjusted(-5, -5, 5, 5), 12, 12);
        }
        QString icono = e.icono;
        if (icono == QStringLiteral("trash") || icono == QStringLiteral("user-trash") || icono == QStringLiteral("titan-trash"))
            icono = QStringLiteral("qrc:/icons/trash.png");
        const bool abriendo = e.ventanas.isEmpty() && e.lanzadaEn && ahora - e.lanzadaEn < 8000;
        if (abriendo)
            p.setOpacity(0.55);
        p.drawPixmap(ri.topLeft(), Iconos::pixmap(icono, Lado, dpr));
        p.setOpacity(1);
        // Punto de "abierta": más ancho y de color de acento si es la de delante
        p.setPen(Qt::NoPen);
        if (!e.ventanas.isEmpty()) {
            p.setBrush(e.activa ? c.acento : c.textoSuave);
            const qreal w = e.activa ? 14 : 5;
            p.drawRoundedRect(QRectF(r.center().x() + 1 - w / 2, Alto - 8, w, 4), 2, 2);
        } else if (abriendo) {
            p.setBrush(c.textoSuave);
            p.drawEllipse(QPointF(r.center().x() + 1, Alto - 6), 2, 2);
        }
    }
    if (m_separador >= 0) {
        const int x = Relleno + m_separador * Celda + AnchoSep / 2;
        p.fillRect(QRect(x, 14, 1, Alto - 28), c.panelBorde);
    }
}

void Dock::mouseMoveEvent(QMouseEvent *ev)
{
    const int i = indiceEn(ev->position().toPoint());
    if (i != m_sobre) {
        m_sobre = i;
        m_etiqueta->hide();
        if (i >= 0)
            m_retrasoEtiqueta->start();
        update();
    }
}

void Dock::leaveEvent(QEvent *)
{
    m_retrasoEtiqueta->stop();
    m_etiqueta->hide();
    if (m_sobre != -1) {
        m_sobre = -1;
        update();
    }
}

bool Dock::event(QEvent *ev)
{
    if (ev->type() == QEvent::ToolTip)
        return true;
    return QWidget::event(ev);
}

void Dock::mousePressEvent(QMouseEvent *ev)
{
    const int i = indiceEn(ev->position().toPoint());
    if (i < 0)
        return;
    m_retrasoEtiqueta->stop();
    m_etiqueta->hide();
    if (ev->button() == Qt::LeftButton)
        pulsar(i);
    else if (ev->button() == Qt::RightButton)
        menu(i, QPoint());
}

void Dock::lanzar(const Elemento &e)
{
    QString exec = e.exec.isEmpty() ? e.appId : e.exec;
    exec.remove(QRegularExpression(QStringLiteral("\\s%[fFuUdDnNickvm]")));
    QStringList partes = QProcess::splitCommand(exec);
    if (partes.isEmpty())
        return;
    const QString prog = partes.takeFirst();
    QProcess::startDetached(prog, partes, QDir::homePath());
}

void Dock::pulsar(int i)
{
    Elemento &e = m_elementos[i];
    if (e.ventanas.isEmpty()) {
        lanzar(e);
        e.lanzadaEn = QDateTime::currentMSecsSinceEpoch();
        for (Elemento &f : m_fijadas)
            if (f.appId == e.appId) f.lanzadaEn = e.lanzadaEn;
        update();
        QTimer::singleShot(8200, this, qOverload<>(&QWidget::update));
        return;
    }
    if (!m_tareas)
        return;
    // Como la barra de Windows: si ya está delante, se minimiza; si tiene
    // varias ventanas, cada clic trae la siguiente.
    if (e.activa && e.ventanas.size() == 1) {
        m_tareas->minimizar(e.ventanas.first(), true);
        return;
    }
    int sig = 0;
    if (e.activa) {
        const int actual = e.ventanas.indexOf(m_ultimaActiva);
        sig = (actual + 1) % e.ventanas.size();
    }
    m_tareas->activar(e.ventanas.at(sig));
}

void Dock::menu(int i, const QPoint &donde)
{
    Q_UNUSED(donde);
    const Elemento e = m_elementos.at(i);
    QVector<Emergente::Opcion> ops;
    ops.append({e.nombre, nullptr, false});
    ops.append({e.ventanas.isEmpty() ? QStringLiteral("Abrir") : QStringLiteral("Nueva ventana"),
                [this, e] { lanzar(e); }, false});
    ops.append({e.fijada ? QStringLiteral("Quitar del Dock") : QStringLiteral("Fijar en el Dock"), [this, e] {
        if (e.fijada) {
            for (int k = 0; k < m_fijadas.size(); ++k)
                if (m_fijadas.at(k).appId == e.appId) { m_fijadas.removeAt(k); break; }
        } else {
            Elemento f = e;
            f.fijada = true;
            f.ventanas.clear();
            if (f.icono.startsWith(QStringLiteral("file://")))
                f.icono = QUrl(f.icono).toLocalFile();
            m_fijadas << f;
        }
        guardarFijadas();
        recomponer();
    }, false});
    if (!e.ventanas.isEmpty() && m_tareas) {
        ops.append({e.ventanas.size() > 1 ? QStringLiteral("Cerrar todas las ventanas") : QStringLiteral("Cerrar"),
                    [this, e] { for (quintptr id : e.ventanas) m_tareas->cerrar(id); }, true});
    }
    if (!m_emergente)
        m_emergente = new Emergente(m_tema);
    const QSize pant = QGuiApplication::primaryScreen() ? QGuiApplication::primaryScreen()->size() : QSize(1280, 720);
    const int x0 = (pant.width() - width()) / 2;
    m_emergente->abrir(ops, QPoint(x0 + rectIcono(i).center().x(), pant.height() - Alto - Margen - 8));
}

// ---------------------------------------------------------------- Etiqueta
Etiqueta::Etiqueta(ThemeManager *tema)
    : m_tema(tema)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setWindowTitle(QStringLiteral("Inti - etiqueta"));
}

void Etiqueta::mostrarEn(const QString &texto, int centroX, int sobreAbajo)
{
    m_texto = texto;
    QFont f = font();
    f.setPixelSize(13);
    f.setWeight(QFont::Medium);
    const int ancho = QFontMetrics(f).horizontalAdvance(texto) + 24;
    resize(ancho, 28);
    hide();
    Capa::aplicar(this, Capa::Encima, Capa::AbajoA | Capa::Izquierda, -1, QStringLiteral("titan-ligero-etiqueta"),
                  QMargins(qMax(4, centroX - ancho / 2), 0, 0, sobreAbajo));
    if (QWindow *w = windowHandle())
        if (auto *ls = LayerShellQt::Window::get(w))
            ls->setMargins(QMargins(qMax(4, centroX - ancho / 2), 0, 0, sobreAbajo));
    show();
    update();
}

void Etiqueta::paintEvent(QPaintEvent *)
{
    const Colores c = colores(m_tema);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.fillRect(rect(), Qt::transparent);
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    QColor fondo = c.panel;
    fondo.setAlpha(245);
    p.setPen(QPen(c.panelBorde, 1));
    p.setBrush(fondo);
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
    QFont f = font();
    f.setPixelSize(13);
    f.setWeight(QFont::Medium);
    p.setFont(f);
    p.setPen(c.texto);
    p.drawText(rect(), Qt::AlignCenter, m_texto);
}

// Al entrar el ratón Qt no manda un "mover": se trata igual, para que el
// resaltado salga ya con el primer evento.
void Dock::enterEvent(QEnterEvent *e)
{
    QMouseEvent m(QEvent::MouseMove, e->position(), e->globalPosition(), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    mouseMoveEvent(&m);
}
