import QtQuick
import QtQuick.Controls
import F1DB

TextField {
    id: control
    property bool hasError: false
    property string errorText: ""

    color: Theme.text
    placeholderTextColor: Theme.textMuted
    selectByMouse: true
    implicitHeight: 34
    leftPadding: 8
    rightPadding: 8

    function clearError() {
        hasError = false
        errorText = ""
    }

    function setError(msg) {
        hasError = true
        errorText = msg || "Invalid"
    }

    onTextChanged: {
        if (hasError)
            clearError()
    }

    background: Rectangle {
        color: Theme.inputBg
        radius: Theme.buttonRadius
        border.color: control.hasError ? Theme.accent : (control.activeFocus ? Theme.accent : Theme.border)
        border.width: (control.activeFocus || control.hasError) ? 1.5 : 1
        Behavior on border.color { ColorAnimation { duration: Theme.motionMs } }
    }

    ToolTip.visible: control.hasError && control.errorText.length > 0 && (control.activeFocus || control.hovered)
    ToolTip.text: control.errorText
    ToolTip.delay: 100
}
