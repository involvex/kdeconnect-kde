/*
 * SPDX-FileCopyrightText: 2025 Adam Fallon <adam.eric.fallon@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.Page
{
    property QtObject pluginInterface
    property QtObject device

    id: root
    title: i18nd("kdeconnect-app", "Webcam")

    ColumnLayout {
        Label {
            text: root.pluginInterface.isRunning ? i18nd("kdeconnect-app", "Webcam is active") : i18nd("kdeconnect-app", "Webcam is not active")
        }

        RowLayout {
            Button {
                text: root.pluginInterface.isRunning ? i18nd("kdeconnect-app", "Stop") : i18nd("kdeconnect-app", "Start")
                onClicked: {
                    if (root.pluginInterface.isRunning) {
                        root.pluginInterface.stopWebcam();
                    } else {
                        root.pluginInterface.startWebcam(widthField.value, heightField.value, fpsField.value, rotationButtonGroup.checkedButton.rotateOption, bitrateField.value * 1000, portField.value);
                    }
                }
            }
        }


        Kirigami.FormLayout {
            enabled: !root.pluginInterface.isRunning
            SpinBox {
                id: widthField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Width:")
                from: 1
                to: 9999
                value: 640
                textFromValue: (value) => {
                    return value;
                }
            }
            SpinBox {
                id: heightField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Height:")
                from: 1
                to: 9999
                value: 480
                textFromValue: (value) => {
                    return value;
                }
            }
            SpinBox {
                id: fpsField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "FPS:")
                from: 1
                to: 120
                value: 30
            }
            ButtonGroup {
                id: rotationButtonGroup
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Rotation:")
                buttons: rotationRow.children
            }
            Row {
                id: rotationRow
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Rotation:")

                Button {
                    readonly property int rotateOption: 0
                    checked: true
                    id: rotate0
                    checkable: true
                    width: Kirigami.Units.gridUnit * 3
                    height: width
                    icon.source: "webcam"
                    icon.width: Kirigami.Units.gridUnit * 2
                    icon.height: Kirigami.Units.gridUnit * 2
                }

                Button {
                    readonly property int rotateOption: 1
                    id: rotate90
                    checkable: true
                    width: Kirigami.Units.gridUnit * 3
                    height: width
                    icon.source: "webcam"
                    icon.width: Kirigami.Units.gridUnit * 2
                    icon.height: Kirigami.Units.gridUnit * 2
                    rotation: 90
                }

                Button {
                    readonly property int rotateOption: 2
                    id: rotate180
                    checkable: true
                    width: Kirigami.Units.gridUnit * 3
                    height: width
                    icon.source: "webcam"
                    icon.width: Kirigami.Units.gridUnit * 2
                    icon.height: Kirigami.Units.gridUnit * 2
                    rotation: 180
                }

                Button {
                    readonly property int rotateOption: 3
                    id: rotate270
                    checkable: true
                    width: Kirigami.Units.gridUnit * 3
                    height: width
                    icon.source: "webcam"
                    icon.width: Kirigami.Units.gridUnit * 2
                    icon.height: Kirigami.Units.gridUnit * 2
                    rotation: 270
                }
            }
            SpinBox {
                id: bitrateField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Bitrate (kbps):")
                from: 1
                to: 99999
                value: 2000
            }
            SpinBox {
                id: portField
                Kirigami.FormData.label: i18nd("kdeconnect-app", "Port:")
                from: 0
                to: 65535
                value: 8087
                textFromValue: (value) => {
                    return value;
                }
            }
            Button {
                text: i18n("Reload virtual webcam driver")
                onClicked: {
                    root.pluginInterface.reloadWebcamDriver();
                }
            }
        }

    }
}

