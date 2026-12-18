// Campo numérico decimal (equivalente a QDoubleSpinBox sin flechas)
import QtQuick
import QtQuick.Controls.Basic
import Centinela

CField {
    id: sp
    property real value: 0
    property real from: -360
    property real to: 360
    property real stepSize: 5
    property int decimals: 2
    signal valueModified()

    function fijar(v) {
        if (isNaN(v))
            v = sp.value
        v = Math.max(sp.from, Math.min(sp.to, v))
        if (v !== sp.value) {
            sp.value = v
            sp.valueModified()
        }
        sp.text = sp.value.toFixed(sp.decimals)
    }

    validator: DoubleValidator {
        bottom: sp.from
        top: sp.to
        decimals: sp.decimals
        notation: DoubleValidator.StandardNotation
        locale: "C"
    }
    Component.onCompleted: text = value.toFixed(decimals)
    onValueChanged: if (!activeFocus) text = value.toFixed(decimals)
    onEditingFinished: fijar(parseFloat(text.replace(",", ".")))
    onTextEdited: {
        const v = parseFloat(text.replace(",", "."))
        if (!isNaN(v) && v >= from && v <= to && v !== value) {
            value = v
            valueModified()
        }
    }
    Keys.onUpPressed: fijar(value + stepSize)
    Keys.onDownPressed: fijar(value - stepSize)
    WheelHandler {
        onWheel: (ev) => sp.fijar(sp.value + (ev.angleDelta.y > 0 ? sp.stepSize : -sp.stepSize))
    }
}
