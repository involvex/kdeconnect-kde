//
// Created by dshatz on 25.17.2.
//


#include "socketworker.h"
#include "QLocalSocket"
#include "QTime"
#include "QFile"
#include "QDir"
#include "QLocalServer"
#include "plugin_location_debug.h"
#include <pwd.h>
#include <sys/stat.h>
#include <cstdlib>

SocketWorker::SocketWorker(): QObject() {

}

SocketWorker::~SocketWorker() {
    m_localServer->close();
}

void SocketWorker::process() {
    m_localServer = new QLocalServer(this);
    const char* homeDir = std::getenv("HOME");
    QString dirPath = QStringLiteral("/usr/share/kdeconnect/");
    QDir dir(dirPath);
    if (dir.mkpath(QStringLiteral("."))) {
        auto name = dirPath + QStringLiteral("gps.sock");
        QFile socketFile(name);
        if (socketFile.exists()) {
            socketFile.remove();
        }
        qWarning(KDECONNECT_PLUGIN_LOCATION) << "Using socket file: " << socketFile.fileName();
        if (!m_localServer->listen(name)) {
            qFatal() << m_localServer->errorString();
            qFatal("Failed to listen on socket server");
            exit(1);
        } else {
            qWarning() << m_localServer->fullServerName();
        }
        connect(m_localServer, SIGNAL(newConnection()), this, SLOT(slotNewConnection()));
        socketFile.setPermissions(QFile::ReadOther | QFile::WriteOther);
    }
}

void SocketWorker::slotNewConnection() {
    qWarning() << "Incoming connection";
    if (m_socket != nullptr && m_socket->isOpen()) {
        m_socket->disconnectFromServer();
        m_socket->waitForDisconnected();
        m_socket->close();
    }
    if (m_localServer->hasPendingConnections()) {
        m_socket = m_localServer->nextPendingConnection();
        qWarning() << "Established new connection";
        connect(m_socket, SIGNAL(disconnected()), this, SLOT(slotDisconnected()));
        this->startedListening();
    }

}

void SocketWorker::sendToCurrentClient(const QString string) {
    if (m_socket != nullptr && m_socket->isWritable()) {
        sendToClient(m_socket, string);
    }
}

void SocketWorker::slotDisconnected() {
    disconnect(m_socket, SIGNAL(disconnected()), this, SLOT(slotDisconnected()));
    this->stoppedListening();
//    m_socket->deleteLater();
    qWarning() << "Connection closed";
}

void SocketWorker::sendToClient(QLocalSocket* localSocket, const QString& string)
{
    localSocket->write(string.toLatin1());
}