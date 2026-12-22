// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// The four calculators, in a black pill as a small Dynamic Island.
Rectangle {
    id: pill
    required property Calc calc
    readonly property var modes: [
        { id: "basic", glyph: "dialpad", name: qsTr("Basic") },
        { id: "scientific", glyph: "function", name: qsTr("Scientific") },
        { id: "programmer", glyph: "code", name: qsTr("Programmer") },
        { id: "converter", glyph: "straighten", name: qsTr("Converter") }]
    readonly property int current: modes.findIndex(m => m.id === calc.mode)
    width: 4 * 33 + 4
    height: 30
    radius: 15
    color: Theme.dark ? "#0b0b0d" : Qt.rgba(0, 0, 0, 0.075)

    Rectangle {
        x: 2 + pill.current * 33
        y: 2
        width: 33
        height: 26
        radius: 13
        color: Theme.dark ? "#34343a" : "#ffffff"
        Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
    }
    Repeater {
        model: pill.modes
        Item {
            id: mode
            required property int index
            required property var modelData
            x: 2 + index * 33
            width: 33
            height: 30
            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData.name
            Accessible.checked: index === pill.current
            Accessible.onPressAction: pill.calc.mode = modelData.id
            Glyph {
                anchors.centerIn: parent
                name: mode.modelData.glyph
                size: 16
                color: mode.index === pill.current ? Theme.accent : area.containsMouse ? Theme.text : Theme.dim
            }
            MouseArea {
                id: area
                anchors.fill: parent
                hoverEnabled: true
                onClicked: pill.calc.mode = mode.modelData.id
            }
        }
    }
}
