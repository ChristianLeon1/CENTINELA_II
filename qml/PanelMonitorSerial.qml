// Monitor serial: cada trama recibida tal como llegó. ListView virtualizado:
// solo existen delegados para las líneas visibles.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Centinela

Card {
    id: mon
    // Barra inferior para escribir y enviar datos al puerto conectado
    property bool entrada: false
    // Fin de línea añadido a lo enviado (como el monitor serial de Arduino)
    readonly property var finesLinea: [
        { text: "Nueva línea (LF)", value: "\n" },
        { text: "Retorno (CR)", value: "\r" },
        { text: "CR + LF", value: "\r\n" },
        { text: "Sin fin de línea", value: "" }
    ]

    function enviar() {
        const t = txtEnviar.text
        if (!t.length)
            return
        Backend.sendCommand(t + cbFin.currentValue, "Enviado al puerto: " + t)
        txtEnviar.clear()
    }

    Binding {
        target: Backend.serialLog
        property: "active"
        value: mon.visible
    }
    Connections {
        target: Backend.serialLog
        function onLinesAppended() {
            if (chkAuto.checked)
                lista.positionViewAtEnd()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            TitleLabel { text: "MONITOR SERIAL · DATOS RECIBIDOS" }
            Item { Layout.fillWidth: true }
            MutedLabel { text: Backend.serialLog.info }
            Item { implicitWidth: 12 }
            CCheck {
                text: "Marca de tiempo"
                checked: Backend.serialLog.showTimestamp
                onToggled: Backend.serialLog.showTimestamp = checked
            }
            CCheck {
                id: chkAuto
                text: "Autodesplazar"
                checked: true
            }
            CButton {
                text: Backend.serialLog.paused ? "Reanudar" : "Pausar"
                onClicked: Backend.serialLog.paused = !Backend.serialLog.paused
            }
            CButton {
                text: "Limpiar"
                onClicked: Backend.serialLog.clear()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.bg
            radius: 7
            border.color: Theme.border

            ListView {
                id: lista
                anchors.fill: parent
                anchors.margins: 6
                clip: true
                model: Backend.serialLog
                reuseItems: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: Math.max(width, 2400)
                flickableDirection: Flickable.AutoFlickIfNeeded
                ScrollBar.vertical: ScrollBar {}
                ScrollBar.horizontal: ScrollBar {}
                delegate: Text {
                    required property string display
                    text: display
                    textFormat: Text.PlainText
                    font.family: Theme.monoFamily
                    font.pointSize: 9
                    color: Theme.success
                }
            }
        }

        RowLayout {
            visible: mon.entrada
            Layout.fillWidth: true
            spacing: 8
            CField {
                id: txtEnviar
                placeholderText: Backend.connected ? "Escribir datos para enviar al puerto…"
                                                   : "Sin conexión: conecta el puerto para enviar"
                font.family: Theme.monoFamily
                Layout.fillWidth: true
                onAccepted: mon.enviar()
            }
            CCombo {
                id: cbFin
                textRole: "text"
                valueRole: "value"
                model: mon.finesLinea
                Layout.preferredWidth: 170
            }
            CButton {
                text: "Enviar"
                variant: "primary"
                enabled: Backend.connected
                onClicked: mon.enviar()
            }
        }
    }
}
