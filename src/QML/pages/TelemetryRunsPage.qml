import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtQuick.Window
import F1DB

Item {
    id: page
    ConfirmDialog { id: confirm }
    property bool applyingPeople: false

    function indexOfId(list, id) {
        if (!list || id <= 0)
            return -1
        for (var i = 0; i < list.length; ++i) {
            if (list[i].id === id)
                return i
        }
        return -1
    }

    function syncPeople() {
        applyingPeople = true
        startDriver.currentIndex = indexOfId(personnelController.drivers, appState.selectedDriverId)
        startVehicle.currentIndex = indexOfId(vehicleController.vehicles, appState.selectedVehicleId)
        applyingPeople = false
    }

    function fillSectors() {
        var d = telemetryController.selectedRunDetails
        if (!d || !d.runId)
            return
        sector1Field.text = String(d.sector1S)
        sector2Field.text = String(d.sector2S)
        sector3Field.text = String(d.sector3S)
        lapField.text = String(d.lapTimeS)
    }

    function refreshScopedRuns() {
        telemetryController.refreshRunsForSession(appState.selectedSessionId)
    }

    function showingLine() {
        if (appState.selectedRunId <= 0)
            return ""
        var d = telemetryController.selectedRunDetails
        if (d && d.runId) {
            return "Showing: " + d.driverFirstName + " " + d.driverLastName
                   + " / " + d.chassisCode
                   + "  ·  lap " + Number(d.lapTimeS).toFixed(3) + " s"
        }
        var who = appState.driverLabel && appState.driverLabel !== "—" ? appState.driverLabel : ""
        var car = appState.vehicleLabel && appState.vehicleLabel !== "—" ? appState.vehicleLabel : ""
        if (!who && !car)
            return ""
        return "Showing: " + (who && car ? who + " / " + car : (who || car))
    }

    function startHint() {
        var missing = []
        if (appState.selectedSessionId <= 0)
            missing.push("a session in the bar")
        if (appState.selectedDriverId <= 0)
            missing.push("a driver")
        if (appState.selectedVehicleId <= 0)
            missing.push("a car")
        if (missing.length === 0)
            return ""
        return "Choose " + missing.join(", ")
    }

    Connections {
        target: telemetryController
        function onSelectedRunDetailsChanged() { fillSectors() }
    }

    Connections {
        target: appState
        function onSelectedSessionIdChanged() { refreshScopedRuns() }
        function onSelectedDriverIdChanged() { syncPeople() }
        function onSelectedVehicleIdChanged() { syncPeople() }
    }

    Connections {
        target: personnelController
        function onDriversChanged() { syncPeople() }
    }

    Connections {
        target: vehicleController
        function onVehiclesChanged() { syncPeople() }
    }

    FileDialog {
        id: importDialog
        title: "Import telemetry CSV"
        nameFilters: ["CSV files (*.csv)", "All files (*)"]
        fileMode: FileDialog.OpenFile
        onAccepted: {
            var path = selectedFile.toString()
            if (path.startsWith("file://"))
                path = path.substring(7)
            telemetryController.importReadingsFromCsv(appState.selectedRunId, path)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        PageHeader {
            title: "Runs"
            summary: "One outing inside the session selected in the bar: one driver, one car, three sector times and a lap. Charts and analytics read this run. Sample data replaces its sensor readings with an example."
            showing: page.showingLine()
            needs: appState.selectedSessionId <= 0 ? "Needs a session" : ""
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Label { text: "Driver"; color: Theme.textMuted; font.pixelSize: 11 }
            Select {
                id: startDriver
                Layout.preferredWidth: 180
                model: personnelController.drivers
                valueRole: "id"
                textRole: "lastName"
                displayText: {
                    if (currentIndex < 0 || !personnelController.drivers || !personnelController.drivers[currentIndex])
                        return "Choose a driver"
                    var driver = personnelController.drivers[currentIndex]
                    return driver.firstName + " " + driver.lastName
                }
                onActivated: if (!page.applyingPeople) Window.window.selectDriver(currentValue || 0)
            }

            Label { text: "Car"; color: Theme.textMuted; font.pixelSize: 11 }
            Select {
                id: startVehicle
                Layout.preferredWidth: 140
                model: vehicleController.vehicles
                textRole: "chassisCode"
                valueRole: "id"
                displayText: {
                    if (currentIndex < 0 || !vehicleController.vehicles || !vehicleController.vehicles[currentIndex])
                        return "Choose a car"
                    return vehicleController.vehicles[currentIndex].chassisCode
                }
                onActivated: if (!page.applyingPeople) Window.window.selectVehicle(currentValue || 0)
            }

            AccentButton {
                text: "Start run"
                available: appState.selectedSessionId > 0
                           && appState.selectedVehicleId > 0
                           && appState.selectedDriverId > 0
                disabledHint: page.startHint()
                onClicked: {
                    var id = telemetryController.startTelemetryRun(
                                appState.selectedSessionId,
                                appState.selectedVehicleId,
                                appState.selectedDriverId)
                    if (id > 0) {
                        refreshScopedRuns()
                        Window.window.selectRun(id)
                    }
                }
            }

            Item { Layout.fillWidth: true }
        }

        Label {
            text: telemetryController.statusMessage
            color: Theme.textMuted
            Layout.fillWidth: true
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            Card {
                title: "Runs in this session"
                Layout.preferredWidth: 340
                Layout.fillHeight: true

                Item {
                    anchors.fill: parent
                    ListView {
                        anchors.fill: parent
                        clip: true
                        model: telemetryController.runs
                        delegate: Rectangle {
                            width: ListView.view.width
                            height: 52
                            radius: 6
                            color: modelData.id === appState.selectedRunId ? Theme.selection : "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                Column {
                                    Layout.fillWidth: true
                                    Label {
                                        text: modelData.label
                                        color: Theme.text
                                        elide: Text.ElideRight
                                        width: parent.width
                                    }
                                    Label {
                                        text: "Lap " + Number(modelData.lapTimeS).toFixed(3) + " s"
                                        color: Theme.textMuted
                                        font.pixelSize: 11
                                    }
                                }
                                AccentButton {
                                    text: "Delete"
                                    primary: false
                                    onClicked: {
                                        var id = modelData.id
                                        var label = modelData.label
                                        var wasSelected = id === appState.selectedRunId
                                        confirm.ask("Delete " + label + " and its telemetry?", function() {
                                            if (telemetryController.removeRun(id) && wasSelected)
                                                Window.window.selectRun(0)
                                            refreshScopedRuns()
                                        })
                                    }
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                anchors.rightMargin: 80
                                onClicked: Window.window.selectRun(modelData.id)
                            }
                        }
                    }
                    EmptyState {
                        active: !telemetryController.runs || telemetryController.runs.length === 0
                        text: appState.selectedSessionId > 0
                              ? "No runs in this session. Choose a driver and a car above, then start a run."
                              : "Select a session in the bar. A run is one driver and one car in that session."
                    }
                }
            }

            Card {
                title: "This run"
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        color: Theme.text
                        text: {
                            var d = telemetryController.selectedRunDetails
                            if (!d || !d.runId)
                                return "Select a run in the list, or start one from the session, driver and car above."
                            return d.sessionDate + " · " + d.chassisCode
                                   + " · " + d.driverFirstName + " " + d.driverLastName
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label { text: "Sector 1 (s)"; color: Theme.textMuted; font.pixelSize: 11 }
                            Field {
                                id: sector1Field
                                Layout.fillWidth: true
                                placeholderText: "28.4"
                                validator: DoubleValidator { bottom: 0; notation: DoubleValidator.StandardNotation }
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label { text: "Sector 2 (s)"; color: Theme.textMuted; font.pixelSize: 11 }
                            Field {
                                id: sector2Field
                                Layout.fillWidth: true
                                placeholderText: "32.1"
                                validator: DoubleValidator { bottom: 0; notation: DoubleValidator.StandardNotation }
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label { text: "Sector 3 (s)"; color: Theme.textMuted; font.pixelSize: 11 }
                            Field {
                                id: sector3Field
                                Layout.fillWidth: true
                                placeholderText: "29.8"
                                validator: DoubleValidator { bottom: 0; notation: DoubleValidator.StandardNotation }
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label { text: "Lap (s)"; color: Theme.textMuted; font.pixelSize: 11 }
                            Field {
                                id: lapField
                                Layout.fillWidth: true
                                placeholderText: "90.3"
                                validator: DoubleValidator { bottom: 0; notation: DoubleValidator.StandardNotation }
                            }
                        }
                        AccentButton {
                            text: "Save sectors"
                            primary: false
                            available: appState.selectedRunId > 0
                            disabledHint: "Select a run first. These times belong to that run."
                            Layout.alignment: Qt.AlignBottom
                            onClicked: {
                                var s1 = parseFloat(sector1Field.text)
                                var s2 = parseFloat(sector2Field.text)
                                var s3 = parseFloat(sector3Field.text)
                                var lap = parseFloat(lapField.text)
                                if (isNaN(s1) || isNaN(s2) || isNaN(s3) || isNaN(lap)) {
                                    sector1Field.setError("Enter a time in seconds")
                                    return
                                }
                                telemetryController.setRunSectors(appState.selectedRunId, s1, s2, s3, lap)
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Select {
                            id: engineerBox
                            Layout.fillWidth: true
                            model: personnelController.engineers
                            valueRole: "id"
                            textRole: "lastName"
                            displayText: {
                                if (currentIndex < 0 || !personnelController.engineers || !personnelController.engineers[currentIndex])
                                    return "Choose an engineer"
                                var e = personnelController.engineers[currentIndex]
                                return e.firstName + " " + e.lastName + " — " + e.division
                            }
                        }
                        AccentButton {
                            text: "Assign"
                            primary: false
                            available: appState.selectedRunId > 0 && engineerBox.currentValue > 0
                            disabledHint: appState.selectedRunId <= 0
                                         ? "Select a run first. Engineers are assigned to a run, not to a car."
                                         : "Choose an engineer. Add people under Drivers & Engineers."
                            onClicked: telemetryController.assignEngineerToRun(
                                           appState.selectedRunId, engineerBox.currentValue)
                        }
                        AccentButton {
                            text: "Import CSV"
                            available: appState.selectedRunId > 0
                            disabledHint: "Select a run first. CSV columns: timestamp, sensor name, value."
                            onClicked: importDialog.open()
                        }
                        AccentButton {
                            text: "Sample data"
                            primary: false
                            available: appState.selectedRunId > 0
                            disabledHint: "Select a run first. This replaces that run's readings with an example."
                            onClicked: telemetryController.insertMockReadings(appState.selectedRunId)
                        }
                    }

                    Label {
                        text: "Engineers on this run"
                        color: Theme.textMuted
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 90
                        ListView {
                            anchors.fill: parent
                            clip: true
                            model: telemetryController.runEngineers
                            delegate: RowLayout {
                                width: ListView.view.width
                                height: 28
                                Label {
                                    text: modelData.firstName + " " + modelData.lastName + " — " + modelData.division
                                    color: Theme.text
                                    Layout.fillWidth: true
                                }
                                AccentButton {
                                    text: "Remove"
                                    primary: false
                                    onClicked: telemetryController.unassignEngineerFromRun(
                                                   appState.selectedRunId, modelData.id)
                                }
                            }
                        }
                        EmptyState {
                            active: !telemetryController.runEngineers || telemetryController.runEngineers.length === 0
                            text: "No engineers on this run. Choose one above and assign them."
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "Sensor"; color: Theme.textMuted; font.pixelSize: 11 }
                        Select {
                            id: statsSensorBox
                            Layout.fillWidth: true
                            model: telemetryController.sensors
                            textRole: "name"
                            valueRole: "id"
                            displayText: {
                                if (currentIndex < 0 || !telemetryController.sensors || !telemetryController.sensors[currentIndex])
                                    return "Choose a sensor"
                                return telemetryController.sensors[currentIndex].name
                            }
                        }
                        AccentButton {
                            text: "Stats"
                            primary: false
                            available: appState.selectedRunId > 0 && statsSensorBox.currentValue > 0
                            disabledHint: appState.selectedRunId <= 0
                                         ? "Select a run first"
                                         : "Choose a sensor. This shows min, max and average for the whole run."
                            onClicked: telemetryController.loadSensorStatistics(
                                           appState.selectedRunId, statsSensorBox.currentValue)
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        color: Theme.text
                        visible: Object.keys(telemetryController.sensorStatistics).length > 0
                        text: {
                            var s = telemetryController.sensorStatistics
                            return "min " + s.minValue + "    max " + s.maxValue + "    avg " + s.avgValue
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }
        }
    }

    Component.onCompleted: {
        fillSectors()
        refreshScopedRuns()
        syncPeople()
    }
}
