import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3
import QtQuick.Window 2.2

Item {
    id: page
    objectName: "speechReviewPage"
    Theme { id: theme }

    readonly property bool vietnamese: app.language === "vi"
    readonly property int languageRevision: app.languageRevision
    readonly property bool hasDraft: qnaVm.speechTranscript.trim().length > 0
    readonly property bool confirmed: qnaVm.speechConfirmedQuestion.length > 0
    readonly property bool hasQnaResult: qnaVm.qnaRequestActive || qnaVm.qnaAnswer.length > 0 || qnaVm.qnaError.length > 0
    property bool synchronizingTranscript: false
    property int recordingSeconds: 0

    // The first drawing of the content takes long on the TX2. The page opens with only a
    // message, the content follows once that message is on the screen.
    readonly property bool current: app.page === "qna"
    property bool contentShown: false
    property bool contentDrawn: false
    property bool messageSeen: false
    property int framesDrawn: 0
    property double openedAt: 0
    onCurrentChanged: {
        if (current && !contentDrawn) {
            contentShown = false
            messageSeen = false
            framesDrawn = 0
            openedAt = Date.now()
            messageTimer.restart()
        }
    }
    function frameDrawn() {
        framesDrawn += 1
        if (framesDrawn < 2)
            return
        framesDrawn = 0
        if (!contentShown) {
            contentShown = true
        } else {
            contentDrawn = true
            console.log("[qna] first page ready after", Date.now() - openedAt, "ms")
        }
    }
    Connections {
        target: page.current && !page.contentDrawn ? page.Window.window : null
        onFrameSwapped: page.frameDrawn()
    }
    // On a fast computer the message would only flash.
    Timer { id: messageTimer; interval: 500; onTriggered: page.messageSeen = true }

    function localized(vi, en) { return vietnamese ? vi : en }
    function synchronizeTranscript() {
        if (transcriptEditor.text === qnaVm.speechTranscript) return
        synchronizingTranscript = true
        transcriptEditor.text = qnaVm.speechTranscript
        synchronizingTranscript = false
    }
    function noteActivity() {
        if (qnaVm.speechReviewActive && !synchronizingTranscript)
            qnaVm.noteSpeechReviewActivity()
    }
    function elapsedText(seconds) {
        var minutes = Math.floor(seconds / 60)
        var remainder = seconds % 60
        return (minutes < 10 ? "0" : "") + minutes + ":"
                + (remainder < 10 ? "0" : "") + remainder
    }

    Component.onCompleted: synchronizeTranscript()
    Connections {
        target: qnaVm
        onSpeechTranscriptChanged: page.synchronizeTranscript()
        onListeningChanged: {
            if (qnaVm.listening) page.recordingSeconds = 0
        }
        onSpeechReviewChanged: {
            if (!qnaVm.speechReviewActive && transcriptEditor.activeFocus)
                page.forceActiveFocus()
        }
        onQnaResultChanged: {
            // New requests/results start at the top; review countdown ticks do not move the page.
            viewport.cancelFlick()
            viewport.contentY = 0
            if (page.hasQnaResult) revealAnswer.restart()
        }
    }
    Timer {
        id: revealAnswer
        interval: 20
        onTriggered: {
            if (!page.hasQnaResult) return
            var top = contentColumn.y + answerPanel.y
            var bottom = top + answerPanel.height
            var maxScroll = Math.max(0, viewport.contentHeight - viewport.height)
            // Scroll only when the answer is actually outside the visible area.
            if (bottom > viewport.contentY + viewport.height)
                viewport.contentY = Math.min(maxScroll, Math.max(0, bottom - viewport.height + 12))
            else if (top < viewport.contentY)
                viewport.contentY = Math.max(0, top - 12)
        }
    }
    Timer {
        interval: 1000
        repeat: true
        running: qnaVm.listening
        onTriggered: page.recordingSeconds += 1
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        anchors.topMargin: 8
        anchors.bottomMargin: 10
        spacing: 0

        HeaderBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 72
            title: {
                page.languageRevision
                return app.t("qna_title")
            }
        }

        Flickable {
            id: viewport
            objectName: "speechReviewViewport"
            visible: page.contentShown
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: Math.max(height, contentColumn.height + 32)
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { }

            Column {
                id: contentColumn
                width: Math.min(820, viewport.width - 32)
                x: (viewport.width - width) / 2
                y: Math.max(16, (viewport.height - height) / 2)
                spacing: 14

                RowLayout {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 14
                    Image {
                        source: "qrc:/assets/robot_reception.png"
                        Layout.preferredWidth: viewport.height < 530 ? 48 : 64
                        Layout.preferredHeight: viewport.height < 530 ? 48 : 64
                        fillMode: Image.PreserveAspectFit
                    }
                    ColumnLayout {
                        spacing: 4
                        Text {
                            text: qnaVm.speechReviewActive
                                ? page.localized("Kiểm tra lời nói", "Review your words")
                                : qnaVm.qnaRequestActive
                                    ? page.localized("Đang tìm câu trả lời", "Finding an answer")
                                    : qnaVm.qnaAnswer.length > 0
                                        ? page.localized("Câu trả lời", "Answer")
                                        : qnaVm.qnaError.length > 0
                                            ? page.localized("Chưa nhận được câu trả lời", "No answer received")
                                            : page.confirmed
                                                ? page.localized("Câu hỏi đã xác nhận", "Question confirmed")
                                                : page.localized("Nói chuyện với AIko", "Talk to AIko")
                            color: theme.primary
                            font.pixelSize: 23
                            font.bold: true
                        }
                        RowLayout {
                            visible: qnaVm.listening
                            spacing: 8
                            Rectangle {
                                width: 9
                                height: 9
                                radius: 5
                                color: theme.dangerAccent
                                SequentialAnimation on opacity {
                                    running: qnaVm.listening
                                    loops: Animation.Infinite
                                    NumberAnimation { from: 1; to: 0.35; duration: 650 }
                                    NumberAnimation { from: 0.35; to: 1; duration: 650 }
                                }
                            }
                            Text {
                                text: page.localized("Đang ghi âm", "Recording") + "  "
                                    + page.elapsedText(page.recordingSeconds)
                                color: theme.danger
                                font.pixelSize: 16
                                font.bold: true
                            }
                        }
                    }
                }

                Text {
                    width: parent.width
                    text: qnaVm.prompt
                    color: qnaVm.qnaError.length > 0 ? theme.danger
                        : qnaVm.qnaAnswer.length > 0 ? theme.scheduleSuccess : theme.textMuted
                    font.pixelSize: 16
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }

                Rectangle {
                    width: parent.width
                    height: page.hasQnaResult
                        ? Math.max(120, Math.min(140, viewport.height * 0.22))
                        : Math.max(180, Math.min(270, viewport.height * 0.39))
                    radius: 16
                    color: theme.surface
                    border.width: qnaVm.speechReviewActive ? 2 : 1
                    border.color: qnaVm.speechReviewActive ? theme.accent : theme.borderSelected

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 12
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                Layout.fillWidth: true
                                text: page.confirmed
                                    ? page.localized("Câu hỏi của bạn", "Your question")
                                    : page.localized("Những gì bạn vừa nói", "What you said")
                                color: theme.primary
                                font.pixelSize: 17
                                font.bold: true
                            }
                            Text {
                                visible: qnaVm.speechReviewActive
                                text: page.localized("Có thể chỉnh sửa", "Editable")
                                color: theme.accent
                                font.pixelSize: 14
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: theme.border
                        }
                        ScrollView {
                            id: transcriptScroll
                            objectName: "speechTranscriptScroll"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            TextArea {
                                id: transcriptEditor
                                objectName: "speechTranscriptEditor"
                                implicitWidth: Math.max(100, transcriptScroll.width - 12)
                                padding: 4
                                font.pixelSize: 24
                                color: theme.textBody
                                textFormat: TextEdit.PlainText
                                wrapMode: TextEdit.Wrap
                                horizontalAlignment: TextEdit.AlignHCenter
                                selectByMouse: true
                                readOnly: !qnaVm.speechReviewActive
                                background: null
                                placeholderText: qnaVm.listening
                                    ? page.localized("Đang thu âm...\nDừng ghi để xem nội dung.",
                                                     "Recording...\nStop to see your words.")
                                    : qnaVm.busy
                                        ? page.localized("Đang nhận dạng lời nói...", "Transcribing your speech...")
                                        : page.localized("Những gì bạn nói sẽ xuất hiện ở đây.",
                                                         "Your words will appear here.")
                                onTextChanged: {
                                    if (!page.synchronizingTranscript && qnaVm.speechReviewActive
                                            && text !== qnaVm.speechTranscript)
                                        qnaVm.setSpeechTranscript(text)
                                }
                                onActiveFocusChanged: {
                                    if (activeFocus) page.noteActivity()
                                }
                                onCursorPositionChanged: {
                                    if (activeFocus) page.noteActivity()
                                }
                                Keys.onPressed: {
                                    page.noteActivity()
                                    event.accepted = false
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    acceptedButtons: Qt.AllButtons
                                    onPressed: {
                                        page.noteActivity()
                                        mouse.accepted = false
                                    }
                                }
                            }
                        }
                    }
                }

                ColumnLayout {
                    visible: qnaVm.speechReviewActive
                    width: parent.width
                    spacing: 8
                    RowLayout {
                        visible: page.hasDraft
                        Layout.alignment: Qt.AlignHCenter
                        spacing: 10
                        Text {
                            text: qnaVm.speechReviewPaused
                                ? page.localized("Đã tạm dừng tự gửi", "Automatic sending paused")
                                : page.localized("Tự gửi câu hỏi sau", "Auto-send in")
                            color: theme.primary
                            font.pixelSize: 17
                        }
                        Rectangle {
                            visible: !qnaVm.speechReviewPaused
                            Layout.preferredWidth: 58
                            Layout.preferredHeight: 32
                            radius: 16
                            color: theme.primarySoft
                            Text {
                                anchors.centerIn: parent
                                text: qnaVm.speechReviewSeconds + "s"
                                color: theme.primary
                                font.pixelSize: 18
                                font.bold: true
                            }
                        }
                    }
                    ProgressBar {
                        id: reviewCountdownBar
                        visible: page.hasDraft && !qnaVm.speechReviewPaused
                        Layout.fillWidth: true
                        from: 0
                        to: 10
                        value: qnaVm.speechReviewSeconds
                        implicitHeight: 6
                        background: Rectangle {
                            implicitHeight: 6
                            color: theme.border
                            radius: 3
                        }
                        contentItem: Item {
                            implicitHeight: 6
                            Rectangle {
                                width: parent.width * reviewCountdownBar.visualPosition
                                height: parent.height
                                color: theme.accent
                                radius: 3
                            }
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: !page.hasDraft
                            ? page.localized("Nhập câu hỏi để bắt đầu đếm thời gian.",
                                             "Enter a question to start the countdown.")
                            : qnaVm.speechReviewPaused
                                ? page.localized("Bạn có thể sửa nội dung rồi nhấn Tiếp tục hoặc Gửi ngay.",
                                                 "Edit your words, then press Resume or Send now.")
                                : page.localized("Chạm hoặc sửa nội dung để bắt đầu lại 10 giây kiểm tra.",
                                                 "Tap or edit the text to restart the 10-second review.")
                        color: theme.textMuted
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                }

                Flow {
                    visible: qnaVm.speechReviewActive
                    width: parent.width
                    spacing: 10
                    layoutDirection: Qt.LeftToRight
                    Button {
                        id: confirmReviewButton
                        objectName: "speechConfirmButton"
                        text: page.localized("Gửi ngay", "Send now")
                        width: Math.max(140, (contentColumn.width - 30) / 4)
                        height: 46
                        enabled: page.hasDraft
                        background: Rectangle {
                            radius: 10
                            color: confirmReviewButton.enabled
                                ? (confirmReviewButton.down ? Qt.darker(theme.primary, 1.12) : theme.primary)
                                : theme.buttonDisabled
                        }
                        contentItem: Text {
                            text: confirmReviewButton.text
                            color: theme.textOnPrimary
                            font.pixelSize: 16
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: qnaVm.confirmSpeechReview()
                    }
                    Button {
                        id: pauseReviewButton
                        objectName: "speechPauseButton"
                        text: qnaVm.speechReviewPaused
                            ? page.localized("Tiếp tục", "Resume")
                            : page.localized("Tạm dừng", "Pause")
                        width: Math.max(120, (contentColumn.width - 30) / 4)
                        height: 46
                        enabled: page.hasDraft
                        background: Rectangle {
                            radius: 10
                            color: pauseReviewButton.down ? theme.surfacePressed : theme.surface
                            border.color: theme.borderSelected
                        }
                        contentItem: Text {
                            text: pauseReviewButton.text
                            color: pauseReviewButton.enabled ? theme.primary : theme.textMuted
                            font.pixelSize: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: qnaVm.setSpeechReviewPaused(!qnaVm.speechReviewPaused)
                    }
                    Button {
                        id: rerecordReviewButton
                        objectName: "speechRerecordButton"
                        text: page.localized("Thu lại", "Record again")
                        width: Math.max(120, (contentColumn.width - 30) / 4)
                        height: 46
                        background: Rectangle {
                            radius: 10
                            color: rerecordReviewButton.down ? theme.borderSelected : theme.primarySoft
                        }
                        contentItem: Text {
                            text: rerecordReviewButton.text
                            color: theme.primary
                            font.pixelSize: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: qnaVm.rerecordSpeech()
                    }
                    Button {
                        id: cancelReviewButton
                        objectName: "speechCancelReviewButton"
                        text: page.localized("Hủy", "Cancel")
                        width: Math.max(100, (contentColumn.width - 30) / 4)
                        height: 46
                        background: Rectangle {
                            radius: 10
                            color: cancelReviewButton.down ? theme.surfacePressed : theme.surface
                            border.color: theme.borderSelected
                        }
                        contentItem: Text {
                            text: cancelReviewButton.text
                            color: theme.danger
                            font.pixelSize: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: qnaVm.cancelSpeechReview()
                    }
                }

                Rectangle {
                    id: answerPanel
                    objectName: "qnaAnswerPanel"
                    visible: page.hasQnaResult
                    width: parent.width
                    height: qnaVm.qnaRequestActive ? 190 : Math.max(170, Math.min(220, viewport.height * 0.32))
                    radius: 16
                    color: theme.surface
                    border.width: 1
                    border.color: qnaVm.qnaError.length > 0 ? theme.dangerAccent : theme.borderSelected
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 10
                        Text {
                            Layout.fillWidth: true
                            text: qnaVm.qnaRequestActive
                                ? page.localized("Đang xử lý câu hỏi", "Processing your question")
                                : qnaVm.qnaError.length > 0
                                    ? page.localized("Chưa có câu trả lời", "Answer unavailable")
                                    : page.localized("Câu trả lời từ AIko", "AIko's answer")
                            color: theme.primary
                            font.pixelSize: 18
                            font.bold: true
                        }
                        RowLayout {
                            visible: qnaVm.qnaRequestActive
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            spacing: 14
                            BusyIndicator {
                                Layout.preferredWidth: 44
                                Layout.preferredHeight: 44
                                running: qnaVm.qnaRequestActive
                            }
                            Text {
                                Layout.fillWidth: true
                                text: page.localized("Đang tìm thông tin và tạo câu trả lời...", "Finding information and preparing your answer...")
                                color: theme.textMuted
                                font.pixelSize: 17
                                wrapMode: Text.WordWrap
                            }
                        }
                        ScrollView {
                            id: answerScroll
                            objectName: "qnaAnswerScroll"
                            visible: !qnaVm.qnaRequestActive
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            TextArea {
                                objectName: "qnaAnswerText"
                                implicitWidth: Math.max(100, answerScroll.width - 12)
                                padding: 2
                                text: qnaVm.qnaError.length > 0 ? qnaVm.qnaError : qnaVm.qnaAnswer
                                font.pixelSize: 20
                                color: qnaVm.qnaError.length > 0 ? theme.danger : theme.textBody
                                textFormat: TextEdit.PlainText
                                wrapMode: TextEdit.Wrap
                                readOnly: true
                                selectByMouse: true
                                background: null
                            }
                        }
                        Button {
                            objectName: "qnaCancelRequestButton"
                            visible: qnaVm.qnaRequestActive
                            Layout.alignment: Qt.AlignRight
                            text: page.localized("Hủy yêu cầu", "Cancel request")
                            onClicked: qnaVm.cancelQnaRequest()
                        }
                        Button {
                            objectName: "qnaRetryButton"
                            visible: !qnaVm.qnaRequestActive && qnaVm.qnaError.length > 0
                            enabled: !qnaVm.busy
                            Layout.alignment: Qt.AlignRight
                            text: page.localized("Gửi lại câu hỏi", "Retry question")
                            onClicked: qnaVm.retryQnaRequest()
                        }
                    }
                }

                ColumnLayout {
                    visible: !qnaVm.speechReviewActive && !qnaVm.qnaRequestActive
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 8
                    Rectangle {
                        Layout.preferredWidth: 84
                        Layout.preferredHeight: 84
                        Layout.alignment: Qt.AlignHCenter
                        radius: 42
                        color: qnaVm.listening ? theme.danger : theme.accent
                        Image {
                            visible: !qnaVm.busy || qnaVm.listening
                            source: "qrc:/assets/icon_mic.png"
                            width: 44
                            height: 44
                            anchors.centerIn: parent
                            fillMode: Image.PreserveAspectFit
                        }
                        BusyIndicator {
                            anchors.centerIn: parent
                            width: 44
                            height: 44
                            running: qnaVm.busy && !qnaVm.listening
                            visible: running
                        }
                        MouseArea {
                            anchors.fill: parent
                            enabled: !qnaVm.busy || qnaVm.listening
                            onClicked: {
                                if (!qnaVm.listening && page.confirmed)
                                    qnaVm.rerecordSpeech()
                                else
                                    qnaVm.toggleListening()
                            }
                        }
                    }
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: qnaVm.listening
                            ? page.localized("Dừng và kiểm tra", "Stop and review")
                            : qnaVm.busy
                                ? page.localized("Đang xử lý...", "Processing...")
                                : page.confirmed
                                    ? page.localized("Thu câu hỏi mới", "Record a new question")
                                    : page.localized("Nhấn để ghi âm", "Tap to record")
                        color: theme.primary
                        font.pixelSize: 16
                    }
                    Button {
                        visible: qnaVm.speechCancellable
                        Layout.alignment: Qt.AlignHCenter
                        text: page.localized("Hủy", "Cancel")
                        onClicked: qnaVm.cancelSpeech()
                    }
                }
            }
        }
    }

    MouseArea {
        id: loadingMessage
        objectName: "qnaLoadingMessage"
        anchors.fill: parent
        anchors.topMargin: 80
        visible: !page.contentDrawn || !page.messageSeen
        Rectangle {
            anchors.centerIn: parent
            width: loadingRow.width + 56
            height: 88
            radius: 12
            color: theme.surface
            border.color: theme.borderSelected
            Row {
                id: loadingRow
                anchors.centerIn: parent
                spacing: 16
                BusyIndicator {
                    width: 44
                    height: 44
                    running: loadingMessage.visible && page.current
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: page.localized("Đang tải, vui lòng chờ...", "Loading, please wait...")
                    color: theme.primary
                    font.pixelSize: 18
                }
            }
        }
    }
}
