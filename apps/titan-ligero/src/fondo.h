#ifndef LIGERO_FONDO_H
#define LIGERO_FONDO_H

#include <QImage>
#include <QList>
#include <QWidget>

class QFileSystemWatcher;

class ThemeManager;

// Fondo de pantalla (capa de fondo). La foto se decodifica YA a la medida de
// la pantalla (QImageReader::setScaledSize: un JPEG de 3200 px se lee a 1366
// sin pasar por el tamaño completo) y se guarda: repintar es copiar memoria.
// Encima, los iconos de la carpeta Escritorio (a la derecha, como en
// titan-shell): un clic elige, doble clic abre.
class Fondo : public QWidget
{
    Q_OBJECT
public:
    explicit Fondo(ThemeManager *tema, QWidget *padre = nullptr);
    void mostrar();

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;

private:
    struct Icono { QString ruta, nombre, icono, exec; };
    void cargar();
    void leerEscritorio();
    QRect rectIcono(int i) const;
    int iconoEn(const QPoint &p) const;
    QList<Icono> m_iconos;
    QFileSystemWatcher *m_vigia = nullptr;
    int m_elegido = -1;
    ThemeManager *m_tema;
    QImage m_imagen;
    QString m_cargada;
};

#endif
