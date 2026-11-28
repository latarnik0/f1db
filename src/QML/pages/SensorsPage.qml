import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import F1DB

Item {
    ConfirmDialog { id: confirm }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        PageHeader {
            title: "Sensors"
            summary: "A catalog of names and units, for example Speed and km/h. Plots are under Charts. A sensor can be deleted only when it has no readings."
        }

        Label {
            text: telemetryController.statusMessage
            color: Theme.textMuted
            Layout.fillWidth: true
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            Field {
                id: nameField
                placeholderText: "Speed"
                Layout.fillWidth: true
            }
            Field {
                id: unitField
                placeholderText: "km/h"
                Layout.preferredWidth: 120
            }
            AccentButton {
                text: "Add sensor"
                onClicked: {
                    if (nameField.text.trim().length === 0) {
                        nameField.setError("Required")
                        return
                    }
                    if (unitField.text.trim().length === 0) {
                        unitField.setError("Required")
                        return
                    }
                    if (telemetryController.addSensor(nameField.text, unitField.text)) {
                        nameField.clear()
                        unitField.clear()
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            ListView {
                anchors.fill: parent
                clip: true
                model: telemetryController.sensors
                delegate: RowLayout {
                    width: ListView.view.width
                    height: 36
                    Label {
                        text: modelData.name
                        color: Theme.text
                        Layout.fillWidth: true
                    }
                    Label {
                        text: modelData.unit
                        color: Theme.textMuted
                        Layout.preferredWidth: 80
                    }
                    AccentButton {
                        text: "Delete"
                        primary: false
                        onClicked: {
                            var id = modelData.id
                            confirm.ask("Delete sensor \"" + modelData.name + "\"?", function() {
                                telemetryController.removeSensor(id)
                            })
                        }
                    }
                }
            }
            EmptyState {
                active: !telemetryController.sensors || telemetryController.sensors.length === 0
                text: "No sensors yet. Add a name and a unit, for example Speed and km/h. Or import a CSV on a run."
            }
        }
    }
}
