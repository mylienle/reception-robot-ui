import QtQuick 2.9
import QtQuick.Controls 2.2

// A question with buttons, or a text to fill in.
Popup {
    id: control
    Theme { id: theme }

    property string message: ""
    property string error: ""
    property bool withInput: false
    property bool secret: false
    // [{ text, danger, run }]; run() returns false to keep the dialog open.
    property var buttons: []
    property alias input: field.text

    function ask(question, answers) {
        withInput = false
        secret = false
        show(question, answers)
    }

    function askText(question, value, answers) {
        secret = false
        askInput(question, value, answers)
    }

    function askPassword(question, answers) {
        secret = true
        askInput(question, "", answers)
    }

    function askInput(question, value, answers) {
        withInput = true
        app.allowInputMethod(field, !secret)
        field.text = value
        show(question, answers)
    }

    // Closing first would let the next question of run() be closed as well.
    function choose(run) {
        app.finishTyping()
        if (run === undefined || run() !== false)
            close()
    }

    function show(question, answers) {
        message = question
        error = ""
        buttons = answers
        open()
    }

    x: parent ? (parent.width - width) / 2 : 0
    y: parent ? Math.max(20, (parent.height - height) / (withInput ? 4 : 2)) : 0
    width: 440
    padding: 22
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    background: Rectangle { radius: 16; color: theme.surface }

    // Only an open popup can take the keyboard.
    onOpened: if (withInput) field.forceActiveFocus()
    onClosed: if (secret) field.text = ""

    contentItem: Column {
        spacing: 16
        Text {
            width: parent.width
            text: control.message
            color: theme.textPrimary
            font.family: "Open Sans"
            font.pixelSize: 16
            wrapMode: Text.WordWrap
        }
        StyledTextField {
            id: field
            visible: control.withInput
            width: parent.width
            echoMode: control.secret ? TextInput.Password : TextInput.Normal
            passwordCharacter: "*" // Open Sans has no bullet for it
            onTextChanged: control.error = ""
            onAccepted: if (control.secret) control.choose(control.buttons[control.buttons.length - 1].run)
        }
        Text {
            visible: text.length > 0
            width: parent.width
            text: control.error
            color: theme.danger
            font.family: "Open Sans"
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
        Row {
            anchors.right: parent.right
            spacing: 8
            Repeater {
                // Not the buttons themselves: Qt 5.9 drops the functions of a model.
                model: control.buttons.length
                SmallButton {
                    readonly property var button: control.buttons[index] || ({})
                    text: button.text || ""
                    active: button.run !== undefined
                    tint: button.danger === true ? theme.dangerAccent : theme.accent
                    onClicked: control.choose(button.run)
                }
            }
        }
    }
}
