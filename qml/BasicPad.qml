// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Pad {
    required property Calc calc
    columns: 4
    keys: [
        { label: "AC", kind: "action", act: "clear", name: qsTr("Clear") }, { label: "( )", kind: "action", act: "parenthesis", name: qsTr("Parentheses") }, { label: "%", kind: "action" }, { label: "÷", kind: "operator" },
        { label: "7" }, { label: "8" }, { label: "9" }, { label: "×", kind: "operator" },
        { label: "4" }, { label: "5" }, { label: "6" }, { label: "−", kind: "operator" },
        { label: "1" }, { label: "2" }, { label: "3" }, { label: "+", kind: "operator" },
        { label: "0" }, { label: calc.point }, { label: "⌫", glyph: "backspace", act: "backspace", name: qsTr("Delete") }, { label: "=", kind: "equals", act: "equals" }]
}
