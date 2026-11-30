#ifndef LIGERO_VISTATAREAS_H
#define LIGERO_VISTATAREAS_H

#include <QRect>
#include <QVector>
#include <QWidget>

#include "tareas.h"

class QLineEdit;
class ThemeManager;

// Win+Tab / Win+Arriba en el escritorio ligero: las ventanas abiertas,
// grandes, con su icono y su título (la elegida con borde de acento y botón
// de cerrar) y «Escribe para buscar una ventana» abajo, como la Vista de
// tareas de titan-shell pero sin miniaturas en vivo ni animaciones.
// (Alt+Tab es el de labwc, que ya trae vista previa.)
class VistaTareas : public QWidget
{
    Q_OBJECT
public:
    VistaTareas(ThemeManager *tema, MonitorTareas *tareas);
    void alternar();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void enterEvent(QEnterEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    void filtrar();
    QRect celda(int i) const;
    QRect cerrarDe(int i) const;
    void ir(int i);

    ThemeManager *m_tema;
    MonitorTareas *m_tareas;
    QLineEdit *m_buscar;
    QVector<Ventana> m_lista;
    int m_sel = 0;
    bool m_capaPuesta = false;
};

#endif
