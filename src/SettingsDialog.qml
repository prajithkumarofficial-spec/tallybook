import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: dialog
    anchors.fill: parent
    color: Qt.alpha("#000000", 0.65)
    visible: false
    z: 60

    readonly property alias opened: dialog.visible

    property string draftSymbol: "$"
    property int draftDecimals: 2
    property bool draftSunday: false
    property string draftLanguage: "en"

    function openDialog() {
        draftSymbol = backend.currencySymbol
        draftDecimals = backend.currencyDecimals
        draftSunday = backend.weekStartsSunday
        draftLanguage = backend.appLanguage !== "" ? backend.appLanguage
                                                   : (translator.language === "de" ? "de" : "en")
        symbolField.text = backend.currencySymbol
        budgetField.text = backend.monthlyBudgetCents > 0
                ? backend.formatEditableNumber(backend.monthlyBudgetCents)
                : ""
        visible = true
        budgetField.forceActiveFocus()
    }

    function saveAndClose() {
        backend.updateSettings(symbolField.text, draftDecimals, budgetField.text,
                               draftSunday, draftLanguage)
        visible = false
    }

    MouseArea {
        anchors.fill: parent
        onClicked: dialog.visible = false
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 500)
        height: Math.min(parent.height - 48, contentCol.implicitHeight + 44)
        radius: theme.radius
        color: theme.background
        border.width: 1
        border.color: Qt.alpha(theme.foreground, 0.14)
        clip: true

        MouseArea { anchors.fill: parent }

        Flickable {
            anchors.fill: parent
            anchors.margins: 22
            contentWidth: width
            contentHeight: contentCol.implicitHeight
            clip: true

            ColumnLayout {
                id: contentCol
                width: parent.width
                spacing: 16

                Text {
                    text: qsTr("Settings")
                    color: theme.foreground
                    font.pixelSize: 18
                    font.weight: Font.Bold
                }

                // Language selector (inside Settings only)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Text {
                        text: qsTr("Language")
                        color: theme.lightForeground
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Repeater {
                            model: [
                                { code: "en", label: "English" },
                                { code: "de", label: "Deutsch" }
                            ]
                            delegate: Rectangle {
                                id: langOpt
                                required property var modelData
                                readonly property bool active: dialog.draftLanguage === modelData.code
                                Layout.fillWidth: true
                                implicitHeight: 34
                                radius: Math.min(4, theme.radius)
                                color: langOpt.active ? theme.accent : theme.darkerBackground
                                border.width: 1
                                border.color: langOpt.active ? theme.accent : Qt.alpha(theme.foreground, 0.14)

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.label
                                    color: langOpt.active ? theme.accentForeground : theme.foreground
                                    font.pixelSize: 13
                                    font.weight: langOpt.active ? Font.Bold : Font.Medium
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: dialog.draftLanguage = modelData.code
                                }
                            }
                        }
                    }
                }

                // Currency presets
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Text {
                        text: qsTr("Currency")
                        color: theme.lightForeground
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 6

                        Repeater {
                            model: [
                                { sym: "$", dec: 2 },
                                { sym: "€", dec: 2 },
                                { sym: "£", dec: 2 },
                                { sym: "₹", dec: 2 },
                                { sym: "¥", dec: 0 },
                                { sym: "kr", dec: 2 },
                                { sym: "CHF", dec: 2 }
                            ]
                            delegate: Rectangle {
                                id: curPreset
                                required property var modelData
                                readonly property bool active: symbolField.text.trim() === modelData.sym
                                implicitWidth: pLbl.implicitWidth + 16
                                implicitHeight: 28
                                radius: Math.min(4, theme.radius)
                                color: curPreset.active ? Qt.alpha(theme.accent, 0.22) : theme.darkerBackground
                                border.width: 1
                                border.color: curPreset.active ? theme.accent : Qt.alpha(theme.foreground, 0.14)

                                Text {
                                    id: pLbl
                                    anchors.centerIn: parent
                                    text: modelData.sym
                                    color: curPreset.active ? theme.accent : theme.foreground
                                    font.pixelSize: 12
                                    font.weight: Font.DemiBold
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        symbolField.text = modelData.sym
                                        dialog.draftDecimals = modelData.dec
                                    }
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Rectangle {
                            Layout.fillWidth: true
                            height: 36
                            radius: Math.min(4, theme.radius)
                            color: theme.darkerBackground
                            border.width: 1
                            border.color: symbolField.activeFocus ? theme.accent : Qt.alpha(theme.foreground, 0.14)

                            TextInput {
                                id: symbolField
                                anchors.fill: parent
                                anchors.margins: 8
                                verticalAlignment: TextInput.AlignVCenter
                                color: theme.foreground
                                font.pixelSize: 13
                                selectByMouse: true
                                Keys.onReturnPressed: dialog.saveAndClose()
                                Keys.onEnterPressed: dialog.saveAndClose()
                                Keys.onEscapePressed: dialog.visible = false
                            }
                        }

                        Rectangle {
                            implicitWidth: decLbl.implicitWidth + 20
                            height: 36
                            radius: Math.min(4, theme.radius)
                            color: decHov.hovered ? Qt.alpha(theme.foreground, 0.1) : theme.darkerBackground
                            border.width: 1
                            border.color: Qt.alpha(theme.foreground, 0.14)
                            HoverHandler { id: decHov }
                            Text {
                                id: decLbl
                                anchors.centerIn: parent
                                text: dialog.draftDecimals === 0 ? qsTr("0 decimals") : qsTr("2 decimals")
                                color: theme.lightForeground
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: dialog.draftDecimals = (dialog.draftDecimals === 0 ? 2 : 0)
                            }
                        }
                    }
                }

                // Monthly budget
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Text {
                        text: qsTr("Monthly Budget Target (optional)")
                        color: theme.lightForeground
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 38
                        radius: Math.min(4, theme.radius)
                        color: theme.darkerBackground
                        border.width: 1
                        border.color: budgetField.activeFocus ? theme.accent : Qt.alpha(theme.foreground, 0.14)

                        Text {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            verticalAlignment: Text.AlignVCenter
                            text: qsTr("Leave blank or 0 to disable budget gauge")
                            color: theme.darkForeground
                            font.pixelSize: 12
                            elide: Text.ElideRight
                            visible: budgetField.text.length === 0
                        }

                        TextInput {
                            id: budgetField
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            verticalAlignment: TextInput.AlignVCenter
                            color: theme.foreground
                            font.pixelSize: 14
                            font.family: "JetBrainsMono Nerd Font"
                            selectByMouse: true
                            Keys.onReturnPressed: dialog.saveAndClose()
                            Keys.onEnterPressed: dialog.saveAndClose()
                            Keys.onEscapePressed: dialog.visible = false
                        }
                    }
                }

                // Week start preference
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Text {
                        text: qsTr("Week Starts On")
                        color: theme.lightForeground
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                    }

                    Rectangle {
                        implicitWidth: monTxt.implicitWidth + 20
                        height: 32
                        radius: Math.min(4, theme.radius)
                        color: !dialog.draftSunday ? theme.accent : theme.darkerBackground
                        border.width: 1
                        border.color: !dialog.draftSunday ? theme.accent : Qt.alpha(theme.foreground, 0.14)

                        Text {
                            id: monTxt
                            anchors.centerIn: parent
                            text: qsTr("Monday")
                            color: !dialog.draftSunday ? theme.accentForeground : theme.lightForeground
                            font.pixelSize: 12
                            font.weight: !dialog.draftSunday ? Font.Bold : Font.Normal
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: dialog.draftSunday = false
                        }
                    }

                    Rectangle {
                        implicitWidth: sunTxt.implicitWidth + 20
                        height: 32
                        radius: Math.min(4, theme.radius)
                        color: dialog.draftSunday ? theme.accent : theme.darkerBackground
                        border.width: 1
                        border.color: dialog.draftSunday ? theme.accent : Qt.alpha(theme.foreground, 0.14)

                        Text {
                            id: sunTxt
                            anchors.centerIn: parent
                            text: qsTr("Sunday")
                            color: dialog.draftSunday ? theme.accentForeground : theme.lightForeground
                            font.pixelSize: 12
                            font.weight: dialog.draftSunday ? Font.Bold : Font.Normal
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: dialog.draftSunday = true
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Item { Layout.fillWidth: true }

                    Rectangle {
                        implicitWidth: dlgCancelTxt.implicitWidth + 22
                        implicitHeight: 32
                        radius: Math.min(4, theme.radius)
                        color: dlgCancelHov.hovered ? Qt.alpha(theme.foreground, 0.1) : theme.darkerBackground
                        border.width: 1
                        border.color: Qt.alpha(theme.foreground, 0.12)
                        HoverHandler { id: dlgCancelHov }
                        Text { id: dlgCancelTxt; anchors.centerIn: parent; text: qsTr("Cancel"); color: theme.lightForeground; font.pixelSize: 12 }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: dialog.visible = false }
                    }

                    Rectangle {
                        implicitWidth: dlgSaveTxt.implicitWidth + 24
                        implicitHeight: 32
                        radius: Math.min(4, theme.radius)
                        color: dlgSaveHov.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent
                        HoverHandler { id: dlgSaveHov }
                        Text { id: dlgSaveTxt; anchors.centerIn: parent; text: qsTr("Save"); color: theme.accentForeground; font.pixelSize: 12; font.weight: Font.Bold }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: dialog.saveAndClose() }
                    }
                }
            }
        }
    }
}
