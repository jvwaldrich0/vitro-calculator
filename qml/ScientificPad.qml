// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Item {
    id: root
    required property Calc calc
    property bool second: false
    property bool hyperbolic: false
    signal pressed(var key)
    signal lit(string token)

    function trig(name) {
        const full = name + (hyperbolic ? "h" : "");
        return second ? { label: full + "⁻¹", send: full + "⁻¹(", kind: "action", small: true } : { label: full, send: full + "(", kind: "action", small: true };
    }
    function key(label, send, more) {
        return Object.assign({ label: label, send: send, kind: "action", small: true }, more ?? {});
    }
    function press(key) {
        if (key.act === "second")
            second = !second;
        else if (key.act === "hyperbolic")
            hyperbolic = !hyperbolic;
        else
            pressed(key);
    }

    Row {
        id: memory
        height: 24
        spacing: 8
        Chips {
            options: [{ value: "deg", label: "DEG" }, { value: "rad", label: "RAD" }, { value: "grad", label: "GRAD" }]
            value: root.calc.angle
            onPicked: value => root.calc.angle = value
        }
        Chips {
            options: ["MC", "MR", "M−", "M+"].map(k => ({ value: k, label: k }))
            onPicked: key => root.pressed({ act: "memory", label: key.replace("−", "-") })
        }
    }
    Pad {
        id: functions
        anchors.top: memory.bottom
        anchors.topMargin: 10
        anchors.bottom: parent.bottom
        width: (parent.width - 12) / 2
        capsule: false
        keys: [
            root.key("2nd", "", { act: "second", on: root.second }), root.trig("sin"), root.trig("cos"), root.trig("tan"),
            root.second ? root.key("x³", "³") : root.key("x²", "²"), root.key("xʸ", "^"), root.key("hyp", "", { act: "hyperbolic", on: root.hyperbolic }), root.key("π", "π"),
            root.second ? root.key("∛", "∛(") : root.key("√", "√("), root.key("ʸ√x", "root("), root.second ? root.key("eˣ", "e^(") : root.key("ln", "ln("), root.key("e", "e"),
            root.key("1/x", "⁻¹"), root.second ? root.key("nCr", "nCr(") : root.key("x!", "!"), root.second ? root.key("10ˣ", "10^(") : root.key("log", "log("), root.key("EE", "E"),
            root.second ? root.key("rand", "", { act: "random" }) : root.key("|x|", "abs("), root.key("mod", " mod "), root.key(";", ";"), root.key("±", "", { act: "negate" })]
        onPressed: key => root.press(key)
    }
    BasicPad {
        id: basic
        calc: root.calc
        anchors.right: parent.right
        anchors.top: functions.top
        anchors.bottom: parent.bottom
        width: functions.width
        onPressed: key => root.pressed(key)
    }
    onLit: token => {
        functions.lit(token);
        basic.lit(token);
    }
}
