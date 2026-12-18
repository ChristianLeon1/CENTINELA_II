// Anillo de paquetes recibidos vs. perdidos con el porcentaje al centro
import QtQuick
import QtQuick.Shapes
import Centinela

Item {
    id: d
    property int received: 0
    property int lost: 0

    readonly property real lado: Math.min(width, height) - 8
    readonly property real grosor: Math.max(6, lado * 0.11)
    readonly property real radio: Math.max(1, (lado - grosor) / 2)
    readonly property int total: received + lost
    readonly property real fraccion: total > 0 ? received / total : 0

    implicitWidth: 110
    implicitHeight: 110

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.border
            strokeWidth: d.grosor
            fillColor: "transparent"
            PathAngleArc { centerX: d.width / 2; centerY: d.height / 2; radiusX: d.radio; radiusY: d.radio; startAngle: 0; sweepAngle: 360 }
        }
    }
    Shape {
        anchors.fill: parent
        visible: d.total > 0
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.success
            strokeWidth: d.grosor
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc { centerX: d.width / 2; centerY: d.height / 2; radiusX: d.radio; radiusY: d.radio; startAngle: -90; sweepAngle: d.fraccion * 360 }
        }
    }
    Shape {
        anchors.fill: parent
        visible: d.total > 0 && d.lost > 0
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.danger
            strokeWidth: d.grosor
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc { centerX: d.width / 2; centerY: d.height / 2; radiusX: d.radio; radiusY: d.radio; startAngle: -90; sweepAngle: -(1 - d.fraccion) * 360 }
        }
    }
    CText {
        anchors.centerIn: parent
        text: d.total > 0 ? (d.fraccion * 100).toFixed(1) + "%" : "--"
        font.pixelSize: Math.max(10, Math.floor(d.lado * 0.17))
        font.bold: true
    }
}
