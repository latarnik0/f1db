import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import F1DB

Dialog {
    id: dialog
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(420, Overlay.overlay ? Overlay.overlay.width - 48 : 420)
    title: "Confirm"
    standardButtons: Dialog.NoButton
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    property string message: "Are you sure?"
    property string confirmText: "Delete"
    property var onConfirm: null

    function ask(text, callback, okLabel) {
        message = text || "Are you sure?"
        confirmText = okLabel || "Delete"
        onConfirm = callback
        open()
    }

    background: Rectangle {
        color: Theme.panel
        radius: Theme.radius
        border.color: Theme.border
    }

    header: Label {
        text: dialog.title
        color: Theme.text
        font.pixelSize: 16
        font.bold: true
        padding: 16
        bottomPadding: 0
    }

    contentItem: Label {
        text: dialog.message
        color: Theme.textMuted
        wrapMode: Text.WordWrap
        padding: 16
    }

    footer: RowLayout {
        spacing: 8
        Item { Layout.fillWidth: true }
        AccentButton {
            text: "Cancel"
            primary: false
            onClicked: dialog.reject()
        }
        AccentButton {
            text: dialog.confirmText
            onClicked: {
                var cb = dialog.onConfirm
                dialog.accept()
                if (typeof cb === "function")
                    cb()
            }
        }
        Item { width: 8 }
    }
}
