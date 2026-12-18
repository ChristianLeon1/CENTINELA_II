import QtQuick
import QtQuick.Controls.Basic
import Centinela

TextField {
    id: f
    color: enabled ? Theme.text : Theme.textDisabled
    placeholderTextColor: Theme.textMuted
    selectionColor: Theme.accent
    selectedTextColor: Theme.onAccent
    leftPadding: 8
    rightPadding: 8
    topPadding: 5
    bottomPadding: 5
    background: Rectangle {
        implicitWidth: 120
        implicitHeight: 30
        radius: 7
        color: Theme.surfaceAlt
        border.width: 1
        border.color: f.activeFocus ? Theme.accent : Theme.border
    }
}
