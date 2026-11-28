import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import F1DB

ColumnLayout {
    id: root
    property string title: ""
    property string summary: ""
    property string showing: ""
    property string needs: ""
    default property alias actions: actionRow.data

    spacing: 4
    Layout.fillWidth: true

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        Label {
            text: root.title
            color: Theme.text
            font.pixelSize: 24
            font.bold: true
        }

        Item { Layout.fillWidth: true }

        RowLayout {
            id: actionRow
            spacing: 8
        }
    }

    Label {
        visible: root.summary.length > 0
        text: root.summary
        color: Theme.textMuted
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }

    RowLayout {
        visible: root.showing.length > 0 || root.needs.length > 0
        Layout.fillWidth: true
        spacing: 8

        Label {
            visible: root.showing.length > 0
            text: root.showing
            color: Theme.text
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        Rectangle {
            visible: root.needs.length > 0
            radius: 6
            color: "#33e10600"
            implicitWidth: needLabel.implicitWidth + 16
            implicitHeight: needLabel.implicitHeight + 8

            Label {
                id: needLabel
                anchors.centerIn: parent
                text: root.needs
                color: Theme.accent
                font.pixelSize: 12
            }
        }
    }
}
