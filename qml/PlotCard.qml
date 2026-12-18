// Tarjeta de gráfica de telemetría: encabezado (título + valor actual) y
// la gráfica GPU (TelemetryPlot) con sus ejes.
import QtQuick
import QtQuick.Layouts
import Centinela

Card {
    id: pc
    sub: true
    property string titulo: ""
    property string unidad: ""
    property color color: Theme.accent
    property int decimales: 2
    property int serie: SeriesStore.Altitud
    property real ventana: 30
    property real altoMinimo: 70
    // Varias series en la misma gráfica: la principal (`serie`) más estas,
    // con escala común. `nombres` etiqueta cada línea (principal primero).
    property var seriesExtra: []
    property var coloresExtra: []
    property var nombres: []
    readonly property bool multiple: seriesExtra.length > 0

    readonly property real ejeIzq: 44
    readonly property real ejeAbajo: 16

    implicitWidth: 200
    implicitHeight: 120

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.topMargin: 8
        anchors.rightMargin: 6
        anchors.bottomMargin: 4
        spacing: 2

        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            TitleLabel {
                text: pc.titulo.toUpperCase()
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            CText {
                visible: !pc.multiple
                text: grafica.hasData ? grafica.lastValue.toFixed(pc.decimales) : "--"
                color: pc.color
                font.pointSize: 13
                font.bold: true
                horizontalAlignment: Text.AlignRight
                Layout.minimumWidth: 90
            }
            // Leyenda con el valor actual de cada serie
            Repeater {
                model: pc.multiple ? pc.seriesExtra.length + 1 : 0
                delegate: CText {
                    required property int index
                    readonly property real valor: index === 0 ? grafica.lastValue
                                                              : (grafica.extraLastValues[index - 1] ?? NaN)
                    text: (pc.nombres[index] || "") + " "
                          + (grafica.hasData && isFinite(valor) ? valor.toFixed(pc.decimales) : "--")
                    color: index === 0 ? pc.color : (pc.coloresExtra[index - 1] || pc.color)
                    font.pointSize: 11
                    font.bold: true
                    horizontalAlignment: Text.AlignRight
                    Layout.minimumWidth: 80
                }
            }
            MutedLabel { text: pc.unidad }
        }

        Item {
            id: area
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: pc.altoMinimo

            TelemetryPlot {
                id: grafica
                x: pc.ejeIzq
                y: 4
                width: Math.max(0, area.width - pc.ejeIzq - 4)
                height: Math.max(0, area.height - 4 - pc.ejeAbajo)
                store: Backend.series
                serie: pc.serie
                windowSeconds: pc.ventana
                lineColor: pc.color
                gridColor: Theme.grid
                extraSeries: pc.seriesExtra
                extraColors: pc.coloresExtra
            }
            // Ejes
            Rectangle { x: grafica.x; y: grafica.y; width: 1; height: grafica.height; color: Theme.grid }
            Rectangle { x: grafica.x; y: grafica.y + grafica.height; width: grafica.width; height: 1; color: Theme.grid }

            Repeater {
                model: 12
                delegate: MutedLabel {
                    required property int index
                    visible: index < grafica.yTickLabels.length
                    text: visible ? grafica.yTickLabels[index] : ""
                    font.pointSize: 8
                    x: grafica.x - 6 - width
                    y: visible ? grafica.y + grafica.yTickPos[index] - height / 2 : 0
                }
            }
            Repeater {
                model: 16
                delegate: MutedLabel {
                    required property int index
                    visible: index < grafica.xTickLabels.length
                    text: visible ? grafica.xTickLabels[index] : ""
                    font.pointSize: 8
                    x: visible ? grafica.x + grafica.xTickPos[index] - width / 2 : 0
                    y: grafica.y + grafica.height + 2
                }
            }
            // Punto de cabeza
            Rectangle {
                visible: grafica.hasData
                width: 8; height: 8; radius: 4
                x: grafica.x + grafica.head.x - 4
                y: grafica.y + grafica.head.y - 4
                color: pc.color
                border.width: 2
                border.color: Theme.surfaceAltBottom
            }
        }
    }
}
