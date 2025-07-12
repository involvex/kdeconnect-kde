/**
 * SPDX-FileCopyrightText: 2025 Yuki Joou <yukijoou@kemonomimi.gay>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

import QtQuick
import QtQuick.Effects

Item {
    id: root
    default required property var target
    property int radius: 5

    width: target.width
    height: target.height

    MultiEffect {
        source: target

        width: target.width
        height: target.height

        maskEnabled: true
        maskSource: mask
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1.0
    }

    Item {
        id: mask
        width: target.width
        height: target.height
        layer.enabled: true
        layer.smooth: true
        visible: false
        Rectangle {
            width: parent.width
            height: parent.height
            radius: root.radius
        }
    }

    Component.onCompleted: target.visible = false
}
