// LED de estado (verde = OK, rojo = falla) con etiqueta debajo
import QtQuick
import QtQuick.Shapes
import Centinela

Item {
    id: led
    property string text: ""
    property bool active: false
    readonly property color tono: active ? Theme.success : Theme.danger

    implicitWidth: Math.max(30, etiqueta.implicitWidth)
    implicitHeight: 30 + 4 + etiqueta.implicitHeight

    Shape {
        id: foco
        width: 30
        height: 30
        anchors.horizontalCenter: parent.horizontalCenter
        preferredRendererType: Shape.CurveRenderer
        ShapePath {   // halo
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: 15; centerY: 15; centerRadius: 15; focalX: 15; focalY: 15
                GradientStop { position: 0.0; color: Qt.alpha(led.tono, 110 / 255) }
                GradientStop { position: 1.0; color: Qt.alpha(led.tono, 0) }
            }
            PathAngleArc { centerX: 15; centerY: 15; radiusX: 15; radiusY: 15; startAngle: 0; sweepAngle: 360 }
        }
        ShapePath {   // núcleo
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: 13; centerY: 13; centerRadius: 8; focalX: 13; focalY: 13
                GradientStop { position: 0.0; color: Qt.lighter(led.tono, 1.4) }
                GradientStop { position: 1.0; color: led.tono }
            }
            PathAngleArc { centerX: 15; centerY: 15; radiusX: 7; radiusY: 7; startAngle: 0; sweepAngle: 360 }
        }
    }
    MutedLabel {
        id: etiqueta
        text: led.text
        anchors.top: foco.bottom
        anchors.topMargin: 4
        anchors.horizontalCenter: parent.horizontalCenter
    }
}
