// Interruptor tipo píldora con colores del tema
import QtQuick
import Centinela

Item {
    id: sw
    property bool checked: false
    signal toggled(bool estado)

    implicitWidth: 44
    implicitHeight: 24

    Rectangle {
        id: pista
        x: 1; y: 2
        width: 40; height: 20
        radius: 10
        color: sw.checked ? Theme.accent : Theme.border
        Behavior on color { ColorAnimation { duration: 120 } }
    }
    Rectangle {
        width: 16; height: 16; radius: 8
        y: pista.y + 2
        x: sw.checked ? pista.x + pista.width - 18 : pista.x + 2
        color: sw.checked ? Theme.onAccent : Theme.surface
        Behavior on x { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
    }
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            sw.checked = !sw.checked
            sw.toggled(sw.checked)
        }
    }
}
