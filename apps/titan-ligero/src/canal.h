#ifndef LIGERO_CANAL_H
#define LIGERO_CANAL_H

#include <QObject>
#include <QString>

class QLocalServer;

// Las órdenes de los atajos de teclado ("titan-shell --toggle-launcher",
// "titan-shell --tecla volumen-subir"...) llegan por el canal local
// titan-shell-ipc-$USER. En la sesión ligera titan-shell no está, así que lo
// escucha titan-ligero y los mismos atajos de labwc sirven para los dos.
// Si titan-shell ya está escuchando, no se toca.
class Canal : public QObject
{
    Q_OBJECT
public:
    explicit Canal(QObject *padre = nullptr);
    bool escuchar();

signals:
    void orden(const QString &orden);

private:
    QLocalServer *m_servidor;
};

#endif
