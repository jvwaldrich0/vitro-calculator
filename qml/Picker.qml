// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// A list over the calculator, to choose from by mouse or by typing.
Item {
    id: picker
    property var items: [] // [{ name, symbol }]
    property int current: -1
    property var done: null
    property bool open: false
    readonly property bool searchable: items.length > 6
    readonly property var found: {
        const wanted = plain(search.text);
        return items.map((item, index) => ({ name: item.name, symbol: item.symbol, index: index })).filter(item => plain(item.name + " " + item.symbol).includes(wanted));
    }
    visible: open

    function plain(text) {
        return text.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase();
    }
    function show(items, current, done) {
        search.text = "";
        picker.items = items;
        picker.current = current;
        picker.done = done;
        open = true;
        list.currentIndex = current;
        list.positionViewAtIndex(current, ListView.Center);
        search.forceActiveFocus();
    }
    function pick(item) {
        open = false;
        if (item)
            done(item.index);
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onClicked: picker.open = false
        onWheel: {}
    }
    Rectangle {
        anchors.fill: parent
        anchors.bottomMargin: Math.max(0, parent.height - (picker.searchable ? 44 : 8) - Math.max(1, picker.found.length) * 36 - 8)
        radius: 16
        color: Theme.popup
        border.color: Theme.line
        MouseArea { anchors.fill: parent }

        Glyph {
            visible: picker.searchable
            x: 14
            y: 14
            size: 16
            name: "search"
            color: Theme.dim
        }
        TextInput {
            id: search
            x: 38
            y: 10
            opacity: picker.searchable ? 1 : 0
            width: parent.width - 52
            height: 24
            verticalAlignment: TextInput.AlignVCenter
            color: Theme.text
            selectionColor: Qt.alpha(Theme.accent, 0.5)
            font.pixelSize: 14
            onTextChanged: list.currentIndex = text === "" ? picker.current : 0
            Keys.onUpPressed: list.decrementCurrentIndex()
            Keys.onDownPressed: list.incrementCurrentIndex()
            Keys.onReturnPressed: picker.pick(picker.found[list.currentIndex])
            Keys.onEnterPressed: picker.pick(picker.found[list.currentIndex])
            Keys.onEscapePressed: picker.open = false
        }
        ListView {
            id: list
            anchors { fill: parent; margins: 6; topMargin: picker.searchable ? 42 : 6 }
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            highlightMoveDuration: 0
            model: picker.found
            delegate: Rectangle {
                id: item
                required property int index
                required property var modelData
                readonly property bool chosen: modelData.index === picker.current
                width: list.width
                height: 36
                radius: 10
                color: ListView.isCurrentItem || area.containsMouse ? Theme.hover : "transparent"
                Accessible.role: Accessible.ListItem
                Accessible.name: modelData.name
                Accessible.onPressAction: picker.pick(modelData)
                Text {
                    anchors { left: parent.left; leftMargin: 10; right: symbol.left; rightMargin: 8; verticalCenter: parent.verticalCenter }
                    elide: Text.ElideRight
                    text: item.modelData.name
                    color: item.chosen ? Theme.accent : Theme.text
                    font.pixelSize: 14
                }
                Text {
                    id: symbol
                    anchors { right: parent.right; rightMargin: item.chosen ? 32 : 10; verticalCenter: parent.verticalCenter }
                    text: item.modelData.symbol
                    color: Theme.dim
                    font.pixelSize: 13
                }
                Glyph {
                    visible: item.chosen
                    anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter }
                    name: "check"
                    size: 16
                    color: Theme.accent
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: picker.pick(item.modelData)
                }
            }
        }
    }
}
