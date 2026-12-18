// Altímetro vertical (0 – 2000 m) renderizado en GPU
import QtQuick
import QtQuick.Shapes
import Centinela

Card {
    id: alt
    property real value: 0          // se recorta a 0: no se muestran alturas negativas
    property real maxima: 0         // altura máxima registrada
    property int decimales: 0       // resolución con la que llega la altura en el paquete
    property bool hayDatos: true
    readonly property real minimo: 0
    readonly property real maximo: 2000

    readonly property real mostrado: Math.max(0, value)
    readonly property real ratio: Math.max(0, Math.min(1, (mostrado - minimo) / (maximo - minimo)))
    readonly property real anchoBarra: 10
    readonly property real barraX: width / 2 + 10
    readonly property real arriba: 40
    readonly property real abajo: height - 120
    readonly property real altoBarra: Math.max(1, abajo - arriba)
    readonly property real altoActivo: altoBarra * ratio
    readonly property real finMarca: barraX - 10

    function yDe(v) { return alt.abajo - alt.altoBarra * (v - alt.minimo) / (alt.maximo - alt.minimo) }

    function marcas(mayores) {
        const out = []
        for (let v = alt.minimo; v <= alt.maximo; v += 100) {
            const esMayor = v % 500 === 0
            if (esMayor !== mayores)
                continue
            const y = alt.yDe(v)
            out.push([Qt.point(alt.finMarca - (esMayor ? 12 : 6), y), Qt.point(alt.finMarca, y)])
        }
        return out
    }

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.textMuted; strokeWidth: 1; fillColor: "transparent"
            PathMultiline { paths: alt.marcas(false) }
        }
        ShapePath {
            strokeColor: Theme.text; strokeWidth: 2; fillColor: "transparent"
            PathMultiline { paths: alt.marcas(true) }
        }
    }

    Repeater {
        model: 5   // 0, 500, 1000, 1500, 2000
        delegate: MutedLabel {
            required property int index
            text: index * 500
            font.pointSize: 9
            x: alt.finMarca - 12 - 8 - width
            y: alt.yDe(index * 500) - height / 2
        }
    }

    // Pista
    Rectangle {
        x: alt.barraX; y: alt.arriba
        width: alt.anchoBarra; height: alt.altoBarra
        radius: alt.anchoBarra / 2
        color: Theme.border
    }
    // Halo de la barra activa
    Repeater {
        model: 4
        delegate: Rectangle {
            required property int index
            readonly property int i: 4 - index
            readonly property real grueso: 4 + i * 4
            visible: alt.altoActivo > 0.5
            x: alt.barraX - grueso / 2
            y: alt.abajo - alt.altoActivo - grueso / 2
            width: alt.anchoBarra + grueso
            height: alt.altoActivo + grueso
            radius: width / 2
            color: "transparent"
            border.width: grueso
            border.color: Qt.alpha(Theme.accent, Math.floor(255 / (i * 2.5)) / 255)
        }
    }
    // Barra activa
    Rectangle {
        visible: alt.altoActivo > 0.5
        x: alt.barraX
        y: alt.abajo - alt.altoActivo
        width: alt.anchoBarra
        height: alt.altoActivo
        radius: alt.anchoBarra / 2
        color: Theme.accent
    }
    // Flecha indicadora (solo se traslada)
    Shape {
        x: alt.barraX + alt.anchoBarra + 8
        y: alt.abajo - alt.altoActivo
        width: 10; height: 1
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeWidth: -1
            fillColor: Theme.accent
            PathPolyline { path: [Qt.point(0, 0), Qt.point(10, -10 / 1.5), Qt.point(10, 10 / 1.5), Qt.point(0, 0)] }
        }
    }
    // Marca de la altura máxima registrada sobre la pista
    Rectangle {
        visible: alt.hayDatos && alt.maxima > 0
        x: alt.barraX - 4
        y: alt.yDe(Math.min(alt.maxima, alt.maximo)) - 1
        width: alt.anchoBarra + 8
        height: 2
        color: Theme.danger
    }
    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: alt.abajo + 28
        spacing: 6
        CText {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "ALTURA: " + (alt.hayDatos ? alt.mostrado.toFixed(alt.decimales) : "--") + " m"
            font.pointSize: 13
        }
        CText {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "MÁX: " + (alt.hayDatos ? Math.max(0, alt.maxima).toFixed(alt.decimales) : "--") + " m"
            font.pointSize: 11
            color: Theme.textMuted
        }
    }
}
