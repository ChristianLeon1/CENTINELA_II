// Franja inferior de la vista General: paquetes / tiempo de misión
// (anillo + gráfica de tasa de paquetes) + cinemática.
import QtQuick
import QtQuick.Layouts
import Centinela

Card {
    implicitHeight: 190

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 12

        Card {
            sub: true
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            Layout.horizontalStretchFactor: 45

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                anchors.topMargin: 8
                anchors.bottomMargin: 8
                spacing: 4

                TitleLabel { text: "PAQUETES Y MISIÓN" }

                // Resumen 50 % / gráfica 50 %: anchos fijos por proporción, sin
                // depender del contenido (no se redimensiona en cada paquete)
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 12

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 1
                        Layout.minimumWidth: 0
                        Layout.horizontalStretchFactor: 50
                        clip: true

                        RowLayout {
                            anchors.fill: parent
                            spacing: 10
                            DonutChart {
                                Layout.preferredWidth: 72
                                Layout.preferredHeight: 72
                                Layout.alignment: Qt.AlignVCenter
                                received: Backend.recibidos
                                lost: Backend.perdidos
                            }
                            GridLayout {
                                columns: 2
                                columnSpacing: 10
                                rowSpacing: 2
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignVCenter
                                component Valor: CText {
                                    font.bold: true
                                    horizontalAlignment: Text.AlignRight
                                    elide: Text.ElideLeft
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
                                }
                                MutedLabel { text: "Recibidos" }
                                Valor { text: Backend.recibidos }
                                MutedLabel { text: "Perdidos" }
                                Valor { text: Backend.perdidos }
                                MutedLabel { text: "T. misión" }
                                Valor { text: Backend.tMision.toFixed(2) + " s" }
                            }
                        }
                    }

                    PlotCard {
                        titulo: "Paquetes / s"
                        unidad: "paq/s"
                        color: Theme.seriePaquetes
                        decimales: 1
                        serie: SeriesStore.Paquetes
                        ventana: 1e9   // sin ventana deslizante: todo el vuelo
                        altoMinimo: 40
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 1
                        Layout.minimumWidth: 0
                        Layout.horizontalStretchFactor: 50
                    }
                }
            }
        }

        PanelCinematica {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            Layout.horizontalStretchFactor: 55
        }
    }
}
