// Botón del tema. variant: "" | "primary" | "danger" | "icon"
import QtQuick
import QtQuick.Controls.Basic
import Centinela

Button {
    id: b
    property string variant: ""
    property bool compacto: false   // telecomandos (padding 5x6)
    property bool barra: false      // barra inferior (padding 1x10)

    readonly property bool primario: variant === "primary"
    readonly property bool peligro: variant === "danger"
    readonly property bool icono: variant === "icon"

    hoverEnabled: true
    font.bold: primario
    font.pointSize: icono ? 13 : (barra ? 9 : 10)
    topPadding: barra ? 1 : (compacto ? 5 : (primario ? 9 : (icono ? 4 : 6)))
    bottomPadding: topPadding
    leftPadding: barra ? 10 : (compacto ? 6 : (primario ? 14 : (icono ? 4 : 12)))
    rightPadding: leftPadding

    readonly property color fondo: !enabled ? Theme.surface
        : down ? Theme.accentPress
        : primario ? (hovered ? Theme.accentHover : Theme.accent)
        : peligro ? (hovered ? Theme.danger : Qt.alpha(Theme.danger, 0.14))
        : hovered ? Qt.alpha(Theme.accent, 0.14) : Theme.surfaceAlt
    readonly property color frente: !enabled ? Theme.textDisabled
        : down ? Theme.onAccent
        : primario ? Theme.onAccent
        : peligro ? (hovered ? Theme.onStatus : Theme.danger)
        : hovered ? Theme.accent : Theme.text
    readonly property color borde: !enabled ? Theme.border
        : primario ? (hovered ? Theme.accentHover : Theme.accent)
        : peligro ? Theme.danger
        : hovered ? Theme.accent : Theme.border

    contentItem: Text {
        text: b.text
        font: b.font
        color: b.frente
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        implicitWidth: b.icono ? 30 : 40
        implicitHeight: b.icono ? 30 : (b.barra ? 22 : 28)
        radius: b.icono ? height / 2 : (b.barra ? 5 : 7)
        color: b.fondo
        border.width: 1
        border.color: b.borde
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
}
