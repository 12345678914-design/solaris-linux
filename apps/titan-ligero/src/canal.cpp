#include "canal.h"

#include <QLocalServer>
#include <QLocalSocket>

Canal::Canal(QObject *padre)
    : QObject(padre)
    , m_servidor(new QLocalServer(this))
{
}

bool Canal::escuchar()
{
    const QString nombre = QStringLiteral("titan-shell-ipc-") + qEnvironmentVariable("USER");
    QLocalSocket prueba;
    prueba.connectToServer(nombre);
    if (prueba.waitForConnected(200))
        return false;   // titan-shell está vivo: es el suyo
    QLocalServer::removeServer(nombre);   // restos de una sesión anterior
    m_servidor->setSocketOptions(QLocalServer::UserAccessOption);
    if (!m_servidor->listen(nombre))
        return false;
    connect(m_servidor, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *c = m_servidor->nextPendingConnection()) {
            auto leer = [this, c] {
                const QList<QByteArray> lineas = c->readAll().split('\n');
                for (const QByteArray &l : lineas) {
                    const QString o = QString::fromUtf8(l).trimmed();
                    if (!o.isEmpty())
                        emit orden(o);
                }
            };
            connect(c, &QLocalSocket::readyRead, c, leer);
            connect(c, &QLocalSocket::disconnected, c, &QObject::deleteLater);
            leer();
        }
    });
    return true;
}
