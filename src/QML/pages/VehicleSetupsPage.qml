import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import F1DB

Item {
    ConfirmDialog { id: confirm }

    function fillSetup() {
        var s = vehicleController.selectedSetup
        if (!s || s.runId === undefined)
            return
        frontWingField.text = String(s.frontWingAngle)
        rearWingField.text = String(s.rearWingAngle)
        brakeBiasField.text = String(s.brakeBias)
        suspensionField.text = String(s.suspensionStiffness)
    }

    function formatDelta(value) {
        if (value === undefined || value === null)
            return "—"
        var n = Number(value)
        if (isNaN(n))
            return "—"
        return (n > 0 ? "+" : "") + n.toFixed(2)
    }

    Connections {
        target: vehicleController
        function onSelectedSetupChanged() { fillSetup() }
    }

    Connections {
        target: inventoryController
        function onPartsChanged() {
            if (appState.selectedVehicleId > 0)
                vehicleController.loadInstalledParts(appState.selectedVehicleId)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        PageHeader {
            title: "Vehicles"
            summary: "Cars in the garage, identified by a chassis code. Wing angles, brake bias and suspension are the setup of the run selected in the bar — not a property of the car. Parts here are taken from the warehouse and stock goes down by one."
            showing: {
                if (appState.selectedRunId <= 0 && appState.selectedVehicleId <= 0)
                    return ""
                var bits = []
                if (appState.selectedVehicleId > 0 && appState.vehicleLabel !== "—")
                    bits.push(appState.vehicleLabel)
                if (appState.selectedRunId > 0) {
                    var who = appState.driverLabel !== "—" ? appState.driverLabel : ""
                    bits.push(who.length > 0 ? who : "selected run")
                }
                return "Showing: " + bits.join("  ·  ")
            }
            needs: appState.selectedRunId <= 0 ? "Needs a run for setup" : ""
            Field {
                id: chassisField
                placeholderText: "RB-01"
                Layout.preferredWidth: 140
            }
            AccentButton {
                text: "Add car"
                available: chassisField.text.trim().length > 0
                disabledHint: "Enter a chassis code, for example RB-01"
                onClicked: {
                    if (vehicleController.addVehicle(chassisField.text))
                        chassisField.clear()
                }
            }
        }

        Label {
            text: vehicleController.statusMessage
            color: Theme.textMuted
            Layout.fillWidth: true
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 1
            spacing: 12

            Card {
                title: "Cars"
                Layout.preferredWidth: 300
                Layout.fillHeight: true

                Item {
                    anchors.fill: parent
                    ListView {
                        anchors.fill: parent
                        clip: true
                        model: vehicleController.vehicles
                        delegate: Rectangle {
                            width: ListView.view.width
                            height: 44
                            radius: 6
                            color: modelData.id === appState.selectedVehicleId ? Theme.selection : "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                Label {
                                    text: modelData.chassisCode
                                    color: Theme.text
                                    Layout.fillWidth: true
                                }
                                AccentButton {
                                    text: "Delete"
                                    primary: false
                                    onClicked: {
                                        var id = modelData.id
                                        var wasSelected = id === appState.selectedVehicleId
                                        confirm.ask("Delete vehicle " + modelData.chassisCode + "? Runs must be removed first.", function() {
                                            if (vehicleController.removeVehicle(id) && wasSelected)
                                                Window.window.selectVehicle(0)
                                        })
                                    }
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                anchors.rightMargin: 80
                                onClicked: Window.window.selectVehicle(modelData.id)
                            }
                        }
                    }
                    EmptyState {
                        active: !vehicleController.vehicles || vehicleController.vehicles.length === 0
                        text: "No cars yet. Add a chassis code, for example RB-01."
                    }
                }
            }

            Card {
                title: "Setup of this run, parts on this car"
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    Label {
                        color: appState.selectedRunId <= 0 ? Theme.accent : Theme.textMuted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                        text: {
                            if (appState.selectedRunId <= 0)
                                return "Setup is saved on a run, not on the car. Select a run in the bar."
                            if (appState.selectedVehicleId <= 0)
                                return "Select a car in the list to install parts. The setup fields still edit the selected run."
                            return appState.vehicleLabel + "  ·  " + appState.driverLabel
                        }
                    }

                    GridLayout {
                        columns: 2
                        Layout.fillWidth: true
                        columnSpacing: 8
                        rowSpacing: 6
                        Label { text: "Front wing °"; color: Theme.textMuted }
                        Field {
                            id: frontWingField
                            Layout.fillWidth: true
                            validator: DoubleValidator { notation: DoubleValidator.StandardNotation }
                        }
                        Label { text: "Rear wing °"; color: Theme.textMuted }
                        Field {
                            id: rearWingField
                            Layout.fillWidth: true
                            validator: DoubleValidator { notation: DoubleValidator.StandardNotation }
                        }
                        Label { text: "Brake bias %"; color: Theme.textMuted }
                        Field {
                            id: brakeBiasField
                            Layout.fillWidth: true
                            validator: DoubleValidator { bottom: 0; top: 100; notation: DoubleValidator.StandardNotation }
                        }
                        Label { text: "Suspension stiffness"; color: Theme.textMuted }
                        Field {
                            id: suspensionField
                            Layout.fillWidth: true
                            validator: DoubleValidator { notation: DoubleValidator.StandardNotation }
                        }
                    }

                    AccentButton {
                        text: "Save setup"
                        available: appState.selectedRunId > 0
                        disabledHint: "Select a run in the bar. Setup is stored on the run, not on the car."
                        Layout.alignment: Qt.AlignRight
                        onClicked: {
                            var fw = parseFloat(frontWingField.text)
                            var rw = parseFloat(rearWingField.text)
                            var bb = parseFloat(brakeBiasField.text)
                            var sus = parseFloat(suspensionField.text)
                            if (isNaN(fw) || isNaN(rw) || isNaN(bb) || isNaN(sus)) {
                                frontWingField.setError("Invalid number")
                                return
                            }
                            vehicleController.setRunSetup(appState.selectedRunId, fw, rw, bb, sus)
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Select {
                            id: partBox
                            Layout.fillWidth: true
                            model: inventoryController.parts
                            textRole: "name"
                            valueRole: "id"
                        }
                        AccentButton {
                            text: "Install"
                            primary: false
                            available: appState.selectedVehicleId > 0 && partBox.currentValue > 0
                            disabledHint: appState.selectedVehicleId <= 0
                                         ? "Select a car in the list. The part comes from the warehouse under Parts."
                                         : "Choose a part. Add it under Parts if the list is empty."
                            onClicked: {
                                if (vehicleController.installPart(appState.selectedVehicleId, partBox.currentValue))
                                    inventoryController.refresh()
                            }
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        ListView {
                            anchors.fill: parent
                            clip: true
                            model: vehicleController.installedParts
                            delegate: RowLayout {
                                width: ListView.view.width
                                spacing: 8
                                Label { text: modelData.name; color: Theme.text; Layout.fillWidth: true }
                                Label { text: modelData.category; color: Theme.textMuted; Layout.preferredWidth: 90 }
                                Label { text: modelData.wearPercent + "%"; color: modelData.wearPercent < 70 ? Theme.accent : Theme.textMuted; Layout.preferredWidth: 48 }
                                AccentButton {
                                    text: "Remove"
                                    primary: false
                                    onClicked: {
                                        var partId = modelData.partId
                                        confirm.ask("Remove part and return to stock?", function() {
                                            vehicleController.removePart(appState.selectedVehicleId, partId)
                                            inventoryController.refresh()
                                        })
                                    }
                                }
                            }
                        }
                        EmptyState {
                            active: !vehicleController.installedParts || vehicleController.installedParts.length === 0
                            text: "Nothing on this car. Add the part under Parts, then install it here. Stock goes down by one."
                        }
                    }
                }
            }
        }

        Card {
            title: "Compare two runs"
            Layout.fillWidth: true
            Layout.preferredHeight: 260

            ColumnLayout {
                anchors.fill: parent
                spacing: 8

                Label {
                    text: "Compares the setup saved on two runs. A run with no saved setup is skipped."
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                    font.pixelSize: 12
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Label { text: "Run A"; color: Theme.textMuted }
                    Select {
                        id: runABox
                        Layout.fillWidth: true
                        model: telemetryController.runs
                        textRole: "label"
                        valueRole: "id"
                    }

                    Label { text: "Run B"; color: Theme.textMuted }
                    Select {
                        id: runBBox
                        Layout.fillWidth: true
                        model: telemetryController.runs
                        textRole: "label"
                        valueRole: "id"
                    }

                    AccentButton {
                        text: "Compare"
                        available: runABox.currentValue > 0 && runBBox.currentValue > 0
                        disabledHint: "Choose two runs that already have a saved setup"
                        onClicked: vehicleController.compareSetups(runABox.currentValue, runBBox.currentValue)
                    }
                }

                Label {
                    visible: vehicleController.comparisonMeta.validA === false
                             || vehicleController.comparisonMeta.validB === false
                    text: vehicleController.statusMessage
                    color: Theme.accent
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Label {
                        text: "Parameter"
                        color: Theme.textMuted
                        font.bold: true
                        Layout.fillWidth: true
                    }
                    Label {
                        text: "A"
                        color: Theme.textMuted
                        font.bold: true
                        Layout.preferredWidth: 90
                        horizontalAlignment: Text.AlignRight
                    }
                    Label {
                        text: "B"
                        color: Theme.textMuted
                        font.bold: true
                        Layout.preferredWidth: 90
                        horizontalAlignment: Text.AlignRight
                    }
                    Label {
                        text: "Delta"
                        color: Theme.textMuted
                        font.bold: true
                        Layout.preferredWidth: 90
                        horizontalAlignment: Text.AlignRight
                    }
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: vehicleController.setupComparison
                    delegate: RowLayout {
                        width: ListView.view.width
                        height: 28
                        spacing: 8
                        Label {
                            text: modelData.parameter
                            color: Theme.text
                            Layout.fillWidth: true
                        }
                        Label {
                            text: Number(modelData.valueA).toFixed(2)
                            color: Theme.text
                            Layout.preferredWidth: 90
                            horizontalAlignment: Text.AlignRight
                        }
                        Label {
                            text: Number(modelData.valueB).toFixed(2)
                            color: Theme.text
                            Layout.preferredWidth: 90
                            horizontalAlignment: Text.AlignRight
                        }
                        Label {
                            text: formatDelta(modelData.delta)
                            color: Theme.accent
                            Layout.preferredWidth: 90
                            horizontalAlignment: Text.AlignRight
                        }
                    }
                }
            }
        }
    }

    Component.onCompleted: {
        fillSetup()
        if (telemetryController.runs.length === 0)
            telemetryController.refresh()
    }
}
