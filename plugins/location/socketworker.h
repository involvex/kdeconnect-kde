#include "QLocalServer"
#include "QObject"

#include <device.h>
//
// Created by dshatz on 25.17.2.
//

#ifndef SOCKETWORKER_H
#define SOCKETWORKER_H


class SocketWorker : public QObject {
    Q_OBJECT
public:
    SocketWorker();
    explicit SocketWorker(QString id)
        : deviceId(id)
    {
    }
    ~SocketWorker();

public Q_SLOTS:
    void process();
    void slotNewConnection();
    void slotDisconnected();
    void sendToCurrentClient(QString string);
Q_SIGNALS:
        void finished();
        void startedListening();
        void stoppedListening();
        void error(QString err);
private:
    // add your variables here
    QLocalServer *m_localServer;
    QLocalSocket *m_socket = nullptr;
    QString deviceId;

    void sendToClient(QLocalSocket* localSocket, const QString& string);
};


#endif //SOCKETWORKER_H
