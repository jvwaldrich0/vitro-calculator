// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

// Follows the color scheme of the system. The glass is the window color, tinted enough
// for a bright wallpaper not to wash it out.
QtObject {
    readonly property SystemPalette palette: SystemPalette {}
    readonly property bool dark: palette.window.hslLightness < 0.5
    readonly property color text: palette.windowText
    readonly property color dim: Qt.alpha(text, 0.58)
    readonly property color faint: Qt.alpha(text, 0.34)
    readonly property color accent: palette.highlight
    readonly property color warning: dark ? "#ff9f0a" : "#c25e00"
    readonly property color line: dark ? Qt.rgba(1, 1, 1, 0.1) : Qt.rgba(0, 0, 0, 0.1)
    readonly property color popup: dark ? Qt.lighter(palette.window, 1.35) : "#ffffff"
    readonly property color digit: dark ? Qt.rgba(1, 1, 1, 0.115) : Qt.rgba(1, 1, 1, 0.78)
    readonly property color action: dark ? Qt.rgba(1, 1, 1, 0.055) : Qt.rgba(0, 0, 0, 0.055)
    readonly property color hover: dark ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(0, 0, 0, 0.06)

    function glass(blur) {
        if (!blur)
            return palette.window;
        return dark ? Qt.alpha(Qt.darker(palette.window, 1.6), 0.88) : Qt.alpha(palette.window, 0.8);
    }
    function sideGlass() {
        return dark ? Qt.rgba(0, 0, 0, 0.2) : Qt.rgba(1, 1, 1, 0.3);
    }
}
