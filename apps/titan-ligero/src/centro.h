#ifndef LIGERO_CENTRO_H
#define LIGERO_CENTRO_H

#include <QRect>
#include <QWidget>

class Avisos;
class ThemeManager;

// Centro de control (clic en la red, la batería o la hora de la barra):
// Wi-Fi, modo oscuro y No molestar; volumen y brillo; las últimas
// notificaciones y Ajustes. Capa de pantalla completa: clic fuera o Esc.
class Centro : public QWidget
{
    Q_OBJECT
public:
    Centro(ThemeManager *tema, Avisos *avisos);
    void alternar();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void enterEvent(QEnterEvent *) override;
    void keyPressEvent(QKeyEvent *) override;

private:
    enum Zona { Nada = -1, Wifi, Oscuro, NoMolestar, Volumen, Brillo, Silenciar, Borrar, Ajustes, Panel };
    QRect panel() const;
    QRect baldosa(int i) const;
    QRect deslizador(int i) const;   // 0 volumen, 1 brillo
    QRect botonBorrar() const;
    QRect botonAjustes() const;
    Zona zonaEn(const QPoint &p) const;
    void arrastrar(int cual, int x);

    ThemeManager *m_tema;
    Avisos *m_avisos;
    bool m_wifi = false, m_noMolestar = false, m_hayBrillo = false, m_mudo = false;
    double m_volumen = 0, m_brillo = 0;
    int m_arrastrando = -1;
    Zona m_sobre = Nada;
    bool m_capaPuesta = false;
};

#endif
