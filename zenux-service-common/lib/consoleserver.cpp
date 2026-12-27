#include "consoleserver.h"

void ConsoleServer::open(int portNo)
{
    if (!isOpen()) {
        if (m_server == nullptr) {
            m_server = new QTcpServer(this);
            m_server->setMaxPendingConnections(1); // we only accept 1 client to connect
            connect(m_server, &QTcpServer::newConnection, this, &ConsoleServer::onClientConnected);
        }
        m_server->listen(QHostAddress::AnyIPv4, portNo);
    }
}

bool ConsoleServer::isOpen() const
{
    return m_server != nullptr && m_server->isListening();
}

void ConsoleServer::close()
{
    // Current behaviour: an open client connection is not closed and continues to
    // work after next open - maybe not the worst for wibbly wobbly schnubbels
    if (m_server)
        m_server->close();
}

QTcpSocket *ConsoleServer::getSocket()
{
    return m_socket;
}

void ConsoleServer::onClientConnected()
{
    qInfo("External SCPI Client connected");
    m_socket = m_server->nextPendingConnection();
    connect(m_socket, &QIODevice::readyRead, this, &ConsoleServer::onDataReceived);
    connect(m_socket, &QAbstractSocket::disconnected, this, &ConsoleServer::onDisconnect);
}

void ConsoleServer::onDataReceived()
{
    QString input;
    while ( m_socket->canReadLine() )
        input += m_socket->readLine();
    input.remove('\r'); // we remove cr lf
    input.remove('\n');
    qInfo("External SCPI command: %s", qPrintable(input));
    emit sigLinesReceived(input);
}

void ConsoleServer::onDisconnect()
{
    qInfo("External SCPI Client disconnected");
    disconnect(m_socket, 0, 0, 0); // we disconnect everything
}
