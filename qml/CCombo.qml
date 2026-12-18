import QtQuick
import QtQuick.Controls.Basic
import Centinela

ComboBox {
    id: cb
    hoverEnabled: true

    function textoDe(dato) {
        return cb.textRole && dato !== undefined && dato !== null && typeof dato === "object"
            ? dato[cb.textRole] : dato
    }

    background: Rectangle {
        implicitWidth: 120
        implicitHeight: 30
        radius: 7
        color: Theme.surfaceAlt
        border.width: 1
        border.color: cb.activeFocus || cb.popup.visible ? Theme.accent : Theme.border
    }
    contentItem: Text {
        leftPadding: 8
        rightPadding: cb.indicator.width + cb.spacing
        text: cb.displayText
        font: cb.font
        color: cb.enabled ? Theme.text : Theme.textDisabled
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    delegate: ItemDelegate {
        id: opcion
        required property var modelData
        required property int index
        width: cb.width
        highlighted: cb.highlightedIndex === index
        contentItem: Text {
            text: cb.textoDe(opcion.modelData)
            font: cb.font
            color: opcion.highlighted ? Theme.onAccent : Theme.text
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle { color: opcion.highlighted ? Theme.accent : "transparent" }
    }
    popup: Popup {
        y: cb.height + 2
        width: cb.width
        implicitHeight: Math.min(contentItem.implicitHeight + 2, 320)
        padding: 1
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: cb.popup.visible ? cb.delegateModel : null
            currentIndex: cb.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator {}
        }
        background: Rectangle {
            color: Theme.surface
            border.color: Theme.border
            radius: 4
        }
    }
}
