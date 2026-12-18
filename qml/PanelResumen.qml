// Franja compacta de resumen (pestañas distintas de General)
import QtQuick
import QtQuick.Layouts
import Centinela

Card {
    implicitHeight: 78

    component Metrica: Card {
        id: m
        property string titulo: ""
        property string valor: "--"
        property bool alerta: false
        sub: true
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1
        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            anchors.topMargin: 4
            anchors.bottomMargin: 4
            spacing: 0
            TitleLabel { text: m.titulo; elide: Text.ElideRight; Layout.fillWidth: true }
            ValueLabel {
                text: m.valor
                color: m.alerta ? Theme.danger : Theme.text
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.topMargin: 6
        anchors.bottomMargin: 6
        spacing: 8

        DonutChart {
            Layout.preferredWidth: 64
            Layout.preferredHeight: 64
            received: Backend.recibidos
            lost: Backend.perdidos
        }
        Metrica { titulo: "RECIBIDOS"; valor: Backend.recibidos }
        Metrica { titulo: "PERDIDOS"; valor: Backend.perdidos }
        Metrica { titulo: "T. MISIÓN"; valor: Backend.tMision.toFixed(2) + " s" }
        Metrica { titulo: "ALTITUD"; valor: Backend.hasData ? Math.max(0, Backend.altRel).toFixed(Backend.altDecimales) + " m" : "-- m" }
        Metrica {
            titulo: "VEL. VERTICAL"
            valor: Backend.hasData ? (Backend.velZ >= 0 ? "+" : "") + Backend.velZ.toFixed(1) + " m/s" : "-- m/s"
        }
        Metrica {
            titulo: "SATÉLITES"
            valor: Backend.numSat + "  " + (Backend.fix ? "FIX" : "SIN FIX")
            alerta: !Backend.fix
        }
    }
}
