import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import F1DB

Rectangle {
    id: root
    property int currentIndex: 0
    color: Theme.panelAlt

    component NavButton: Button {
        id: nav
        property int navIndex: 0
        property string hint: ""
        Layout.fillWidth: true
        checkable: true
        checked: root.currentIndex === navIndex
        onClicked: root.currentIndex = navIndex
        leftPadding: 14
        rightPadding: 8
        topPadding: 6
        bottomPadding: 6
        implicitHeight: hint.length > 0 ? 50 : 36

        background: Rectangle {
            radius: 8
            color: nav.checked ? Theme.selection : (nav.hovered ? Theme.panel : "transparent")
            Behavior on color { ColorAnimation { duration: Theme.motionMs } }

            Rectangle {
                width: 3
                height: parent.height - 12
                anchors.left: parent.left
                anchors.leftMargin: 2
                anchors.verticalCenter: parent.verticalCenter
                radius: 1
                color: Theme.accent
                visible: nav.checked
            }
        }
        contentItem: Column {
            spacing: 1
            Label {
                width: parent.width
                text: nav.text
                color: Theme.text
                font.pixelSize: 13
                font.weight: nav.checked ? Font.Medium : Font.Normal
                elide: Text.ElideRight
            }
            Label {
                width: parent.width
                visible: nav.hint.length > 0
                text: nav.hint
                color: Theme.textMuted
                font.pixelSize: 10
                elide: Text.ElideRight
            }
        }
    }

    component SectionLabel: Label {
        color: Theme.textMuted
        font.pixelSize: 11
        font.weight: Font.Medium
        font.letterSpacing: 1.4
        Layout.fillWidth: true
        Layout.topMargin: 10
        Layout.bottomMargin: 2
        leftPadding: 8
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 4

        Label {
            text: "F1DB"
            color: Theme.accent
            font.pixelSize: 18
            font.weight: Font.Medium
            font.letterSpacing: 1.6
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 4
        }

        SectionLabel { text: "RACE DAY" }
        NavButton { navIndex: 0; text: "Home"; hint: "what to do, in order" }
        NavButton { navIndex: 1; text: "Sessions"; hint: "tracks, then practice, qualifying, race" }
        NavButton { navIndex: 2; text: "Runs"; hint: "one outing: who, which car, lap time" }
        NavButton { navIndex: 3; text: "Charts"; hint: "sensor traces for the selected run" }
        NavButton { navIndex: 4; text: "Analytics"; hint: "lap times, part wear, time window" }

        SectionLabel { text: "GARAGE" }
        NavButton { navIndex: 5; text: "Vehicles"; hint: "cars; setup belongs to the selected run" }
        NavButton { navIndex: 6; text: "Parts"; hint: "warehouse; install parts on a car" }

        SectionLabel { text: "TEAM" }
        NavButton { navIndex: 7; text: "Drivers & Engineers"; hint: "people; assign engineers on a run" }

        Item { Layout.fillHeight: true }

        SectionLabel { text: "SYSTEM" }
        NavButton { navIndex: 8; text: "Sensors"; hint: "names and units, not the plots" }
        NavButton { navIndex: 9; text: "Settings"; hint: "database file, export, sample data" }
    }
}
