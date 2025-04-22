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
#include <sstream>
#include <sys/wait.h>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

#include "generated/webcaminterface.h"
#include "plugin_webcam_debug.h"

#include <KNotification>
#include <fstream>
#include <iostream>
#include <unistd.h>

K_PLUGIN_CLASS_WITH_JSON(WebcamPlugin, "kdeconnect_webcam.json")

#define PORT 8087

VirtualWebcamWorker::VirtualWebcamWorker()
    : m_child_pid(-1)

{
    // this->moveToThread(m_thread);

    // TODO: deal with errors
}

VirtualWebcamWorker::~VirtualWebcamWorker()
{
}

void VirtualWebcamWorker::start(const QString &path, const int fps)
{
    this->stop();

    QString inp_address = QString::fromStdString("srt://0.0.0.0:");
    inp_address.append(QString::number(PORT));
    inp_address.append(QString::fromStdString("?transtype=live&latency=0&recv_buffer_size=0"));

    char *const argv[] = {
        "ffmpeg",
        //"-threads", "1",
        "-r",
        QString::number(fps).toLocal8Bit().data(),
        "-flags",
        "low_delay",
        "-fflags",
        "nobuffer",
        "-mode",
        "listener",
        "-i",
        inp_address.toLocal8Bit().data(),
        "-f",
        "v4l2",
        "-pix_fmt",
        "yuv420p",
        //"-vf", "setpts=0",
        path.toLocal8Bit().data(),
        NULL,
    };

    m_child_pid = fork();
    if (m_child_pid == 0) {
        execvp("ffmpeg", argv);
        exit(0);
    } else if (m_child_pid == -1) {
        // TODO: throw error here
    }
}

void VirtualWebcamWorker::stop()
{
    if (m_child_pid > 0) {
        kill(m_child_pid, SIGKILL);
        waitpid(m_child_pid, nullptr, 0);
        m_child_pid = -1;
    }
}

void WebcamPlugin::receivePacket(const NetworkPacket &np)
{
}

QString WebcamPlugin::dbusPath() const
{
    return QLatin1String("/modules/kdeconnect/devices/%1/webcam").arg(device()->id());
}

void WebcamPlugin::startWebcam(const int width, const int height, const int fps, const int rotation)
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
                     });

    sendPacket(np);
}

void WebcamPlugin::stopWebcam()
{
    m_worker.stop();
}

void WebcamPlugin::initVirtualCamera(const int fps)
{
    // TODO: use v4l2loopback-ctl and don't delete any other virtual devices
    int result = std::system(
        "pkexec sh -c \"modprobe -r v4l2loopback && modprobe v4l2loopback devices=1 exclusive_caps=1 card_label='KDEConnect_Virtual_Camera' && sleep 1 && "
        "v4l2loopback-ctl list > /tmp/virtcamdevicelist.txt\"");

    if (result != 0) {
        // TODO: show log error here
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
        KNotification *notif = new KNotification(QStringLiteral("failedCreateVirtualCamera"));
        notif->setComponentName(QStringLiteral("kdeconnect"));
        notif->setText(QStringLiteral("Failed to create virtual camera!"));
        notif->setTitle(QStringLiteral("KDEConnect virtual camera error"));
        notif->sendEvent();
        return;
    }

    m_worker.start(QString::fromStdString(path), fps);
}

#include "webcamplugin.moc"
