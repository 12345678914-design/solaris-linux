#ifndef LIGERO_FONDO_H
#define LIGERO_FONDO_H

#include <QImage>
#include <QWidget>

class ThemeManager;

// Fondo de pantalla (capa de fondo). La foto se decodifica YA a la medida de
// la pantalla (QImageReader::setScaledSize: un JPEG de 3200 px se lee a 1366
// sin pasar por el tamaño completo) y se guarda: repintar es copiar memoria.
class Fondo : public QWidget
{
    Q_OBJECT
public:
    explicit Fondo(ThemeManager *tema, QWidget *padre = nullptr);
    void mostrar();

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;

private:
    void cargar();
    ThemeManager *m_tema;
    QImage m_imagen;
    QString m_cargada;
};

#endif
