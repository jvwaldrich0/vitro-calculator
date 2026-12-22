// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// One key. kind: digit, action, operator (drawn over the blue capsule) or equals.
Item {
    id: key
    property var spec: ({})
    readonly property string kind: spec.kind ?? "digit"
    readonly property bool usable: spec.enabled ?? true
    property bool lit: false
    signal clicked
    Accessible.role: Accessible.Button
    Accessible.name: spec.name ?? spec.label ?? ""
    Accessible.onPressAction: clicked()

    function flash() {
        lit = true;
        unlight.restart();
    }
    Timer {
        id: unlight
        interval: 110
        onTriggered: key.lit = false
    }

    readonly property bool down: usable && (area.pressed || lit)
    Rectangle {
        anchors.fill: parent
        anchors.margins: key.kind === "equals" ? 5 : 0
        radius: Math.min(width, height) / 2
        scale: key.down ? 0.95 : 1
        Behavior on scale { NumberAnimation { duration: 90 } }
        opacity: key.usable ? 1 : 0.35
        readonly property color base: key.kind === "equals" ? "#ffffff" : key.kind === "operator" ? "transparent" : key.spec.on ? Qt.alpha(Theme.accent, 0.3)
            : key.kind === "action" ? Theme.action : Theme.digit
        color: base
        border.width: !Theme.dark && key.kind === "digit" ? 1 : 0
        border.color: Qt.rgba(0, 0, 0, 0.05)
        Rectangle { // hover and press
            anchors.fill: parent
            radius: parent.radius
            readonly property real amount: key.down ? 0.2 : area.containsMouse && key.usable ? 0.08 : 0
            color: key.kind === "operator" ? Qt.rgba(1, 1, 1, amount * 1.4) : key.kind === "equals" ? Qt.alpha(Theme.accent, amount) : Qt.alpha(Theme.text, amount * (Theme.dark ? 1 : 0.7))
            Behavior on color { ColorAnimation { duration: 90 } }
        }
    }
    Glyph {
        anchors.centerIn: parent
        visible: !!key.spec.glyph
        name: key.spec.glyph ?? ""
        size: 20
        color: label.color
    }
    Text {
        id: label
        anchors.centerIn: parent
        anchors.verticalCenterOffset: key.kind === "operator" || key.kind === "equals" ? -1 : 0
        visible: !key.spec.glyph
        text: key.spec.label ?? ""
        opacity: key.usable ? 1 : 0.35
        color: key.kind === "operator" ? "#ffffff" : key.kind === "equals" ? Theme.accent : key.spec.on ? Theme.accent : Theme.text
        font.pixelSize: key.kind === "operator" || key.kind === "equals" ? 25 : text.length > 3 ? 13 : key.spec.small || text.length > 2 ? 15 : key.kind === "action" ? 17 : 21
        font.weight: key.kind === "equals" ? Font.Medium : Font.Normal
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        enabled: key.usable
        onClicked: key.clicked()
    }
}
