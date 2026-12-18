import QtQuick
import QtQuick.Controls.Basic
import Centinela

Slider {
    id: s
    background: Rectangle {
        x: s.leftPadding
        y: s.topPadding + s.availableHeight / 2 - height / 2
        implicitWidth: 200
        implicitHeight: 6
        width: s.availableWidth
        height: 6
        radius: 3
        color: Theme.surfaceAlt
        border.color: Theme.border
        Rectangle {
            width: s.visualPosition * parent.width
            height: parent.height
            radius: 3
            color: s.enabled ? Theme.accent : Theme.border
        }
    }
    handle: Rectangle {
        x: s.leftPadding + s.visualPosition * (s.availableWidth - width)
        y: s.topPadding + s.availableHeight / 2 - height / 2
        implicitWidth: 14
        implicitHeight: 14
        radius: 7
        color: Theme.text
        border.color: Theme.accent
        border.width: 2
    }
}
