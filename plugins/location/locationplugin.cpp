/**
 * SPDX-FileCopyrightText: 2013 Albert Vaca <albertvaka@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "locationplugin.h"

#include <KLocalizedString>
#include <KPluginFactory>

#include <QDBusConnection>
#include <QDebug>

#include "socketworker.h"
#include <QThread>
#include <core/daemon.h>
#include <core/device.h>
#include <sys/socket.h>

#include "plugin_location_debug.h"

K_PLUGIN_CLASS_WITH_JSON(LocationPlugin, "kdeconnect_location.json")

LocationPlugin::LocationPlugin(QObject *parent, const QVariantList &args):
    KdeConnectPlugin(parent, args)
{
    m_socketWorker = new SocketWorker(this->device()->id());
    m_thread = new QThread();
    m_socketWorker->moveToThread(m_thread);
    connect(m_thread, &QThread::started, m_socketWorker, &SocketWorker::process);
    connect(m_socketWorker, SIGNAL(finished()), m_thread, SLOT(quit()));
    connect(m_socketWorker, SIGNAL(finished()), m_socketWorker, SLOT(deleteLater()));
    connect(m_socketWorker, &SocketWorker::startedListening, this, &LocationPlugin::consumerConnected);
    connect(m_socketWorker, &SocketWorker::stoppedListening, this, &LocationPlugin::consumerDisconnected);
    connect(m_thread, SIGNAL(finished()), m_thread, SLOT(deleteLater()));
    connect(this, SIGNAL(onDataReceived(QString)), m_socketWorker, SLOT(sendToCurrentClient(QString)));
    m_thread->start();
}

void LocationPlugin::consumerConnected() {
    sendLocationRequest(true);
}

void LocationPlugin::consumerDisconnected() {
    sendLocationRequest(false);
}

void LocationPlugin::sendLocationRequest(bool enable) {
    NetworkPacket np(PACKET_TYPE_LOCATION);
    np.set(QStringLiteral("enable"), enable);
    bool success = sendPacket(np);
}

LocationPlugin::~LocationPlugin() {
    if (m_thread != nullptr)
        m_thread->quit();
}

void LocationPlugin::receivePacket(const NetworkPacket &np)
{
    auto a = np.get<QString>(QStringLiteral("nmea"));
    if (m_socketWorker != nullptr)
        onDataReceived(a);
        // m_socketWorker->sendToCurrentClient(a);
}

QString LocationPlugin::dbusPath() const
{
    return QLatin1String("/modules/kdeconnect/devices/%1/location").arg(device()->id());
}

#include "moc_locationplugin.cpp"
#include "locationplugin.moc"
