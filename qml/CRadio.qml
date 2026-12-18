import QtQuick
import QtQuick.Controls.Basic
import Centinela

RadioButton {
    id: r
    spacing: 6
    indicator: Rectangle {
        implicitWidth: 15
        implicitHeight: 15
        x: r.leftPadding
        y: r.topPadding + (r.availableHeight - height) / 2
        radius: 8
        color: r.checked ? Theme.accent : Theme.surfaceAlt
        border.color: r.checked ? Theme.accent : Theme.border
    }
    contentItem: Text {
        text: r.text
        font: r.font
        color: r.enabled ? Theme.text : Theme.textDisabled
        verticalAlignment: Text.AlignVCenter
        leftPadding: r.indicator.width + r.spacing
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
}
