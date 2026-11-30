#include "sistema.h"

#include <QDir>
#include <QProcess>
#include <QStringList>

namespace {
QString salida(const QString &prog, const QStringList &args)
{
    QProcess p;
    p.start(prog, args);
    if (!p.waitForFinished(1500)) {
        p.kill();
        return QString();
    }
    return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
}
const QString Salida = QStringLiteral("@DEFAULT_AUDIO_SINK@");
const QString Micro = QStringLiteral("@DEFAULT_AUDIO_SOURCE@");

bool leer(const QString &disp, double *valor, bool *mudo)
{
    // "Volume: 0.45" o "Volume: 0.45 [MUTED]"
    const QString o = salida(QStringLiteral("wpctl"), {QStringLiteral("get-volume"), disp});
    if (!o.startsWith(QStringLiteral("Volume:")))
        return false;
    bool ok = false;
    const double v = o.section(QLatin1Char(' '), 1, 1).toDouble(&ok);
    if (!ok)
        return false;
    *valor = qBound(0.0, v, 1.0);
    *mudo = o.contains(QStringLiteral("MUTED"));
    return true;
}
} // namespace

namespace Sistema {

bool volumen(const QString &cambio, double *valor, bool *mudo)
{
    if (!cambio.isEmpty()) {
        // -l 1.0: no pasar del 100 %
        salida(QStringLiteral("wpctl"), {QStringLiteral("set-volume"), QStringLiteral("-l"), QStringLiteral("1.0"), Salida, cambio});
        if (!cambio.endsWith(QLatin1Char('-')))
            salida(QStringLiteral("wpctl"), {QStringLiteral("set-mute"), Salida, QStringLiteral("0")});
    }
    return leer(Salida, valor, mudo);
}

bool silenciar(bool micro, double *valor, bool *mudo)
{
    const QString d = micro ? Micro : Salida;
    salida(QStringLiteral("wpctl"), {QStringLiteral("set-mute"), d, QStringLiteral("toggle")});
    return leer(d, valor, mudo);
}

bool hayBrillo()
{
    return !QDir(QStringLiteral("/sys/class/backlight")).entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty();
}

bool brillo(const QString &cambio, double *valor)
{
    // brightnessctl -m: "intel_backlight,backlight,412,43%,960". -n1: bajar
    // nunca apaga del todo la pantalla.
    QStringList args{QStringLiteral("-m"), QStringLiteral("-c"), QStringLiteral("backlight")};
    if (!cambio.isEmpty())
        args << QStringLiteral("-n1") << QStringLiteral("set") << cambio;
    const QStringList c = salida(QStringLiteral("brightnessctl"), args).section(QLatin1Char('\n'), 0, 0).split(QLatin1Char(','));
    if (c.size() < 5 || c.at(4).toDouble() <= 0)
        return false;
    *valor = qBound(0.0, c.at(2).toDouble() / c.at(4).toDouble(), 1.0);
    return true;
}

bool wifiEncendido()
{
    return salida(QStringLiteral("nmcli"), {QStringLiteral("radio"), QStringLiteral("wifi")}) == QLatin1String("enabled");
}

void ponerWifi(bool encendido)
{
    QProcess::startDetached(QStringLiteral("nmcli"), {QStringLiteral("radio"), QStringLiteral("wifi"),
                                                     encendido ? QStringLiteral("on") : QStringLiteral("off")});
}

} // namespace Sistema
