import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import F1DB

Item {
    id: page

    function contextShowing() {
        var bits = []
        if (appState.selectedTrackId > 0)
            bits.push(appState.trackLabel)
        if (appState.selectedSessionId > 0)
            bits.push(appState.sessionLabel)
        if (appState.selectedRunId > 0) {
            var who = appState.driverLabel && appState.driverLabel !== "—" ? appState.driverLabel : ""
            var car = appState.vehicleLabel && appState.vehicleLabel !== "—" ? appState.vehicleLabel : ""
            if (who && car)
                bits.push(who + " / " + car)
            else if (who || car)
                bits.push(who || car)
        }
        return bits.length === 0 ? "" : "Showing: " + bits.join("  ·  ")
    }

    component StepRow: RowLayout {
        property string stepTitle: ""
        property string detail: ""
        property bool done: false
        property string actionText: "Open"
        property int pageIndex: 0
        property bool showSample: false

        Layout.fillWidth: true
        spacing: 10

        Label {
            text: done ? "✓" : "○"
            color: done ? Theme.success : Theme.textMuted
            font.pixelSize: 16
            Layout.preferredWidth: 22
            horizontalAlignment: Text.AlignHCenter
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1
            Label {
                text: stepTitle
                color: Theme.text
                font.pixelSize: 14
                Layout.fillWidth: true
            }
            Label {
                text: detail
                color: Theme.textMuted
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        AccentButton {
            text: actionText
            primary: !done
            onClicked: Window.window.openPage(pageIndex)
        }

        AccentButton {
            visible: showSample
            text: "Sample data"
            primary: false
            available: appState.selectedRunId > 0
            disabledHint: "Select a run in the bar first. This replaces that run's readings with an example."
            onClicked: telemetryController.insertMockReadings(appState.selectedRunId)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        PageHeader {
            title: "Home"
            summary: "Everything hangs off one chain: track, then session, then run. People, cars, parts and sensors are catalogs you fill along the way. Wing angles and brake bias are saved on the run, not on the car."
            showing: page.contextShowing()
        }

        Card {
            title: "Do this in order"
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                StepRow {
                    stepTitle: "1  Track"
                    detail: "A circuit. Every session belongs to one track."
                    done: sessionController.tracks && sessionController.tracks.length > 0
                    actionText: "Sessions"
                    pageIndex: 1
                }
                StepRow {
                    stepTitle: "2  Session"
                    detail: "One block of running on that track: practice, qualifying or race, plus the weather."
                    done: sessionController.sessions && sessionController.sessions.length > 0
                    actionText: "Sessions"
                    pageIndex: 1
                }
                StepRow {
                    stepTitle: "3  Driver"
                    detail: "Someone who can start a run. Experience is 1–5; 5 is the most experienced."
                    done: personnelController.drivers && personnelController.drivers.length > 0
                    actionText: "People"
                    pageIndex: 7
                }
                StepRow {
                    stepTitle: "4  Car"
                    detail: "A chassis code, for example RB-01. Parts from the warehouse are installed on it."
                    done: vehicleController.vehicles && vehicleController.vehicles.length > 0
                    actionText: "Vehicles"
                    pageIndex: 5
                }
                StepRow {
                    stepTitle: "5  Run"
                    detail: "One outing in the selected session: one driver, one car, three sector times and a lap."
                    done: telemetryController.runs && telemetryController.runs.length > 0
                    actionText: "Runs"
                    pageIndex: 2
                }
                StepRow {
                    stepTitle: "6  Readings"
                    detail: "Sensor samples for a run. Import a CSV on Runs, or generate an example for the run selected in the bar."
                    done: telemetryController.sensors && telemetryController.sensors.length > 0
                             && telemetryController.runs && telemetryController.runs.length > 0
                    actionText: "Runs"
                    pageIndex: 2
                    showSample: true
                }
                StepRow {
                    stepTitle: "7  Charts"
                    detail: "Three sensor traces for the run selected in the bar. The axis is seconds; the window counts samples."
                    done: appState.selectedRunId > 0
                          && telemetryController.sensors && telemetryController.sensors.length > 0
                    actionText: "Charts"
                    pageIndex: 3
                }

                Item { Layout.fillHeight: true }

                Label {
                    visible: telemetryController.statusMessage.length > 0
                    text: telemetryController.statusMessage
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
        }
    }
}
