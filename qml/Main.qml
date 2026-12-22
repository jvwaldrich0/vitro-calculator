// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window

Window {
    id: window
    readonly property var sizes: ({ basic: [336, 548], scientific: [636, 540], programmer: [520, 736], converter: [336, 640] })
    readonly property int historyWidth: calc.historyOpen ? 264 : 0
    readonly property bool filled: visibility === Window.Maximized || visibility === Window.FullScreen
    readonly property Field field: calc.mode === "converter" ? converter.field : display.field

    flags: Qt.Window | Qt.FramelessWindowHint
    color: "transparent"
    title: Qt.application.displayName
    width: sizes[calc.mode][0] + historyWidth
    height: sizes[calc.mode][1]
    minimumWidth: sizes[calc.mode][0] * 0.88 + historyWidth
    minimumHeight: sizes[calc.mode][1] * 0.84
    visible: true

    function fit() {
        if (filled)
            return;
        width = sizes[calc.mode][0] + historyWidth;
        height = sizes[calc.mode][1];
        const right = Screen.virtualX + Screen.desktopAvailableWidth;
        if (x < right && x + width > right)
            x = Math.max(Screen.virtualX, right - width);
    }
    function press(key) {
        calc.select(field.selectionStart, field.selectionEnd);
        switch (key.act) {
        case undefined: calc.insert(key.send ?? key.label); break;
        case "memory": calc.useMemory(key.label); break;
        default: calc[key.act]();
        }
    }
    function choose(what) {
        if (what === "category")
            picker.show(calc.categories, calc.category, i => calc.category = i);
        else if (what === "from")
            picker.show(calc.units, calc.from, i => calc.from = i);
        else
            picker.show(calc.units, calc.to, i => calc.to = i);
    }

    Calc {
        id: calc
        onModeChanged: {
            picker.open = false;
            Qt.callLater(window.fit); // after the sizes follow the mode
            window.field.forceActiveFocus();
        }
        onHistoryOpenChanged: Qt.callLater(window.fit)
        onTyped: token => {
            for (const pad of [basic, scientific, programmer])
                if (pad.visible)
                    pad.lit(token);
        }
    }
    Frame {
        id: frame
        window: window
        radius: 12
    }
    Component.onCompleted: field.forceActiveFocus()
    onActiveChanged: if (active && !picker.open) field.forceActiveFocus()

    Shortcut { sequence: "Ctrl+1"; onActivated: calc.mode = "basic" }
    Shortcut { sequence: "Ctrl+2"; onActivated: calc.mode = "scientific" }
    Shortcut { sequence: "Ctrl+3"; onActivated: calc.mode = "programmer" }
    Shortcut { sequence: "Ctrl+4"; onActivated: calc.mode = "converter" }
    Shortcut { sequence: "Ctrl+H"; onActivated: calc.historyOpen = !calc.historyOpen }
    Shortcut { sequences: [StandardKey.Quit, StandardKey.Close]; onActivated: window.close() }

    Rectangle {
        anchors.fill: parent
        radius: window.filled ? 0 : 12
        color: Theme.glass(frame.blur)
        border.width: window.filled ? 0 : 1
        border.color: Theme.dark ? Qt.rgba(1, 1, 1, 0.13) : Qt.rgba(0, 0, 0, 0.1)
    }
    MouseArea { // any empty spot moves the window
        anchors.fill: parent
        property point from
        onPressed: mouse => from = Qt.point(mouse.x, mouse.y)
        onPositionChanged: mouse => {
            if (pressed && Math.hypot(mouse.x - from.x, mouse.y - from.y) > 5)
                window.startSystemMove();
        }
        onDoubleClicked: mouse => {
            if (mouse.y < 48)
                window.filled ? window.showNormal() : window.showMaximized();
        }
    }

    Item {
        id: main
        anchors { fill: parent; rightMargin: window.historyWidth }

        WindowButtons { x: 18; y: 17.5; window: window }
        ModeSwitch { anchors.horizontalCenter: parent.horizontalCenter; anchors.horizontalCenterOffset: 6; y: 9; calc: calc }
        Row {
            anchors { right: parent.right; rightMargin: 10 }
            y: 10
            GlyphButton {
                glyph: "tune"
                label: qsTr("Number format")
                onClicked: picker.show([{ name: qsTr("Like the system"), symbol: "" }, { name: "1.234,56", symbol: "" }, { name: "1,234.56", symbol: "" }],
                    ["auto", "comma", "point"].indexOf(calc.separators), i => calc.separators = ["auto", "comma", "point"][i])
            }
            GlyphButton {
                glyph: "history"
                label: qsTr("History")
                active: calc.historyOpen
                onClicked: calc.historyOpen = !calc.historyOpen
            }
        }

        Item {
            id: content
            anchors { fill: parent; margins: 16; topMargin: 52 }
            readonly property string mode: calc.mode

            Display {
                id: display
                calc: calc
                visible: content.mode !== "converter"
                width: parent.width
                height: content.mode === "basic" ? parent.height * 0.29 : content.mode === "scientific" ? parent.height * 0.26 : 108
            }
            Converter {
                id: converter
                calc: calc
                visible: content.mode === "converter"
                width: parent.width
                height: parent.height * 0.39
                onChoose: what => window.choose(what)
            }
            BasicPad {
                id: basic
                calc: calc
                visible: content.mode === "basic" || content.mode === "converter"
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; top: content.mode === "converter" ? converter.bottom : display.bottom; topMargin: 14 }
                onPressed: key => window.press(key)
            }
            ScientificPad {
                id: scientific
                calc: calc
                visible: content.mode === "scientific"
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; top: display.bottom; topMargin: 12 }
                onPressed: key => window.press(key)
            }
            ProgrammerPad {
                id: programmer
                calc: calc
                visible: content.mode === "programmer"
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; top: display.bottom; topMargin: 8 }
                onPressed: key => window.press(key)
            }
            Picker {
                id: picker
                anchors.fill: parent
                onOpenChanged: if (!open) window.field.forceActiveFocus()
            }
        }
    }

    Rectangle {
        visible: calc.historyOpen
        anchors { right: parent.right; top: parent.top; bottom: parent.bottom; margins: window.filled ? 0 : 1 }
        width: window.historyWidth - 1
        topRightRadius: window.filled ? 0 : 11
        bottomRightRadius: topRightRadius
        color: Theme.sideGlass()
        Rectangle { width: 1; height: parent.height; color: Theme.line }
        MouseArea { // the same as the rest of the window
            anchors.fill: parent
            onPressed: window.startSystemMove()
        }
        History { anchors.fill: parent; calc: calc; onUsed: window.field.forceActiveFocus() }
    }

    Repeater { // the edges resize the window
        model: window.filled ? [] : [Qt.TopEdge, Qt.BottomEdge, Qt.LeftEdge, Qt.RightEdge, Qt.TopEdge | Qt.LeftEdge, Qt.TopEdge | Qt.RightEdge, Qt.BottomEdge | Qt.LeftEdge, Qt.BottomEdge | Qt.RightEdge]
        MouseArea {
            required property int modelData
            readonly property bool atLeft: modelData & Qt.LeftEdge
            readonly property bool atRight: modelData & Qt.RightEdge
            readonly property bool atTop: modelData & Qt.TopEdge
            readonly property bool atBottom: modelData & Qt.BottomEdge
            readonly property bool corner: (atLeft || atRight) && (atTop || atBottom)
            readonly property int thick: corner ? 10 : 5
            x: atRight ? window.width - thick : atLeft ? 0 : 10
            y: atBottom ? window.height - thick : atTop ? 0 : 10
            width: atLeft || atRight ? thick : window.width - 20
            height: atTop || atBottom ? thick : window.height - 20
            cursorShape: !corner ? (atLeft || atRight ? Qt.SizeHorCursor : Qt.SizeVerCursor) : atLeft === atTop ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
            onPressed: window.startSystemResize(modelData)
        }
    }
}
