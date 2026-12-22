// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// A unit to choose, and next to it whatever is put inside.
Rectangle {
    id: row
    property var unit: ({ name: "", symbol: "" })
    default property alias content: slot.data
    signal choose
    radius: 16
    color: Theme.dark ? Qt.rgba(0, 0, 0, 0.2) : Qt.rgba(1, 1, 1, 0.55)
    Rectangle {
        id: button
        x: 6
        y: 6
        width: Math.min(parent.width * 0.46, column.width + 38)
        height: parent.height - 12
        radius: 11
        color: area.containsMouse ? Theme.hover : "transparent"
        Accessible.role: Accessible.Button
        Accessible.name: row.unit.name
        Accessible.onPressAction: row.choose()
        Column {
            id: column
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(row.width * 0.46 - 38, Math.max(symbol.implicitWidth, name.implicitWidth))
            Text { id: symbol; text: row.unit.symbol; color: Theme.text; font.pixelSize: 18; font.weight: Font.DemiBold }
            Text { id: name; text: row.unit.name; color: Theme.dim; font.pixelSize: 11; width: parent.width; elide: Text.ElideRight }
        }
        Glyph {
            anchors { right: parent.right; rightMargin: 6; verticalCenter: parent.verticalCenter }
            name: "keyboard-arrow-down"
            size: 16
            color: Theme.dim
        }
        MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            onClicked: row.choose()
        }
    }
    Item {
        id: slot
        anchors { left: button.right; right: parent.right; rightMargin: 14; leftMargin: 8; top: parent.top; bottom: parent.bottom }
    }
}
