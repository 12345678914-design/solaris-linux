#ifndef LIGERO_INDICADOR_H
#define LIGERO_INDICADOR_H

#include <QWidget>

class ThemeManager;
class QTimer;

// Indicador de volumen / brillo / micrófono al pulsar sus teclas: una
// cápsula abajo en el centro con el icono y la barra; se va a los 1,6 s.
class Indicador : public QWidget
{
    Q_OBJECT
public:
    explicit Indicador(ThemeManager *tema);
    void mostrar(const QString &tipo, double valor, bool mudo);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    ThemeManager *m_tema;
    QTimer *m_ocultar;
    QString m_tipo;
    double m_valor = 0;
    bool m_mudo = false;
    bool m_capaPuesta = false;
};

#endif
