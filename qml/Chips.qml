// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// A few options side by side, one of them chosen.
Rectangle {
    id: chips
    property var options: [] // [{ value, label }]
    property var value
    signal picked(var value)
    width: row.width + 4
    height: 24
    radius: 12
    color: Theme.action
    Row {
        id: row
        x: 2
        y: 2
        Repeater {
            model: chips.options
            Rectangle {
                id: chip
                required property var modelData
                readonly property bool on: modelData.value === chips.value
                width: Math.max(30, label.implicitWidth + 16)
                height: 20
                radius: 10
                color: on ? Qt.alpha(Theme.accent, 0.26) : area.containsMouse ? Theme.hover : "transparent"
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.label
                Accessible.checked: on
                Accessible.onPressAction: chips.picked(modelData.value)
                Text {
                    id: label
                    anchors.centerIn: parent
                    text: chip.modelData.label
                    color: chip.on ? (Theme.dark ? Qt.lighter(Theme.accent, 1.3) : Theme.accent) : Theme.dim
                    font.pixelSize: 11
                    font.weight: Font.Medium
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: chips.picked(chip.modelData.value)
                }
            }
        }
    }
}
