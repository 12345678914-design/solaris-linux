#ifndef LIGERO_BARRA_H
#define LIGERO_BARRA_H

#include <QRect>
#include <QWidget>

class ThemeManager;
class QTimer;

// Barra de arriba: botón Inicio (sol de Inti), red, batería y reloj.
// Se repinta solo cuando cambia algo (cada minuto el reloj; la red y la
// batería se leen de /sys cada 15 s, que es leer dos ficheros).
class Barra : public QWidget
{
    Q_OBJECT
public:
    static constexpr int Alto = 30;
    explicit Barra(ThemeManager *tema, QWidget *padre = nullptr);
    void mostrar();

signals:
    void inicioPulsado();
    void centroPulsado();     // red, batería u hora: centro de control

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void enterEvent(QEnterEvent *) override;
    void leaveEvent(QEvent *) override;

private:
    void leerEstado();
    void programarReloj();

    ThemeManager *m_tema;
    QTimer *m_reloj;
    QRect m_zonaInicio;
    bool m_sobreInicio = false;
    // estado
    int m_bateria = -1;          // -1: sin batería
    bool m_cargando = false;
    enum Red { SinRed, Cable, Wifi } m_red = SinRed;
};

#endif
