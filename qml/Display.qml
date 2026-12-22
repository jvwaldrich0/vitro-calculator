// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Item {
    id: display
    required property Calc calc
    property alias field: field

    Text { // the memory, and what was calculated
        id: memory
        visible: display.calc.memory !== "" && display.calc.mode === "scientific"
        text: "M  " + display.calc.memory
        color: Theme.accent
        font.pixelSize: 12
        font.weight: Font.Medium
        elide: Text.ElideRight
        width: Math.min(implicitWidth, parent.width / 2)
    }
    Text {
        anchors { left: memory.visible ? memory.right : parent.left; right: parent.right; leftMargin: 12 }
        height: 20
        horizontalAlignment: Text.AlignRight
        elide: Text.ElideLeft
        text: display.calc.previous === "" ? "" : display.calc.previous + " ="
        color: Theme.dim
        font.pixelSize: 15
        font.features: ({ "tnum": 1 })
    }
    Field {
        id: field
        calc: display.calc
        anchors { left: parent.left; right: parent.right; top: parent.top; topMargin: 20; bottom: result.top }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 2
            anchors.verticalCenter: parent.verticalCenter
            visible: field.text === "" && field.preeditText === ""
            text: "0"
            color: Theme.faint
            font: field.font
        }
    }
    Text { // the result so far; a click takes it
        id: result
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 26
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        text: display.calc.error !== "" ? display.calc.error : display.calc.preview !== "" ? "= " + display.calc.preview : ""
        color: display.calc.error !== "" ? Theme.warning : area.containsMouse ? Theme.text : Theme.dim
        font.pixelSize: 18
        font.features: ({ "tnum": 1 })
        MouseArea {
            id: area
            enabled: display.calc.preview !== ""
            anchors.right: parent.right
            width: Math.min(parent.width, parent.implicitWidth)
            height: parent.height
            hoverEnabled: true
            onClicked: display.calc.equals()
        }
    }
}
