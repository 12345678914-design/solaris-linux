#include "AsistenteAcople.h"

#include "DockModel.h"
#include "TitanPrefs.h"
#include "WayfireIpc.h"

#include <QJsonArray>
#include <QTimer>

namespace {
// Bordes acoplados de Wayfire: 1 arriba, 2 abajo, 4 izquierda, 8 derecha
constexpr int ARRIBA = 1, ABAJO = 2, IZQ = 4, DER = 8;

QRect rectDe(const QJsonObject &g)
{
    return QRect(g.value(QStringLiteral("x")).toInt(), g.value(QStringLiteral("y")).toInt(),
                 g.value(QStringLiteral("width")).toInt(), g.value(QStringLiteral("height")).toInt());
}

bool esVentanaNormal(const QJsonObject &o)
{
    return o.value(QStringLiteral("role")).toString() == QLatin1String("toplevel")
        && o.value(QStringLiteral("layer")).toString() == QLatin1String("workspace")
        && o.value(QStringLiteral("mapped")).toBool();
}

double cubre(const QRect &a, const QRect &zona)   // fracción de la zona que tapa a
{
    const QRect i = a.intersected(zona);
    return zona.isEmpty() ? 0 : double(i.width()) * i.height() / (double(zona.width()) * zona.height());
}
}

AsistenteAcople::AsistenteAcople(TitanPrefs *prefs, DockModel *dock, QObject *padre)
    : QObject(padre), m_prefs(prefs), m_dock(dock), m_caduca(new QTimer(this))
{
    m_caduca->setSingleShot(true);
    m_caduca->setInterval(30000);
    connect(m_caduca, &QTimer::timeout, this, &AsistenteAcople::cerrar);
    WayfireIpc *ipc = WayfireIpc::instancia();
    if (!ipc->disponible())
        return;
    connect(ipc, &WayfireIpc::vistaAcoplada, this, &AsistenteAcople::alAcoplar);
    connect(ipc, &WayfireIpc::vistaEnfocada, this, &AsistenteAcople::alEnfocar);
    connect(ipc, &WayfireIpc::vistaMovida, this, &AsistenteAcople::alMover);
    connect(ipc, &WayfireIpc::escritorioCambiado, this, &AsistenteAcople::cerrar);
}

void AsistenteAcople::alAcoplar(const QJsonObject &v)
{
    const int id = v.value(QStringLiteral("id")).toInt(-1);
    if (m_visible && id != m_idAcoplada)
        cerrar();
    if (!m_prefs->b(QStringLiteral("Ventanas/sugerirAcople")) || !esVentanaNormal(v)
        || v.value(QStringLiteral("fullscreen")).toBool())
        return;
    const int bordes = v.value(QStringLiteral("tiled-edges")).toInt();
    const QRect g = rectDe(v.value(QStringLiteral("geometry")).toObject());
    const int salida = v.value(QStringLiteral("output-id")).toInt(-1);

    // Zona útil de la pantalla (sin barra ni Dock), relativa a ella
    QRect util, pantalla;
    for (const QJsonValue &o : WayfireIpc::instancia()->llamarDoc(QStringLiteral("window-rules/list-outputs")).array()) {
        const QJsonObject s = o.toObject();
        if (s.value(QStringLiteral("id")).toInt() != salida)
            continue;
        const QRect gs = rectDe(s.value(QStringLiteral("geometry")).toObject());
        pantalla = QRect(0, 0, gs.width(), gs.height());
        util = rectDe(s.value(QStringLiteral("workarea")).toObject());
        if (util.isEmpty())
            util = pantalla;
    }
    if (util.isEmpty())
        return;

    // El hueco que queda al lado: media pantalla -> la otra mitad; un
    // cuarto -> el cuarto de al lado en la misma fila
    QRect zona;
    const bool mitad = (bordes & ARRIBA) && (bordes & ABAJO);
    if ((bordes & IZQ) && !(bordes & DER))
        zona = QRect(QPoint(g.right() + 1, mitad ? util.top() : g.top()), QPoint(util.right(), mitad ? util.bottom() : g.bottom()));
    else if ((bordes & DER) && !(bordes & IZQ))
        zona = QRect(QPoint(util.left(), mitad ? util.top() : g.top()), QPoint(g.left() - 1, mitad ? util.bottom() : g.bottom()));
    if (zona.width() < 240 || zona.height() < 180 || (!mitad && !((bordes & ARRIBA) || (bordes & ABAJO))))
        return;

    // Las otras ventanas de este escritorio; si alguna ya ocupa el hueco, nada
    QVariantList lista;
    for (const QJsonValue &x : WayfireIpc::instancia()->llamarDoc(QStringLiteral("window-rules/list-views")).array()) {
        const QJsonObject o = x.toObject();
        const int idO = o.value(QStringLiteral("id")).toInt();
        if (idO == id || !esVentanaNormal(o) || o.value(QStringLiteral("output-id")).toInt() != salida)
            continue;
        const QRect r = rectDe(o.value(QStringLiteral("geometry")).toObject());
        const bool minimizada = o.value(QStringLiteral("minimized")).toBool();
        if (!minimizada && !r.intersects(pantalla))
            continue;   // está en otro escritorio
        if (!minimizada && cubre(r, zona) > 0.8 && cubre(zona, r) > 0.8)
            return;     // el hueco ya está ocupado
        const QString appId = o.value(QStringLiteral("app-id")).toString();
        const QString titulo = o.value(QStringLiteral("title")).toString();
        lista.append(QVariantMap{
            {QStringLiteral("id"), idO},
            {QStringLiteral("titulo"), titulo.isEmpty() ? appId : titulo},
            {QStringLiteral("icono"), m_dock ? m_dock->iconoVentana(appId, titulo) : QString()},
            {QStringLiteral("minimizada"), minimizada}});
        if (lista.size() >= 8)
            break;
    }
    if (lista.isEmpty())
        return;

    m_idAcoplada = id;
    m_acoplada = g;
    m_zona = zona;
    m_sugerencias = lista;
    m_visible = true;
    m_caduca->start();
    emit cambiado();
}

void AsistenteAcople::alEnfocar(int idVista)
{
    // Pulsar otra ventana (no la recién acoplada, que se enfoca sola) lo cierra
    if (m_visible && idVista >= 0 && idVista != m_idAcoplada)
        cerrar();
}

void AsistenteAcople::alMover(const QJsonObject &v)
{
    if (m_visible && v.value(QStringLiteral("id")).toInt() == m_idAcoplada
        && rectDe(v.value(QStringLiteral("geometry")).toObject()) != m_acoplada)
        cerrar();
}

void AsistenteAcople::elegir(int idVista)
{
    const QRect z = m_zona;
    cerrar();
    WayfireIpc *ipc = WayfireIpc::instancia();
    for (const QVariant &s : std::as_const(m_sugerencias)) {
        const QVariantMap m = s.toMap();
        if (m.value(QStringLiteral("id")).toInt() == idVista && m.value(QStringLiteral("minimizada")).toBool())
            ipc->llamar(QStringLiteral("wm-actions/set-minimized"),
                        QJsonObject{{QStringLiteral("view_id"), idVista}, {QStringLiteral("state"), false}});
    }
    ipc->llamar(QStringLiteral("window-rules/configure-view"),
                QJsonObject{{QStringLiteral("id"), idVista},
                            {QStringLiteral("geometry"), QJsonObject{{QStringLiteral("x"), z.x()}, {QStringLiteral("y"), z.y()},
                                                                     {QStringLiteral("width"), z.width()},
                                                                     {QStringLiteral("height"), z.height()}}}});
    ipc->llamar(QStringLiteral("window-rules/focus-view"), QJsonObject{{QStringLiteral("id"), idVista}});
}

void AsistenteAcople::cerrar()
{
    m_caduca->stop();
    if (!m_visible)
        return;
    m_visible = false;
    emit cambiado();
}
