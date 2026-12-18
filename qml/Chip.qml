// Etiqueta tipo píldora; estado: "" | "success" | "warning" | "danger"
import QtQuick
import Centinela

Rectangle {
    id: chip
    property alias text: etiqueta.text
    property string estado: ""
    property bool compacto: false
    // true: el texto ocupa todo el ancho de la píldora, alineado a la izquierda
    property bool llenar: false
    property real reservaDerecha: 0   // espacio para un indicador a la derecha
    readonly property real relleno: compacto ? 8 : 10
    readonly property color tono: estado === "success" ? Theme.success
                                : estado === "danger" ? Theme.danger
                                : estado === "warning" ? Theme.warning : Theme.textMuted

    implicitWidth: etiqueta.implicitWidth + 2 * relleno
    implicitHeight: etiqueta.implicitHeight + (compacto ? 2 : 6)
    radius: compacto ? 5 : 6
    color: estado === "" ? Theme.surfaceAlt : Qt.alpha(tono, 0.14)
    border.width: 1
    border.color: estado === "" ? Theme.border : tono

    CText {
        id: etiqueta
        anchors.verticalCenter: parent.verticalCenter
        x: chip.llenar ? chip.relleno : (chip.width - width) / 2
        width: chip.llenar ? Math.max(0, chip.width - 2 * chip.relleno - chip.reservaDerecha)
                           : Math.min(implicitWidth, chip.width - 2 * chip.relleno)
        elide: Text.ElideRight
        horizontalAlignment: chip.llenar ? Text.AlignLeft : Text.AlignHCenter
        color: chip.tono
        font.bold: true
        font.pointSize: chip.compacto ? 9 : 10
    }
}
