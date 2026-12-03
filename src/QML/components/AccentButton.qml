import QtQuick
import QtQuick.Controls
import F1DB

Item {
    id: root
    property string text: ""
    property bool primary: true
    property bool available: true
    property string disabledHint: ""
    signal clicked()

    implicitWidth: button.implicitWidth
    implicitHeight: button.implicitHeight

    Button {
        id: button
        anchors.fill: parent
        enabled: root.available
        onClicked: root.clicked()
        implicitHeight: 34
        leftPadding: 12
        rightPadding: 12

        background: Rectangle {
            radius: Theme.buttonRadius
            color: !button.enabled
                   ? Theme.panel
                   : (button.down
                      ? (root.primary ? Theme.accentHover : Theme.panel)
                      : (button.hovered
                         ? (root.primary ? Theme.accentHover : Theme.panel)
                         : (root.primary ? Theme.accent : Theme.panelAlt)))
            border.color: root.primary ? "transparent" : Theme.border
            Behavior on color { ColorAnimation { duration: Theme.motionMs } }
            Behavior on border.color { ColorAnimation { duration: Theme.motionMs } }
        }

        contentItem: Text {
            text: root.text
            color: button.enabled ? Theme.text : Theme.textMuted
            font.pixelSize: 13
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    MouseArea {
        id: hintArea
        anchors.fill: parent
        z: 1
        enabled: !root.available && root.disabledHint.length > 0
        hoverEnabled: true
        acceptedButtons: Qt.NoButton
    }

    ToolTip.visible: hintArea.containsMouse
    ToolTip.text: root.disabledHint
    ToolTip.delay: 250
}
