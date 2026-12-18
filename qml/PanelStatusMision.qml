// Pestaña "Status de misión": estados, paquetes, detalle de la última trama
// y monitor serial.
import QtQuick
import QtQuick.Layouts
import Centinela

Item {
    RowLayout {
        anchors.fill: parent
        spacing: 10

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            Layout.horizontalStretchFactor: 40
            spacing: 10

            PanelEstados { Layout.fillWidth: true }

            // Paquetes
            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    anchors.topMargin: 10
                    anchors.bottomMargin: 10
                    spacing: 8
                    RowLayout {
                        spacing: 14
                        DonutChart {
                            Layout.preferredWidth: 96
                            Layout.preferredHeight: 96
                            received: Backend.recibidos
                            lost: Backend.perdidos
                        }
                        GridLayout {
                            columns: 2
                            rowSpacing: 4
                            Layout.fillWidth: true
                            TitleLabel { text: "PAQUETES"; Layout.columnSpan: 2 }
                            MutedLabel { text: "Recibidos" }
                            ValueLabel { text: Backend.recibidos; Layout.alignment: Qt.AlignRight }
                            MutedLabel { text: "Perdidos" }
                            ValueLabel { text: Backend.perdidos; Layout.alignment: Qt.AlignRight }
                        }
                    }
                    PlotCard {
                        titulo: "Paquetes / s"
                        unidad: "paq/s"
                        color: Theme.seriePaquetes
                        decimales: 1
                        serie: SeriesStore.Paquetes
                        ventana: 1e9
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 150
                    }
                }
            }

            // Detalle de la última trama
            Card {
                Layout.fillWidth: true
                implicitHeight: detalle.implicitHeight + 20
                ColumnLayout {
                    id: detalle
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    anchors.topMargin: 10
                    anchors.bottomMargin: 10
                    spacing: 6
                    TitleLabel { text: "DETALLE DE TELEMETRÍA" }
                    GridLayout {
                        columns: 2
                        columnSpacing: 12
                        rowSpacing: 5
                        Layout.fillWidth: true

                        component Clave: MutedLabel { Layout.fillWidth: true }
                        component Valor: CText {
                            property bool hay: Backend.hasSlowData
                            font.bold: true
                            Layout.alignment: Qt.AlignRight
                        }

                        Clave { text: "Tiempo de misión" }
                        Valor { text: hay ? Backend.tMisionLento.toFixed(2) + " s" : "--" }
                        Clave { text: "Hora GPS" }
                        Valor { text: hay ? Backend.horaGps : "--" }
                        Clave { text: "Satélites" }
                        Valor {
                            text: hay ? Backend.numSatLento : "--"
                            color: hay && Backend.numSatLento < Backend.minSatFix ? Theme.danger : Theme.text
                        }
                        Clave { text: "Último comando" }
                        Valor { text: hay ? Backend.ultimoComando : "--" }
                        Clave { text: "Origen disparo" }
                        Valor { text: hay ? Backend.origenDisparo : "--" }
                        Clave { text: "Altitud máxima" }
                        Valor { text: hay ? Backend.altMax.toFixed(1) + " m" : "--" }
                        Clave { text: "Temperatura" }
                        Valor { text: hay ? Backend.temp.toFixed(1) + " °C" : "--" }
                        Clave { text: "Voltaje" }
                        Valor { text: hay ? Backend.vbat.toFixed(2) + " V" : "--" }
                        Clave { text: "Corriente" }
                        Valor { text: hay ? Backend.current.toFixed(1) + " mA" : "--" }
                        Clave { text: "Batería Aviónica" }
                        Valor { text: hay ? Backend.bat + " %" : "--" }
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            Layout.horizontalStretchFactor: 60
            spacing: 10

            PanelComandos {
                columnas: 7
                Layout.fillWidth: true
            }
            PanelMonitorSerial {
                entrada: true
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }
    }
}
