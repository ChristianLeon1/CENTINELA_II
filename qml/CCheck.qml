import QtQuick
import QtQuick.Controls.Basic
import Centinela

CheckBox {
    id: c
    spacing: 6
    indicator: Rectangle {
        implicitWidth: 15
        implicitHeight: 15
        x: c.leftPadding
        y: c.topPadding + (c.availableHeight - height) / 2
        radius: 4
        color: c.checked ? Theme.accent : Theme.surfaceAlt
        border.color: c.checked ? Theme.accent : Theme.border
    }
    contentItem: Text {
        text: c.text
        font: c.font
        color: c.enabled ? Theme.text : Theme.textDisabled
        verticalAlignment: Text.AlignVCenter
        leftPadding: c.indicator.width + c.spacing
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
}
