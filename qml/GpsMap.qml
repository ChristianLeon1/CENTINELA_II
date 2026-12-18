// Mapa GPS nativo con las teselas locales (sin internet y sin Chromium).
//
// Cada tesela es una Image asíncrona: se decodifica en el hilo de carga de
// imágenes y se dibuja como textura en la GPU. La traza es geometría del
// scene graph (MapTrail) y solo crece con fix GPS válido.
import QtQuick
import Centinela

Card {
    id: mapa
    readonly property int zoom: 18
    readonly property real tamMundo: 256 * Math.pow(2, zoom)
    readonly property bool hayPos: Backend.hasData && !(Backend.lat === 0 && Backend.lon === 0)

    property real centroX: lonAX(-99.1350)
    property real centroY: latAY(19.5031)
    // Origen local: evita coordenadas de ~10^7 px en float32 de la GPU
    property real origenX: Math.floor(centroX / 256) * 256
    property real origenY: Math.floor(centroY / 256) * 256
    property var teselas: []
    property string claveTeselas: ""

    function lonAX(lon) { return (lon + 180) / 360 * tamMundo }
    function latAY(lat) {
        const la = Math.max(-85.05112878, Math.min(85.05112878, lat))
        const s = Math.sin(la * Math.PI / 180)
        return (0.5 - Math.log((1 + s) / (1 - s)) / (4 * Math.PI)) * tamMundo
    }
    function actualizarTeselas() {
        const w = vista.width, h = vista.height
        if (w <= 0 || h <= 0)
            return
        const tx0 = Math.floor((centroX - w / 2) / 256) - 1
        const tx1 = Math.floor((centroX + w / 2) / 256) + 1
        const ty0 = Math.floor((centroY - h / 2) / 256) - 1
        const ty1 = Math.floor((centroY + h / 2) / 256) + 1
        const clave = tx0 + "," + tx1 + "," + ty0 + "," + ty1
        if (clave === claveTeselas)
            return
        claveTeselas = clave
        const lista = []
        for (let tx = tx0; tx <= tx1; ++tx)
            for (let ty = ty0; ty <= ty1; ++ty)
                lista.push({ tx: tx, ty: ty })
        teselas = lista
    }

    onCentroXChanged: actualizarTeselas()
    onCentroYChanged: actualizarTeselas()

    Connections {
        target: Backend
        function onFastChanged() {
            if (!mapa.hayPos)
                return
            mapa.centroX = mapa.lonAX(Backend.lon)
            mapa.centroY = mapa.latAY(Backend.lat)
            // Re-anclar solo si el vehículo se alejó muchísimo del origen
            if (Math.abs(mapa.centroX - mapa.origenX) > 1e6 || Math.abs(mapa.centroY - mapa.origenY) > 1e6) {
                mapa.origenX = Math.floor(mapa.centroX / 256) * 256
                mapa.origenY = Math.floor(mapa.centroY / 256) * 256
            }
        }
        function onViewCleared() { traza.limpiar() }
    }

    Item {
        id: vista
        anchors.fill: parent
        anchors.margins: 6
        clip: true
        onWidthChanged: mapa.actualizarTeselas()
        onHeightChanged: mapa.actualizarTeselas()

        Rectangle { anchors.fill: parent; color: Theme.bg; radius: 8 }

        Item {
            id: contenido
            x: Math.round(vista.width / 2 - (mapa.centroX - mapa.origenX))
            y: Math.round(vista.height / 2 - (mapa.centroY - mapa.origenY))

            Repeater {
                model: mapa.teselas
                delegate: Image {
                    required property var modelData
                    x: modelData.tx * 256 - mapa.origenX
                    y: modelData.ty * 256 - mapa.origenY
                    width: 256
                    height: 256
                    source: Backend.mapsUrl + "/" + mapa.zoom + "/" + modelData.tx + "/" + modelData.ty + ".jpg"
                    asynchronous: true
                    cache: true
                    smooth: false
                    retainWhileLoading: true
                }
            }

            MapTrail {
                id: traza
                track: Backend.track
                originX: mapa.origenX
                originY: mapa.origenY
                zoom: mapa.zoom
                color: Theme.accent
                lineWidth: 3
                opacity: 0.85
            }

            // Halo + marcador de la posición actual
            Rectangle {
                width: 32; height: 32; radius: 16
                x: mapa.centroX - mapa.origenX - 16
                y: mapa.centroY - mapa.origenY - 16
                color: Qt.alpha(Theme.accent, 0.22)
            }
            Rectangle {
                width: 14; height: 14; radius: 7
                x: mapa.centroX - mapa.origenX - 7
                y: mapa.centroY - mapa.origenY - 7
                color: Theme.accent
                border.width: 3
                border.color: Theme.surface
            }
        }

        // --- HUD ---
        Rectangle {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 14
            width: Math.max(170, hud.implicitWidth + 28)
            height: hud.implicitHeight + 20
            radius: 10
            color: Qt.alpha(Theme.surface, 0.88)
            border.color: Theme.border

            Column {
                id: hud
                anchors.centerIn: parent
                width: parent.width - 28
                spacing: 4

                CText {
                    text: "POSICIÓN GPS"
                    color: Theme.accent
                    font.pixelSize: 10
                    font.bold: true
                    font.letterSpacing: 2
                }
                Grid {
                    columns: 2
                    columnSpacing: 14
                    rowSpacing: 4
                    width: parent.width

                    component Clave: CText {
                        color: Theme.textMuted
                        font.pixelSize: 11
                        font.bold: true
                        font.letterSpacing: 1.2
                    }
                    component Valor: CText {
                        font.pixelSize: 13
                        font.family: Theme.monoFamily
                        horizontalAlignment: Text.AlignRight
                        width: hud.width - 50
                    }

                    Clave { text: "LAT" }
                    Valor { text: mapa.hayPos ? Backend.lat.toFixed(6) : "--.------" }
                    Clave { text: "LON" }
                    Valor { text: mapa.hayPos ? Backend.lon.toFixed(6) : "--.------" }
                    Clave { text: "ALT" }
                    Valor { text: Backend.hasData ? Backend.altGps.toFixed(1) + " m" : "-- m" }
                    Clave { text: "SAT" }
                    Valor { text: Backend.numSat }
                    Clave { text: "HORA" }
                    Valor { text: Backend.hasData ? Backend.horaGps : "--:--:--" }
                }
                Rectangle {
                    width: parent.width
                    height: fixTxt.implicitHeight + 6
                    radius: 6
                    color: "transparent"
                    border.color: Backend.fix ? Theme.success : Theme.danger
                    CText {
                        id: fixTxt
                        anchors.centerIn: parent
                        text: Backend.fix ? "FIX GPS · TRAZANDO" : "SIN FIX (< " + Backend.minSatFix + " SAT)"
                        color: Backend.fix ? Theme.success : Theme.danger
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 1.5
                    }
                }
            }
        }
    }

    Component.onCompleted: actualizarTeselas()
}
