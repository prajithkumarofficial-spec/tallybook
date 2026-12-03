import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: rail
    required property var colorResolver

    readonly property color panelBg: theme.darkBackground
    readonly property color panelBorder: Qt.alpha(theme.foreground, 0.08)

    Flickable {
        id: railScroll
        anchors.fill: parent
        contentWidth: width
        contentHeight: Math.max(height, railCol.implicitHeight)
        clip: true
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: railCol
            width: railScroll.width
            height: railScroll.contentHeight
            spacing: 10

    // 1. 7-Day Week Velocity Chart
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: weekChartCol.implicitHeight + 20
        radius: theme.radius
        color: rail.panelBg
        border.width: 1
        border.color: rail.panelBorder

        ColumnLayout {
            id: weekChartCol
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            RowLayout {
                Layout.fillWidth: true

                Text {
                    text: qsTr("Weekly Rhythm")
                    color: theme.foreground
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                Text {
                    text: {
                        void(translator.language)
                        return backend.weekRangeLabel
                    }
                    color: theme.darkForeground
                    font.pixelSize: 11
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 62
                spacing: 6

                Repeater {
                    model: backend.weekDailySeries
                    delegate: Item {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        readonly property bool isSel: modelData.isSelected
                        readonly property bool isTod: modelData.isToday
                        readonly property real ratio: modelData.ratio

                        HoverHandler { id: barHover }

                        ToolTip.visible: barHover.hovered
                        ToolTip.delay: 120
                        ToolTip.text: {
                            void(translator.language)
                            return modelData.dateIso + " · " + backend.formatAmount(modelData.cents)
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: backend.selectDate(modelData.dateIso)
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 4

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true

                                Rectangle {
                                    id: barFill
                                    anchors.bottom: parent.bottom
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: Math.max(14, parent.width * 0.62)
                                    height: modelData.cents > 0 ? Math.max(8, (parent.height - 6) * ratio) : 3
                                    radius: Math.min(4, theme.radius)
                                    color: isSel ? theme.accent
                                                 : (modelData.cents > 0 ? Qt.alpha(theme.accent, barHover.hovered ? 0.85 : 0.48)
                                                                        : Qt.alpha(theme.foreground, 0.1))

                                    Behavior on height { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
                                    Behavior on color { ColorAnimation { duration: 120 } }
                                }
                            }

                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: {
                                    void(translator.language)
                                    return modelData.dayShort
                                }
                                color: isSel ? theme.accent : (isTod ? theme.foreground : theme.darkForeground)
                                font.pixelSize: 11
                                font.weight: isSel || isTod ? Font.Bold : Font.Normal
                            }
                        }
                    }
                }
            }
        }
    }

    // 2. Monthly Heatmap Calendar
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: monthGridCol.implicitHeight + 20
        radius: theme.radius
        color: rail.panelBg
        border.width: 1
        border.color: rail.panelBorder

        ColumnLayout {
            id: monthGridCol
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6

            RowLayout {
                Layout.fillWidth: true

                Text {
                    text: qsTr("Spending Heatmap")
                    color: theme.foreground
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                Text {
                    text: {
                        void(translator.language)
                        return backend.monthLabel
                    }
                    color: theme.darkForeground
                    font.pixelSize: 11
                }
            }

            // Weekday header row aligned to weekDailySeries order
            RowLayout {
                Layout.fillWidth: true
                spacing: 3

                Repeater {
                    model: backend.weekDailySeries
                    delegate: Text {
                        required property var modelData
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: {
                            void(translator.language)
                            return modelData.dayShort.slice(0, 2)
                        }
                        color: theme.darkForeground
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 7
                rowSpacing: 3
                columnSpacing: 3

                Repeater {
                    model: backend.monthCalendarCells
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 20
                        radius: Math.min(4, theme.radius)

                        readonly property bool inM: modelData.inMonth
                        readonly property bool isSel: modelData.isSelected
                        readonly property bool isTod: modelData.isToday
                        readonly property real inten: modelData.intensity

                        color: !inM ? "transparent"
                                    : (modelData.cents > 0 ? Qt.alpha(theme.accent, 0.14 + inten * 0.66)
                                                           : Qt.alpha(theme.foreground, 0.04))
                        border.width: isSel ? 1.5 : (isTod ? 1 : 0)
                        border.color: isSel ? theme.foreground : (isTod ? theme.accent : "transparent")
                        opacity: inM ? 1.0 : 0.25

                        HoverHandler { id: cellHover }

                        ToolTip.visible: cellHover.hovered && inM
                        ToolTip.delay: 120
                        ToolTip.text: {
                            void(translator.language)
                            if (modelData.cents > 0)
                                return modelData.dateIso + " · " + backend.formatAmount(modelData.cents)
                            return modelData.dateIso + " · " + qsTr("No expenses")
                        }

                        Text {
                            anchors.centerIn: parent
                            text: modelData.day
                            color: inten > 0.55 && inM ? theme.accentForeground
                                                       : (isSel ? theme.foreground : theme.lightForeground)
                            font.pixelSize: 11
                            font.weight: isSel || isTod ? Font.Bold : Font.Normal
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: inM
                            cursorShape: inM ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: backend.selectDate(modelData.dateIso)
                        }
                    }
                }
            }
        }
    }

    // 3. Category Breakdown
    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        implicitHeight: catCol.implicitHeight + 24
        radius: theme.radius
        color: rail.panelBg
        border.width: 1
        border.color: rail.panelBorder
        clip: true

        ColumnLayout {
            id: catCol
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            spacing: 7

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: qsTr("Categories")
                    color: theme.foreground
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                // Breakdown period toggle
                RowLayout {
                    spacing: 2
                    Repeater {
                        model: [
                            { id: "day", label: qsTr("Day") },
                            { id: "week", label: qsTr("Week") },
                            { id: "month", label: qsTr("Month") }
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            readonly property bool active: backend.breakdownScope === modelData.id
                            implicitWidth: bTxt.implicitWidth + 12
                            implicitHeight: 22
                            radius: Math.min(4, theme.radius)
                            color: active ? Qt.alpha(theme.accent, 0.2) : "transparent"
                            border.width: active ? 1 : 0
                            border.color: Qt.alpha(theme.accent, 0.45)

                            Text {
                                id: bTxt
                                anchors.centerIn: parent
                                text: modelData.label
                                color: active ? theme.accent : theme.darkForeground
                                font.pixelSize: 11
                                font.weight: active ? Font.DemiBold : Font.Normal
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: backend.breakdownScope = modelData.id
                            }
                        }
                    }
                }
            }

            // Segmented proportion ribbon
            Rectangle {
                Layout.fillWidth: true
                height: 8
                radius: Math.min(4, theme.radius)
                color: Qt.alpha(theme.foreground, 0.06)
                clip: true

                RowLayout {
                    anchors.fill: parent
                    spacing: 2

                    Repeater {
                        model: backend.categoryBreakdown
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillHeight: true
                            Layout.fillWidth: true
                            Layout.preferredWidth: Math.max(4, Math.round(modelData.share * 1000))
                            color: rail.colorResolver(modelData.colorKey)
                        }
                    }
                }
            }

            Text {
                visible: backend.categoryBreakdown.length === 0
                text: qsTr("No expenses in this period yet.")
                color: theme.darkForeground
                font.pixelSize: 12
                Layout.topMargin: 4
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 5
                visible: backend.categoryBreakdown.length > 0

                Repeater {
                    model: backend.categoryBreakdown
                    delegate: ColumnLayout {
                        id: catBreakRow
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3
                        readonly property color c: rail.colorResolver(modelData.colorKey)

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Rectangle {
                                width: 8
                                height: 8
                                radius: 4
                                color: catBreakRow.c
                            }

                            Text {
                                text: {
                                    void(translator.language)
                                    return modelData.label
                                }
                                color: theme.foreground
                                font.pixelSize: 12
                                font.weight: Font.Medium
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }

                            Text {
                                text: Math.round(modelData.share * 100) + "%"
                                color: theme.darkForeground
                                font.pixelSize: 11
                            }

                            Text {
                                text: {
                                    void(translator.language)
                                    return backend.formatAmount(modelData.cents)
                                }
                                color: theme.foreground
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                font.family: "JetBrainsMono Nerd Font"
                            }
                        }
                    }
                }
            }
        }
    }
        }
    }
}
