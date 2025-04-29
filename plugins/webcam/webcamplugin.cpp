/**
 * SPDX-FileCopyrightText: 2025 Adam Fallon <adam.eric.fallon@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */
#include "webcamplugin.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QNetworkInterface>
#include <csignal>
#include <cstdlib>
#include <knotification.h>
#include <qdbusconnectioninterface.h>

#include <KPluginFactory>

#include <core/device.h>
#include <core/kdeconnectplugin.h>
#include <dbushelper.h>
#include <qhostaddress.h>
#include <qloggingcategory.h>

#include <cstdlib>

#include <qnetworkinterface.h>
#include <qstringliteral.h>
#include <qtmetamacros.h>
#include <sstream>
#include <sys/wait.h>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

#include <KF6/KF6PulseAudioQt/PulseAudioQt/context.h>
#include <KF6/KF6PulseAudioQt/PulseAudioQt/sink.h>
#include <KF6/KF6PulseAudioQt/PulseAudioQt/source.h>

#include <KNotification>
#include <fstream>
#include <unistd.h>

#include <core/daemon.h>

K_PLUGIN_CLASS_WITH_JSON(WebcamPlugin, "kdeconnect_webcam.json")

#define PORT 8087

VirtualWebcamWorker::VirtualWebcamWorker()
    : m_child_pid(-1)
{
    QObject::connect(&m_timer, &QTimer::timeout, this, &VirtualWebcamWorker::handleChildProcessEnding);
    m_timer.start(2000);
}

VirtualWebcamWorker::~VirtualWebcamWorker()
{
    stop();
}

void VirtualWebcamWorker::start(const QString &path, const int fps)
{
    using namespace PulseAudioQt;

    stop();
    startVirtualMicrophone();

    QString inp_address = QString::fromStdString("srt://0.0.0.0:");
    inp_address.append(QString::number(PORT));
    inp_address.append(QString::fromStdString("?transtype=live&latency=0&recv_buffer_size=0&timeout=10000000"));

    setenv("PULSE_SINK", "kdeconnect_virtual_sink", 1);
    m_child_pid = fork();
    if (m_child_pid == 0) {
        char *const argv[] = {
            const_cast<char *>("ffmpeg"),
            const_cast<char *>("-r"),
            QString::number(fps).toLocal8Bit().data(),
            const_cast<char *>("-flags"),
            const_cast<char *>("low_delay"),
            const_cast<char *>("-fflags"),
            const_cast<char *>("nobuffer"),
            const_cast<char *>("-mode"),
            const_cast<char *>("listener"),
            const_cast<char *>("-i"),
            inp_address.toLocal8Bit().data(),
            const_cast<char *>("-map"),
            const_cast<char *>("0:v"),
            const_cast<char *>("-f"),
            const_cast<char *>("v4l2"),
            const_cast<char *>("-pix_fmt"),
            const_cast<char *>("yuv420p"),
            path.toLocal8Bit().data(),
            const_cast<char *>("-map"),
            const_cast<char *>("0:a"),
            const_cast<char *>("-f"),
            const_cast<char *>("pulse"),
            const_cast<char *>("\"KDE Connect webcam audio\""),
            NULL,
        };

        execvp("ffmpeg", argv);
        exit(0);
    } else if (m_child_pid == -1) {
        Q_EMIT error(i18n("Failed to start webcam stream. Make sure ffmpeg is installed correctly"));
        return;
    }

    Q_EMIT started();
}

void VirtualWebcamWorker::stop()
{
    if (isRunning()) {
        kill(m_child_pid, SIGKILL);
        waitpid(m_child_pid, nullptr, 0);
        m_child_pid = -1;
        Q_EMIT stopped();
    }
}

void VirtualWebcamWorker::startVirtualMicrophone()
{
    using namespace PulseAudioQt;
    Context *pa_ctx = Context::instance();

    bool sink_exists = false;
    for (Sink *sink : pa_ctx->sinks()) {
        if (sink->properties().value(QLatin1String("node.name")) == VIRTUAL_SINK_NAME) {
            sink_exists = true;
            break;
        }
    }

    bool src_exists = false;
    for (Source *source : pa_ctx->sources()) {
        if (source->properties().value(QLatin1String("node.name")) == VIRTUAL_SOURCE_NAME) {
            src_exists = true;
            break;
        }
    }

    if (!sink_exists) {
        pa_ctx->loadModule(QStringLiteral("module-null-sink"),
                           QStringLiteral("sink_name=") + VIRTUAL_SINK_NAME + QStringLiteral(" sink_properties=device.description=KdeConnectVirtualSink"));
    }

    if (!src_exists) {
        pa_ctx->loadModule(QStringLiteral("module-remap-source"),
                           QStringLiteral("master=") + VIRTUAL_SINK_NAME + QStringLiteral(".monitor source_name=") + VIRTUAL_SOURCE_NAME
                               + QStringLiteral(" source_properties=device.description=KdeConnectVirtualMic"));
    }
}

bool VirtualWebcamWorker::isRunning() const
{
    return m_child_pid > 0;
}

void VirtualWebcamWorker::handleChildProcessEnding()
{
    if (!isRunning()) {
        return;
    }

    int status;
    pid_t result = waitpid(m_child_pid, &status, WNOHANG);
    if (result != 0) {
        stop();
    }
}

WebcamPlugin::WebcamPlugin(QObject *parent, const QVariantList &args)
    : KdeConnectPlugin(parent, args)
{
    QObject::connect(&m_worker, &VirtualWebcamWorker::started, this, &WebcamPlugin::onWebcamWorkerStarted);
    QObject::connect(&m_worker, &VirtualWebcamWorker::stopped, this, &WebcamPlugin::onWebcamWorkerStopped);
    QObject::connect(&m_worker, &VirtualWebcamWorker::error, this, &WebcamPlugin::onWebcamError);
}

WebcamPlugin::~WebcamPlugin()
{
    stopWebcam();
}

QString WebcamPlugin::dbusPath() const
{
    return QLatin1String("/modules/kdeconnect/devices/%1/webcam").arg(device()->id());
}

void WebcamPlugin::startWebcam(const int width, const int height, const int fps, const int rotation, const int bitrate)
{
    stopWebcam();
    initVirtualCamera(fps);

    const QHostAddress localhost = QHostAddress(QHostAddress::LocalHost);
    QVector<QString> possible_addresses;

    for (const QNetworkInterface &iface : QNetworkInterface::allInterfaces()) {
        int flags = iface.flags();
        if (!(flags & QNetworkInterface::IsUp) || (flags & QNetworkInterface::IsLoopBack)) {
            continue;
        }

        for (const QHostAddress &addr : iface.allAddresses()) {
            if (addr.protocol() != QAbstractSocket::IPv4Protocol)
                continue;
            possible_addresses.push_back(addr.toString());
        }
    }

    NetworkPacket np(PACKET_TYPE_WEBCAM,
                     {
                         {QLatin1String("addresses"), possible_addresses},
                         {QLatin1String("port"), PORT},
                         {QLatin1String("width"), width},
                         {QLatin1String("height"), height},
                         {QLatin1String("fps"), fps},
                         {QLatin1String("rotation"), rotation},
                         {QLatin1String("bitrate"), bitrate},
                     });

    sendPacket(np);
}

void WebcamPlugin::stopWebcam()
{
    m_worker.stop();
}

void WebcamPlugin::initVirtualCamera(const int fps)
{
    const QString error_str =
        i18n("Failed to start virtual camera (make sure v4l2loopback is installed correctly, or temporarily disable applications using the webcam)");
    // TODO: use v4l2loopback-ctl and don't delete any other virtual devices
    int result = std::system(
        "pkexec sh -c \"modprobe -r v4l2loopback && modprobe v4l2loopback devices=1 exclusive_caps=1 card_label='KDEConnect_Virtual_Camera' && sleep 1 && "
        "v4l2loopback-ctl list > /tmp/virtcamdevicelist.txt\"");

    if (result != 0) {
        Q_EMIT onWebcamError(error_str);
        return;
    }

    // getting device path
    std::ifstream dev_list("/tmp/virtcamdevicelist.txt");
    std::string line;
    std::string path = "";
    while (getline(dev_list, line)) {
        std::istringstream ss(line);

        std::string temp_path;
        ss >> temp_path;
        ss >> temp_path;

        std::string temp;
        ss >> temp;
        if (temp == "KDEConnect_Virtual_Camera") {
            path = temp_path;
            break;
        }
    }

    if (path == "") {
        Q_EMIT onWebcamError(error_str);
        return;
    }

    m_worker.start(QString::fromStdString(path), fps);
}

bool WebcamPlugin::isRunning() const
{
    return m_worker.isRunning();
}

void WebcamPlugin::onWebcamWorkerStarted()
{
    Daemon::instance()->sendSimpleNotification(QStringLiteral("webcamStreamStarting"),
                                               device()->name(),
                                               i18n("Starting webcam stream"),
                                               QStringLiteral("webcam"));
    Q_EMIT isRunningChanged();
}

void WebcamPlugin::onWebcamWorkerStopped()
{
    Daemon::instance()->sendSimpleNotification(QStringLiteral("webcamStreamStopped"),
                                               device()->name(),
                                               i18n("Stopped webcam stream"),
                                               QStringLiteral("webcam"));
    Q_EMIT isRunningChanged();
}

void WebcamPlugin::onWebcamError(QString err)
{
    Daemon::instance()->reportError(i18n("KDE Connect Webcam"), err);
    Q_EMIT isRunningChanged();
}

#include "webcamplugin.moc"
