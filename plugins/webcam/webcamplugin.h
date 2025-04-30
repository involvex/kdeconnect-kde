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

#include <KLocalizedString>
#include <core/kdeconnectplugin.h>
#include <qthread.h>
#include <qtimer.h>
#include <qtmetamacros.h>

#define PACKET_TYPE_WEBCAM_REQUEST QStringLiteral("kdeconnect.webcam.request_stream")
#define VIRTUAL_SINK_NAME QStringLiteral("kdeconnect_virtual_sink")
#define VIRTUAL_SOURCE_NAME QStringLiteral("kdeconnect_virtual_mic")

class VirtualWebcamWorker : public QObject
{
    Q_OBJECT

public:
    VirtualWebcamWorker();
    ~VirtualWebcamWorker();

public Q_SLOTS:
    void start(const QString &path, int fps, int port);
    void stop();
    bool isRunning() const;

Q_SIGNALS:
    void started();
    void stopped();
    void error(QString err);

private Q_SLOTS:
    void handleChildProcessEnding();

private:
    int m_child_pid;
    QTimer m_timer;

    void startVirtualMicrophone();
};

class WebcamPlugin : public KdeConnectPlugin
{
    Q_OBJECT
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY isRunningChanged)
    Q_CLASSINFO("D-Bus Interface", "org.kde.kdeconnect.device.webcam")

public:
    using KdeConnectPlugin::KdeConnectPlugin;

    explicit WebcamPlugin(QObject *parent, const QVariantList &args);
    ~WebcamPlugin() override;

    Q_SCRIPTABLE void startWebcam(int width, int height, int fps, int rotation, int bitrate, int port);
    Q_SCRIPTABLE void stopWebcam();
    Q_SCRIPTABLE void reloadWebcamDriver();

    QString dbusPath() const override;

    bool isRunning() const;

Q_SIGNALS:
    Q_SCRIPTABLE void isRunningChanged();

private:
    VirtualWebcamWorker m_worker;
    QString initVirtualCamera();

private Q_SLOTS:
    void onWebcamWorkerStarted();
    void onWebcamWorkerStopped();
    void onWebcamError(QString err);
};
