import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: overlay
    anchors.fill: parent
    color: Qt.alpha("#000000", 0.65)
    visible: false
    z: 50

    signal closeRequested()

    MouseArea {
        anchors.fill: parent
        onClicked: overlay.closeRequested()
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 720)
        height: cardCol.implicitHeight + 44
        radius: theme.radius
        color: theme.background
        border.width: 1
        border.color: Qt.alpha(theme.foreground, 0.14)

        MouseArea { anchors.fill: parent }

        ColumnLayout {
            id: cardCol
            anchors.fill: parent
            anchors.margins: 22
            spacing: 14

            RowLayout {
                Layout.fillWidth: true

                Text {
                    text: qsTr("Keyboard Shortcuts")
                    color: theme.foreground
                    font.pixelSize: 17
                    font.weight: Font.Bold
                    Layout.fillWidth: true
                }

                Button {
                    text: qsTr("Close")
                    Material.roundedScale: theme.radius
                    onClicked: overlay.closeRequested()
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 18
                rowSpacing: 8

                Repeater {
                    model: [
                        { key: "Space / N", desc: qsTr("Focus quick-add bar") },
                        { key: "/", desc: qsTr("Search expenses") },
                        { key: "1 / 2 / 3 / 4", desc: qsTr("Day / Week / Month / All view") },
                        { key: "H / L  (← / →)", desc: qsTr("Previous / next day") },
                        { key: "T", desc: qsTr("Jump to today") },
                        { key: "J / K  (↓ / ↑)", desc: qsTr("Select expense") },
                        { key: "E / Enter", desc: qsTr("Edit selected expense") },
                        { key: "Del / Backspace", desc: qsTr("Delete selected expense") },
                        { key: "Ctrl+Z / Ctrl+Shift+Z", desc: qsTr("Undo / Redo") },
                        { key: "Ctrl+E / Ctrl+O", desc: qsTr("Export CSV / Import file") },
                        { key: "Ctrl+, / Ctrl+B", desc: qsTr("Settings (language, currency, budget)") },
                        { key: "? / Q", desc: qsTr("Toggle shortcuts / Quit") }
                    ]
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10

                        Rectangle {
                            implicitWidth: keyLabel.implicitWidth + 12
                            implicitHeight: 24
                            radius: Math.min(4, theme.radius)
                            color: theme.darkerBackground
                            border.width: 1
                            border.color: Qt.alpha(theme.foreground, 0.14)

                            Text {
                                id: keyLabel
                                anchors.centerIn: parent
                                text: modelData.key
                                color: theme.accent
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                font.family: "JetBrainsMono Nerd Font"
                            }
                        }

                        Text {
                            text: modelData.desc
                            color: theme.lightForeground
                            font.pixelSize: 12
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
}
