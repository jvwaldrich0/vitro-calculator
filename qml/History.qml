// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Item {
    id: root
    required property Calc calc
    signal used

    Text {
        x: 18
        height: 48
        verticalAlignment: Text.AlignVCenter
        text: qsTr("History")
        color: Theme.text
        font.pixelSize: 14
        font.weight: Font.DemiBold
    }
    GlyphButton {
        anchors { right: parent.right; rightMargin: 12 }
        y: 10
        visible: list.count > 0
        glyph: "delete"
        label: qsTr("Clear history")
        onClicked: root.calc.clearHistory()
    }
    Text {
        anchors.centerIn: parent
        width: parent.width - 40
        visible: list.count === 0
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: qsTr("What you calculate shows up here")
        color: Theme.faint
        font.pixelSize: 13
    }
    ListView {
        id: list
        anchors { fill: parent; topMargin: 48; leftMargin: 8; rightMargin: 8; bottomMargin: 8 }
        clip: true
        spacing: 2
        boundsBehavior: Flickable.StopAtBounds
        model: root.calc.history
        delegate: Rectangle {
            id: entry
            required property int index
            required property var modelData
            readonly property bool hovered: hover.hovered
            width: list.width
            height: 54
            radius: 11
            color: hovered ? Theme.hover : "transparent"
            Accessible.role: Accessible.Button
            Accessible.name: modelData.text + " = " + modelData.result
            HoverHandler { id: hover }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    root.calc.recall(entry.index);
                    root.used();
                }
            }
            Text {
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 8; leftMargin: entry.hovered ? 66 : 10; rightMargin: 10 }
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideLeft
                text: entry.modelData.text
                color: Theme.dim
                font.pixelSize: 12
            }
            Text {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 7; leftMargin: entry.hovered ? 66 : 10; rightMargin: 10 }
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideRight
                text: entry.modelData.result
                color: Theme.text
                font.pixelSize: 17
                font.features: ({ "tnum": 1 })
            }
            Row {
                visible: entry.hovered
                x: 6
                anchors.verticalCenter: parent.verticalCenter
                GlyphButton { glyph: "content-copy"; label: qsTr("Copy result"); onClicked: root.calc.copy(entry.modelData.result) }
                GlyphButton { glyph: "close"; label: qsTr("Remove"); onClicked: root.calc.forget(entry.index) }
            }
        }
    }
}
