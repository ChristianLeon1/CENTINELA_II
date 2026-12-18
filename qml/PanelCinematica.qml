// Velocidad vertical, aceleraciones por eje y brújula
import QtQuick
import QtQuick.Layouts
import Centinela

Card {
    sub: true

    component Columna: ColumnLayout {
        id: columna
        property alias titulo: etiqueta.text
        default property alias contenido: hueco.data
        spacing: 2
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1
        Item {
            id: hueco
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
        TitleLabel {
            id: etiqueta
            Layout.alignment: Qt.AlignHCenter
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.topMargin: 6
        anchors.bottomMargin: 6
        spacing: 10

        Columna {
            titulo: "VELOCIDAD"
            Speedometer { anchors.fill: parent; maxValue: 200; unit: "m/s"; steps: 10; value: Math.abs(Backend.velZ) }
        }
        Columna {
            titulo: "ACEL. X"
            Speedometer { anchors.fill: parent; maxValue: 20; unit: "m/s²"; steps: 5; value: Math.abs(Backend.ax) }
        }
        Columna {
            titulo: "ACEL. Y"
            Speedometer { anchors.fill: parent; maxValue: 20; unit: "m/s²"; steps: 5; value: Math.abs(Backend.ay) }
        }
        Columna {
            titulo: "ACEL. Z"
            Speedometer { anchors.fill: parent; maxValue: 20; unit: "m/s²"; steps: 5; value: Math.abs(Backend.az) }
        }
        Columna {
            titulo: "BRÚJULA"
            Compass { anchors.fill: parent; heading: Backend.yaw }
        }
    }
}
