// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window

// Close, minimize and maximize, the same as in the rest of Vitro.
Row {
    id: buttons
    required property Window window
    spacing: 8
    readonly property bool maximized: window.visibility === Window.Maximized
    HoverHandler { id: hover }

    Repeater {
        model: [{ color: "#ff5f57", name: qsTr("Close") }, { color: "#febc2e", name: qsTr("Minimize") }, { color: "#28c840", name: qsTr("Maximize") }]
        Rectangle {
            id: button
            required property int index
            required property var modelData
            width: 13
            height: 13
            radius: 6.5
            readonly property color base: buttons.window.active || hover.hovered ? modelData.color : Theme.dark ? "#5f5f63" : "#cdcdd1"
            color: area.pressed ? Qt.darker(base, 1.2) : base
            border.width: 0.5
            border.color: Qt.rgba(0, 0, 0, 0.16)
            Accessible.role: Accessible.Button
            Accessible.name: modelData.name
            Accessible.onPressAction: act()
            function act() {
                if (index === 0)
                    buttons.window.close();
                else if (index === 1)
                    buttons.window.showMinimized();
                else if (buttons.maximized)
                    buttons.window.showNormal();
                else
                    buttons.window.showMaximized();
            }
            Item {
                anchors.fill: parent
                visible: hover.hovered
                rotation: button.index === 0 ? 45 : 0
                Rectangle { anchors.centerIn: parent; width: 7.4; height: 1.3; radius: 0.6; color: Qt.rgba(0, 0, 0, 0.6); antialiasing: true }
                Rectangle { anchors.centerIn: parent; width: 1.3; height: 7.4; radius: 0.6; color: Qt.rgba(0, 0, 0, 0.6); antialiasing: true
                    visible: button.index === 0 || (button.index === 2 && !buttons.maximized) }
            }
            MouseArea {
                id: area
                anchors.fill: parent
                anchors.margins: -3
                onClicked: button.act()
            }
        }
    }
}
