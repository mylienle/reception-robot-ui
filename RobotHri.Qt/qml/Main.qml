import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3

ApplicationWindow {
    id: window
    visible: true
    width: 1280
    height: 720
    minimumWidth: 960
    minimumHeight: 600
    title: "Robot HRI"
    color: theme.pageBackground
    font.family: "Open Sans"

    FontLoader { source: "qrc:/assets/OpenSans-Regular.ttf" }
    FontLoader { source: "qrc:/assets/OpenSans-Semibold.ttf" }
    Theme { id: theme }

    property int languageRevision: app.languageRevision
    property bool railExpanded: false
    readonly property var pageIds: ["main", "qna", "navigation", "lab", "delivery", "setup"]

    function text(key) {
        languageRevision
        return app.t(key)
    }

    function go(page) {
        app.navigate(page)
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: window.railExpanded ? 200 : 72
            color: theme.primary
            radius: 0

            Rectangle { anchors.fill: parent; color: theme.primary; z: -1 }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 0
                spacing: 0

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 72
                    Image { source: "qrc:/assets/icon_menu.svg"; width: 28; height: 20; anchors.verticalCenter: parent.verticalCenter; x: window.railExpanded ? 16 : (parent.width - width) / 2; fillMode: Image.PreserveAspectFit; smooth: true }
                    Text { visible: window.railExpanded; text: "Menu"; color: theme.textOnPrimary; font.family: "Open Sans"; font.pixelSize: 22; font.bold: true; anchors.verticalCenter: parent.verticalCenter; x: 58 }
                    MouseArea { anchors.fill: parent; onClicked: window.railExpanded = !window.railExpanded }
                }
                NavButton { pageId: "setup"; text: "Setup"; iconSource: "qrc:/assets/icon_settings.svg"; expanded: window.railExpanded }
                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: theme.overlayStrong; Layout.leftMargin: 8; Layout.rightMargin: 8 }
                NavButton { pageId: "main"; text: "Main"; iconSource: "qrc:/assets/icon_home.svg"; expanded: window.railExpanded }
                NavButton { pageId: "qna"; text: "Q&A"; iconSource: "qrc:/assets/icon_qna.svg"; expanded: window.railExpanded }
                NavButton { pageId: "navigation"; text: "Navigation"; iconSource: "qrc:/assets/icon_navigation.svg"; expanded: window.railExpanded }
                NavButton { pageId: "lab"; text: "Lab"; iconSource: "qrc:/assets/icon_lab.svg"; expanded: window.railExpanded }
                NavButton { pageId: "delivery"; text: "Delivery"; iconSource: "qrc:/assets/icon_delivery.svg"; expanded: window.railExpanded }
                Item { Layout.fillHeight: true }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: Math.max(0, window.pageIds.indexOf(app.page))

            Item {
                id: mainPage
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.topMargin: 8
                    anchors.rightMargin: 12
                    anchors.bottomMargin: 12
                    spacing: 8

                    HeaderBar { title: window.text("main_title"); Layout.fillWidth: true }
                    Card {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 132
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 18
                            spacing: 18
                            Image { source: "qrc:/assets/robot_reception.png"; Layout.preferredWidth: 96; Layout.preferredHeight: 96; fillMode: Image.PreserveAspectFit }
                            Text { text: app.welcomeText; Layout.fillWidth: true; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 20; color: theme.textBody }
                            Image { source: "qrc:/assets/logo_fablab.png"; Layout.preferredWidth: 76; Layout.preferredHeight: 76; fillMode: Image.PreserveAspectFit }
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        columns: 2
                        columnSpacing: 8
                        rowSpacing: 8

                        Repeater {
                            model: [
                                ["qna", "main_qna", "qrc:/assets/icon_mic.png"],
                                ["navigation", "main_navigation", "qrc:/assets/icon_nav.png"],
                                ["lab", "main_lab", "qrc:/assets/icon_nav.png"],
                                ["delivery", "main_delivery", "qrc:/assets/icon_delivery_dark.svg"]
                            ]
                            ActionCard {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                label: window.text(modelData[1])
                                iconSource: modelData[2]
                                iconSize: 64
                                onClicked: window.go(modelData[0])
                            }
                        }
                    }
                }
            }

            Item {
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.topMargin: 8
                    anchors.rightMargin: 12
                    anchors.bottomMargin: 10
                    spacing: 0
                    HeaderBar { title: window.text("qna_title"); Layout.fillWidth: true }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Column {
                            anchors.top: parent.top
                            anchors.topMargin: 18
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 18

                            Card {
                                width: 220
                                height: 220
                                anchors.horizontalCenter: parent.horizontalCenter
                                Image {
                                    source: "qrc:/assets/robot_reception.png"
                                    width: 120
                                    height: 120
                                    anchors.centerIn: parent
                                    fillMode: Image.PreserveAspectFit
                                }
                            }

                            Rectangle {
                                width: Math.min(620, window.width - 160)
                                height: promptText.implicitHeight + 28
                                anchors.horizontalCenter: parent.horizontalCenter
                                radius: 20
                                color: theme.border
                                Text {
                                    id: promptText
                                    anchors.centerIn: parent
                                    width: parent.width - 40
                                    text: qnaVm.prompt
                                    color: theme.primary
                                    font.pixelSize: 18
                                    horizontalAlignment: Text.AlignHCenter
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: 84
                        Layout.preferredHeight: 84
                        Layout.alignment: Qt.AlignHCenter
                        radius: 42
                        color: qnaVm.listening ? theme.danger : theme.primary
                        Image { source: "qrc:/assets/icon_mic.png"; width: 46; height: 46; anchors.centerIn: parent; fillMode: Image.PreserveAspectFit }
                        MouseArea { anchors.fill: parent; onClicked: qnaVm.toggleListening() }
                    }

                    Row {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 12
                        Layout.bottomMargin: 14
                        spacing: 16
                        Text { text: "\uE15D"; font.family: "Segoe Fluent Icons"; font.pixelSize: 18; color: theme.primary }
                        Text { text: "AIko is ready"; font.pixelSize: 16; color: theme.textMuted }
                    }
                }
            }

            Item {
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.topMargin: 8
                    anchors.rightMargin: 12
                    anchors.bottomMargin: 10
                    spacing: 14
                    HeaderBar { title: window.text("nav_title"); Layout.fillWidth: true }
                    Card {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 68
                        Text { anchors.centerIn: parent; text: navigationVm.message; font.pixelSize: 20; color: theme.textBody }
                    }
                    GridLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 220
                        columns: 3
                        columnSpacing: 12
                        rowSpacing: 12
                        Repeater {
                            model: navigationVm.rooms
                            RoomButton {
                                text: window.text(modelData.translationKey)
                                active: navigationVm.activeRoomKey === modelData.key
                                enabled: !navigationVm.navigating
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                onClicked: navigationVm.selectRoom(modelData.key)
                            }
                        }
                    }
                    Card {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        Image {
                            id: robotMap
                            anchors.fill: parent
                            anchors.margins: 10
                            source: "image://robotmap/b1"
                            fillMode: Image.PreserveAspectFit
                            Rectangle {
                                width: 18
                                height: 18
                                radius: 9
                                color: theme.dangerAccent
                                border.color: theme.surface
                                border.width: 2
                                x: robotMap.sourceSize.width > 0 ? (robotMap.width - robotMap.paintedWidth) / 2 + app.robotMapX * robotMap.paintedWidth / Math.max(1, app.mapPixelWidth) - width / 2 : 0
                                y: robotMap.sourceSize.height > 0 ? (robotMap.height - robotMap.paintedHeight) / 2 + app.robotMapY * robotMap.paintedHeight / Math.max(1, app.mapPixelHeight) - height / 2 : 0
                            }
                        }
                    }
                }
                NavigationProgressPopup {
                    visible: navigationVm.navigating
                    message: navigationVm.message
                    onCancelled: navigationVm.cancel()
                }
            }

            Item {
                id: labPage
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.topMargin: 8
                    anchors.rightMargin: 12
                    anchors.bottomMargin: 12
                    spacing: 12
                    HeaderBar { title: window.text("lab_title"); Layout.fillWidth: true }
                    Rectangle {
                        visible: !labVm.showingDetail
                        Layout.fillWidth: true
                        Layout.preferredHeight: labPrompt.implicitHeight + 28
                        radius: 20
                        color: theme.border
                        Text { id: labPrompt; anchors.centerIn: parent; width: parent.width - 40; text: window.text("lab_prompt"); wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter; color: theme.primary; font.pixelSize: 16 }
                    }
                    ListView {
                        visible: !labVm.showingDetail
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 14
                        model: labVm.devices
                        delegate: Item {
                            width: ListView.view.width
                            height: 108
                            Card { anchors.fill: parent }
                            RowLayout {
                                anchors.fill: parent
                                spacing: 0
                                Image { source: "qrc:/assets/" + modelData.image; Layout.preferredWidth: 130; Layout.fillHeight: true; fillMode: Image.PreserveAspectCrop }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.leftMargin: 16
                                    Layout.rightMargin: 16
                                    spacing: 4
                                    Text { text: window.text(modelData.titleKey); Layout.fillWidth: true; wrapMode: Text.WordWrap; font.pixelSize: 16; font.bold: true; color: theme.primary }
                                    Text { text: modelData.subtitle; Layout.fillWidth: true; font.pixelSize: 12; color: theme.textMuted }
                                }
                            }
                            MouseArea { anchors.fill: parent; onClicked: labVm.selectDevice(modelData.key) }
                        }
                    }
                    Item {
                        visible: labVm.showingDetail
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Item {
                            anchors.fill: parent
                            Card {
                                id: labImageCard
                                width: parent.width * 0.4 - 8
                                anchors.left: parent.left
                                anchors.top: parent.top
                                anchors.bottom: parent.bottom
                                Image { anchors.fill: parent; anchors.margins: 12; source: labVm.showingDetail ? "qrc:/assets/" + labVm.selectedDevice.image : ""; fillMode: Image.PreserveAspectFit }
                            }
                            ColumnLayout {
                                anchors.left: labImageCard.right
                                anchors.leftMargin: 16
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.bottom: parent.bottom
                                spacing: 12
                                Text { text: labVm.showingDetail ? window.text(labVm.selectedDevice.titleKey) : ""; Layout.fillWidth: true; color: theme.primary; font.pixelSize: 22; font.bold: true; wrapMode: Text.WordWrap }
                                Card {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Flickable {
                                        anchors.fill: parent
                                        anchors.margins: 16
                                        clip: true
                                        contentWidth: width
                                        contentHeight: detailDescription.implicitHeight
                                        Text { id: detailDescription; width: parent.width; text: labVm.showingDetail ? window.text(labVm.selectedDevice.descriptionKey) : ""; color: theme.textBody; font.pixelSize: 14; lineHeight: 1.5; wrapMode: Text.WordWrap }
                                    }
                                }
                                Item {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 52
                                    PrimaryButton {
                                        width: (parent.width - 12) / 2
                                        height: parent.height
                                        anchors.left: parent.left
                                        text: window.text("lab_read_aloud")
                                        onClicked: labVm.speak(detailDescription.text)
                                    }
                                    Item {
                                        width: (parent.width - 12) / 2
                                        height: parent.height
                                        anchors.right: parent.right
                                        Rectangle { anchors.fill: parent; radius: 18; color: backMouse.pressed ? theme.surfaceHover : "transparent"; border.width: 1; border.color: theme.primary }
                                        Text { anchors.fill: parent; text: window.text("lab_back"); color: theme.primary; font.family: "Open Sans"; font.pixelSize: 16; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                        MouseArea { id: backMouse; anchors.fill: parent; onClicked: labVm.clearSelection() }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Item {
                id: deliveryPage
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.topMargin: 10
                    anchors.rightMargin: 14
                    anchors.bottomMargin: 14
                    spacing: 12
                    HeaderBar { title: window.text("deli_title"); Layout.fillWidth: true }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 58
                        radius: 20
                        color: theme.border
                        Text { anchors.centerIn: parent; text: deliveryVm.message; color: theme.primary; font.pixelSize: 18 }
                    }
                    Card {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 16
                            spacing: 10
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 12
                                Rectangle {
                                    Layout.preferredWidth: 44
                                    Layout.preferredHeight: 44
                                    radius: 22
                                    color: theme.controlTrack
                                    Text { anchors.centerIn: parent; text: "\uD83D\uDCE6"; font.pixelSize: 24 }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text { text: window.text("deli_form_title"); color: theme.primary; font.pixelSize: 18; font.bold: true }
                                    Text { text: window.text("deli_form_subtitle"); color: theme.textMuted; font.pixelSize: 14 }
                                }
                            }
                            Text { text: "Destination"; color: theme.primary; font.pixelSize: 14; font.bold: true }
                            StyledComboBox {
                                id: destination
                                Layout.preferredHeight: 46
                                Layout.fillWidth: true
                                model: navigationVm.rooms
                                displayText: currentIndex < 0 ? window.text("deli_choose_destination") : window.text(navigationVm.rooms[currentIndex].translationKey)
                                delegate: ItemDelegate {
                                    width: parent.width
                                    text: window.text(modelData.translationKey)
                                }
                            }
                            GridLayout {
                                Layout.fillWidth: true
                                columns: 2
                                columnSpacing: 12
                                rowSpacing: 10
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Text { text: window.text("deli_item_label"); color: theme.textMuted; font.pixelSize: 14 }
                                    StyledTextField { id: item; placeholderText: window.text("deli_item_placeholder"); Layout.fillWidth: true }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Text { text: window.text("deli_note_label"); color: theme.textMuted; font.pixelSize: 14 }
                                    StyledTextField { id: note; placeholderText: window.text("deli_note_placeholder"); Layout.fillWidth: true }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Text { text: window.text("deli_sender_label"); color: theme.textMuted; font.pixelSize: 14 }
                                    StyledTextField { id: sender; placeholderText: window.text("deli_sender_placeholder"); Layout.fillWidth: true }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Text { text: window.text("deli_receiver_label"); color: theme.textMuted; font.pixelSize: 14 }
                                    StyledTextField { id: receiver; placeholderText: window.text("deli_receiver_placeholder"); Layout.fillWidth: true }
                                }
                            }
                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: theme.border; Layout.topMargin: 6 }
                            Item { Layout.fillHeight: true }
                            PrimaryButton {
                                text: deliveryVm.delivering ? window.text("deli_received") : window.text("deli_start_delivery")
                                Layout.fillWidth: true
                                onClicked: {
                                    if (deliveryVm.delivering) {
                                        deliveryVm.finish()
                                    } else {
                                        deliveryVm.start(deliveryVm.roomKeyAt(destination.currentIndex), item.text, sender.text, receiver.text, note.text)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Item {
                id: setupPage
                property string section: "route"
                property var sections: [
                    ["basic", "\uE713", "setup_nav_basic"], ["sound", "\uE15D", "setup_nav_sound"],
                    ["voice", "\uE720", "setup_nav_voice"], ["delivery", "\uE7BF", "setup_nav_delivery"],
                    ["route", "\uE707", "setup_nav_route"], ["time", "\uE823", "setup_nav_time"],
                    ["map", "\uE7C3", "setup_nav_map"], ["expression", "\uE706", "setup_nav_expression"],
                    ["system", "\uE946", "setup_nav_system"], ["other", "\uE700", "setup_nav_other"],
                    ["upgrade", "\uE74A", "setup_nav_upgrade"], ["developer", "\uE77B", "setup_nav_developer"]
                ]

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Card {
                        Layout.preferredWidth: 260
                        Layout.fillHeight: true
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 0
                            spacing: 0
                            Text { text: window.text("setup_title"); color: theme.primary; font.pixelSize: 24; font.bold: true; Layout.fillWidth: true; Layout.margins: 16 }
                            Flickable {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                contentWidth: width
                                contentHeight: setupItems.height
                                clip: true
                                Column {
                                    id: setupItems
                                    width: parent.width
                                    Repeater {
                                        model: setupPage.sections
                                        Item {
                                            width: setupItems.width
                                            height: 48
                                            Rectangle { anchors.fill: parent; anchors.margins: 8; color: setupPage.section === modelData[0] ? theme.primary : "transparent"; radius: 8 }
                                            Row {
                                                anchors.verticalCenter: parent.verticalCenter
                                                x: 18
                                                spacing: 10
                                                Text { text: modelData[1]; font.family: "Segoe Fluent Icons"; font.pixelSize: 16; color: setupPage.section === modelData[0] ? theme.textOnPrimary : theme.primary; width: 22; horizontalAlignment: Text.AlignHCenter }
                                                Text { text: window.text(modelData[2]); font.pixelSize: 14; color: setupPage.section === modelData[0] ? theme.textOnPrimary : theme.primary; verticalAlignment: Text.AlignVCenter }
                                            }
                                            MouseArea { anchors.fill: parent; onClicked: setupPage.section = modelData[0] }
                                        }
                                    }
                                }
                            }
                            PrimaryButton {
                                text: window.text("setup_save")
                                Layout.fillWidth: true
                                Layout.margins: 16
                                Layout.preferredHeight: 52
                                onClicked: setupVm.save()
                            }
                            PrimaryButton { text: window.text("setup_exit"); Layout.fillWidth: true; Layout.leftMargin: 16; Layout.rightMargin: 16; Layout.bottomMargin: 16; Layout.preferredHeight: 52; onClicked: window.go("main") }
                        }
                    }

                    Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: theme.border }

                    Card {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Flickable {
                            anchors.fill: parent
                            contentWidth: width
                            // Match MAUI's SetupContentPadding="28,20": the
                            // trailing spacer below is part of the scrollable
                            // content, so the last setting can scroll fully
                            // above the viewport edge.
                            contentHeight: Math.max(height, setupBody.y + setupBody.height)
                            clip: true
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                            Column {
                                id: setupBody
                                x: 28
                                y: 20
                                width: parent.width - 56
                                spacing: 0

                                Item {
                                    visible: setupPage.section === "basic"
                                    width: parent.width
                                    height: visible ? 560 : 0
                                    Column {
                                        anchors.fill: parent
                                        spacing: 18
                                        Text { width: parent.width; text: window.text("setup_basic_title"); horizontalAlignment: Text.AlignHCenter; color: theme.primary; font.family: "Open Sans"; font.pixelSize: 18; font.bold: true }
                                        Row {
                                            width: parent.width
                                            height: 66
                                            spacing: Math.max(8, (width - 450) / 4)
                                            Repeater {
                                                model: [["fast", "\uE945", "setup_basic_mode_fast"], ["multi", "\uE8FD", "setup_basic_mode_multi"], ["direct", "\uE707", "setup_basic_mode_direct"], ["route", "\uE7C3", "setup_basic_mode_route"], ["custom", "\uE713", "setup_basic_mode_custom"]]
                                                Item {
                                                    width: 90; height: 66
                                                    readonly property bool selected: setupVm.basicMode === modelData[0]
                                                    Column {
                                                        anchors.fill: parent; spacing: 4
                                                        Text { width: parent.width; text: modelData[1]; font.family: "Segoe Fluent Icons"; font.pixelSize: 28; color: parent.parent.selected ? theme.primary : theme.textMuted; horizontalAlignment: Text.AlignHCenter }
                                                        Text { width: parent.width; text: window.text(modelData[2]); font.family: "Open Sans"; font.pixelSize: 12; font.bold: parent.parent.selected; color: parent.parent.selected ? theme.primary : theme.textMuted; horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight }
                                                        Rectangle { width: parent.width; height: 2; visible: parent.parent.selected; color: theme.primary }
                                                    }
                                                    MouseArea { anchors.fill: parent; onClicked: setupVm.basicMode = modelData[0] }
                                                }
                                            }
                                        }
                                        Card {
                                            width: parent.width; height: 416
                                            SettingsDropdownRow { width: parent.width; title: window.text("setup_basic_delivery_mode"); description: window.text("setup_basic_delivery_mode_desc"); value: window.text("setup_basic_mode_" + setupVm.basicMode) }
                                            SettingsDropdownRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 76; title: window.text("setup_basic_obstacle_mode"); description: window.text("setup_basic_obstacle_mode_desc"); value: app.language === "vi" ? "Chế độ tránh chướng ngại vật linh hoạt" : "Flexible obstacle avoidance" }
                                            SettingsDropdownRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 152; title: window.text("setup_basic_auto_return"); value: app.language === "vi" ? "Tắt" : "Off" }
                                            SettingsDropdownRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 212; title: window.text("setup_basic_home_point"); description: window.text("setup_basic_home_point_desc"); value: app.language === "vi" ? "Trạm sạc" : "Charging station" }
                                            SettingsDropdownRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 288; title: window.text("setup_basic_charge_point"); description: window.text("setup_basic_charge_point_desc"); value: app.language === "vi" ? "1-Trạm sạc" : "1-Charging station" }
                                        }
                                    }
                                }

                                Item {
                                    visible: setupPage.section === "sound"
                                    width: parent.width
                                    height: visible ? 390 : 0
                                    Card {
                                        anchors.fill: parent
                                        SettingsToggleRow { width: parent.width; title: window.text("setup_sound_toggle"); checked: setupVm.soundOn; onToggled: setupVm.soundOn = checked }
                                        SettingsStepperRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 60; title: window.text("setup_sound_volume"); value: setupVm.speechVolume; onValueChangedByUser: setupVm.speechVolume = value }
                                        SettingsStepperRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 120; title: window.text("setup_sound_music"); value: setupVm.musicVolume; onValueChangedByUser: setupVm.musicVolume = value }
                                        SettingsStepperRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 180; title: window.text("setup_sound_speech"); value: setupVm.speechVolume; onValueChangedByUser: setupVm.speechVolume = value }
                                        SettingsStepperRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 240; title: window.text("setup_sound_obstacle"); value: setupVm.obstacleVolume; onValueChangedByUser: setupVm.obstacleVolume = value }
                                        SettingsDropdownRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 300; title: window.text("setup_sound_choose_music"); value: "Năm Qua Đã Làm Gì.mp3" }
                                    }
                                }

                                Item {
                                    visible: setupPage.section === "time"
                                    width: parent.width
                                    height: visible ? 470 : 0
                                    Column {
                                        anchors.fill: parent; spacing: 16
                                        Text { width: parent.width; text: window.text("setup_time_title"); color: theme.primary; font.pixelSize: 18; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                                        Row {
                                            width: parent.width; height: 42; spacing: 12
                                            Repeater {
                                                model: [["setup_time_tab_charging", theme.primary], ["setup_time_tab_waiting", theme.scheduleWarning], ["setup_time_tab_custom", theme.scheduleSuccess]]
                                                Item {
                                                    width: Math.min(160, (parent.width - 24) / 3); height: 42
                                                    Rectangle { anchors.fill: parent; radius: 20; color: modelData[1]; opacity: setupVm.timeTab === index ? 1 : 0.65 }
                                                    Text { anchors.fill: parent; text: window.text(modelData[0]); color: theme.textOnPrimary; font.family: "Open Sans"; font.bold: true; font.pixelSize: 14; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                                    MouseArea { anchors.fill: parent; onClicked: setupVm.timeTab = index }
                                                }
                                            }
                                        }
                                        Card {
                                            width: parent.width; height: 370
                                            Column {
                                                anchors.fill: parent
                                                Rectangle { width: parent.width; height: 34; color: theme.surfacePressed; Text { anchors.centerIn: parent; text: "#     " + window.text("setup_time_col_time") + "       " + window.text("setup_time_col_name") + "       " + window.text("setup_time_col_type") + "       " + window.text("setup_time_col_route") + "       " + window.text("setup_time_col_status"); color: theme.textMuted; font.pixelSize: 12 } }
                                                Repeater {
                                                    model: [["1", "05:00"], ["2", "23:00"], ["3", "17:00"], ["4", "11:00"]]
                                                    Item {
                                                        width: parent.width; height: 80
                                                        Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }
                                                        Text { anchors.left: parent.left; anchors.leftMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: modelData[0] + "     " + modelData[1] + "     " + (app.language === "vi" ? "Sạc điện" : "Charging") + "     " + (app.language === "vi" ? "Thời gian" : "Time") + "     " + (app.language === "vi" ? "Trạm sạc" : "Charging station"); color: theme.primary; font.pixelSize: 12 }
                                                        Column {
                                                            anchors.right: parent.right
                                                            anchors.rightMargin: 12
                                                            anchors.verticalCenter: parent.verticalCenter
                                                            spacing: 4
                                                            Rectangle { width: 66; height: 22; radius: 4; color: theme.primary; Text { anchors.centerIn: parent; text: window.text("setup_time_edit"); color: theme.textOnPrimary; font.pixelSize: 11 } }
                                                            Rectangle { width: 66; height: 22; radius: 4; color: theme.danger; Text { anchors.centerIn: parent; text: window.text("setup_time_delete"); color: theme.textOnPrimary; font.pixelSize: 11 } }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }

                                Item {
                                    visible: setupPage.section === "delivery"
                                    width: parent.width
                                    height: visible ? 660 : 0
                                    Card {
                                        width: parent.width
                                        height: 660
                                        SettingsSliderRow { width: parent.width; title: window.text("setup_delivery_wait_time"); description: window.text("setup_delivery_wait_time_desc"); value: setupVm.deliveryWaitTime; minimum: 5; maximum: 300; unit: "s"; onValueChangedByUser: setupVm.deliveryWaitTime = value }
                                        SettingsSliderRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 112; title: window.text("setup_delivery_speed"); description: window.text("setup_delivery_speed_desc"); value: setupVm.navigationSpeed; minimum: 0; maximum: 5; unit: "m/s"; decimals: 2; onValueChangedByUser: setupVm.navigationSpeed = value }
                                        SettingsSliderRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 224; title: window.text("setup_delivery_collision_decel"); description: window.text("setup_delivery_collision_decel_desc"); value: setupVm.roughTerrainSpeed; minimum: 0; maximum: 5; unit: "m/s"; decimals: 2; onValueChangedByUser: setupVm.roughTerrainSpeed = value }
                                        SettingsSliderRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 336; title: window.text("setup_delivery_rotation_speed"); description: window.text("setup_delivery_rotation_speed_desc"); value: setupVm.rotationSpeed; minimum: 0; maximum: 1.2; decimals: 1; onValueChangedByUser: setupVm.rotationSpeed = value }
                                        SettingsToggleRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 448; title: window.text("setup_delivery_weight_limit"); checked: setupVm.weightLimitEnabled; onToggled: setupVm.weightLimitEnabled = checked }
                                        SettingsDropdownRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 508; title: window.text("setup_delivery_reverse"); description: window.text("setup_delivery_reverse_desc"); value: app.language === "vi" ? "Lùi chủ động" : "Active reverse" }
                                        SettingsToggleRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 584; title: window.text("setup_delivery_voice_countdown"); description: window.text("setup_delivery_voice_countdown_desc"); checked: setupVm.voiceCountdownEnabled; onToggled: setupVm.voiceCountdownEnabled = checked }
                                    }
                                }

                                Item {
                                    visible: setupPage.section === "map"
                                    width: parent.width
                                    height: visible ? 560 : 0
                                    Column {
                                        anchors.fill: parent; spacing: 14
                                        Text { text: window.text("setup_map_title"); color: theme.primary; font.pixelSize: 18; font.bold: true }
                                        Card {
                                            width: parent.width; height: 82
                                            Text { anchors.left: parent.left; anchors.leftMargin: 16; anchors.top: parent.top; anchors.topMargin: 12; text: "Select Active Map:"; color: theme.primary; font.pixelSize: 14; font.bold: true }
                                            Row {
                                                anchors.left: parent.left
                                                anchors.leftMargin: 16
                                                anchors.bottom: parent.bottom
                                                anchors.bottomMargin: 12
                                                spacing: 24
                                                Text { text: (setupVm.mapB1Selected ? "◉" : "○") + "  Map B1"; color: theme.primary; font.pixelSize: 14; MouseArea { anchors.fill: parent; onClicked: setupVm.mapB1Selected = true } }
                                                Text { text: (!setupVm.mapB1Selected ? "◉" : "○") + "  Map B2"; color: theme.primary; font.pixelSize: 14; MouseArea { anchors.fill: parent; onClicked: setupVm.mapB1Selected = false } }
                                            }
                                        }
                                        Text { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: "X: " + app.robotMapX.toFixed(2) + ", Y: " + app.robotMapY.toFixed(2); color: theme.textBody; font.pixelSize: 14 }
                                        Card { width: parent.width; height: 360; Image { anchors.fill: parent; anchors.margins: 10; source: "image://robotmap/" + (setupVm.mapB1Selected ? "b1" : "b2"); fillMode: Image.PreserveAspectFit } }
                                    }
                                }

                                Item {
                                    visible: setupPage.section === "route"
                                    width: parent.width
                                    height: visible ? 240 : 0
                                    Card {
                                        anchors.fill: parent
                                        SettingsSliderRow { width: parent.width; title: window.text("setup_route_wait_time"); description: window.text("setup_route_wait_time_desc"); value: setupVm.routeWaitTime; minimum: 0; maximum: 300; unit: "s"; onValueChangedByUser: setupVm.routeWaitTime = value }
                                        SettingsSliderRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 112; title: window.text("setup_route_speed"); description: window.text("setup_route_speed_desc"); value: setupVm.navigationSpeed; minimum: 0; maximum: 5; unit: "m/s"; decimals: 2; onValueChangedByUser: setupVm.navigationSpeed = value }
                                    }
                                }

                                Item {
                                    visible: setupPage.section === "system"
                                    width: parent.width
                                    height: visible ? 1080 : 0
                                    Column {
                                        anchors.fill: parent; spacing: 16
                                        Card {
                                            width: parent.width; height: 70
                                            SettingsToggleRow { width: parent.width; title: window.text("setup_sys_password"); checked: setupVm.passwordEnabled; onToggled: setupVm.passwordEnabled = checked }
                                            PrimaryButton { width: 150; height: 40; anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: window.text("setup_sys_change_password") }
                                        }
                                        Card {
                                            width: parent.width; height: 88
                                            Text { anchors.left: parent.left; anchors.leftMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: window.text("setup_sys_positioning") + "\n" + window.text("setup_sys_positioning_desc"); color: theme.primary; font.pixelSize: 14; lineHeight: 1.3 }
                                            PrimaryButton { width: 150; height: 40; anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: window.text("setup_sys_start_positioning") }
                                        }
                                        Text { text: window.text("setup_sys_info_title"); color: theme.primary; font.pixelSize: 18; font.bold: true }
                                        Card {
                                            width: parent.width; height: 240
                                            SettingsInfoRow { width: parent.width; title: window.text("setup_sys_serial_lbl"); value: "2382404203023ML" }
                                            Item {
                                                width: parent.width
                                                height: 48
                                                anchors.top: parent.top
                                                anchors.topMargin: 48
                                                Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }
                                                Text { anchors.left: parent.left; anchors.leftMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: window.text("setup_sys_version_lbl"); color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 14 }
                                                PrimaryButton { width: 120; height: 32; anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: window.text("setup_sys_check_update"); fill: theme.primary }
                                                Text { anchors.right: parent.right; anchors.rightMargin: 148; anchors.verticalCenter: parent.verticalCenter; text: "3.9.4 (260105(058f01)-176)"; color: theme.primary; font.family: "Open Sans"; font.pixelSize: 14; elide: Text.ElideLeft }
                                            }
                                            SettingsInfoRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 96; title: window.text("setup_sys_chassis_ver_lbl"); value: "2.12.19-pi64 / 1.3.85" }
                                            SettingsInfoRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 144; title: window.text("setup_sys_sdk_ver_lbl"); value: "1.1.225" }
                                            SettingsInfoRow { width: parent.width; anchors.top: parent.top; anchors.topMargin: 192; title: window.text("setup_sys_first_act_lbl"); value: window.text("setup_sys_no_data") }
                                        }
                                        Text { text: window.text("setup_sys_network_info"); color: theme.primary; font.pixelSize: 18; font.bold: true }
                                        Card {
                                            width: parent.width; height: 336
                                            Repeater {
                                                model: [["setup_sys_ssid", "—"], ["setup_sys_mac_head", "—"], ["setup_sys_ip_head", "—"], ["setup_sys_mac_wlan", "—"], ["setup_sys_ip_wlan", "—"], ["setup_sys_mac_chassis", "—"], ["setup_sys_imei", "—"]]
                                                SettingsInfoRow { width: parent.width; y: index * 48; title: window.text(modelData[0]); value: modelData[1] }
                                            }
                                        }
                                        Text { text: window.text("setup_sys_factory_reset"); color: theme.primary; font.pixelSize: 18; font.bold: true }
                                        Card {
                                            width: parent.width; height: 78
                                            Text { anchors.left: parent.left; anchors.leftMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: window.text("setup_sys_factory_reset_desc"); color: theme.primary; font.pixelSize: 14 }
                                            PrimaryButton { width: 170; height: 40; anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: window.text("setup_sys_factory_reset_btn"); fill: theme.danger }
                                        }
                                    }
                                }

                                Item {
                                    visible: setupPage.section === "voice" || setupPage.section === "expression" || setupPage.section === "other" || setupPage.section === "upgrade" || setupPage.section === "developer"
                                    width: parent.width
                                    height: visible ? 260 : 0
                                    Column {
                                        anchors.centerIn: parent; spacing: 12
                                        Text { width: parent.width; text: "\uE814"; font.family: "Segoe Fluent Icons"; font.pixelSize: 32; color: theme.primary; horizontalAlignment: Text.AlignHCenter }
                                        Text { width: parent.width; text: window.text("setup_coming_soon"); font.pixelSize: 18; color: theme.textMuted; horizontalAlignment: Text.AlignHCenter }
                                    }
                                }

                                // Bottom part of MAUI's vertical SetupContentPadding.
                                // This must be a child of the Flickable content, not
                                // merely extra contentHeight, otherwise it is clipped
                                // while the final row is scrolling into view.
                                Item { width: parent.width; height: 20 }
                            }
                        }
                    }
                }
            }
        }
    }
}
