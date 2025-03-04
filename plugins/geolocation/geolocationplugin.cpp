/**
 * SPDX-FileCopyrightText: 2025 Daniels Šatcs <dev@dshatz.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "geolocationplugin.h"

#include <KLocalizedString>
#include <KPluginFactory>

#include <QDBusConnection>
#include <QDebug>

#include "socketworker.h"
#include <QThread>
#include <core/daemon.h>
#include <core/device.h>
#include <sys/socket.h>

#include "plugin_geolocation_debug.h"

K_PLUGIN_CLASS_WITH_JSON(GeolocationPlugin, "kdeconnect_geolocation.json")

GeolocationPlugin::GeolocationPlugin(QObject *parent, const QVariantList &args)
    : KdeConnectPlugin(parent, args)
{
    m_socketWorker = new SocketWorker(this->device()->id());
    m_thread = new QThread();
    m_socketWorker->moveToThread(m_thread);
    connect(m_thread, &QThread::started, m_socketWorker, &SocketWorker::process);
    connect(m_socketWorker, SIGNAL(finished()), m_thread, SLOT(quit()));
    connect(m_socketWorker, SIGNAL(finished()), m_socketWorker, SLOT(deleteLater()));
    connect(m_socketWorker, &SocketWorker::startedListening, this, &GeolocationPlugin::consumerConnected);
    connect(m_socketWorker, &SocketWorker::stoppedListening, this, &GeolocationPlugin::consumerDisconnected);
    connect(m_thread, SIGNAL(finished()), m_thread, SLOT(deleteLater()));
    connect(this, SIGNAL(onDataReceived(QString)), m_socketWorker, SLOT(sendToCurrentClient(QString)));
    m_thread->start();
}

void GeolocationPlugin::consumerConnected()
{
    sendLocationRequest(true);
}

void GeolocationPlugin::consumerDisconnected()
{
    sendLocationRequest(false);
}

void GeolocationPlugin::sendLocationRequest(bool enable)
{
    NetworkPacket np(PACKET_TYPE_LOCATION_REQUEST);
    np.set(QStringLiteral("enable"), enable);
    sendPacket(np);
}

GeolocationPlugin::~GeolocationPlugin()
{
    if (m_thread != nullptr)
        m_thread->quit();
}

void GeolocationPlugin::receivePacket(const NetworkPacket &np)
{
    auto a = np.get<QString>(QStringLiteral("nmea"));
    if (m_socketWorker != nullptr)
        onDataReceived(a);
}

QString GeolocationPlugin::dbusPath() const
{
    return QLatin1String("/modules/kdeconnect/devices/%1/geolocation").arg(device()->id());
}

#include "geolocationplugin.moc"
#include "moc_geolocationplugin.cpp"
