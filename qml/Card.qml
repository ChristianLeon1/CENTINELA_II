// Tarjeta del tema (equivalente a QFrame[panel] / QFrame[subpanel])
import QtQuick
import Centinela

Rectangle {
    id: card
    property bool sub: false
    radius: sub ? 4 : 6
    border.width: 1
    border.color: Qt.alpha(Theme.border, 0.55)
    gradient: Gradient {
        GradientStop { position: 0.0; color: card.sub ? Theme.surfaceAltTop : Theme.surfaceTop }
        GradientStop { position: 1.0; color: card.sub ? Theme.surfaceAltBottom : Theme.surfaceBottom }
    }
}
