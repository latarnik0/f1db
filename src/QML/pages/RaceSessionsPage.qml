import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import F1DB

Item {
    id: page
    ConfirmDialog { id: confirm }

    function trackName(trackId) {
        var tracks = sessionController.tracks
        if (!tracks)
            return ""
        for (var i = 0; i < tracks.length; ++i) {
            if (tracks[i].id === trackId)
                return tracks[i].name
        }
        return "Unknown track"
    }

    function visibleSessionCount() {
        var all = sessionController.sessions
        if (!all)
            return 0
        if (appState.selectedTrackId <= 0)
            return all.length
        var count = 0
        for (var i = 0; i < all.length; ++i) {
            if (all[i].trackId === appState.selectedTrackId)
                ++count
        }
        return count
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        PageHeader {
            title: "Sessions"
            summary: "A track is a circuit. A session is one block of running on that track — practice, qualifying or race — plus the weather. Runs belong to a session. The track highlighted here is the one in the bar."
            showing: appState.selectedTrackId > 0 ? ("Showing: " + appState.trackLabel) : ""
            needs: appState.selectedTrackId <= 0 ? "Needs a track" : ""
            AccentButton {
                text: "Refresh"
                primary: false
                onClicked: sessionController.refresh()
            }
        }

        Label {
            text: sessionController.statusMessage
            color: Theme.textMuted
            Layout.fillWidth: true
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            Card {
                title: "Tracks"
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Field {
                            id: trackNameField
                            placeholderText: "Monza"
                            Layout.fillWidth: true
                        }
                        Field {
                            id: trackLocationField
                            placeholderText: "Italy"
                            Layout.preferredWidth: 140
                        }
                        AccentButton {
                            text: "Add"
                            onClicked: {
                                if (trackNameField.text.trim().length === 0) {
                                    trackNameField.setError("Required")
                                    return
                                }
                                if (trackLocationField.text.trim().length === 0) {
                                    trackLocationField.setError("Required")
                                    return
                                }
                                if (sessionController.addTrack(trackNameField.text, trackLocationField.text)) {
                                    trackNameField.clear()
                                    trackLocationField.clear()
                                }
                            }
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        ListView {
                            id: trackList
                            anchors.fill: parent
                            clip: true
                            model: sessionController.tracks
                            delegate: Rectangle {
                                width: ListView.view.width
                                height: 40
                                radius: 6
                                color: modelData.id === appState.selectedTrackId ? Theme.selection : "transparent"
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    Label {
                                        text: modelData.name
                                        color: Theme.text
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: modelData.location
                                        color: Theme.textMuted
                                        elide: Text.ElideRight
                                    }
                                    AccentButton {
                                        text: "Delete"
                                        primary: false
                                        onClicked: {
                                            var id = modelData.id
                                            confirm.ask("Delete track \"" + modelData.name + "\"? Sessions must be removed first.", function() {
                                                sessionController.removeTrack(id)
                                            })
                                        }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    anchors.rightMargin: 80
                                    onClicked: Window.window.selectTrack(modelData.id)
                                }
                            }
                        }
                        EmptyState {
                            active: !sessionController.tracks || sessionController.tracks.length === 0
                            text: "No tracks yet. Add a circuit name and a place, for example Monza and Italy."
                        }
                    }
                }
            }

            Card {
                title: "Sessions"
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Field {
                            id: sessionTypeField
                            placeholderText: "Qualifying"
                            Layout.preferredWidth: 120
                        }
                        Field {
                            id: weatherField
                            placeholderText: "Dry"
                            Layout.fillWidth: true
                        }
                        AccentButton {
                            text: "Start session"
                            available: appState.selectedTrackId > 0
                            disabledHint: "Select a track in the bar or in the list first"
                            onClicked: {
                                if (sessionTypeField.text.trim().length === 0) {
                                    sessionTypeField.setError("Required")
                                    return
                                }
                                if (weatherField.text.trim().length === 0) {
                                    weatherField.setError("Required")
                                    return
                                }
                                if (sessionController.startSession(
                                            appState.selectedTrackId,
                                            sessionTypeField.text,
                                            weatherField.text)) {
                                    sessionTypeField.clear()
                                    weatherField.clear()
                                }
                            }
                        }
                    }

                    Label {
                        visible: Object.keys(sessionController.selectedSessionDetails).length > 0
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        color: Theme.text
                        text: {
                            var d = sessionController.selectedSessionDetails
                            return d.trackName + " · " + d.trackLocation + " · " + d.sessionDate
                                   + " · " + d.sessionType + " · " + d.weather
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        ListView {
                            anchors.fill: parent
                            clip: true
                            model: sessionController.sessions
                            delegate: Rectangle {
                                visible: appState.selectedTrackId <= 0 || modelData.trackId === appState.selectedTrackId
                                width: ListView.view.width
                                height: visible ? 40 : 0
                                radius: 6
                                color: modelData.id === appState.selectedSessionId ? Theme.selection : "transparent"
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    Label {
                                        text: trackName(modelData.trackId)
                                        color: Theme.text
                                        Layout.preferredWidth: 120
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: modelData.sessionDate
                                        color: Theme.textMuted
                                        Layout.preferredWidth: 140
                                    }
                                    Label {
                                        text: modelData.sessionType + " · " + modelData.weather
                                        color: Theme.text
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    AccentButton {
                                        text: "Delete"
                                        primary: false
                                        onClicked: {
                                            var id = modelData.id
                                            var kind = modelData.sessionType + " · " + modelData.weather
                                            var wasSelected = id === appState.selectedSessionId
                                            confirm.ask("Delete " + kind + " and its runs?", function() {
                                                if (sessionController.removeSession(id) && wasSelected)
                                                    Window.window.selectSession(0)
                                            })
                                        }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    anchors.rightMargin: 80
                                    onClicked: Window.window.selectSession(modelData.id)
                                }
                            }
                        }
                        EmptyState {
                            active: page.visibleSessionCount() === 0
                            text: appState.selectedTrackId > 0
                                  ? "No sessions on this track. Enter a type such as Qualifying and weather such as Dry, then start a session."
                                  : "Select a track in the bar or in the list, then start a session."
                        }
                    }
                }
            }
        }
    }
}
