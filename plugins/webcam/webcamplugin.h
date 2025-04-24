/**
 * SPDX-FileCopyrightText: 2025 Adam Fallon <adam.eric.fallon@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include <KF6/KF6PulseAudioQt/PulseAudioQt/context.h>
#include <KNotification>
#include <QDBusServiceWatcher>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSharedPointer>
#include <QString>

#include <core/kdeconnectplugin.h>
#include <qthread.h>
#include <qtmetamacros.h>

#define PACKET_TYPE_WEBCAM QStringLiteral("kdeconnect.webcam")
#define VIRTUAL_SINK_NAME QStringLiteral("kdeconnect_virtual_sink")
#define VIRTUAL_SOURCE_NAME QStringLiteral("kdeconnect_virtual_mic")

class VirtualWebcamWorker : public QObject
{
    Q_OBJECT

public:
    VirtualWebcamWorker();
    ~VirtualWebcamWorker();

public Q_SLOTS:
    void start(const QString &path, const int fps);
    void stop();

Q_SIGNALS:
    void finished();
    void error(QString err);

private:
    int m_child_pid;

    void startVirtualMicrophone();
};

class WebcamPlugin : public KdeConnectPlugin
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.kdeconnect.device.webcam")

public:
    using KdeConnectPlugin::KdeConnectPlugin;

    Q_SCRIPTABLE void startWebcam(const int width, const int height, const int fps, const int rotation, const int bitrate);
    Q_SCRIPTABLE void stopWebcam();

    void receivePacket(const NetworkPacket &np) override;
    QString dbusPath() const override;

private:
    VirtualWebcamWorker m_worker;

    void initVirtualCamera(const int fps);
};
