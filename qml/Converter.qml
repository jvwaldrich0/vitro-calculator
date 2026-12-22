// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Item {
    id: root
    required property Calc calc
    property alias field: field
    readonly property bool currency: calc.category === 0
    signal choose(string what) // category, from or to

    Rectangle {
        id: category
        width: categoryRow.width + 24
        height: 28
        radius: 14
        color: area.containsMouse ? Theme.hover : Theme.action
        Accessible.role: Accessible.Button
        Accessible.name: categoryName.text
        Accessible.onPressAction: root.choose("category")
        Row {
            id: categoryRow
            x: 14
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            Text { id: categoryName; text: root.calc.categories[root.calc.category].name; color: Theme.text; font.pixelSize: 13; font.weight: Font.Medium }
            Glyph { name: "keyboard-arrow-down"; size: 16; color: Theme.dim }
        }
        MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            onClicked: root.choose("category")
        }
    }
    Text {
        visible: root.currency || root.calc.error !== ""
        anchors { left: category.right; leftMargin: 8; right: root.currency ? update.left : parent.right; rightMargin: 4; verticalCenter: category.verticalCenter }
        horizontalAlignment: Text.AlignRight
        elide: Text.ElideRight
        text: root.calc.error !== "" ? root.calc.error : root.calc.ratesState === "failed" ? qsTr("Couldn’t update") : root.calc.ratesDate !== "" ? qsTr("Rates of %1").arg(root.calc.ratesDate) : ""
        color: root.calc.error !== "" || root.calc.ratesState === "failed" ? Theme.warning : Theme.dim
        font.pixelSize: 11
    }
    GlyphButton {
        id: update
        visible: root.currency
        anchors { right: parent.right; verticalCenter: category.verticalCenter }
        glyph: "sync"
        label: qsTr("Update exchange rates")
        spinning: root.calc.ratesState === "loading"
        onClicked: root.calc.updateRates()
    }

    UnitRow {
        id: from
        anchors { left: parent.left; right: parent.right; top: category.bottom; topMargin: 10 }
        height: (parent.height - 46) / 2
        unit: root.calc.units[root.calc.from] ?? { name: "", symbol: "" }
        onChoose: root.choose("from")
        Field {
            id: field
            calc: root.calc
            anchors.fill: parent
            largest: 30
            smallest: 15
            Text {
                anchors { right: parent.right; rightMargin: 2; verticalCenter: parent.verticalCenter }
                visible: field.text === "" && field.preeditText === ""
                text: "0"
                color: Theme.faint
                font: field.font
            }
        }
    }
    UnitRow {
        anchors { left: parent.left; right: parent.right; top: from.bottom; topMargin: 8 }
        height: from.height
        unit: root.calc.units[root.calc.to] ?? { name: "", symbol: "" }
        onChoose: root.choose("to")
        Text {
            anchors.fill: parent
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
            text: root.calc.preview === "" ? "0" : root.calc.preview
            color: root.calc.preview === "" ? Theme.faint : Theme.accent
            font.pixelSize: 30
            font.weight: Font.Light
            font.features: ({ "tnum": 1 })
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 13
            elide: Text.ElideRight
        }
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: from.y + from.height + 4 - height / 2
        width: 34
        height: 34
        radius: 17
        color: Theme.popup
        border.color: Theme.line
        GlyphButton {
            anchors.centerIn: parent
            glyph: "swap-vert"
            label: qsTr("Swap units")
            onClicked: root.calc.swapUnits()
        }
    }
}
