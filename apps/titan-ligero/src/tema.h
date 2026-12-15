#ifndef LIGERO_TEMA_H
#define LIGERO_TEMA_H

#include "ThemeManager.h"

#include <QColor>

// Colores del escritorio ligero. Son los de titan-shell (Theme.qml) sin
// transparencias caras: el "cristal" es un tinte plano con un poco de alfa.
struct Colores
{
    QColor panel, panelBorde, texto, textoSuave, resalte, acento, sobreAcento;
};

inline Colores colores(const ThemeManager *t)
{
    Colores c;
    const bool oscuro = !t || t->isDark();
    c.acento = QColor(t ? t->accent() : QStringLiteral("#0071e3"));
    if (!c.acento.isValid())
        c.acento = QColor(QStringLiteral("#0071e3"));
    c.sobreAcento = c.acento.lightnessF() > 0.7 ? QColor(20, 20, 24) : QColor(255, 255, 255);
    if (oscuro) {
        c.panel = QColor(24, 25, 31, 226);
        c.panelBorde = QColor(255, 255, 255, 30);
        c.texto = QColor(245, 246, 250);
        c.textoSuave = QColor(245, 246, 250, 160);
        c.resalte = QColor(255, 255, 255, 34);
    } else {
        c.panel = QColor(246, 246, 249, 232);
        c.panelBorde = QColor(0, 0, 0, 28);
        c.texto = QColor(28, 28, 32);
        c.textoSuave = QColor(28, 28, 32, 150);
        c.resalte = QColor(0, 0, 0, 22);
    }
    return c;
}

#endif
