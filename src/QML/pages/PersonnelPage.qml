import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import F1DB

Item {
    ConfirmDialog { id: confirm }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        PageHeader {
            title: "Drivers & Engineers"
            summary: "Drivers start a run. Experience is 1–5; 5 is the most experienced. Engineers have a division, for example Aero, and are assigned to a run under Runs — not to a car."
        }

        Label {
            text: personnelController.statusMessage
            color: Theme.textMuted
            Layout.fillWidth: true
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            Card {
                title: "Drivers"
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Field { id: dFirst; placeholderText: "Max"; Layout.fillWidth: true }
                        Field { id: dLast; placeholderText: "Verstappen"; Layout.fillWidth: true }
                        Field {
                            id: dExp
                            placeholderText: "1–5"
                            Layout.preferredWidth: 70
                            validator: IntValidator { bottom: 1; top: 5 }
                        }
                        AccentButton {
                            text: "Add"
                            onClicked: {
                                if (dFirst.text.trim().length === 0) {
                                    dFirst.setError("Required")
                                    return
                                }
                                if (dLast.text.trim().length === 0) {
                                    dLast.setError("Required")
                                    return
                                }
                                var exp = parseInt(dExp.text)
                                if (isNaN(exp) || exp < 1 || exp > 5) {
                                    dExp.setError("1..5")
                                    return
                                }
                                if (personnelController.addDriver(dFirst.text, dLast.text, exp)) {
                                    dFirst.clear()
                                    dLast.clear()
                                    dExp.clear()
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Field {
                            id: driverFilter
                            placeholderText: "Last name"
                            Layout.fillWidth: true
                            onEditingFinished: personnelController.filterDriversByLastName(text)
                        }
                        Field {
                            id: expFilter
                            placeholderText: "1–5"
                            Layout.preferredWidth: 50
                            validator: IntValidator { bottom: 1; top: 5 }
                        }
                        AccentButton {
                            text: "By experience"
                            primary: false
                            onClicked: {
                                var e = parseInt(expFilter.text)
                                if (!isNaN(e))
                                    personnelController.filterDriversByExperience(e)
                            }
                        }
                        AccentButton {
                            text: "Clear"
                            primary: false
                            onClicked: {
                                driverFilter.clear()
                                expFilter.clear()
                                personnelController.filterDriversByLastName("")
                            }
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        ListView {
                            anchors.fill: parent
                            clip: true
                            model: personnelController.drivers
                            delegate: Rectangle {
                                width: ListView.view.width
                                height: 44
                                radius: 6
                                color: modelData.id === appState.selectedDriverId ? Theme.selection : "transparent"
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    Label {
                                        text: modelData.firstName + " " + modelData.lastName
                                        color: Theme.text
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        text: "Experience " + modelData.experienceLvl + "/5"
                                        color: Theme.textMuted
                                        Layout.preferredWidth: 120
                                    }
                                    AccentButton {
                                        text: "Exp +1"
                                        primary: false
                                        available: modelData.experienceLvl < 5
                                        disabledHint: "Already 5, the highest experience"
                                        onClicked: personnelController.updateDriverExperience(
                                                       modelData.id, modelData.experienceLvl + 1)
                                    }
                                    AccentButton {
                                        text: "Delete"
                                        primary: false
                                        onClicked: {
                                            var id = modelData.id
                                            confirm.ask("Delete driver " + modelData.lastName + "? Runs must be removed first.", function() {
                                                personnelController.removeDriver(id)
                                            })
                                        }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    anchors.rightMargin: 230
                                    onClicked: Window.window.selectDriver(modelData.id)
                                }
                            }
                        }
                        EmptyState {
                            active: !personnelController.drivers || personnelController.drivers.length === 0
                            text: "No drivers yet. Add a first name, a last name and experience from 1 to 5."
                        }
                    }
                }
            }

            Card {
                title: "Engineers"
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Field { id: eFirst; placeholderText: "Andrea"; Layout.fillWidth: true }
                        Field { id: eLast; placeholderText: "Stella"; Layout.fillWidth: true }
                        Field { id: eDiv; placeholderText: "Aero"; Layout.fillWidth: true }
                        AccentButton {
                            text: "Add"
                            onClicked: {
                                if (eFirst.text.trim().length === 0 || eLast.text.trim().length === 0 || eDiv.text.trim().length === 0) {
                                    eFirst.setError("Required fields")
                                    return
                                }
                                if (personnelController.addEngineer(eFirst.text, eLast.text, eDiv.text)) {
                                    eFirst.clear()
                                    eLast.clear()
                                    eDiv.clear()
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Field {
                            id: engFilter
                            placeholderText: "Last name"
                            Layout.fillWidth: true
                            onEditingFinished: personnelController.filterEngineersByLastName(text)
                        }
                        Field {
                            id: divFilter
                            placeholderText: "Aero"
                            Layout.preferredWidth: 120
                            onEditingFinished: personnelController.filterEngineersByDivision(text)
                        }
                        AccentButton {
                            text: "Clear"
                            primary: false
                            onClicked: {
                                engFilter.clear()
                                divFilter.clear()
                                personnelController.filterEngineersByLastName("")
                            }
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        ListView {
                            anchors.fill: parent
                            clip: true
                            model: personnelController.engineers
                            delegate: RowLayout {
                                width: ListView.view.width
                                height: 44
                                Label {
                                    text: modelData.firstName + " " + modelData.lastName + " — " + modelData.division
                                    color: Theme.text
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                AccentButton {
                                    text: "Delete"
                                    primary: false
                                    onClicked: {
                                        var id = modelData.id
                                        confirm.ask("Delete engineer " + modelData.lastName + "?", function() {
                                            personnelController.removeEngineer(id)
                                        })
                                    }
                                }
                            }
                        }
                        EmptyState {
                            active: !personnelController.engineers || personnelController.engineers.length === 0
                            text: "No engineers yet. Add a name and a division such as Aero. Assign them to a run under Runs."
                        }
                    }
                }
            }
        }
    }
}
