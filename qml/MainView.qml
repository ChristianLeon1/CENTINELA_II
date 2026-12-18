// Ventana principal de la estación terrena.
//
// Pestañas:
//   General           GPS + telecomandos, visor 3D + altímetro, paquetes +
//                     cinemática, estados + gráficas
//   Gráficas          todas las series de telemetría
//   Status de misión  estados, paquetes, detalle de trama y monitor serial
//   Navegación        visor 3D, trayectoria 3D y dinámica
// Las páginas ocultas no se renderizan ni recalculan sus gráficas.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Centinela

Item {
    id: mv
    // Hueco donde se coloca el visor 3D único (General o Navegación)
    property Item visorSlot: slotGeneral

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            Layout.topMargin: 10
            Layout.bottomMargin: 8
            spacing: 8

            PanelSuperior { Layout.fillWidth: true }

            TabBar {
                id: tabs
                Layout.fillWidth: true
                background: Item {
                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 1
                        color: Qt.alpha(Theme.border, 0.55)
                    }
                }
                Repeater {
                    model: ["GENERAL", "GRÁFICAS", "STATUS DE MISIÓN", "NAVEGACIÓN"]
                    delegate: TabButton {
                        id: pestana
                        required property string modelData
                        text: modelData
                        width: implicitWidth
                        hoverEnabled: true
                        leftPadding: 22
                        rightPadding: 22
                        topPadding: 7
                        bottomPadding: 7
                        contentItem: Text {
                            text: pestana.text
                            font.bold: true
                            font.letterSpacing: 1
                            color: pestana.checked ? Theme.accent : (pestana.hovered ? Theme.text : Theme.textMuted)
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Item {
                            Rectangle {
                                anchors.bottom: parent.bottom
                                width: parent.width
                                height: 2
                                color: pestana.checked ? Theme.accent : "transparent"
                            }
                        }
                        HoverHandler { cursorShape: Qt.PointingHandCursor }
                    }
                }
                onCurrentIndexChanged: {
                    if (currentIndex === 0)
                        mv.visorSlot = slotGeneral
                    else if (currentIndex === 3)
                        mv.visorSlot = slotNav
                }
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: tabs.currentIndex

                // ---------- GENERAL ----------
                Item {
                    RowLayout {
                        anchors.fill: parent
                        anchors.topMargin: 10
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            Layout.horizontalStretchFactor: 3
                            spacing: 10

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 10

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.preferredWidth: 1
                                    Layout.horizontalStretchFactor: 9
                                    spacing: 10
                                    GpsMap {
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                    }
                                    PanelComandos { columnas: 4; Layout.fillWidth: true }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.preferredWidth: 1
                                    Layout.horizontalStretchFactor: 13
                                    spacing: 10
                                    Item {
                                        id: slotGeneral
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        Layout.preferredWidth: 1
                                        Layout.horizontalStretchFactor: 3
                                    }
                                    Altimetro {
                                        value: Backend.altRel
                                        maxima: Backend.altMaxRegistrada
                                        decimales: Backend.altDecimales
                                        hayDatos: Backend.hasData
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        Layout.preferredWidth: 1
                                        Layout.horizontalStretchFactor: 1
                                        Layout.minimumWidth: 170
                                    }
                                }
                            }

                            PanelMision { Layout.fillWidth: true }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            Layout.horizontalStretchFactor: 1
                            spacing: 10
                            PanelEstados { Layout.fillWidth: true }
                            PanelGraficas {
                                compacto: true
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                            }
                        }
                    }
                }

                // ---------- GRÁFICAS ----------
                Item {
                    PanelGraficas {
                        anchors.fill: parent
                        anchors.topMargin: 10
                    }
                }

                // ---------- STATUS DE MISIÓN ----------
                Item {
                    PanelStatusMision {
                        anchors.fill: parent
                        anchors.topMargin: 10
                    }
                }

                // ---------- NAVEGACIÓN ----------
                Item {
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.topMargin: 10
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            spacing: 10
                            Item {
                                id: slotNav
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.preferredWidth: 1
                            }
                            PanelTrayectoria3D {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.preferredWidth: 1
                            }
                        }

                        // Dinámica: velocidad, aceleraciones y brújula
                        Card {
                            Layout.fillWidth: true
                            implicitHeight: 210
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                anchors.topMargin: 8
                                anchors.bottomMargin: 8
                                spacing: 4
                                TitleLabel { text: "DINÁMICA" }
                                PanelCinematica {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                }
                            }
                        }
                    }
                }
            }

            // Franja compacta: solo fuera de General (General ya trae la suya)
            PanelResumen {
                visible: tabs.currentIndex !== 0
                Layout.fillWidth: true
            }
        }

        BottomBar { Layout.fillWidth: true }
    }
}
