/**
 * SPDX-FileCopyrightText: 2025 Daniels Šatcs <dev@dshatz.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "socketworker.h"

#include <core/kdeconnectplugin.h>
#define PACKET_TYPE_LOCATION_REQUEST QStringLiteral("kdeconnect.geolocation.request")
#define PACKET_TYPE_LOCATION_NMEA QStringLiteral("kdeconnect.geolocation.nmea")

class GeolocationPlugin : public KdeConnectPlugin
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.kdeconnect.device.geolocation")

public:
    using KdeConnectPlugin::KdeConnectPlugin;
    explicit GeolocationPlugin(QObject *parent, const QVariantList &args);
    ~GeolocationPlugin();
    void receivePacket(const NetworkPacket &np) override;
    QString dbusPath() const override;
public Q_SLOTS:
    void consumerConnected();
    void consumerDisconnected();
Q_SIGNALS:
    void onDataReceived(const QString data);

private:
    SocketWorker *m_socketWorker = nullptr;
    QThread *m_thread;

    void sendLocationRequest(bool enableLocation);
};
