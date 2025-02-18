/**
 * SPDX-FileCopyrightText: 2013 Albert Vaca <albertvaka@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "generated/systeminterfaces/geoclueroot.h"
#include "generated/systeminterfaces/geoclueposition.h"
#include "socketworker.h"

#include <core/kdeconnectplugin.h>
#define PACKET_TYPE_LOCATION QStringLiteral("kdeconnect.location")

class LocationPlugin : public KdeConnectPlugin
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.kdeconnect.device.location")

public:
    using KdeConnectPlugin::KdeConnectPlugin;
    explicit LocationPlugin(QObject *parent, const QVariantList &args);
    ~LocationPlugin();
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
