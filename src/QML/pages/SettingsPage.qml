import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import F1DB

Item {
    FileDialog {
        id: dbPathDialog
        title: "Choose database file for next launch"
        nameFilters: ["SQLite (*.db)", "All files (*)"]
        fileMode: FileDialog.SaveFile
        onAccepted: {
            var path = selectedFile.toString()
            if (path.startsWith("file://"))
                path = path.substring(7)
            appState.setPreferredDbPath(path)
        }
    }

    FileDialog {
        id: exportDialog
        title: "Export selected run to CSV"
        nameFilters: ["CSV files (*.csv)"]
        fileMode: FileDialog.SaveFile
        onAccepted: {
            var path = selectedFile.toString()
            if (path.startsWith("file://"))
                path = path.substring(7)
            telemetryController.exportRunToCsv(appState.selectedRunId, path)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        PageHeader {
            title: "Settings"
            summary: "The database file is used the next time the app starts. Export and sample data apply to the run selected in the bar. Sample data replaces that run's sensor readings with an example."
            showing: appState.selectedRunId > 0
                     ? ("Showing: " + appState.driverLabel + " / " + appState.vehicleLabel)
                     : ""
            needs: appState.selectedRunId <= 0 ? "Needs a run to export or fill readings" : ""
        }

        Card {
            title: "Database"
            Layout.fillWidth: true
            Layout.preferredHeight: 200

            ColumnLayout {
                anchors.fill: parent
                spacing: 8
                Label {
                    text: "Path: " + appState.dbPath
                    color: Theme.text
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Label {
                    text: appState.dbConnected ? "Status: connected" : "Status: offline — restart after fixing the file"
                    color: appState.dbConnected ? Theme.success : Theme.accent
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Label {
                    text: "Log: " + appState.logPath
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                RowLayout {
                    AccentButton {
                        text: "Set DB path (next launch)"
                        primary: false
                        onClicked: dbPathDialog.open()
                    }
                    Label {
                        text: appState.preferredDbPathHint
                        color: Theme.textMuted
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }
                }
            }
        }

        Card {
            title: "Telemetry tools"
            Layout.fillWidth: true
            Layout.preferredHeight: 160

            ColumnLayout {
                anchors.fill: parent
                spacing: 8
                Label {
                    text: appState.selectedRunId > 0
                          ? (appState.driverLabel + " / " + appState.vehicleLabel)
                          : "Select a run in the bar. Export and sample data use that run."
                    color: appState.selectedRunId > 0 ? Theme.text : Theme.accent
                }
                RowLayout {
                    AccentButton {
                        text: "Export run CSV"
                        available: appState.selectedRunId > 0
                        disabledHint: "Select a run in the bar"
                        onClicked: exportDialog.open()
                    }
                    AccentButton {
                        text: "Generate sample data"
                        primary: false
                        available: appState.selectedRunId > 0
                        disabledHint: "Select a run in the bar. This replaces that run's readings with an example."
                        onClicked: telemetryController.insertMockReadings(appState.selectedRunId)
                    }
                }
                Label {
                    text: telemetryController.statusMessage
                    color: Theme.textMuted
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}
