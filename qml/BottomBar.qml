// Barra de control inferior (equivalente al QToolBar de la versión Python)
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Centinela

Rectangle {
    id: barra
    implicitHeight: 34
    color: Theme.surface

    component Separador: Rectangle {
        implicitWidth: 1
        Layout.fillHeight: true
        Layout.topMargin: 6
        Layout.bottomMargin: 6
        Layout.leftMargin: 6
        Layout.rightMargin: 6
        color: Theme.border
    }
    component Etiqueta: MutedLabel {
        font.pointSize: 9
    }

    Rectangle { width: parent.width; height: 1; color: Theme.border }

    // ---- Historial de la consola ----
    property int avisosSinLeer: 0
    readonly property int maxHistorial: 500
    ListModel { id: historial }
    Connections {
        target: Backend
        function onConsoleEvent(hora, mensaje, categoria) {
            historial.append({ hora: hora, mensaje: mensaje, categoria: categoria })
            if (historial.count > barra.maxHistorial)
                historial.remove(0, historial.count - barra.maxHistorial)
            if ((categoria === "warning" || categoria === "danger") && !panelHistorial.opened)
                barra.avisosSinLeer++
            if (panelHistorial.opened)
                listaHistorial.positionViewAtEnd()
        }
    }

    Popup {
        id: panelHistorial
        parent: barra
        x: chipConsola.x + 8
        y: -height - 6
        width: Math.max(560, chipConsola.width)
        height: 320
        padding: 10
        onOpened: { barra.avisosSinLeer = 0; listaHistorial.positionViewAtEnd() }
        background: Rectangle {
            color: Theme.surface
            radius: 8
            border.color: Theme.border
        }
        ColumnLayout {
            anchors.fill: parent
            spacing: 6
            RowLayout {
                Layout.fillWidth: true
                TitleLabel { text: "HISTORIAL DE LA CONSOLA" }
                Item { Layout.fillWidth: true }
                CButton { text: "Limpiar"; compacto: true; onClicked: historial.clear() }
                CButton { text: "Cerrar"; compacto: true; onClicked: panelHistorial.close() }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.bg
                radius: 6
                border.color: Theme.border
                ListView {
                    id: listaHistorial
                    anchors.fill: parent
                    anchors.margins: 6
                    clip: true
                    model: historial
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}
                    delegate: Text {
                        required property string hora
                        required property string mensaje
                        required property string categoria
                        width: ListView.view.width
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        font.family: Theme.monoFamily
                        font.pointSize: 9
                        text: hora + "  " + mensaje
                        color: categoria === "danger" ? Theme.danger
                             : categoria === "warning" ? Theme.warning
                             : categoria === "success" ? Theme.success : Theme.text
                    }
                }
                MutedLabel {
                    anchors.centerIn: parent
                    visible: historial.count === 0
                    text: "Sin mensajes"
                }
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 4

        Etiqueta { text: "Puerto" }
        Chip { compacto: true; text: Backend.configPort; estado: Backend.connected ? "success" : "" }
        Etiqueta { text: "Baud" }
        Chip { compacto: true; text: Backend.configBaud }

        Separador {}
        CButton {
            barra: true
            text: "Conectar"
            enabled: !Backend.connected
            onClicked: Backend.requestConnect(Backend.configPort, Backend.configBaud)
        }
        CButton {
            barra: true
            text: "Desconectar"
            enabled: Backend.connected
            onClicked: Backend.requestDisconnect()
        }

        Separador { visible: Backend.simulationMode }
        Chip { visible: Backend.simulationMode; compacto: true; text: Backend.simLabel }
        CButton {
            visible: Backend.simulationMode
            barra: true
            text: "⟲  Repetir simulación"
            onClicked: Backend.repeatSimulation()
        }

        Separador {}
        Etiqueta { text: "Ahorro" }
        ToggleSwitch { onToggled: (estado) => Backend.setSavingMode(estado) }

        Separador {}
        Etiqueta { text: "Consola" }
        Chip {
            id: chipConsola
            compacto: true
            llenar: true
            reservaDerecha: insignia.visible ? insignia.width + 6 : 0
            text: Backend.statusMessage
            estado: Backend.statusCategory
            // Ocupa todo el espacio hasta las baterías
            Layout.fillWidth: true
            Layout.minimumWidth: 200
            Layout.rightMargin: 6
            HoverHandler { id: hoverConsola; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: panelHistorial.opened ? panelHistorial.close() : panelHistorial.open() }
            ToolTip.visible: hoverConsola.hovered && !panelHistorial.opened
            ToolTip.delay: 600
            ToolTip.text: "Clic para ver el historial de mensajes"

            // Avisos / errores sin leer
            Rectangle {
                id: insignia
                visible: barra.avisosSinLeer > 0
                anchors.right: parent.right
                anchors.rightMargin: 4
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(height, cuenta.implicitWidth + 10)
                height: cuenta.implicitHeight + 2
                radius: height / 2
                color: Theme.danger
                CText {
                    id: cuenta
                    anchors.centerIn: parent
                    text: barra.avisosSinLeer > 99 ? "99+" : barra.avisosSinLeer
                    color: Theme.onStatus
                    font.pointSize: 8
                    font.bold: true
                }
            }
        }

        Etiqueta {
            text: Backend.hasSlowData ? "Batería Aviónica: " + Backend.bat + "%" : "Batería Aviónica: --%"
            color: Backend.hasSlowData && Backend.bat <= 20 ? Theme.danger : Theme.textMuted
            font.bold: Backend.hasSlowData && Backend.bat <= 20
        }
        Separador {}
        Etiqueta {
            text: Backend.pcBattery < 0 ? "Batería PC: N/A" : "Batería PC: " + Backend.pcBattery + "%"
            color: Backend.pcBattery >= 0 && Backend.pcBattery <= 20 ? Theme.danger : Theme.textMuted
            font.bold: Backend.pcBattery >= 0 && Backend.pcBattery <= 20
        }
    }
}
