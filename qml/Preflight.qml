// Ventana Pre-Flight: calibración 3D, modo (serial / simulación) y monitor
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import Centinela

Item {
    id: pf
    required property var ventana
    property alias visorSlot: slot3d

    // Velocidades de reproducción de la simulación
    readonly property var velocidades: [0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0]
    readonly property var bauds: ["9600", "19200", "31250", "38400", "57600", "74880", "115200",
                                  "230400", "250000", "460800", "500000", "921600", "1000000", "2000000"]
    property var puertos: ["Ninguno"]
    property real duracionSim: 0
    property real inicioGuardado: Number(Config.get("inicio_simulacion", 0))

    function actualizarPuertos(lista) {
        const nuevos = lista.length ? lista.slice() : ["Ninguno"]
        if (JSON.stringify(nuevos) === JSON.stringify(pf.puertos) && cbPuerto.count > 0)
            return
        const previo = cbPuerto.currentText
        const guardado = String(Config.get("puerto", "Ninguno"))
        pf.puertos = nuevos
        let i = nuevos.indexOf(previo)
        if (i < 0)
            i = nuevos.indexOf(guardado)
        cbPuerto.currentIndex = Math.max(0, i)
    }

    function calcularDuracion(ruta) {
        slInicio.enabled = false
        if (!ruta) {
            lblInicio.text = "--:-- / --:--"
            return
        }
        lblInicio.text = "calculando…"
        Backend.computeCsvDuration(ruta)
    }

    function etiquetaInicio() {
        lblInicio.text = Backend.formatTime(slInicio.value / 10) + " / " + Backend.formatTime(pf.duracionSim)
    }

    // Asigna `eje` al ángulo dado. Si otro ángulo ya lo usaba, intercambian
    // ejes: cada eje del sensor queda asignado exactamente una vez.
    function asignarEje(angulo, eje) {
        const props = { "Pitch": "mapPitch", "Roll": "mapRoll", "Yaw": "mapYaw" }
        const propio = props[angulo]
        const anterior = pf.ventana[propio]
        if (anterior === eje)
            return
        for (const a in props)
            if (a !== angulo && pf.ventana[props[a]] === eje)
                pf.ventana[props[a]] = anterior
        pf.ventana[propio] = eje
    }

    function finalizar() {
        Config.update({
            "puerto": cbPuerto.currentText,
            "baudrate": parseInt(cbBaud.currentText),
            "map_pitch": ventana.mapPitch,
            "map_roll": ventana.mapRoll,
            "map_yaw": ventana.mapYaw,
            "offset_pitch": ventana.offsetPitch,
            "offset_roll": ventana.offsetRoll,
            "offset_yaw": ventana.offsetYaw,
            "invert_pitch": ventana.invertPitch,
            "invert_roll": ventana.invertRoll,
            "invert_yaw": ventana.invertYaw,
            "conjugar_q": ventana.conjugarQ,
            "is_simulation": rbSim.checked,
            "archivo_simulacion": txtCsv.text,
            "velocidad_simulacion": cbVel.currentValue,
            "inicio_simulacion": slInicio.value / 10,
            "tema": Theme.name
        })
        ventana.lanzar()
    }

    Connections {
        target: Backend
        function onPortsChanged() { pf.actualizarPuertos(Backend.ports) }
        function onStatusLine(linea) {
            monitor.append(linea)
            monitor.cursorPosition = monitor.length
        }
        function onCsvDurationReady(ruta, duracion) {
            if (ruta !== txtCsv.text)
                return  // llegó tarde: ya se eligió otro archivo
            if (duracion < 0) {
                lblInicio.text = "Archivo no válido"
                return
            }
            pf.duracionSim = duracion
            slInicio.to = Math.max(1, Math.floor(duracion * 10))   // pasos de 0.1 s
            slInicio.enabled = duracion > 0
            slInicio.value = Math.floor(Math.min(pf.inicioGuardado, duracion) * 10)
            pf.inicioGuardado = 0   // solo aplica al archivo guardado
            pf.etiquetaInicio()
        }
    }

    FileDialog {
        id: dialogoCsv
        title: "Seleccionar CSV de Simulación"
        currentFolder: Backend.baseDirUrl
        nameFilters: ["Archivos CSV (*.csv)", "Todos los archivos (*)"]
        options: FileDialog.DontUseNativeDialog
        onAccepted: txtCsv.text = Backend.urlToLocalFile(selectedFile)
    }

    component Celda: CText { font.bold: true }

    GridLayout {
        anchors.fill: parent
        anchors.margins: 11
        columns: 2
        rowSpacing: 15
        columnSpacing: 15

        // ---------- CUADRANTE 1: CONFIGURACIÓN 3D ----------
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            Layout.preferredHeight: 1
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 11
                spacing: 8
                TitleLabel { text: "CONFIGURACIÓN 3D" }
                GridLayout {
                    columns: 4
                    rowSpacing: 10
                    columnSpacing: 10
                    Layout.fillWidth: true

                    Celda { text: "Sensor" }
                    Celda { text: "Mapear a" }
                    Celda { text: "Offset (°)" }
                    Celda { text: "Invertir" }

                    CText { text: "Pitch:" }
                    CCombo {
                        model: ["X", "Y", "Z"]
                        currentIndex: Math.max(0, ["X", "Y", "Z"].indexOf(pf.ventana.mapPitch))
                        onActivated: pf.asignarEje("Pitch", currentText)
                        Layout.fillWidth: true
                    }
                    CDoubleSpin {
                        value: pf.ventana.offsetPitch
                        onValueModified: pf.ventana.offsetPitch = value
                        Layout.fillWidth: true
                    }
                    CCheck {
                        text: "Inv."
                        checked: pf.ventana.invertPitch
                        onToggled: pf.ventana.invertPitch = checked
                    }

                    CText { text: "Roll:" }
                    CCombo {
                        model: ["X", "Y", "Z"]
                        currentIndex: Math.max(0, ["X", "Y", "Z"].indexOf(pf.ventana.mapRoll))
                        onActivated: pf.asignarEje("Roll", currentText)
                        Layout.fillWidth: true
                    }
                    CDoubleSpin {
                        value: pf.ventana.offsetRoll
                        onValueModified: pf.ventana.offsetRoll = value
                        Layout.fillWidth: true
                    }
                    CCheck {
                        text: "Inv."
                        checked: pf.ventana.invertRoll
                        onToggled: pf.ventana.invertRoll = checked
                    }

                    CText { text: "Yaw:" }
                    CCombo {
                        model: ["X", "Y", "Z"]
                        currentIndex: Math.max(0, ["X", "Y", "Z"].indexOf(pf.ventana.mapYaw))
                        onActivated: pf.asignarEje("Yaw", currentText)
                        Layout.fillWidth: true
                    }
                    CDoubleSpin {
                        value: pf.ventana.offsetYaw
                        onValueModified: pf.ventana.offsetYaw = value
                        Layout.fillWidth: true
                    }
                    CCheck {
                        text: "Inv."
                        checked: pf.ventana.invertYaw
                        onToggled: pf.ventana.invertYaw = checked
                    }
                }
                CCheck {
                    text: "Conjugar cuaternión (el sensor reporta la rotación inversa)"
                    checked: pf.ventana.conjugarQ
                    onToggled: pf.ventana.conjugarQ = checked
                    Layout.topMargin: 4
                }
                MutedLabel {
                    text: "Cada eje del sensor se asigna una sola vez (al elegir uno ocupado se intercambian). "
                          + "Las flechas del visor muestran hacia dónde queda cada eje del sensor."
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Item { Layout.fillHeight: true }
            }
        }

        // ---------- CUADRANTE 2: MODELO 3D ----------
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            Layout.preferredHeight: 1
            Item {
                id: slot3d
                anchors.fill: parent
                anchors.margins: 11
            }
        }

        // ---------- CUADRANTE 3: COMUNICACIÓN & MODO ----------
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            Layout.preferredHeight: 1
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 11
                spacing: 6
                TitleLabel { text: "COMUNICACIÓN & MODO" }
                CText { text: "Modo de Operación:" }
                CRadio {
                    id: rbMision
                    text: "Misión Real (Serial Live)"
                    checked: !Config.get("is_simulation", false)
                }
                CRadio {
                    id: rbSim
                    text: "Simulación (CSV/Internal)"
                    checked: !!Config.get("is_simulation", false)
                }

                // Configuración del puerto: solo en modo serial
                ColumnLayout {
                    visible: rbMision.checked
                    Layout.fillWidth: true
                    spacing: 6
                    CText { text: "Puerto COM:" }
                    CCombo {
                        id: cbPuerto
                        model: pf.puertos
                        Layout.fillWidth: true
                    }
                    CText { text: "Baudrate:" }
                    CCombo {
                        id: cbBaud
                        model: pf.bauds
                        currentIndex: Math.max(0, pf.bauds.indexOf(String(Config.get("baudrate", 115200))))
                        Layout.fillWidth: true
                    }
                    CButton {
                        text: "ESTABLECER CONEXIÓN"
                        variant: "primary"
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        onClicked: Backend.requestConnect(cbPuerto.currentText, parseInt(cbBaud.currentText))
                    }
                }

                ColumnLayout {
                    visible: rbSim.checked
                    Layout.fillWidth: true
                    spacing: 6
                    RowLayout {
                        Layout.fillWidth: true
                        CField {
                            id: txtCsv
                            readOnly: true
                            placeholderText: "Seleccionar archivo de simulación..."
                            text: String(Config.get("archivo_simulacion", ""))
                            Layout.fillWidth: true
                            onTextChanged: pf.calcularDuracion(text)
                        }
                        CButton {
                            text: "Explorar"
                            onClicked: dialogoCsv.open()
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        CText { text: "Velocidad:" }
                        CCombo {
                            id: cbVel
                            textRole: "text"
                            valueRole: "value"
                            model: pf.velocidades.map(v => ({ text: "x" + v, value: v }))
                            Layout.fillWidth: true
                            Component.onCompleted: {
                                const guardada = Number(Config.get("velocidad_simulacion", 1.0))
                                let mejor = 0
                                for (let i = 0; i < pf.velocidades.length; ++i)
                                    if (Math.abs(pf.velocidades[i] - guardada) < Math.abs(pf.velocidades[mejor] - guardada))
                                        mejor = i
                                currentIndex = mejor
                            }
                        }
                    }
                    // Punto de inicio, como la barra de un reproductor de video
                    RowLayout {
                        Layout.fillWidth: true
                        CText { text: "Iniciar desde:" }
                        CButton {
                            text: "⏮"
                            Layout.preferredWidth: 36
                            ToolTip.visible: hovered
                            ToolTip.text: "Desde el inicio"
                            onClicked: slInicio.value = 0
                        }
                        CSlider {
                            id: slInicio
                            enabled: false
                            from: 0
                            to: 1
                            stepSize: 1
                            Layout.fillWidth: true
                            onValueChanged: if (enabled) pf.etiquetaInicio()
                        }
                        CText {
                            id: lblInicio
                            text: "calculando…"
                            horizontalAlignment: Text.AlignRight
                            Layout.minimumWidth: 130
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        // ---------- CUADRANTE 4: MONITOR SERIAL ----------
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            Layout.preferredHeight: 1
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 11
                spacing: 6
                TitleLabel { text: "MONITOR SERIAL" }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Theme.bg
                    radius: 7
                    border.color: Theme.border
                    ScrollView {
                        anchors.fill: parent
                        anchors.margins: 4
                        TextArea {
                            id: monitor
                            readOnly: true
                            wrapMode: TextEdit.NoWrap
                            font.family: Theme.monoFamily
                            font.pointSize: 9
                            color: Theme.success
                            selectionColor: Theme.accent
                            selectedTextColor: Theme.onAccent
                            background: null
                        }
                    }
                }
            }
        }

        // ---------- Barra inferior: tema + lanzar ----------
        RowLayout {
            Layout.columnSpan: 2
            Layout.fillWidth: true
            spacing: 10
            CButton {
                text: Theme.dark ? "☀  Tema claro" : "☾  Tema oscuro"
                onClicked: Theme.toggle()
            }
            CButton {
                text: "ESTABLECER CONFIGURACIÓN Y LANZAR"
                variant: "primary"
                Layout.fillWidth: true
                onClicked: pf.finalizar()
            }
        }
    }

    Component.onCompleted: {
        actualizarPuertos(Backend.ports)
        calcularDuracion(txtCsv.text)
    }
}
