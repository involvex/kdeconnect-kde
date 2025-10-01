/**
 * SPDX-FileCopyrightText: 2025 Daniels Šatcs <dev@dshatz.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "socketworker.h"
#include "QDir"
#include "QFile"
#include "QLocalServer"
#include "plugin_geolocation_debug.h"
#include <QLocalSocket>
#include <QStandardPaths>
#include <cstdlib>
#include <pwd.h>
#include <sys/stat.h>

SocketWorker::SocketWorker()
{
}

SocketWorker::~SocketWorker()
{
    m_localServer->close();
}

void SocketWorker::process()
{
    m_localServer = new QLocalServer(this);
    QString sockPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QDir sockDir = QDir(sockPath);
    QString socketFilePath = sockDir.filePath(QStringLiteral("kdeconnect-NEMA-") + this->deviceId + QStringLiteral(".sock"));
    QFile socketFile(socketFilePath);
    if (socketFile.exists()) {
        socketFile.remove();
    }
    qDebug() << "Using socket file: " << socketFile.fileName();
    if (!m_localServer->listen(socketFile.fileName())) {
        qFatal() << m_localServer->errorString();
        qFatal("Failed to listen on socket server");
        exit(1);
    } else {
        qWarning() << m_localServer->fullServerName();
    }
    connect(m_localServer, SIGNAL(newConnection()), this, SLOT(slotNewConnection()));
    socketFile.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadOther | QFile::WriteOther);
}

void SocketWorker::slotNewConnection()
{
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

void SocketWorker::sendToCurrentClient(const QString string)
{
    if (m_socket != nullptr && m_socket->isWritable()) {
        sendToClient(m_socket, string);
    }
}

void SocketWorker::slotDisconnected()
{
    disconnect(m_socket, SIGNAL(disconnected()), this, SLOT(slotDisconnected()));
    this->stoppedListening();
    qWarning() << "Connection closed";
}

void SocketWorker::sendToClient(QLocalSocket *localSocket, const QString &string)
{
    localSocket->write(string.toLatin1());
}