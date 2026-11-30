#ifndef LIGERO_SISTEMA_H
#define LIGERO_SISTEMA_H

#include <QString>

// Volumen (wpctl), brillo (brightnessctl, por logind: sin root) y Wi-Fi
// (nmcli), con las mismas órdenes que titan-shell.
namespace Sistema {

// cambio: "5%+", "5%-", "0.40" o "" (solo leer)
bool volumen(const QString &cambio, double *valor, bool *mudo);
bool silenciar(bool micro, double *valor, bool *mudo);
bool hayBrillo();
bool brillo(const QString &cambio, double *valor);
bool wifiEncendido();
void ponerWifi(bool encendido);

} // namespace Sistema

#endif
