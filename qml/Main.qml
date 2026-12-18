// Ventana raíz: Pre-Flight y, tras lanzar, la estación terrena.
// El visor 3D es único y se reubica entre ambos (el modelo se carga una vez).
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Window
import Centinela

ApplicationWindow {
    id: win

    property bool pantallaCompleta: true
    property bool lanzado: false

    // Calibración 3D compartida entre el Pre-Flight y la estación
    property string mapPitch: String(Config.get("map_pitch", "X"))
    property string mapRoll: String(Config.get("map_roll", "Y"))
    property string mapYaw: String(Config.get("map_yaw", "Z"))
    property bool invertPitch: !!Config.get("invert_pitch", false)
    property bool invertRoll: !!Config.get("invert_roll", false)
    property bool invertYaw: !!Config.get("invert_yaw", false)
    property real offsetPitch: Number(Config.get("offset_pitch", 0))
    property real offsetRoll: Number(Config.get("offset_roll", 0))
    property real offsetYaw: Number(Config.get("offset_yaw", 0))
    property bool conjugarQ: !!Config.get("conjugar_q", false)

    // Un mapeo guardado con ejes repetidos no es un cambio de base válido
    Component.onCompleted: {
        const m = [mapPitch, mapRoll, mapYaw]
        if (m.some(e => ["X", "Y", "Z"].indexOf(e) < 0) || new Set(m).size !== 3) {
            mapPitch = "X"; mapRoll = "Y"; mapYaw = "Z"
        }
    }

    readonly property Item visorSlot: lanzado ? (principal.item ? principal.item.visorSlot : null)
                                              : (preflight.item ? preflight.item.visorSlot : null)

    width: 1000
    height: 760
    minimumWidth: lanzado ? 800 : 1000
    minimumHeight: lanzado ? 600 : 760
    maximumWidth: lanzado ? 16777215 : 1000
    maximumHeight: lanzado ? 16777215 : 760
    visible: true
    title: lanzado ? "Estación Terrena - CENTINELA II" : "CENTINELA II - Pre-Flight Check & Configuration"
    color: Theme.bg

    font.family: Theme.fontFamily
    font.pointSize: 10
    palette {
        window: Theme.bg
        windowText: Theme.text
        base: Theme.surfaceAlt
        alternateBase: Theme.surface
        text: Theme.text
        button: Theme.surfaceAlt
        buttonText: Theme.text
        highlight: Theme.accent
        highlightedText: Theme.onAccent
        placeholderText: Theme.textMuted
        toolTipBase: Theme.surface
        toolTipText: Theme.text
        mid: Theme.border
        dark: Theme.textMuted
        light: Theme.surfaceAlt
        midlight: Theme.surface
    }

    function lanzar() {
        lanzado = true
        if (pantallaCompleta)
            showFullScreen()
        else
            showMaximized()
        Backend.launch()
    }

    Loader {
        id: preflight
        anchors.fill: parent
        active: !win.lanzado
        sourceComponent: Preflight { ventana: win }
    }

    Loader {
        id: principal
        anchors.fill: parent
        active: win.lanzado
        sourceComponent: MainView {}
    }

    Item {
        id: almacen
        visible: false
    }

    Visor3D {
        parent: win.visorSlot ? win.visorSlot : almacen
        anchors.fill: parent

        qW: Backend.q0
        qX: Backend.q1
        qY: Backend.q2
        qZ: Backend.q3
        altura: Backend.altRel * 10

        mapPitch: win.mapPitch
        mapRoll: win.mapRoll
        mapYaw: win.mapYaw
        invertPitch: win.invertPitch
        invertRoll: win.invertRoll
        invertYaw: win.invertYaw
        offsetPitch: win.offsetPitch
        offsetRoll: win.offsetRoll
        offsetYaw: win.offsetYaw
        conjugar: win.conjugarQ
        mostrarEjes: !win.lanzado
    }
}
