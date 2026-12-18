// Tarjeta de trayectoria 3D: solo agrega puntos con fix GPS válido
import QtQuick
import QtQuick.Layouts
import Centinela

Card {
    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        anchors.topMargin: 10
        anchors.bottomMargin: 10
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            TitleLabel { text: "TRAYECTORIA 3D" }
            Item { Layout.fillWidth: true }
            MutedLabel { text: "Traza con fix GPS (≥ " + Backend.minSatFix + " satélites)" }
            CButton {
                text: "Limpiar"
                onClicked: vista.geometria.limpiar()
            }
        }

        Trajectory3D {
            id: vista
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: 240
            Layout.minimumHeight: 200
        }
    }
}
