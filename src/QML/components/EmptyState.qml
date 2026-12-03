import QtQuick
import QtQuick.Controls
import F1DB

Item {
    id: root
    property string text: "Nothing here yet"
    property bool active: false
    visible: active
    anchors.fill: parent
    z: 1

    Label {
        anchors.centerIn: parent
        width: parent.width - 32
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        color: Theme.textMuted
        text: root.text
    }
}
