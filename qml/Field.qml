// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// The expression. Calc owns the text: it adds the separators and decides what each key does.
TextInput {
    id: field
    required property Calc calc
    property real largest: 46
    property real smallest: 20
    clip: true
    horizontalAlignment: TextInput.AlignRight
    verticalAlignment: TextInput.AlignVCenter
    color: Theme.text
    selectionColor: Qt.alpha(Theme.accent, 0.5)
    selectedTextColor: Theme.text
    selectByMouse: true
    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
    font.weight: Font.Light
    font.features: ({ "tnum": 1 })
    font.pixelSize: Math.max(smallest, Math.min(largest, Math.floor(largest * (width - 6) / Math.max(1, metrics.advanceWidth))))
    Accessible.role: Accessible.EditableText
    Accessible.name: qsTr("Expression")

    cursorDelegate: Item {
        id: caret
        width: 2
        visible: field.cursorVisible
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 2
            height: field.font.pixelSize * 0.86
            radius: 1
            color: Theme.accent
        }
        SequentialAnimation on opacity {
            running: field.activeFocus
            loops: Animation.Infinite
            PauseAnimation { duration: 550 }
            PropertyAction { value: 0 }
            PauseAnimation { duration: 450 }
            PropertyAction { value: 1 }
        }
    }

    TextMetrics {
        id: metrics
        font.family: field.font.family
        font.weight: field.font.weight
        font.features: field.font.features
        font.pixelSize: field.largest
        text: field.text
    }

    function sync() {
        text = calc.text;
        cursorPosition = calc.cursor;
    }
    Component.onCompleted: sync()
    Connections {
        target: field.calc
        function onTextChanged() { field.sync(); }
    }
    onTextEdited: calc.edited(text, cursorPosition)
    Keys.onPressed: event => {
        calc.select(selectionStart, selectionEnd);
        if (event.matches(StandardKey.Paste))
            calc.pasteClipboard();
        else if (event.matches(StandardKey.Undo))
            calc.undo();
        else if (event.matches(StandardKey.Copy) && selectionStart === selectionEnd)
            calc.copy();
        else if (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier) || !calc.type(event.key, event.text))
            return;
        event.accepted = true;
    }
    MouseArea { // the middle button pastes too, and has to go through Calc
        anchors.fill: parent
        acceptedButtons: Qt.MiddleButton
        cursorShape: Qt.IBeamCursor
        onClicked: field.calc.pasteClipboard()
    }
}
