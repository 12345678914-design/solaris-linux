#ifndef LIGERO_DOCK_H
#define LIGERO_DOCK_H

#include <QVector>
#include <QWidget>

// Nombre de la app encima del icono al pasar el ratón (superficie propia:
// los QToolTip no salen sobre una capa layer-shell).
class Etiqueta : public QWidget
{
public:
    explicit Etiqueta(class ThemeManager *tema);
    void mostrarEn(const QString &texto, int centroX, int sobreAbajo);
protected:
    void paintEvent(QPaintEvent *) override;
private:
    class ThemeManager *m_tema;
    QString m_texto;
};

class ThemeManager;
class MonitorTareas;
class QFileSystemWatcher;
class QTimer;
class Etiqueta;
class Emergente;

// Dock: las apps fijadas (~/.config/titan/dock_pinned.json, el mismo fichero
// que titan-shell) y las abiertas. Clic: abrir, traer delante o minimizar
// (como la barra de Windows). Clic derecho: fijar/quitar, nueva ventana,
// cerrar. Sin animaciones: el icono abierto lleva un punto debajo.
class Dock : public QWidget
{
    Q_OBJECT
public:
    explicit Dock(ThemeManager *tema, MonitorTareas *tareas, QWidget *padre = nullptr);
    void mostrar();

    struct Elemento {
        QString appId, nombre, icono, exec;
        bool fijada = false;
        bool activa = false;
        QVector<quintptr> ventanas;
        qint64 lanzadaEn = 0;
    };

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void enterEvent(QEnterEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void leaveEvent(QEvent *) override;
    bool event(QEvent *) override;

private:
    void cargarFijadas();
    void guardarFijadas();
    void recomponer();
    void ajustarTamano();
    int indiceEn(const QPoint &p) const;
    QRect rectIcono(int i) const;
    void pulsar(int i);
    void menu(int i, const QPoint &donde);
    void lanzar(const Elemento &e);

    ThemeManager *m_tema;
    MonitorTareas *m_tareas;
    QFileSystemWatcher *m_vigia;
    QVector<Elemento> m_fijadas;
    QVector<Elemento> m_elementos;
    int m_sobre = -1;
    int m_separador = -1;     // índice antes del que va la raya (apps no fijadas)
    quintptr m_ultimaActiva = 0;
    Etiqueta *m_etiqueta;
    Emergente *m_emergente = nullptr;
    QTimer *m_retrasoEtiqueta;
};

#endif
