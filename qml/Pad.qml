// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes

// A grid of keys. The operators, in the last column, share one tall capsule.
Item {
    id: pad
    property var keys: []
    property int columns: 4
    property real gap: 8
    property bool capsule: true
    signal pressed(var key)
    signal lit(string token)

    readonly property int rows: Math.ceil(keys.length / columns)
    readonly property real cellWidth: (width - gap * (columns - 1)) / columns
    readonly property real cellHeight: (height - gap * (rows - 1)) / rows

    Shape { // a Rectangle with a gradient has jagged corners without a GPU
        visible: pad.capsule
        x: pad.width - width
        width: pad.cellWidth
        height: pad.height
        antialiasing: true
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeWidth: -1
            fillGradient: LinearGradient {
                x1: 0; y1: 0; x2: 0; y2: pad.height
                GradientStop { position: 0; color: Qt.lighter(Theme.accent, 1.12) }
                GradientStop { position: 1; color: Qt.darker(Theme.accent, 1.1) }
            }
            PathRectangle { width: pad.cellWidth; height: pad.height; radius: Math.min(pad.cellWidth, pad.cellHeight) / 2 }
        }
    }
    Repeater {
        model: pad.keys.length
        Key {
            required property int index
            spec: pad.keys[index] ?? {}
            x: (index % pad.columns) * (pad.cellWidth + pad.gap)
            y: Math.floor(index / pad.columns) * (pad.cellHeight + pad.gap)
            width: pad.cellWidth
            height: pad.cellHeight
            onClicked: pad.pressed(spec)
            Connections {
                target: pad
                function onLit(token) {
                    if ((spec.send ?? spec.label ?? "").trim() === token.trim())
                        flash();
                }
            }
        }
    }
}
