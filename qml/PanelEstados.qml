import QtQuick
import QtQuick.Layouts
import Centinela

Card {
    id: pe
    implicitHeight: col.implicitHeight + 24

    readonly property var estilo: ({
        espera:     { fondo: Theme.surfaceAlt, texto: Theme.text,     borde: Theme.border },
        ascenso:    { fondo: Theme.warning,    texto: Theme.onStatus, borde: Theme.warning },
        apogeo:     { fondo: Theme.accent,     texto: Theme.onAccent, borde: Theme.accent },
        despliegue: { fondo: Theme.danger,     texto: Theme.onStatus, borde: Theme.danger },
        descenso:   { fondo: Theme.success,    texto: Theme.onStatus, borde: Theme.success }
    })
    readonly property var actual: estilo[Backend.etapaEstilo] || estilo.espera

    ColumnLayout {
        id: col
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        TitleLabel { text: "ESTADOS DEL SISTEMA" }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 4
            Layout.bottomMargin: 4
            spacing: 10
            LedIndicator { text: "Micro SD"; active: Backend.sd; Layout.fillWidth: true }
            LedIndicator { text: "MOSFET"; active: Backend.mosfet; Layout.fillWidth: true }
            LedIndicator { text: "Fix GPS"; active: Backend.gpsFix; Layout.fillWidth: true }
        }

        TitleLabel { text: "ETAPA DE MISIÓN" }

        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 36
            implicitHeight: etapa.implicitHeight + 12
            radius: 8
            color: pe.actual.fondo
            border.color: pe.actual.borde
            CText {
                id: etapa
                anchors.centerIn: parent
                text: Backend.etapa
                color: pe.actual.texto
                font.pointSize: 12
                font.bold: true
                font.letterSpacing: 1
            }
        }

        MutedLabel {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: "Origen disparo: " + Backend.origenDisparo
        }
    }
}
