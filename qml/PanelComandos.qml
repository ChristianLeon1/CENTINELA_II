// Telecomandos de aviónica y payload
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Centinela

Card {
    id: pc
    property int columnas: 3
    implicitHeight: col.implicitHeight + 20

    // (texto del botón, código, descripción para la consola, variante)
    readonly property var botones: [
        ["Reset", "0", "Reset", "danger"],
        ["Localización", "1", "Ráfaga de localización a 2.4 kHz", ""],
        ["Abrir recuperación", "10", "Abrir sistema de recuperación", ""],
        ["Cerrar recuperación", "11", "Cerrar sistema de recuperación", ""],
        ["Iniciar T. misión", "5", "Iniciar tiempo de misión", ""],
        ["Desplegar paracaídas", "9", "Desplegar paracaídas", "danger"],
        ["Abortar misión", "8", "Abortar misión", "danger"]
    ]

    function enviarLibre() {
        const t = libre.text.trim()
        if (!t)
            return
        // Igual que los botones: salto de línea final para el Arduino
        Backend.sendCommand(t + "\n", "Comando libre enviado: " + t)
        libre.clear()
    }

    ColumnLayout {
        id: col
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        anchors.topMargin: 10
        anchors.bottomMargin: 10
        spacing: 6

        TitleLabel { text: "TELECOMANDOS" }

        GridLayout {
            Layout.fillWidth: true
            columns: pc.columnas
            rowSpacing: 6
            columnSpacing: 6
            Repeater {
                model: pc.botones
                delegate: CButton {
                    required property var modelData
                    compacto: true
                    text: modelData[0]
                    variant: modelData[3]
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    ToolTip.visible: hovered
                    ToolTip.delay: 600
                    ToolTip.text: "Código " + modelData[1]
                    onClicked: Backend.sendCommand(modelData[1] + "\n",
                                                   "Comando enviado: " + modelData[2] + " (" + modelData[1] + ")")
                }
            }
        }

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.border }

        TitleLabel { text: "COMANDO LIBRE" }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            CField {
                id: libre
                placeholderText: "Ej: 99, TEST…"
                Layout.fillWidth: true
                Layout.horizontalStretchFactor: 3
                onAccepted: pc.enviarLibre()
            }
            CButton {
                text: "Enviar"
                variant: "primary"
                Layout.fillWidth: true
                Layout.horizontalStretchFactor: 1
                onClicked: pc.enviarLibre()
            }
        }
    }
}
