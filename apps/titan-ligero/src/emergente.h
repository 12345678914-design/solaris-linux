#ifndef LIGERO_EMERGENTE_H
#define LIGERO_EMERGENTE_H

#include <QStringList>
#include <QVector>
#include <QWidget>
#include <functional>

class ThemeManager;

// Menú emergente propio: una capa transparente de pantalla completa que
// dibuja el menú donde se pida. Un clic fuera o Esc lo cierran. (Los QMenu
// de Qt no se colocan bien sobre layer-shell: Qt no sabe dónde está el Dock.)
class Emergente : public QWidget
{
    Q_OBJECT
public:
    struct Opcion {
        QString texto;
        std::function<void()> accion;   // vacía: es un título
        bool separadorAntes = false;
    };
    explicit Emergente(ThemeManager *tema);
    // 'ancla': punto de la pantalla (centro de abajo del menú)
    void abrir(const QVector<Opcion> &opciones, const QPoint &anclaAbajo);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void enterEvent(QEnterEvent *) override;
    void keyPressEvent(QKeyEvent *) override;

private:
    int opcionEn(const QPoint &p) const;
    QRect rectOpcion(int i) const;
    void cerrar();

    ThemeManager *m_tema;
    QVector<Opcion> m_opciones;
    QRect m_caja;
    int m_sobre = -1;
    bool m_capaPuesta = false;
};

#endif
