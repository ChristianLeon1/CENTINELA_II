// Brújula adaptativa renderizada en GPU. La aguja es geometría fija que gira
// con `rotation` (transformación en GPU, sin re-triangular).
import QtQuick
import QtQuick.Shapes
import Centinela

Item {
    id: g
    property real heading: 0

    readonly property real rumbo: ((Math.trunc(heading) % 360) + 360) % 360
    readonly property real r: Math.min(width, height) * 0.45
    readonly property real cx: width / 2
    readonly property real cy: height / 2
    readonly property bool dibujable: r >= 10
    readonly property var direcciones: ["N", "NE", "E", "SE", "S", "SW", "W", "NW", "N"]

    implicitWidth: 120
    implicitHeight: 120

    function marcas(mayores) {
        const out = []
        for (let i = 0; i < 360; i += 5) {
            const esMayor = (i % 30) === 0
            if (esMayor !== mayores)
                continue
            const ang = (i - 90) * Math.PI / 180
            const c = Math.cos(ang), s = Math.sin(ang)
            const ri = g.r * (esMayor ? 0.88 : 0.95)
            out.push([Qt.point(g.cx + ri * c, g.cy + ri * s), Qt.point(g.cx + g.r * c, g.cy + g.r * s)])
        }
        return out
    }

    function punto(gradosDesdeNorte, radio) {
        const ang = (gradosDesdeNorte - 90) * Math.PI / 180
        return Qt.point(g.cx + radio * Math.cos(ang), g.cy + radio * Math.sin(ang))
    }

    // --- Anillos y marcas ---
    Shape {
        anchors.fill: parent
        visible: g.dibujable
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.border
            strokeWidth: Math.max(1, Math.floor(g.r * 0.02))
            fillColor: "transparent"
            PathAngleArc { centerX: g.cx; centerY: g.cy; radiusX: g.r * 1.05; radiusY: g.r * 1.05; startAngle: 0; sweepAngle: 360 }
        }
        ShapePath {
            strokeColor: Qt.alpha(Theme.accent, 40 / 255)
            strokeWidth: Math.max(1, Math.floor(g.r * 0.01))
            fillColor: "transparent"
            PathAngleArc { centerX: g.cx; centerY: g.cy; radiusX: g.r * 0.75; radiusY: g.r * 0.75; startAngle: 0; sweepAngle: 360 }
        }
        ShapePath {
            strokeColor: Theme.border
            strokeWidth: Math.max(1, Math.floor(g.r * 0.005))
            fillColor: "transparent"
            PathMultiline { paths: g.marcas(false) }
        }
        ShapePath {
            strokeColor: Theme.text
            strokeWidth: Math.max(1, Math.floor(g.r * 0.015))
            fillColor: "transparent"
            PathMultiline { paths: g.marcas(true) }
        }
    }

    // --- Cardinales y grados ---
    Repeater {
        model: 12
        delegate: CText {
            required property int index
            readonly property int grados: index * 30
            readonly property bool cardinal: grados % 90 === 0
            readonly property point p: g.punto(grados, g.r * 0.65)
            visible: g.dibujable
            text: cardinal ? ["N", "E", "S", "W"][grados / 90] : String(grados)
            color: grados === 0 ? Theme.danger : (cardinal ? Theme.text : Theme.textMuted)
            font.bold: cardinal
            font.pointSize: cardinal ? Math.max(6, Math.floor(g.r * 0.12)) : Math.max(5, Math.floor(g.r * 0.06))
            x: p.x - width / 2
            y: p.y - height / 2
        }
    }

    // --- Rumbo al centro ---
    CText {
        id: valor
        visible: g.dibujable
        text: Math.floor(g.rumbo) + "°"
        font.pointSize: 10
        font.bold: true
        anchors.horizontalCenter: parent.horizontalCenter
        y: g.cy - g.r * 0.1 - height * 0.55
    }
    MutedLabel {
        visible: g.dibujable
        text: g.direcciones[Math.floor((g.rumbo + 22.5) / 45)]
        font.pointSize: Math.max(6, Math.floor(g.r * 0.12))
        anchors.horizontalCenter: parent.horizontalCenter
        y: g.cy + g.r * 0.15 - height * 0.75
    }

    // --- Aguja con halo (geometría apuntando al norte; gira en GPU) ---
    Item {
        anchors.fill: parent
        visible: g.dibujable
        rotation: g.rumbo
        Shape {
            id: aguja
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            readonly property point punta: g.punto(0, g.r * 1.02)
            readonly property point izq: g.punto(-5, g.r * 0.35)
            readonly property point der: g.punto(5, g.r * 0.35)
            readonly property real base: Math.max(1, Math.floor(g.r * 0.015))

            ShapePath {
                strokeColor: Qt.alpha(Theme.accent, 25 / 255); strokeWidth: 4 * aguja.base; fillColor: "transparent"
                capStyle: ShapePath.RoundCap; joinStyle: ShapePath.RoundJoin
                PathPolyline { path: [aguja.punta, aguja.izq, aguja.der] }
            }
            ShapePath {
                strokeColor: Qt.alpha(Theme.accent, 34 / 255); strokeWidth: 3 * aguja.base; fillColor: "transparent"
                capStyle: ShapePath.RoundCap; joinStyle: ShapePath.RoundJoin
                PathPolyline { path: [aguja.punta, aguja.izq, aguja.der] }
            }
            ShapePath {
                strokeColor: Qt.alpha(Theme.accent, 51 / 255); strokeWidth: 2 * aguja.base; fillColor: "transparent"
                capStyle: ShapePath.RoundCap; joinStyle: ShapePath.RoundJoin
                PathPolyline { path: [aguja.punta, aguja.izq, aguja.der] }
            }
            ShapePath {
                strokeColor: Qt.alpha(Theme.accent, 102 / 255); strokeWidth: aguja.base; fillColor: "transparent"
                capStyle: ShapePath.RoundCap; joinStyle: ShapePath.RoundJoin
                PathPolyline { path: [aguja.punta, aguja.izq, aguja.der] }
            }
            ShapePath {
                strokeColor: Theme.accent
                strokeWidth: Math.max(1, Math.floor(g.r * 0.01))
                fillColor: Theme.accent
                joinStyle: ShapePath.RoundJoin
                PathPolyline { path: [aguja.punta, aguja.izq, aguja.der, aguja.punta] }
            }
        }
    }
}
