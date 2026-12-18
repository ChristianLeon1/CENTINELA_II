// Velocímetro moderno (arco de 270°) renderizado en GPU con Qt Quick Shapes.
// Las marcas son geometría estática; la aguja gira con una transformación
// (sin re-triangular) y solo el arco activo cambia con el valor.
import QtQuick
import QtQuick.Shapes
import Centinela

Item {
    id: g
    property real value: 0
    property real maxValue: 200
    property string unit: "m/s"
    property int steps: 10

    readonly property int pasos: Math.max(5, steps)
    readonly property real ratio: maxValue > 0 ? Math.max(0, Math.min(1, value / maxValue)) : 0
    readonly property real r: Math.min(width, height) * 0.45
    readonly property real cx: width / 2
    readonly property real cy: height / 2
    readonly property real anchoPista: Math.max(2, Math.floor(r * 0.075))
    readonly property bool dibujable: r >= 10
    // Ángulos de QML: 0 = las 3 en punto, positivo = sentido horario
    readonly property real inicio: 135
    readonly property real barrido: 270

    implicitWidth: 120
    implicitHeight: 120

    function marcas(mayores) {
        const out = []
        const total = g.pasos * 5
        for (let i = 0; i <= total; ++i) {
            const esMayor = (i % 5) === 0
            if (esMayor !== mayores)
                continue
            const ang = (225 - 270 * i / total) * Math.PI / 180
            const c = Math.cos(ang), s = -Math.sin(ang)
            const ri = g.r * (esMayor ? 0.88 : 0.96)
            const ro = g.r * (esMayor ? 1.05 : 1.02)
            out.push([Qt.point(g.cx + ri * c, g.cy + ri * s), Qt.point(g.cx + ro * c, g.cy + ro * s)])
        }
        return out
    }

    function textoValor() {
        const v = Math.round(g.value * 100) / 100
        return Number.isInteger(v) ? v.toFixed(1) : String(v)
    }

    // --- Pista, marcas (estático) ---
    Shape {
        anchors.fill: parent
        visible: g.dibujable
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.border
            strokeWidth: g.anchoPista
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: g.cx; centerY: g.cy; radiusX: g.r; radiusY: g.r
                startAngle: g.inicio; sweepAngle: g.barrido
            }
        }
        ShapePath {
            strokeColor: Theme.border
            strokeWidth: Math.max(1, Math.floor(g.r * 0.015))
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: g.cx; centerY: g.cy; radiusX: g.r * 0.82; radiusY: g.r * 0.82
                startAngle: g.inicio; sweepAngle: g.barrido
            }
        }
        ShapePath {
            strokeColor: Theme.textDisabled
            strokeWidth: Math.max(1, Math.floor(g.r * 0.008))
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

    // --- Arco activo con halo luminoso ---
    Shape {
        anchors.fill: parent
        visible: g.dibujable && g.ratio > 0.001
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Qt.alpha(Theme.accent, 25 / 255)
            strokeWidth: g.anchoPista + 4 * g.r * 0.035
            fillColor: "transparent"; capStyle: ShapePath.RoundCap
            PathAngleArc { centerX: g.cx; centerY: g.cy; radiusX: g.r; radiusY: g.r; startAngle: g.inicio; sweepAngle: g.barrido * g.ratio }
        }
        ShapePath {
            strokeColor: Qt.alpha(Theme.accent, 34 / 255)
            strokeWidth: g.anchoPista + 3 * g.r * 0.035
            fillColor: "transparent"; capStyle: ShapePath.RoundCap
            PathAngleArc { centerX: g.cx; centerY: g.cy; radiusX: g.r; radiusY: g.r; startAngle: g.inicio; sweepAngle: g.barrido * g.ratio }
        }
        ShapePath {
            strokeColor: Qt.alpha(Theme.accent, 51 / 255)
            strokeWidth: g.anchoPista + 2 * g.r * 0.035
            fillColor: "transparent"; capStyle: ShapePath.RoundCap
            PathAngleArc { centerX: g.cx; centerY: g.cy; radiusX: g.r; radiusY: g.r; startAngle: g.inicio; sweepAngle: g.barrido * g.ratio }
        }
        ShapePath {
            strokeColor: Qt.alpha(Theme.accent, 102 / 255)
            strokeWidth: g.anchoPista + g.r * 0.035
            fillColor: "transparent"; capStyle: ShapePath.RoundCap
            PathAngleArc { centerX: g.cx; centerY: g.cy; radiusX: g.r; radiusY: g.r; startAngle: g.inicio; sweepAngle: g.barrido * g.ratio }
        }
        ShapePath {
            strokeColor: Theme.accent
            strokeWidth: Math.max(2, Math.floor(g.r * 0.05))
            fillColor: "transparent"; capStyle: ShapePath.RoundCap
            PathAngleArc { centerX: g.cx; centerY: g.cy; radiusX: g.r; radiusY: g.r; startAngle: g.inicio; sweepAngle: g.barrido * g.ratio }
        }
    }

    // --- Números de la escala ---
    Repeater {
        model: g.pasos + 1
        delegate: CText {
            required property int index
            readonly property real ang: (225 - 270 * index / g.pasos) * Math.PI / 180
            visible: g.dibujable
            text: Math.floor(g.maxValue * index / g.pasos)
            font.pointSize: Math.max(5, Math.floor(g.r * 0.07))
            x: g.cx + g.r * 0.72 * Math.cos(ang) - width / 2
            y: g.cy - g.r * 0.72 * Math.sin(ang) - height / 2
        }
    }

    // --- Aguja (gira en GPU) ---
    Item {
        anchors.fill: parent
        visible: g.dibujable
        rotation: g.inicio + g.barrido * g.ratio
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: Theme.accent
                strokeWidth: Math.max(2, Math.floor(g.r * 0.04))
                capStyle: ShapePath.RoundCap
                fillColor: "transparent"
                startX: g.cx + g.r * 0.75; startY: g.cy
                PathLine { x: g.cx + g.r * 0.95; y: g.cy }
            }
            ShapePath {
                strokeColor: Theme.surface
                strokeWidth: Math.max(1, Math.floor(g.r * 0.015))
                capStyle: ShapePath.RoundCap
                fillColor: "transparent"
                startX: g.cx + g.r * 0.75; startY: g.cy
                PathLine { x: g.cx + g.r * 0.95; y: g.cy }
            }
        }
    }

    // --- Valor central y unidad ---
    CText {
        visible: g.dibujable
        text: g.textoValor()
        font.pointSize: 10
        anchors.horizontalCenter: parent.horizontalCenter
        y: g.cy - g.r * 0.05 - height * 0.6
    }
    MutedLabel {
        visible: g.dibujable
        text: g.unit
        font.pointSize: Math.max(5, Math.floor(g.r * 0.08))
        anchors.horizontalCenter: parent.horizontalCenter
        y: g.cy + g.r * 0.18 - height * 0.8
    }
}
