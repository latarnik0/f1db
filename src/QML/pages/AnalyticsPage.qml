import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import F1DB

Item {
    id: page

    readonly property int chartsPageIndex: 3
    readonly property int partsPageIndex: 6

    property bool syncingTrack: false
    property bool syncingSensor: false
    property bool syncingCategory: false
    property var categoryChoices: []

    function indexOfId(list, id) {
        if (!list || id <= 0)
            return -1
        for (var i = 0; i < list.length; ++i) {
            if (list[i].id === id)
                return i
        }
        return -1
    }

    function indexOfName(list, name) {
        if (!list || !name)
            return -1
        for (var i = 0; i < list.length; ++i) {
            if (list[i].name === name)
                return i
        }
        return -1
    }

    function rebuildCategories() {
        var parts = inventoryController.parts || []
        var seen = {}
        var out = []
        for (var i = 0; i < parts.length; ++i) {
            var cat = parts[i].category
            if (!cat || seen[cat])
                continue
            seen[cat] = true
            out.push({ id: out.length + 1, name: cat })
        }
        if (!seen["AERO"])
            out.unshift({ id: 0, name: "AERO" })
        categoryChoices = out
    }

    function syncTrackSelect() {
        syncingTrack = true
        var idx = indexOfId(sessionController.tracks, appState.selectedTrackId)
        if (idx < 0 && appState.trackLabel && appState.trackLabel !== "—")
            idx = indexOfName(sessionController.tracks, appState.trackLabel)
        trackBox.currentIndex = idx
        syncingTrack = false
    }

    function syncSensorSelect() {
        syncingSensor = true
        var sensors = telemetryController.sensors || []
        var idx = indexOfName(sensors, "Speed")
        if (idx < 0 && sensors.length > 0)
            idx = 0
        sensorBox.currentIndex = idx
        syncingSensor = false
    }

    function syncCategorySelect() {
        syncingCategory = true
        rebuildCategories()
        var idx = indexOfName(categoryChoices, "AERO")
        if (idx < 0 && categoryChoices.length > 0)
            idx = 0
        categoryBox.currentIndex = idx
        syncingCategory = false
    }

    function selectedTrackName() {
        if (trackBox.currentIndex >= 0 && trackBox.currentValue)
            return trackBox.displayText
        if (appState.trackLabel && appState.trackLabel !== "—")
            return appState.trackLabel
        return ""
    }

    function selectedCategoryName() {
        if (categoryBox.currentIndex >= 0 && categoryChoices[categoryBox.currentIndex])
            return categoryChoices[categoryBox.currentIndex].name
        return "AERO"
    }

    function selectedSensorName() {
        if (sensorBox.currentIndex >= 0 && sensorBox.displayText)
            return sensorBox.displayText
        return "Speed"
    }

    function maxLapValue() {
        return maxLapField.text.trim() === "" ? 90 : parseFloat(maxLapField.text)
    }

    function minWearValue() {
        return minWearField.text.trim() === "" ? 80 : parseFloat(minWearField.text)
    }

    function runTrackPerformance() {
        var name = selectedTrackName()
        if (!name) {
            telemetryController.queryTrackPerformance("", maxLapValue())
            return
        }
        telemetryController.queryTrackPerformance(name, maxLapValue())
    }

    function runWearQuery() {
        inventoryController.queryInstalledPartsWear(minWearValue(), selectedCategoryName())
    }

    function runWindowStats() {
        var t0 = windowT0Field.text.trim() === "" ? 0 : parseFloat(windowT0Field.text)
        var t1 = windowT1Field.text.trim() === "" ? 100 : parseFloat(windowT1Field.text)
        telemetryController.getSensorWindowStats(
                    appState.selectedRunId,
                    selectedSensorName(),
                    t0,
                    t1)
    }

    function useFullSensorRange() {
        if (appState.selectedRunId <= 0 || sensorBox.currentValue <= 0)
            return
        var readings = telemetryController.fetchRunTelemetry(appState.selectedRunId, sensorBox.currentValue)
        if (!readings || readings.length === 0) {
            windowT0Field.text = "0"
            windowT1Field.text = "100"
            runWindowStats()
            return
        }
        var tMin = Number(readings[0].timestamp)
        var tMax = tMin
        for (var i = 1; i < readings.length; ++i) {
            var t = Number(readings[i].timestamp)
            if (t < tMin)
                tMin = t
            if (t > tMax)
                tMax = t
        }
        windowT0Field.text = String(tMin)
        windowT1Field.text = String(tMax)
        runWindowStats()
    }

    function openRunInCharts(runId) {
        if (runId <= 0)
            return
        Window.window.selectRun(runId)
        Window.window.openPage(chartsPageIndex)
    }

    function openPartsPage() {
        Window.window.openPage(partsPageIndex)
    }

    Connections {
        target: appState
        function onSelectedTrackIdChanged() {
            syncTrackSelect()
            runTrackPerformance()
        }
        function onSelectedRunIdChanged() {
            runWindowStats()
        }
    }

    Connections {
        target: sessionController
        function onTracksChanged() { syncTrackSelect() }
    }

    Connections {
        target: telemetryController
        function onSensorsChanged() { syncSensorSelect() }
    }

    Connections {
        target: inventoryController
        function onPartsChanged() {
            syncCategorySelect()
            runWearQuery()
        }
    }

    ScrollView {
        anchors.fill: parent
        anchors.margins: 16
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: parent.width
            spacing: 12

            PageHeader {
                title: "Analytics"
                summary: "Three questions. Lap times use the track in the bar and only runs with a saved setup. Wear is the warehouse percent of parts mounted on a car. The time window reads one sensor on the selected run, in seconds."
                showing: appState.selectedRunId > 0
                         ? ("Showing: " + appState.trackLabel + " · " + appState.driverLabel + " / " + appState.vehicleLabel)
                         : (appState.selectedTrackId > 0 ? ("Showing: " + appState.trackLabel) : "")
            }

            Card {
                title: "Laps faster than a time"
                Layout.fillWidth: true
                Layout.preferredHeight: 260

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Select {
                            id: trackBox
                            Layout.fillWidth: true
                            model: sessionController.tracks
                            textRole: "name"
                            valueRole: "id"
                            onActivated: {
                                if (page.syncingTrack)
                                    return
                                if (currentValue > 0)
                                    Window.window.selectTrack(currentValue)
                                page.runTrackPerformance()
                            }
                        }
                        Label { text: "Laps faster than (s)"; color: Theme.textMuted; font.pixelSize: 11 }
                        Field {
                            id: maxLapField
                            text: "90"
                            Layout.preferredWidth: 120
                            validator: DoubleValidator { bottom: 0; notation: DoubleValidator.StandardNotation }
                            onEditingFinished: page.runTrackPerformance()
                        }
                        AccentButton {
                            text: "Refresh"
                            onClicked: page.runTrackPerformance()
                        }
                    }

                    Label {
                        text: telemetryController.trackPerformanceStatus
                        color: Theme.textMuted
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: telemetryController.trackPerformanceResults
                        delegate: Rectangle {
                            width: ListView.view.width
                            height: 40
                            radius: 6
                            color: rowMa.containsMouse ? Theme.selection : "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                Label { text: modelData.lastName; color: Theme.text; Layout.fillWidth: true }
                                Label { text: Number(modelData.lapTime).toFixed(3) + " s"; color: Theme.accent; Layout.preferredWidth: 88 }
                                Label { text: "front " + Number(modelData.wingAngleFront).toFixed(1) + "°"; color: Theme.textMuted; Layout.preferredWidth: 88 }
                            }
                            MouseArea {
                                id: rowMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: page.openRunInCharts(modelData.runId)
                            }
                        }

                        Label {
                            anchors.centerIn: parent
                            visible: telemetryController.trackPerformanceResults.length === 0
                            color: Theme.textMuted
                            text: selectedTrackName() === ""
                                  ? "Select a track in the bar or in the list"
                                  : "No runs faster than this lap time"
                        }
                    }
                }
            }

            Card {
                title: "Installed parts this worn"
                Layout.fillWidth: true
                Layout.preferredHeight: 260

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "Wear at least (%)"; color: Theme.textMuted; font.pixelSize: 11 }
                        Field {
                            id: minWearField
                            text: "80"
                            Layout.preferredWidth: 110
                            validator: DoubleValidator { bottom: 0; top: 100; notation: DoubleValidator.StandardNotation }
                            onEditingFinished: page.runWearQuery()
                        }
                        Label { text: "Part category"; color: Theme.textMuted; font.pixelSize: 11 }
                        Select {
                            id: categoryBox
                            Layout.fillWidth: true
                            model: page.categoryChoices
                            textRole: "name"
                            valueRole: "id"
                            onActivated: {
                                if (!page.syncingCategory)
                                    page.runWearQuery()
                            }
                        }
                        AccentButton {
                            text: "Refresh"
                            onClicked: page.runWearQuery()
                        }
                    }

                    Label {
                        text: inventoryController.criticalWearStatus
                        color: Theme.textMuted
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: inventoryController.criticalWearParts
                        delegate: Rectangle {
                            width: ListView.view.width
                            height: 40
                            radius: 6
                            color: wearMa.containsMouse ? Theme.selection : "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                Label { text: modelData.name; color: Theme.text; Layout.fillWidth: true }
                                Label { text: modelData.chassisCode; color: Theme.textMuted; Layout.preferredWidth: 100 }
                                Label {
                                    text: Number(modelData.wearPercentage).toFixed(1) + "%"
                                    color: modelData.wearPercentage >= page.minWearValue() ? Theme.accent : Theme.text
                                    Layout.preferredWidth: 70
                                }
                            }
                            MouseArea {
                                id: wearMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: page.openPartsPage()
                            }
                        }

                        Label {
                            anchors.centerIn: parent
                            visible: inventoryController.criticalWearParts.length === 0
                            color: Theme.textMuted
                            text: "No mounted parts in this category are worn that much. The percent is the one saved on the part in Parts."
                        }
                    }
                }
            }

            Card {
                title: "One sensor between two times"
                Layout.fillWidth: true
                Layout.preferredHeight: 220

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    Label {
                        Layout.fillWidth: true
                        text: appState.selectedRunId > 0
                              ? (appState.driverLabel + " / " + appState.vehicleLabel)
                              : "Needs a run — pick one in the bar"
                        color: appState.selectedRunId > 0 ? Theme.text : Theme.accent
                        elide: Text.ElideRight
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Select {
                            id: sensorBox
                            Layout.fillWidth: true
                            model: telemetryController.sensors
                            textRole: "name"
                            valueRole: "id"
                            onActivated: {
                                if (!page.syncingSensor)
                                    page.runWindowStats()
                            }
                        }
                        Label { text: "From (s)"; color: Theme.textMuted; font.pixelSize: 11 }
                        Field {
                            id: windowT0Field
                            text: "0"
                            Layout.preferredWidth: 70
                            validator: DoubleValidator { bottom: 0; notation: DoubleValidator.StandardNotation }
                        }
                        Label { text: "To (s)"; color: Theme.textMuted; font.pixelSize: 11 }
                        Field {
                            id: windowT1Field
                            text: "100"
                            Layout.preferredWidth: 70
                            validator: DoubleValidator { bottom: 0; notation: DoubleValidator.StandardNotation }
                        }
                        AccentButton {
                            text: "Full range"
                            primary: false
                            available: appState.selectedRunId > 0 && sensorBox.currentValue > 0
                            disabledHint: appState.selectedRunId <= 0
                                         ? "Select a run in the bar"
                                         : "Choose a sensor"
                            onClicked: page.useFullSensorRange()
                        }
                        AccentButton {
                            text: "Refresh"
                            available: appState.selectedRunId > 0
                            disabledHint: "Select a run in the bar"
                            onClicked: page.runWindowStats()
                        }
                    }

                    Label {
                        text: telemetryController.windowStatsStatus
                        color: Theme.textMuted
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 24
                        ColumnLayout {
                            Label { text: "Max"; color: Theme.textMuted; font.pixelSize: 12 }
                            Label {
                                text: telemetryController.sensorWindowStats.hasData
                                      ? Number(telemetryController.sensorWindowStats.maxValue).toFixed(2)
                                      : "—"
                                color: Theme.accent
                                font.pixelSize: 28
                                font.bold: true
                            }
                        }
                        ColumnLayout {
                            Label { text: "Min"; color: Theme.textMuted; font.pixelSize: 12 }
                            Label {
                                text: telemetryController.sensorWindowStats.hasData
                                      ? Number(telemetryController.sensorWindowStats.minValue).toFixed(2)
                                      : "—"
                                color: Theme.text
                                font.pixelSize: 28
                                font.bold: true
                            }
                        }
                        ColumnLayout {
                            Label { text: "Avg"; color: Theme.textMuted; font.pixelSize: 12 }
                            Label {
                                text: telemetryController.sensorWindowStats.hasData
                                      ? Number(telemetryController.sensorWindowStats.avgValue).toFixed(2)
                                      : "—"
                                color: Theme.text
                                font.pixelSize: 28
                                font.bold: true
                            }
                        }
                        Item { Layout.fillWidth: true }
                        AccentButton {
                            text: "Open Charts"
                            available: appState.selectedRunId > 0
                            disabledHint: "Select a run in the bar"
                            onClicked: page.openRunInCharts(appState.selectedRunId)
                        }
                    }
                }
            }
        }
    }

    Component.onCompleted: {
        syncTrackSelect()
        syncSensorSelect()
        syncCategorySelect()
        runTrackPerformance()
        runWearQuery()
        runWindowStats()
    }
}
