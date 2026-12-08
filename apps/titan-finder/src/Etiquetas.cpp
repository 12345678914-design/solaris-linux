// Explorador de archivos: etiquetas de colores (como en macOS).
//
// Se guardan en el propio archivo, en el atributo extendido user.xdg.tags
// (estándar de freedesktop: lo leen también Dolphin y Baloo de KDE), como
// nombres separados por comas: "Rojo,Verde". Así la etiqueta viaja con el
// archivo aunque se mueva o se le cambie el nombre.
//
// No hay ningún indexador funcionando de fondo: al pulsar un color se busca
// en ese momento en la carpeta personal (en otro hilo) y en la lista de lo que
// se etiquetó desde aquí (~/.local/share/titan/etiquetas.list), que sirve para
// encontrar también lo etiquetado en otros discos.
//
// Las memorias con FAT32/exFAT/NTFS no guardan atributos: se avisa.

#include "FinderBackend.h"
#include <QFile>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QtConcurrent/QtConcurrentRun>
#include <sys/xattr.h>
#include <cerrno>

namespace {
const char *const ATRIBUTO = "user.xdg.tags";

struct Etiqueta { const char *clave; const char *nombre; const char *color; };
// El orden es el del panel lateral. El nombre es lo que se guarda en el archivo.
const Etiqueta ETIQUETAS[] = {
    {"red", "Rojo", "#ff3b30"},     {"orange", "Naranja", "#ff9500"}, {"yellow", "Amarillo", "#ffcc00"},
    {"green", "Verde", "#34c759"},  {"blue", "Azul", "#007aff"},      {"purple", "Morado", "#af52de"},
    {"gray", "Gris", "#8e8e93"},
};

// Clave ("red") de una etiqueta escrita en el archivo ("Rojo", "rojo" o "red").
QString claveDe(const QString &escrita)
{
    const QString t = escrita.trimmed();
    for (const Etiqueta &e : ETIQUETAS)
        if (t.compare(QLatin1String(e.nombre), Qt::CaseInsensitive) == 0 || t.compare(QLatin1String(e.clave), Qt::CaseInsensitive) == 0)
            return QLatin1String(e.clave);
    return {};
}

const Etiqueta *buscar(const QString &clave)
{
    for (const Etiqueta &e : ETIQUETAS)
        if (clave == QLatin1String(e.clave))
            return &e;
    return nullptr;
}

// Todas las etiquetas del archivo, también las que no son de color (de Dolphin)
QStringList leer(const QString &ruta)
{
    const QByteArray r = QFile::encodeName(ruta);
    char buf[1024];
    const ssize_t n = getxattr(r.constData(), ATRIBUTO, buf, sizeof(buf));
    if (n <= 0)
        return {};
    QStringList l;
    for (const QString &t : QString::fromUtf8(buf, int(n)).split(QLatin1Char(','), Qt::SkipEmptyParts))
        if (!t.trimmed().isEmpty())
            l << t.trimmed();
    return l;
}

// 0 si fue bien; si no, el errno
int escribir(const QString &ruta, const QStringList &etiquetas)
{
    const QByteArray r = QFile::encodeName(ruta);
    if (etiquetas.isEmpty()) {
        if (removexattr(r.constData(), ATRIBUTO) == 0 || errno == ENODATA)
            return 0;
        return errno;
    }
    const QByteArray v = etiquetas.join(QLatin1Char(',')).toUtf8();
    return setxattr(r.constData(), ATRIBUTO, v.constData(), size_t(v.size()), 0) == 0 ? 0 : errno;
}

QString ficheroLista()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/titan/etiquetas.list");
}

QStringList leerLista()
{
    QFile f(ficheroLista());
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}

void guardarLista(const QStringList &l)
{
    QDir().mkpath(QFileInfo(ficheroLista()).absolutePath());
    QSaveFile f(ficheroLista());
    if (f.open(QIODevice::WriteOnly)) {
        f.write((l.join(QLatin1Char('\n')) + QLatin1Char('\n')).toUtf8());
        f.commit();
    }
}
} // namespace

// ---------------------------------------------------------------- para la interfaz

QVariantList FinderBackend::etiquetasDisponibles() const
{
    QVariantList l;
    for (const Etiqueta &e : ETIQUETAS)
        l << QVariantMap{{QStringLiteral("clave"), QLatin1String(e.clave)},
                         {QStringLiteral("nombre"), QLatin1String(e.nombre)},
                         {QStringLiteral("color"), QLatin1String(e.color)}};
    return l;
}

QStringList FinderBackend::etiquetasDe(const QString &path) const
{
    QStringList claves;
    for (const QString &t : leer(path)) {
        const QString c = claveDe(t);
        if (!c.isEmpty() && !claves.contains(c))
            claves << c;
    }
    return claves;
}

// Colores (#rrggbb) en el orden del panel, para los puntos de cada archivo
QStringList FinderBackend::coloresDe(const QString &path) const
{
    const QStringList claves = etiquetasDe(path);
    QStringList colores;
    for (const Etiqueta &e : ETIQUETAS)
        if (claves.contains(QLatin1String(e.clave)))
            colores << QLatin1String(e.color);
    return colores;
}

QString FinderBackend::nombresEtiquetas(const QString &path) const
{
    const QStringList claves = etiquetasDe(path);
    QStringList nombres;
    for (const Etiqueta &e : ETIQUETAS)
        if (claves.contains(QLatin1String(e.clave)))
            nombres << QLatin1String(e.nombre);
    return nombres.join(QStringLiteral(", "));
}

bool FinderBackend::enEtiqueta() const
{
    return esRutaEtiqueta(m_currentPath);
}

bool FinderBackend::esRutaEtiqueta(const QString &ruta)
{
    return ruta.startsWith(QLatin1String("tag:")) && buscar(ruta.mid(4)) != nullptr;
}

QString FinderBackend::nombreEtiqueta(const QString &ruta)
{
    const Etiqueta *e = esRutaEtiqueta(ruta) ? buscar(ruta.mid(4)) : nullptr;
    return e ? QLatin1String(e->nombre) : QString();
}

// Pone la etiqueta a todos; si ya la tenían todos, se la quita (como en macOS)
void FinderBackend::alternarEtiqueta(const QStringList &paths, const QString &clave)
{
    const Etiqueta *e = buscar(clave);
    if (!e || paths.isEmpty())
        return;
    bool todos = true;
    for (const QString &p : paths)
        if (!etiquetasDe(p).contains(clave))
            todos = false;

    int fallos = 0, sinSoporte = 0;
    QStringList lista = leerLista();
    bool listaCambia = false;
    for (const QString &p : paths) {
        QStringList actuales = leer(p);
        // Quitar cualquier forma de escribir esta etiqueta (Rojo, rojo, red)
        QStringList nuevas;
        for (const QString &t : std::as_const(actuales))
            if (claveDe(t) != clave)
                nuevas << t;
        if (!todos)
            nuevas << QLatin1String(e->nombre);
        const int err = escribir(p, nuevas);
        if (err == ENOTSUP || err == EOPNOTSUPP)
            ++sinSoporte;
        else if (err != 0)
            ++fallos;
        else if (!todos && !lista.contains(p)) {
            lista << p;
            listaCambia = true;
        }
    }
    if (listaCambia)
        guardarLista(lista);

    if (sinSoporte > 0)
        ponerAviso(QStringLiteral("Esta unidad no admite etiquetas (memorias USB con FAT32, exFAT o NTFS). Cópialo a tu carpeta personal para etiquetarlo."));
    else if (fallos > 0)
        ponerAviso(fallos == 1 ? QStringLiteral("No se pudo cambiar la etiqueta: no tienes permiso sobre ese elemento.")
                               : QStringLiteral("No se pudo cambiar la etiqueta de %1 elementos: no tienes permiso.").arg(fallos));
    actualizarEtiquetas(paths);
}

void FinderBackend::quitarEtiquetas(const QStringList &paths)
{
    for (const QString &p : paths) {
        QStringList otras;
        for (const QString &t : leer(p))
            if (claveDe(t).isEmpty())
                otras << t; // las que no son de color (p. ej. de Dolphin) se quedan
        escribir(p, otras);
    }
    actualizarEtiquetas(paths);
}

// Vuelve a pintar los puntos de lo que cambió (o recarga la vista de un color)
void FinderBackend::actualizarEtiquetas(const QStringList &paths)
{
    if (enEtiqueta()) {
        loadDirectory(m_currentPath);
        return;
    }
    const QSet<QString> cambiados(paths.cbegin(), paths.cend());
    auto repasar = [&](QVariantList &l) {
        for (QVariant &v : l) {
            QVariantMap m = v.toMap();
            const QString p = m.value(QStringLiteral("path")).toString();
            if (cambiados.contains(p)) {
                m[QStringLiteral("etiquetas")] = coloresDe(p);
                v = m;
            }
        }
    };
    repasar(m_rawEntries);
    repasar(m_extraBusqueda);
    filterAndSortEntries();
}

// ---------------------------------------------------------------- vista de un color

void FinderBackend::cargarEtiqueta(const QString &clave)
{
    const Etiqueta *e = buscar(clave);
    if (!e)
        return;
    const int generacion = ++m_generacionBusqueda;
    const QString casa = QDir::homePath();
    const QString papelera = rutaPapelera();
    const bool ocultos = m_showHiddenFiles;
    const QStringList lista = leerLista();

    m_buscando = true;
    emit busquedaChanged();
    disconnect(&m_busqueda, nullptr, this, nullptr);
    connect(&m_busqueda, &QFutureWatcher<QVariantList>::finished, this, [this, generacion, clave, casa] {
        if (generacion != m_generacionBusqueda || m_currentPath != QStringLiteral("tag:") + clave)
            return; // ya se está en otra parte
        m_buscando = false;
        emit busquedaChanged();
        m_rawEntries.clear();
        for (const QVariant &v : m_busqueda.result()) {
            const QFileInfo fi(v.toString());
            QVariantMap en = entradaDe(fi);
            const QString carpeta = fi.absolutePath();
            en[QStringLiteral("dondeEsta")] = carpeta == casa ? QStringLiteral("Carpeta personal")
                                            : carpeta.startsWith(casa + QLatin1Char('/')) ? QDir(casa).relativeFilePath(carpeta)
                                            : carpeta;
            m_rawEntries.append(en);
        }
        filterAndSortEntries();
    });

    m_busqueda.setFuture(QtConcurrent::run([casa, papelera, ocultos, lista, clave, generacion, this]() {
        auto tiene = [&clave](const QString &ruta) {
            for (const QString &t : leer(ruta))
                if (claveDe(t) == clave)
                    return true;
            return false;
        };
        QStringList encontrados;
        QSet<QString> vistos;
        // 1) Lo etiquetado desde aquí (también en otros discos)
        QStringList vigentes;
        for (const QString &p : lista) {
            if (!QFileInfo::exists(p))
                continue;
            vigentes << p;
            if (tiene(p) && !vistos.contains(p)) {
                vistos.insert(p);
                encontrados << p;
            }
        }
        if (vigentes.size() != lista.size())
            guardarLista(vigentes); // se olvidan los que ya no existen
        // 2) La carpeta personal, por si se etiquetó con otra app o se movió
        QStringList pendientes{casa};
        const QDir::Filters extra = ocultos ? QDir::Filters(QDir::Hidden) : QDir::Filters();
        int recorridos = 0;
        while (!pendientes.isEmpty() && encontrados.size() < 500 && recorridos < 200000) {
            if (generacion != m_generacionBusqueda)
                return QVariantList();
            const QString dir = pendientes.takeFirst();
            if (dir.startsWith(papelera))
                continue;
            for (const QFileInfo &fi : QDir(dir).entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | extra)) {
                ++recorridos;
                const QString p = fi.absoluteFilePath();
                if (!vistos.contains(p) && tiene(p)) {
                    vistos.insert(p);
                    encontrados << p;
                }
                if (fi.isDir() && !fi.isSymLink())
                    pendientes << p;
            }
        }
        QVariantList r;
        for (const QString &p : std::as_const(encontrados))
            r << p;
        return r;
    }));
}
