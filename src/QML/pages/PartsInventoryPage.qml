import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import F1DB

Item {
    id: page
    property int selectedPartId: 0
    ConfirmDialog { id: confirm }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        PageHeader {
            title: "Parts"
            summary: "Warehouse stock. Category is a short tag such as AERO. Wear is 0 when the part is new and 100 when it is worn out. Installing a part onto a car happens under Vehicles and removes one from stock."
        }

        Label {
            text: inventoryController.statusMessage
            color: Theme.textMuted
            Layout.fillWidth: true
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            Field {
                id: nameField
                placeholderText: "Front wing"
                Layout.fillWidth: true
            }
            Field {
                id: categoryField
                placeholderText: "AERO"
                Layout.preferredWidth: 140
            }
            Field {
                id: stockField
                placeholderText: "Stock, e.g. 4"
                Layout.preferredWidth: 70
                validator: IntValidator { bottom: 0 }
            }
            Field {
                id: wearField
                placeholderText: "Wear %, 0 = new"
                Layout.preferredWidth: 80
                validator: DoubleValidator { bottom: 0; top: 100; notation: DoubleValidator.StandardNotation }
            }
            AccentButton {
                text: "Add"
                onClicked: {
                    if (nameField.text.trim().length === 0) {
                        nameField.setError("Required")
                        return
                    }
                    if (categoryField.text.trim().length === 0) {
                        categoryField.setError("Required")
                        return
                    }
                    var wear = wearField.text.trim() === "" ? 0 : parseFloat(wearField.text)
                    var stock = stockField.text.trim() === "" ? 0 : parseInt(stockField.text)
                    if (inventoryController.addPart(nameField.text, categoryField.text, stock, wear)) {
                        nameField.clear()
                        categoryField.clear()
                        stockField.clear()
                        wearField.clear()
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Field {
                id: nameFilterField
                placeholderText: "Name, e.g. Front wing"
                Layout.preferredWidth: 180
                onEditingFinished: inventoryController.filterByName(text)
            }
            AccentButton {
                text: "Find"
                primary: false
                onClicked: inventoryController.filterByName(nameFilterField.text)
            }
            Field {
                id: filterField
                placeholderText: "Category, e.g. AERO"
                Layout.preferredWidth: 180
                onEditingFinished: inventoryController.filterByCategory(text)
            }
            AccentButton {
                text: "Filter"
                primary: false
                onClicked: inventoryController.filterByCategory(filterField.text)
            }
            AccentButton {
                text: "Clear"
                primary: false
                onClicked: {
                    nameFilterField.clear()
                    filterField.clear()
                    inventoryController.refresh()
                }
            }
            Item { Layout.fillWidth: true }
            Label {
                color: Theme.textMuted
                text: page.selectedPartId > 0 ? ("Editing " + nameUpdateField.text) : "Select a part in the list to edit name, category, stock and wear"
            }
            AccentButton {
                text: "Save edits"
                primary: false
                available: page.selectedPartId > 0
                disabledHint: "Select a part in the list"
                onClicked: {
                    var wear = parseFloat(wearUpdateField.text)
                    var stock = parseInt(stockUpdateField.text)
                    if (isNaN(wear) || isNaN(stock)) {
                        wearUpdateField.setError("Invalid")
                        return
                    }
                    inventoryController.updatePart(
                                page.selectedPartId,
                                nameUpdateField.text,
                                categoryUpdateField.text,
                                stock,
                                wear)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: page.selectedPartId > 0
            Field { id: nameUpdateField; placeholderText: "Front wing"; Layout.fillWidth: true }
            Field { id: categoryUpdateField; placeholderText: "AERO"; Layout.preferredWidth: 120 }
            Field {
                id: stockUpdateField
                placeholderText: "Stock, e.g. 4"
                Layout.preferredWidth: 70
                validator: IntValidator { bottom: 0 }
            }
            Field {
                id: wearUpdateField
                placeholderText: "Wear %, 0 = new"
                Layout.preferredWidth: 80
                validator: DoubleValidator { bottom: 0; top: 100; notation: DoubleValidator.StandardNotation }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            ListView {
                anchors.fill: parent
                clip: true
                model: inventoryController.parts
                delegate: Rectangle {
                    width: ListView.view.width
                    height: 44
                    radius: 6
                    color: modelData.id === page.selectedPartId ? Theme.selection : "transparent"
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        Label { text: modelData.name; color: Theme.text; Layout.fillWidth: true }
                        Label { text: modelData.category; color: Theme.textMuted; Layout.preferredWidth: 120 }
                        Label { text: "×" + modelData.stockQuantity; color: Theme.textMuted; Layout.preferredWidth: 48 }
                        Label { text: modelData.wearPercent + "%"; color: modelData.wearPercent < 70 ? Theme.accent : Theme.textMuted; Layout.preferredWidth: 56 }
                        AccentButton {
                            text: "Delete"
                            primary: false
                            onClicked: {
                                var id = modelData.id
                                confirm.ask("Delete part \"" + modelData.name + "\"?", function() {
                                    if (inventoryController.removePart(id) && page.selectedPartId === id)
                                        page.selectedPartId = 0
                                })
                            }
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        anchors.rightMargin: 80
                        onClicked: {
                            page.selectedPartId = modelData.id
                            nameUpdateField.text = modelData.name
                            categoryUpdateField.text = modelData.category
                            stockUpdateField.text = String(modelData.stockQuantity)
                            wearUpdateField.text = String(modelData.wearPercent)
                        }
                    }
                }
            }
            EmptyState {
                active: !inventoryController.parts || inventoryController.parts.length === 0
                text: "The warehouse is empty. Add a name, a category such as AERO, a stock count and a wear percent (0 when new)."
            }
        }
    }
}
