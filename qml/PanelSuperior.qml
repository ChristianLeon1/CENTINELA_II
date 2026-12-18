// Encabezado: logo, título de misión, GPU en uso, reloj y selector de tema
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Centinela

Card {
    id: sup
    implicitHeight: 64

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 14
        anchors.topMargin: 6
        anchors.bottomMargin: 6
        spacing: 14

        Image {
            visible: Backend.logoAvailable
            source: Backend.logoAvailable ? "image://tint/" + Theme.text.toString().substring(1) + "/44" : ""
            sourceSize.height: 44
            asynchronous: true
            fillMode: Image.PreserveAspectFit
            Layout.preferredHeight: 44
            Layout.preferredWidth: implicitWidth
        }
        ValueLabel {
            visible: !Backend.logoAvailable
            text: "ORBITAL"
        }

        Item { Layout.fillWidth: true }

        CText {
            text: "CENTINELA II"
            font.pointSize: 22
            font.bold: true
            font.letterSpacing: 4
        }
        ColumnLayout {
            visible: sup.width >= 900
            spacing: 0
            TitleLabel { text: "CENTRO INICIAL" }
            TitleLabel { text: "EJECUCIÓN LANZAMIENTO" }
        }

        Item { Layout.fillWidth: true }

        MutedLabel {
            visible: text !== "" && sup.width >= 1200
            text: Backend.gpuInfo !== "" ? "GPU: " + Backend.gpuInfo : ""
            font.pointSize: 8
            elide: Text.ElideRight
            Layout.maximumWidth: 380
        }
        CText {
            id: reloj
            text: "--:--:--"
            font.pointSize: 15
            font.family: Theme.monoFamily
        }
        CButton {
            variant: "icon"
            // Muestra el icono del tema AL QUE se cambiará
            text: Theme.dark ? "☀" : "☾"
            ToolTip.visible: hovered
            ToolTip.delay: 500
            ToolTip.text: Theme.dark ? "Cambiar a tema claro" : "Cambiar a tema oscuro"
            onClicked: Theme.toggle()
        }
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: reloj.text = Qt.formatTime(new Date(), "hh:mm:ss")
    }
}
