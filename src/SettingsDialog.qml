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

    function openDialog() {
        draftSymbol = backend.currencySymbol
        draftDecimals = backend.currencyDecimals
        draftSunday = backend.weekStartsSunday
        symbolField.text = backend.currencySymbol
        budgetField.text = backend.monthlyBudgetCents > 0
                ? (backend.monthlyBudgetCents / 100.0).toFixed(backend.currencyDecimals)
                : ""
        visible = true
        budgetField.forceActiveFocus()
    }

    function saveAndClose() {
        backend.updateSettings(symbolField.text, draftDecimals, budgetField.text, draftSunday)
        visible = false
    }

    MouseArea {
        anchors.fill: parent
        onClicked: dialog.visible = false
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 460)
        height: contentCol.implicitHeight + 44
        radius: theme.radius
        color: theme.background
        border.width: 1
        border.color: Qt.alpha(theme.foreground, 0.14)

        MouseArea { anchors.fill: parent }

        ColumnLayout {
            id: contentCol
            anchors.fill: parent
            anchors.margins: 22
            spacing: 14

            Text {
                text: qsTr("Currency & Budget")
                color: theme.foreground
                font.pixelSize: 17
                font.weight: Font.Bold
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
                            { sym: "₹", dec: 2 },
                            { sym: "€", dec: 2 },
                            { sym: "£", dec: 2 },
                            { sym: "¥", dec: 0 },
                            { sym: "kr", dec: 2 },
                            { sym: "CHF", dec: 2 }
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            readonly property bool active: symbolField.text.trim() === modelData.sym
                            implicitWidth: pLbl.implicitWidth + 16
                            implicitHeight: 28
                            radius: Math.min(4, theme.radius)
                            color: active ? Qt.alpha(theme.accent, 0.22) : theme.darkerBackground
                            border.width: 1
                            border.color: active ? theme.accent : Qt.alpha(theme.foreground, 0.14)

                            Text {
                                id: pLbl
                                anchors.centerIn: parent
                                text: modelData.sym
                                color: active ? theme.accent : theme.foreground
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
                            Keys.onEscapePressed: dialog.visible = false
                        }
                    }

                    Button {
                        text: dialog.draftDecimals === 0 ? qsTr("0 decimals") : qsTr("2 decimals")
                        Material.roundedScale: theme.radius
                        onClicked: dialog.draftDecimals = (dialog.draftDecimals === 0 ? 2 : 0)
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
                        verticalAlignment: Text.AlignVCenter
                        text: qsTr("Leave blank or 0 to disable budget gauge")
                        color: theme.darkForeground
                        font.pixelSize: 12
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

                Button {
                    text: qsTr("Monday")
                    highlighted: !dialog.draftSunday
                    Material.roundedScale: theme.radius
                    Material.accent: theme.accent
                    onClicked: dialog.draftSunday = false
                }

                Button {
                    text: qsTr("Sunday")
                    highlighted: dialog.draftSunday
                    Material.roundedScale: theme.radius
                    Material.accent: theme.accent
                    onClicked: dialog.draftSunday = true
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
