/*
 * SPDX-FileCopyrightText: 2025 Adam Fallon <adam.eric.fallon@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtMultimedia
import org.kde.kirigami as Kirigami
import org.kde.kdeconnect

Kirigami.Page
{
    property QtObject pluginInterface
    property QtObject device

    id: root
    title: i18nd("kdeconnect-app", "Webcam")

    ColumnLayout {
        RowLayout {
            Button {
                text: i18nd("kdeconnect-app", "Load")
                onClicked: {
                    root.pluginInterface.startWebcam(widthField.value, heightField.value, fpsField.value, rotationField.currentIndex, bitrateField.value * 1000);
                }
            }

            Button {
                text: i18nd("kdeconnect-app", "Stop")
                onClicked: {
                    root.pluginInterface.stopWebcam();
                }
            }
        }


        Kirigami.FormLayout {
            SpinBox {
                id: widthField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Width:")
                from: 1
                to: 9999
                value: 640
            }
            SpinBox {
                id: heightField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Height:")
                from: 1
                to: 9999
                value: 480
            }
            SpinBox {
                id: fpsField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "FPS:")
                from: 1
                to: 120
                value: 30
            }
            ComboBox {
                id: rotationField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Rotation:")
                model: [
                    i18nd("kdeconnect-app", "0° (vertical upright)"),
                    i18nd("kdeconnect-app", "90°"),
                    i18nd("kdeconnect-app", "180°"),
                    i18nd("kdeconnect-app", "270°")
                ]
            }
            SpinBox {
                id: bitrateField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Bitrate (kbps):")
                from: 1
                to: 99999
                value: 2000
            }
        }

    }
}

