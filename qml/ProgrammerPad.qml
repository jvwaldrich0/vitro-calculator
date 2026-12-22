// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Item {
    id: root
    required property Calc calc
    signal pressed(var key)
    signal lit(string token)
    onLit: token => pad.lit(token)

    function digit(d) {
        return { label: d, enabled: parseInt(d, 16) < calc.base };
    }
    function word(name, send) {
        return { label: name, send: send ?? " " + name + " ", kind: "action", small: true };
    }

    Column {
        id: bases
        width: parent.width
        spacing: 2
        Repeater {
            model: [[16, "HEX"], [10, "DEC"], [8, "OCT"], [2, "BIN"]]
            Rectangle {
                id: row
                required property var modelData
                readonly property bool on: root.calc.base === modelData[0]
                width: bases.width
                height: 26
                radius: 8
                color: on ? Qt.alpha(Theme.accent, 0.16) : area.containsMouse ? Theme.hover : "transparent"
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData[1] + " " + value.text
                Accessible.checked: on
                Accessible.onPressAction: root.calc.base = modelData[0]
                Text {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: row.modelData[1]
                    color: row.on ? Theme.accent : Theme.dim
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }
                Text {
                    id: value
                    anchors { left: parent.left; leftMargin: 52; right: parent.right; rightMargin: 10; verticalCenter: parent.verticalCenter }
                    horizontalAlignment: Text.AlignRight
                    text: root.calc.bases[row.modelData[0]] ?? "0"
                    color: row.on ? Theme.text : Theme.dim
                    font.pixelSize: 14
                    font.features: ({ "tnum": 1 })
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 8
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: root.calc.base = row.modelData[0]
                }
            }
        }
    }

    // The bits, 32 to a row. A click flips one.
    Column {
        id: bits
        anchors.top: bases.bottom
        anchors.topMargin: 10
        width: parent.width
        spacing: 3
        readonly property int perRow: Math.min(32, root.calc.bits)
        readonly property real cell: (width - 20 - (perRow / 4 - 1) * 6) / 32
        Repeater {
            model: Math.ceil(root.calc.bits / 32)
            Item {
                id: line
                required property int index
                x: 10
                width: bits.width - 20
                height: 19
                Repeater {
                    model: bits.perRow
                    Item {
                        id: bit
                        required property int index
                        readonly property int at: line.index * 32 + index // from the left
                        readonly property int number: root.calc.bits - 1 - at
                        readonly property bool on: root.calc.bitString[at] === "1"
                        width: bits.cell
                        height: 19
                        x: line.width - (bits.perRow - index) * bits.cell - Math.floor((bits.perRow - 1 - index) / 4) * 6
                        Accessible.role: Accessible.CheckBox
                        Accessible.name: qsTr("Bit %1").arg(number)
                        Accessible.checked: on
                        Accessible.onToggleAction: root.calc.toggleBit(number)
                        Rectangle {
                            anchors.centerIn: parent
                            width: Math.min(parent.width - 2, 10)
                            height: 15
                            radius: width / 2
                            color: bit.on ? Theme.accent : bitArea.containsMouse ? Qt.alpha(Theme.text, 0.3) : Qt.alpha(Theme.text, 0.13)
                        }
                        MouseArea {
                            id: bitArea
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: root.calc.toggleBit(bit.number)
                        }
                    }
                }
            }
        }
    }

    Item {
        id: word
        anchors.top: bits.bottom
        anchors.topMargin: 10
        width: parent.width
        height: 24
        Chips {
            options: [8, 16, 32, 64].map(n => ({ value: n, label: n + " bit" }))
            value: root.calc.bits
            onPicked: value => root.calc.bits = value
        }
        Chips {
            anchors.right: parent.right
            options: [{ value: true, label: qsTr("Signed") }, { value: false, label: qsTr("Unsigned") }]
            value: root.calc.isSigned
            onPicked: value => root.calc.isSigned = value
        }
    }

    Pad {
        id: pad
        anchors { top: word.bottom; topMargin: 10; bottom: parent.bottom; left: parent.left; right: parent.right }
        columns: 7
        gap: 7
        keys: [
            root.word("AND"), root.word("<<"), root.word(">>"), { label: "AC", kind: "action", act: "clear", name: qsTr("Clear") }, { label: "( )", kind: "action", act: "parenthesis", name: qsTr("Parentheses") }, root.word("MOD"), { label: "÷", kind: "operator" },
            root.word("OR"), root.digit("E"), root.digit("F"), root.digit("7"), root.digit("8"), root.digit("9"), { label: "×", kind: "operator" },
            root.word("XOR"), root.digit("C"), root.digit("D"), root.digit("4"), root.digit("5"), root.digit("6"), { label: "−", kind: "operator" },
            root.word("NOT", "NOT "), root.digit("A"), root.digit("B"), root.digit("1"), root.digit("2"), root.digit("3"), { label: "+", kind: "operator" },
            root.word("NAND"), root.word("NOR"), { label: "±", kind: "action", act: "negate" }, root.digit("0"), { label: "00" }, { label: "⌫", glyph: "backspace", act: "backspace", name: qsTr("Delete") }, { label: "=", kind: "equals", act: "equals" }]
        onPressed: key => root.pressed(key)
    }
}
