#ifndef LIGERO_MENU_H
#define LIGERO_MENU_H

#include "TitanRecientes.h"

#include <QDateTime>
#include <QList>
#include <QRect>
#include <QWidget>

class QLineEdit;
class ThemeManager;

// Menú de inicio «Amanecer» (el mismo diseño que titan-shell, en Qt Widgets
// y dibujado a mano para que vaya fluido por software): franja cálida con el
// sol, el saludo y la energía; a la derecha el buscador, «Tus apps»,
// «Carpetas» y «Seguir donde lo dejaste». «Todas ›» o al escribir: la lista
// completa de apps. Es una capa de pantalla completa: un clic fuera o Esc
// lo cierran.
class Menu : public QWidget
{
    Q_OBJECT
public:
    explicit Menu(ThemeManager *tema);
    void alternar();
    bool abierto() const { return isVisible(); }

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void enterEvent(QEnterEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    struct App { QString nombre, icono, exec, clave; };
    enum class Zona { Nada, App, Carpeta, Reciente, Energia, Todas, Volver, Panel };
    struct Golpe { Zona zona = Zona::Nada; int i = -1; };

    void abrir();
    void cerrar();
    void cargarApps();
    void filtrar();
    QList<int> appsVisibles() const;
    bool enInicio() const;
    void lanzar(int app);
    void abrirRuta(const QString &ruta);
    void energia(int i);
    Golpe golpe(const QPoint &p) const;

    // Geometría (en coordenadas del widget)
    QRect panel() const;
    QRect franja() const;
    QRect derecha() const;
    QRect celdaApp(int pos) const;
    QRect chipCarpeta(int i) const;
    QRect tarjetaReciente(int i) const;
    QRect botonEnergia(int i) const;
    QRect enlaceTodas() const;
    int filaInicioLista() const;

    ThemeManager *m_tema;
    QLineEdit *m_buscar;
    QList<App> m_apps;
    QList<int> m_filtradas;
    QList<titan::Carpeta> m_carpetas;
    QList<titan::Reciente> m_recientes;
    bool m_todas = false;
    int m_sel = 0;
    int m_scroll = 0;            // filas desplazadas en la lista completa
    Golpe m_sobre;
    QString m_confirmar;         // "reboot"/"poweroff": pulsar otra vez
    QDateTime m_ahora;
    bool m_capaPuesta = false;
};

#endif
