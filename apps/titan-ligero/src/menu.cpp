#include "menu.h"

#include "capa.h"
#include "iconos.h"
#include "tema.h"
#include "TitanDesktopEntry.h"
#include "TitanIconoApp.h"

#include <QCollator>
#include <QDesktopServices>
#include <QDir>
#include <QImageReader>
#include <QKeyEvent>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMimeDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QSet>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QtMath>
#include <pwd.h>
#include <unistd.h>

namespace {
constexpr int AnchoPanel = 860;
constexpr int AltoPanel = 560;
constexpr int AnchoFranja = 250;
constexpr int Columnas = 6;
constexpr int AltoCelda = 86;

// Las de «Tus apps», en el orden del diseño; luego el resto
const QStringList Preferidas = {
    QStringLiteral("titan-finder"), QStringLiteral("firefox"), QStringLiteral("titan-settings"),
    QStringLiteral("titan-terminal"), QStringLiteral("onlyoffice"), QStringLiteral("discover"),
    QStringLiteral("titan-musica"), QStringLiteral("titan-fotos"), QStringLiteral("titan-video"),
    QStringLiteral("titan-calendar"), QStringLiteral("titan-calc"), QStringLiteral("titan-clock")};

const char *const TextosEnergia[] = {"Bloquear", "Suspender", "Reiniciar", "Apagar"};

QString nombreDePila()
{
    QString n;
    if (const passwd *pw = getpwuid(getuid())) {
        n = QString::fromLocal8Bit(pw->pw_gecos).section(QLatin1Char(','), 0, 0).trimmed();
        if (n.isEmpty())
            n = QString::fromLocal8Bit(pw->pw_name);
    }
    n = n.section(QLatin1Char(' '), 0, 0);
    if (n == n.toUpper())
        n = n.toLower();   // «ISAI» → «Isai»
    return n.isEmpty() ? n : n.left(1).toUpper() + n.mid(1);
}

// Ruta del icono del tema para un archivo o carpeta (con su genérico de
// respaldo); el tema lo busca TitanIconoApp como en el resto del escritorio.
QString iconoArchivo(const QString &ruta, bool carpeta)
{
    QStringList nombres;
    if (carpeta) {
        nombres << QStringLiteral("folder") << QStringLiteral("inode-directory");
    } else {
        static QMimeDatabase mime;
        const QMimeType t = mime.mimeTypeForFile(ruta);
        nombres << t.iconName() << t.genericIconName() << QStringLiteral("text-x-generic");
    }
    for (const QString &n : nombres) {
        const QString r = titan::buscarIconoTema(n);
        if (!r.isEmpty())
            return r;
    }
    return carpeta ? QStringLiteral("qrc:/icons/finder.png") : QStringLiteral("qrc:/icons/files.png");
}

// Icono dibujado de los botones de energía (16x16), como en titan-shell
void dibujarEnergia(QPainter &p, const QRectF &r, int tipo, const QColor &color)
{
    p.save();
    p.translate(r.topLeft());
    p.setRenderHint(QPainter::Antialiasing);
    QPen lapiz(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(lapiz);
    p.setBrush(Qt::NoBrush);
    if (tipo == 3) {               // apagar
        p.drawArc(QRectF(2.5, 3.5, 11, 11), 53 * 16, -286 * 16);
        p.drawLine(QPointF(8, 2), QPointF(8, 8));
    } else if (tipo == 0) {        // candado
        p.drawArc(QRectF(4.8, 3, 6.4, 6.4), 0, 180 * 16);
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawRoundedRect(QRectF(3.5, 6.5, 9, 6.8), 1.2, 1.2);
    } else if (tipo == 2) {        // reiniciar
        p.drawArc(QRectF(2.5, 2.5, 11, 11), 23 * 16, -281 * 16);
        p.drawPolyline(QPolygonF({QPointF(4.7, 4.9), QPointF(6.8, 2.6), QPointF(3.9, 1.4)}));
    } else {                       // luna
        QPainterPath luna;
        luna.addEllipse(QRectF(2, 2, 12, 12));
        QPainterPath mordisco;
        mordisco.addEllipse(QRectF(6.5, 0.5, 10, 10));
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawPath(luna.subtracted(mordisco));
    }
    p.restore();
}
} // namespace

Menu::Menu(ThemeManager *tema)
    : QWidget(nullptr, Qt::FramelessWindowHint)
    , m_tema(tema)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    resize(1280, 720);

    m_buscar = new QLineEdit(this);
    m_buscar->setPlaceholderText(QStringLiteral("Escribe para buscar aplicaciones"));
    m_buscar->setFrame(false);
    m_buscar->installEventFilter(this);
    connect(m_buscar, &QLineEdit::textChanged, this, [this] {
        m_sel = 0;
        m_scroll = 0;
        filtrar();
        update();
    });

    // El reloj de la franja
    auto *reloj = new QTimer(this);
    reloj->setInterval(15000);
    connect(reloj, &QTimer::timeout, this, [this] {
        m_ahora = QDateTime::currentDateTime();
        update(franja());
    });
    reloj->start();
}

void Menu::alternar()
{
    if (isVisible())
        cerrar();
    else
        abrir();
}

void Menu::abrir()
{
    cargarApps();
    m_carpetas = titan::carpetasPersonales();
    m_recientes = titan::archivosRecientes(3);
    m_todas = false;
    m_sel = 0;
    m_scroll = 0;
    m_confirmar.clear();
    m_sobre = {};
    m_ahora = QDateTime::currentDateTime();
    m_buscar->clear();
    filtrar();

    const Colores c = colores(m_tema);
    m_buscar->setStyleSheet(QStringLiteral(
        "QLineEdit { background: rgba(%1,%2,%3,%4); color: %5; border: 1px solid %6;"
        " border-radius: 12px; padding: 0 14px 0 14px; font-size: 13px; }")
        .arg(c.texto.red()).arg(c.texto.green()).arg(c.texto.blue()).arg(m_tema && !m_tema->isDark() ? 0.05 : 0.08)
        .arg(c.texto.name(), c.acento.name()));

    if (!m_capaPuesta) {
        Capa::aplicar(this, Capa::Encima, Capa::Todas, -1, QStringLiteral("titan-ligero-menu"), {}, true);
        m_capaPuesta = true;
    }
    show();
    activateWindow();
    m_buscar->setFocus();
}

void Menu::cerrar()
{
    hide();
}

void Menu::cargarApps()
{
    m_apps.clear();
    QSet<QString> vistos;
    for (const QString &dir : titan::dirsAplicaciones()) {
        const QDir d(dir);
        for (const QFileInfo &fi : d.entryInfoList({QStringLiteral("*.desktop")}, QDir::Files)) {
            if (vistos.contains(fi.fileName()))
                continue;   // el de la carpeta del usuario manda
            vistos.insert(fi.fileName());
            const auto k = titan::leerDesktop(fi.absoluteFilePath());
            if (k.value(QStringLiteral("Type")) != QLatin1String("Application")
                || titan::esVerdadero(k.value(QStringLiteral("NoDisplay")))
                || titan::esVerdadero(k.value(QStringLiteral("Hidden"))))
                continue;
            const QString solo = k.value(QStringLiteral("OnlyShowIn"));
            if (!solo.isEmpty() && !titan::listaContieneEscritorio(solo))
                continue;
            if (titan::listaContieneEscritorio(k.value(QStringLiteral("NotShowIn"))))
                continue;
            QString exec = k.value(QStringLiteral("Exec"));
            exec.remove(QRegularExpression(QStringLiteral("\\s*%[fFuUdDnNickvm]")));
            if (exec.trimmed().isEmpty())
                continue;
            QString nombre = k.value(QStringLiteral("Name[es]"));
            if (nombre.isEmpty())
                nombre = k.value(QStringLiteral("Name"));
            App a;
            a.nombre = nombre;
            a.exec = exec.trimmed();
            a.icono = titan::iconoApp(k.value(QStringLiteral("Icon")), a.exec);
            a.clave = (a.exec + QLatin1Char(' ') + k.value(QStringLiteral("Icon")) + QLatin1Char(' ')
                       + fi.fileName()).toLower();
            m_apps.append(a);
        }
    }
    QCollator orden(QLocale(QLocale::Spanish));
    orden.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(m_apps.begin(), m_apps.end(), [&](const App &a, const App &b) { return orden.compare(a.nombre, b.nombre) < 0; });
}

bool Menu::enInicio() const
{
    return !m_todas && m_buscar->text().trimmed().isEmpty();
}

void Menu::filtrar()
{
    m_filtradas.clear();
    const QString q = m_buscar->text().trimmed().toLower();
    if (enInicio()) {
        QSet<int> usadas;
        for (const QString &pref : Preferidas) {
            for (int i = 0; i < m_apps.size() && m_filtradas.size() < 12; ++i) {
                if (!usadas.contains(i) && m_apps[i].clave.contains(pref)) {
                    usadas.insert(i);
                    m_filtradas.append(i);
                    break;
                }
            }
        }
        for (int i = 0; i < m_apps.size() && m_filtradas.size() < 12; ++i)
            if (!usadas.contains(i)) { usadas.insert(i); m_filtradas.append(i); }
        return;
    }
    for (int i = 0; i < m_apps.size(); ++i) {
        if (q.isEmpty() || m_apps[i].nombre.toLower().contains(q) || m_apps[i].clave.contains(q))
            m_filtradas.append(i);
    }
    // Primero las que empiezan por lo escrito
    if (!q.isEmpty())
        std::stable_sort(m_filtradas.begin(), m_filtradas.end(), [&](int a, int b) {
            return m_apps[a].nombre.toLower().startsWith(q) && !m_apps[b].nombre.toLower().startsWith(q);
        });
}

QList<int> Menu::appsVisibles() const { return m_filtradas; }

void Menu::lanzar(int app)
{
    if (app < 0 || app >= m_apps.size())
        return;
    QStringList partes = QProcess::splitCommand(m_apps[app].exec);
    if (partes.isEmpty())
        return;
    const QString prog = partes.takeFirst();
    QProcess::startDetached(prog, partes, QDir::homePath());
    cerrar();
}

void Menu::abrirRuta(const QString &ruta)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(ruta));
    cerrar();
}

void Menu::energia(int i)
{
    if (i == 0) {
        cerrar();
        QProcess::startDetached(QStringLiteral("titan-bloquear"), {});
    } else if (i == 1) {
        cerrar();
        QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("suspend")});
    } else {
        // Reiniciar y apagar piden una segunda pulsación (como el menú de titan-shell)
        const QString que = i == 2 ? QStringLiteral("reboot") : QStringLiteral("poweroff");
        if (m_confirmar != que) {
            m_confirmar = que;
            update(franja());
            QTimer::singleShot(4000, this, [this, que] {
                if (m_confirmar == que) { m_confirmar.clear(); update(franja()); }
            });
            return;
        }
        cerrar();
        QProcess::startDetached(QStringLiteral("systemctl"), {que});
    }
}

// ---------------------------------------------------------------- geometría

QRect Menu::panel() const
{
    const int w = qMin(AnchoPanel, width() - 24);
    const int h = qMin(AltoPanel, height() - 120);
    return QRect((width() - w) / 2, qMax(38, (height() - h) / 2 - 10), w, h);
}

QRect Menu::franja() const
{
    const QRect p = panel();
    return QRect(p.left(), p.top(), AnchoFranja, p.height());
}

QRect Menu::derecha() const
{
    const QRect p = panel();
    return QRect(p.left() + AnchoFranja + 22, p.top() + 20, p.width() - AnchoFranja - 44, p.height() - 38);
}

int Menu::filaInicioLista() const { return derecha().top() + (enInicio() ? 82 : 92); }

QRect Menu::celdaApp(int pos) const
{
    const QRect d = derecha();
    const int ancho = d.width() / Columnas;
    const int fila = pos / Columnas - (enInicio() ? 0 : m_scroll);
    return QRect(d.left() + (pos % Columnas) * ancho, filaInicioLista() + fila * AltoCelda, ancho, AltoCelda);
}

QRect Menu::enlaceTodas() const
{
    const QRect d = derecha();
    return QRect(d.right() - 70, d.top() + 56, 70, 22);
}

QRect Menu::chipCarpeta(int i) const
{
    const QRect d = derecha();
    const QFontMetrics fm(font());
    int x = d.left();
    for (int k = 0; k < i; ++k)
        x += fm.horizontalAdvance(m_carpetas[k].nombre) + 48 + 8;
    return QRect(x, filaInicioLista() + 2 * AltoCelda + 38, fm.horizontalAdvance(m_carpetas[i].nombre) + 48, 32);
}

QRect Menu::tarjetaReciente(int i) const
{
    const QRect d = derecha();
    const int y = filaInicioLista() + 2 * AltoCelda + 38 + 32 + 44;
    const int ancho = (d.width() - 20) / 3;
    return QRect(d.left() + i * (ancho + 10), y, ancho, d.bottom() - y);
}

QRect Menu::botonEnergia(int i) const
{
    const QRect f = franja().adjusted(22, 0, -22, -22);
    if (i == 3)
        return QRect(f.left(), f.bottom() - 44, f.width(), 44);
    const int abajo = f.bottom() - 44 - 22;
    return QRect(f.left(), abajo - (3 - i) * 47 + 9, f.width(), 38);
}

Menu::Golpe Menu::golpe(const QPoint &p) const
{
    if (!panel().contains(p))
        return {Zona::Nada, -1};
    for (int i = 0; i < 4; ++i)
        if (botonEnergia(i).contains(p)) return {Zona::Energia, i};
    if (enInicio()) {
        if (enlaceTodas().contains(p)) return {Zona::Todas, -1};
        for (int i = 0; i < m_carpetas.size(); ++i)
            if (chipCarpeta(i).contains(p)) return {Zona::Carpeta, i};
        for (int i = 0; i < m_recientes.size(); ++i)
            if (tarjetaReciente(i).contains(p)) return {Zona::Reciente, i};
    } else if (m_buscar->text().isEmpty() && QRect(derecha().left(), derecha().top() + 54, 28, 28).contains(p)) {
        return {Zona::Volver, -1};
    }
    const QRect zonaLista(derecha().left(), filaInicioLista(), derecha().width(),
                          enInicio() ? 2 * AltoCelda : derecha().bottom() - filaInicioLista());
    if (zonaLista.contains(p)) {
        for (int i = 0; i < m_filtradas.size(); ++i)
            if (celdaApp(i).contains(p)) return {Zona::App, i};
    }
    return {Zona::Panel, -1};
}

// ---------------------------------------------------------------- dibujo

void Menu::resizeEvent(QResizeEvent *)
{
    const QRect d = derecha();
    m_buscar->setGeometry(d.left(), d.top(), d.width(), 40);
}

void Menu::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const Colores c = colores(m_tema);
    const bool oscuro = !m_tema || m_tema->isDark();
    const qreal dpr = devicePixelRatioF();

    p.fillRect(rect(), QColor(0, 0, 0, 70));

    const QRect pn = panel();
    QPainterPath forma;
    forma.addRoundedRect(QRectF(pn).adjusted(0.5, 0.5, -0.5, -0.5), 22, 22);
    p.fillPath(forma, oscuro ? QColor(22, 23, 29, 244) : QColor(246, 246, 249, 246));
    p.setPen(c.panelBorde);
    p.drawPath(forma);

    // ---- Franja «Amanecer»
    const QRect fr = franja();
    p.save();
    p.setClipPath(forma);
    p.setClipRect(fr, Qt::IntersectClip);
    QLinearGradient g(fr.topLeft(), fr.bottomLeft());
    g.setColorAt(0.0, QColor(0xeb, 0xa6, 0x3f));
    g.setColorAt(0.45, QColor(0xe6, 0x8a, 0x2e));
    g.setColorAt(0.75, QColor(0xc4, 0x5f, 0x45));
    g.setColorAt(1.0, QColor(0x7d, 0x35, 0x66));
    p.fillRect(fr, g);
    const QPointF sol(fr.right() - 52, fr.top() + 112);
    p.setPen(QPen(QColor(255, 248, 225, 107), 1.6, Qt::SolidLine, Qt::RoundCap));
    for (int i = 0; i < 28; ++i) {
        const qreal a = 2 * M_PI * i / 28, r2 = (i % 2) ? 120 : 160;
        p.drawLine(sol + QPointF(70 * qCos(a), 70 * qSin(a)), sol + QPointF(r2 * qCos(a), r2 * qSin(a)));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 237, 189, 77));
    p.drawEllipse(sol, 56, 56);
    p.drawPixmap(QRectF(sol.x() - 46, sol.y() - 46, 92, 92),
                 Iconos::pixmap(QStringLiteral("qrc:/icons/solaris-logo.png"), 92, dpr), QRectF());
    p.restore();

    const int h = m_ahora.time().hour();
    const QString nombre = nombreDePila();
    QString saludo = h >= 5 && h < 12 ? QStringLiteral("Buenos días")
                   : h >= 12 && h < 20 ? QStringLiteral("Buenas tardes") : QStringLiteral("Buenas noches");
    if (!nombre.isEmpty())
        saludo += QLatin1Char(',');
    QFont f = font();
    int y = fr.top() + 196;
    f.setPixelSize(21);
    f.setWeight(QFont::Normal);
    p.setFont(f);
    p.setPen(QColor(255, 250, 240));
    p.drawText(QRect(fr.left() + 28, y, fr.width() - 48, 28), Qt::AlignLeft | Qt::AlignVCenter, saludo);
    y += 30;
    if (!nombre.isEmpty()) {
        f.setPixelSize(29);
        f.setWeight(QFont::Bold);
        p.setFont(f);
        p.setPen(Qt::white);
        p.drawText(QRect(fr.left() + 28, y, fr.width() - 48, 38), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(nombre, Qt::ElideRight, fr.width() - 48));
        y += 40;
    }
    y += 12;
    f.setPixelSize(13);
    f.setWeight(QFont::Normal);
    p.setFont(f);
    p.setPen(QColor(255, 250, 240, 235));
    QString fecha = QLocale(QLocale::Spanish).toString(m_ahora.date(), QStringLiteral("dddd, d 'de' MMMM"));
    fecha[0] = fecha[0].toUpper();
    p.drawText(QRect(fr.left() + 28, y, fr.width() - 40, 20), Qt::AlignLeft | Qt::AlignVCenter, fecha);
    p.drawText(QRect(fr.left() + 28, y + 20, fr.width() - 40, 20), Qt::AlignLeft | Qt::AlignVCenter,
               m_ahora.toString(QStringLiteral("HH:mm")));

    for (int i = 0; i < 4; ++i) {
        const QRect b = botonEnergia(i);
        const bool sobre = m_sobre.zona == Zona::Energia && m_sobre.i == i;
        const bool principal = i == 3;
        const bool confirma = (i == 2 && m_confirmar == QLatin1String("reboot"))
                              || (i == 3 && m_confirmar == QLatin1String("poweroff"));
        p.setPen(Qt::NoPen);
        p.setBrush(principal ? QColor(255, 255, 255, sobre ? 255 : 237) : QColor(255, 255, 255, sobre ? 77 : 43));
        p.drawRoundedRect(b, 10, 10);
        const QColor tinta = principal ? QColor(0xc6, 0x35, 0x2c) : Qt::white;
        dibujarEnergia(p, QRectF(b.left() + 18, b.center().y() - 8, 16, 16), i, tinta);
        f.setPixelSize(13);
        f.setWeight(principal ? QFont::DemiBold : QFont::Medium);
        p.setFont(f);
        p.setPen(tinta);
        p.drawText(b.adjusted(46, 0, -8, 0), Qt::AlignLeft | Qt::AlignVCenter,
                   confirma ? QStringLiteral("Pulsa otra vez") : QString::fromUtf8(TextosEnergia[i]));
    }

    // ---- Derecha
    const QRect d = derecha();
    auto titulo = [&](const QString &t, int yy) {
        f.setPixelSize(13);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(c.texto);
        p.drawText(QRect(d.left() + 4, yy, d.width(), 20), Qt::AlignLeft | Qt::AlignVCenter, t);
    };

    if (enInicio()) {
        titulo(QStringLiteral("Tus apps"), d.top() + 57);
        f.setPixelSize(12);
        f.setWeight(QFont::Normal);
        p.setFont(f);
        p.setPen(m_sobre.zona == Zona::Todas ? c.acento : c.textoSuave);
        p.drawText(enlaceTodas(), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("Todas ›"));
    } else if (m_buscar->text().isEmpty()) {
        const QRect v(d.left(), d.top() + 54, 28, 28);
        p.setPen(c.panelBorde);
        p.setBrush(m_sobre.zona == Zona::Volver ? c.resalte : Qt::transparent);
        p.drawEllipse(v);
        f.setPixelSize(17);
        p.setFont(f);
        p.setPen(c.texto);
        p.drawText(v.adjusted(0, -2, 0, 0), Qt::AlignCenter, QStringLiteral("‹"));
        f.setPixelSize(13);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.drawText(QRect(v.right() + 10, v.top(), 200, 28), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Todas las apps"));
    } else {
        titulo(m_filtradas.isEmpty() ? QStringLiteral("Sin resultados") : QStringLiteral("Aplicaciones"), d.top() + 60);
    }

    // Apps
    const int arriba = filaInicioLista();
    const int abajo = enInicio() ? arriba + 2 * AltoCelda : d.bottom();
    p.save();
    p.setClipRect(QRect(d.left() - 4, arriba, d.width() + 8, abajo - arriba));
    for (int i = 0; i < m_filtradas.size(); ++i) {
        const QRect cel = celdaApp(i);
        if (cel.bottom() < arriba || cel.top() > abajo)
            continue;
        const App &a = m_apps[m_filtradas[i]];
        if (i == m_sel) {
            p.setPen(c.panelBorde);
            p.setBrush(c.resalte);
            p.drawRoundedRect(cel.adjusted(4, 2, -4, -2), 12, 12);
        }
        const QPixmap ic = Iconos::pixmap(a.icono.isEmpty() ? QStringLiteral("qrc:/icons/apps-folder.png") : a.icono, 46, dpr);
        p.drawPixmap(QRect(cel.center().x() - 23, cel.top() + 8, 46, 46), ic);
        f.setPixelSize(11);
        f.setWeight(QFont::Medium);
        p.setFont(f);
        p.setPen(c.texto);
        p.drawText(QRect(cel.left() + 6, cel.top() + 58, cel.width() - 12, 26), Qt::AlignHCenter | Qt::AlignTop,
                   p.fontMetrics().elidedText(a.nombre, Qt::ElideRight, cel.width() - 12));
    }
    p.restore();

    if (!enInicio())
        return;

    // Carpetas
    const int yCarpetas = arriba + 2 * AltoCelda + 12;
    if (!m_carpetas.isEmpty()) {
        titulo(QStringLiteral("Carpetas"), yCarpetas);
        for (int i = 0; i < m_carpetas.size(); ++i) {
            const QRect ch = chipCarpeta(i);
            if (ch.right() > d.right())
                break;
            const bool sobre = m_sobre.zona == Zona::Carpeta && m_sobre.i == i;
            p.setPen(c.panelBorde);
            p.setBrush(sobre ? c.resalte : QColor(c.texto.red(), c.texto.green(), c.texto.blue(), 14));
            p.drawRoundedRect(QRectF(ch).adjusted(0.5, 0.5, -0.5, -0.5), 16, 16);
            p.drawPixmap(QRect(ch.left() + 13, ch.center().y() - 10, 20, 20),
                         Iconos::pixmap(iconoArchivo(m_carpetas[i].ruta, true), 20, dpr));
            f.setPixelSize(12);
            f.setWeight(QFont::Medium);
            p.setFont(f);
            p.setPen(c.texto);
            p.drawText(ch.adjusted(40, 0, -8, 0), Qt::AlignLeft | Qt::AlignVCenter, m_carpetas[i].nombre);
        }
    }

    // Seguir donde lo dejaste
    const int ySeguir = yCarpetas + 32 + 36;
    titulo(QStringLiteral("Seguir donde lo dejaste"), ySeguir);
    if (m_recientes.isEmpty()) {
        f.setPixelSize(12);
        f.setWeight(QFont::Normal);
        p.setFont(f);
        p.setPen(c.textoSuave);
        p.drawText(QRect(d.left() + 4, ySeguir + 28, d.width(), 20), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("Los archivos que abras aparecerán aquí."));
    }
    for (int i = 0; i < m_recientes.size(); ++i) {
        const titan::Reciente &r = m_recientes[i];
        const QRect t = tarjetaReciente(i);
        const bool sobre = m_sobre.zona == Zona::Reciente && m_sobre.i == i;
        p.setPen(c.panelBorde);
        p.setBrush(sobre ? c.resalte : QColor(c.texto.red(), c.texto.green(), c.texto.blue(), 12));
        p.drawRoundedRect(QRectF(t).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
        const QRect hoja = t.adjusted(7, 7, -7, -52);
        if (hoja.height() > 20) {
            p.setPen(QColor(0, 0, 0, 20));
            p.setBrush(oscuro ? QColor(0xe9, 0xea, 0xee) : Qt::white);
            p.drawRoundedRect(hoja, 7, 7);
            bool hecha = false;
            if (r.imagen) {
                // Vista previa pequeña (se decodifica ya reducida)
                static QHash<QString, QPixmap> cache;
                QPixmap &pm = cache[r.ruta];
                if (pm.isNull()) {
                    QImageReader lector(r.ruta);
                    const QSize tam = lector.size();
                    if (tam.isValid()) {
                        lector.setScaledSize(tam.scaled(hoja.size() * dpr, Qt::KeepAspectRatioByExpanding));
                        pm = QPixmap::fromImage(lector.read());
                    }
                }
                if (!pm.isNull()) {
                    QPainterPath recorte;
                    recorte.addRoundedRect(hoja, 7, 7);
                    p.save();
                    p.setClipPath(recorte);
                    const QSizeF s = QSizeF(pm.size()) / dpr;
                    p.drawPixmap(QRectF(hoja.center().x() - s.width() / 2, hoja.center().y() - s.height() / 2,
                                        s.width(), s.height()), pm, QRectF(pm.rect()));
                    p.restore();
                    hecha = true;
                }
            }
            if (!hecha) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(0xc9, 0xcc, 0xd4));
                const qreal anchos[] = {0.55, 0.9, 0.9, 0.7, 0.85};
                for (int k = 0; k < 5 && 12 + k * 11 + 4 < hoja.height(); ++k)
                    p.drawRoundedRect(QRectF(hoja.left() + 12, hoja.top() + 12 + k * 11,
                                             (hoja.width() - 24) * anchos[k], 4), 2, 2);
            }
        }
        p.drawPixmap(QRect(t.left() + 10, t.bottom() - 36, 22, 22), Iconos::pixmap(iconoArchivo(r.ruta, false), 22, dpr));
        f.setPixelSize(12);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(c.texto);
        p.drawText(QRect(t.left() + 40, t.bottom() - 44, t.width() - 48, 18), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(r.nombre, Qt::ElideMiddle, t.width() - 48));
        f.setPixelSize(10);
        f.setWeight(QFont::Normal);
        p.setFont(f);
        p.setPen(c.textoSuave);
        p.drawText(QRect(t.left() + 40, t.bottom() - 26, t.width() - 48, 16), Qt::AlignLeft | Qt::AlignVCenter, r.cuando);
    }
}

// ---------------------------------------------------------------- ratón y teclado

void Menu::enterEvent(QEnterEvent *e)
{
    // Con layer-shell la primera posición llega solo con el «enter»
    QMouseEvent mov(QEvent::MouseMove, e->position(), e->globalPosition(), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    mouseMoveEvent(&mov);
}

void Menu::mouseMoveEvent(QMouseEvent *e)
{
    const Golpe g = golpe(e->position().toPoint());
    if (g.zona == Zona::App && g.i != m_sel) {
        m_sel = g.i;
        update();
    }
    if (g.zona != m_sobre.zona || g.i != m_sobre.i) {
        m_sobre = g;
        update();
    }
    setCursor(g.zona == Zona::Nada || g.zona == Zona::Panel ? Qt::ArrowCursor : Qt::PointingHandCursor);
}

void Menu::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) {
        if (!panel().contains(e->position().toPoint())) cerrar();
        return;
    }
    const Golpe g = golpe(e->position().toPoint());
    switch (g.zona) {
    case Zona::Nada: cerrar(); break;
    case Zona::App: lanzar(m_filtradas.value(g.i, -1)); break;
    case Zona::Carpeta: abrirRuta(m_carpetas[g.i].ruta); break;
    case Zona::Reciente: abrirRuta(m_recientes[g.i].ruta); break;
    case Zona::Energia: energia(g.i); break;
    case Zona::Todas: m_todas = true; m_sel = 0; filtrar(); update(); break;
    case Zona::Volver: m_todas = false; m_sel = 0; filtrar(); update(); break;
    case Zona::Panel: break;
    }
    m_buscar->setFocus();
}

void Menu::wheelEvent(QWheelEvent *e)
{
    if (enInicio())
        return;
    const int filas = (m_filtradas.size() + Columnas - 1) / Columnas;
    const int caben = (derecha().bottom() - filaInicioLista()) / AltoCelda;
    m_scroll = qBound(0, m_scroll + (e->angleDelta().y() < 0 ? 1 : -1), qMax(0, filas - caben));
    update();
}

bool Menu::eventFilter(QObject *o, QEvent *e)
{
    if (o != m_buscar || e->type() != QEvent::KeyPress)
        return QWidget::eventFilter(o, e);
    auto *k = static_cast<QKeyEvent *>(e);
    const int n = m_filtradas.size();
    auto mover = [&](int paso) {
        if (n == 0) return;
        m_sel = qBound(0, m_sel + paso, n - 1);
        if (!enInicio()) {
            // Que la elegida se vea
            const int caben = (derecha().bottom() - filaInicioLista()) / AltoCelda;
            const int fila = m_sel / Columnas;
            if (fila < m_scroll) m_scroll = fila;
            else if (fila >= m_scroll + caben) m_scroll = fila - caben + 1;
        }
        update();
    };
    switch (k->key()) {
    case Qt::Key_Escape:
        if (!m_buscar->text().isEmpty()) m_buscar->clear();
        else if (m_todas) { m_todas = false; m_sel = 0; filtrar(); update(); }
        else cerrar();
        return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        lanzar(m_filtradas.value(m_sel, -1));
        return true;
    case Qt::Key_Tab:
        if (m_buscar->text().isEmpty()) { m_todas = !m_todas; m_sel = 0; m_scroll = 0; filtrar(); update(); }
        return true;
    case Qt::Key_Down: mover(Columnas); return true;
    case Qt::Key_Up: mover(-Columnas); return true;
    case Qt::Key_Right:
        if (m_buscar->cursorPosition() == m_buscar->text().size()) { mover(1); return true; }
        break;
    case Qt::Key_Left:
        if (m_buscar->cursorPosition() == 0) { mover(-1); return true; }
        break;
    default:
        break;
    }
    return QWidget::eventFilter(o, e);
}
