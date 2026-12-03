import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: root
    required property var rowData
    required property int rowIndex
    required property bool selected
    required property bool editing
    required property var colorResolver

    signal selectRequested()
    signal editRequested()
    signal cancelEditRequested()
    signal deleteRequested()

    width: ListView.view ? ListView.view.width : 480
    implicitHeight: column.implicitHeight + 6

    readonly property color catColor: colorResolver(rowData.colorKey)
    readonly property color cardSurface: selected ? Qt.lighter(theme.background, theme.isLight ? 0.96 : 1.15)
                                                  : theme.darkBackground
    readonly property color subtleBorder: selected ? theme.accent : Qt.alpha(theme.foreground, 0.08)

    function commitInlineEdit() {
        if (backend.parseAndUpdateExpense(rowData.id, amountInput.text, noteInput.text,
                                          editCategory, dateInput.text)) {
            root.cancelEditRequested()
        }
    }

    property string editCategory: rowData.category
    onEditingChanged: {
        if (editing) {
            editCategory = rowData.category
            amountInput.text = rowData.editNumber
            noteInput.text = rowData.note
            dateInput.text = rowData.dateIso
            noteInput.forceActiveFocus()
        }
    }

    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        spacing: 6

        // Day section header with exact daily subtotal
        RowLayout {
            visible: rowData.isNewDayGroup
            Layout.fillWidth: true
            Layout.topMargin: rowIndex > 0 ? 8 : 2
            Layout.bottomMargin: 2
            Layout.leftMargin: 4
            Layout.rightMargin: 4
            spacing: 8

            Text {
                text: {
                    void(translator.language)
                    return rowData.dayHeader
                }
                color: theme.lightForeground
                font.pixelSize: 12
                font.weight: Font.DemiBold
                Layout.fillWidth: true
                elide: Text.ElideRight
            }

            Text {
                text: {
                    void(translator.language)
                    return backend.formatAmount(rowData.daySubtotalCents)
                }
                color: theme.darkForeground
                font.pixelSize: 12
                font.weight: Font.Medium
                font.family: "JetBrainsMono Nerd Font"
            }
        }

        // Expense card (display or inline editor)
        Rectangle {
            id: card
            Layout.fillWidth: true
            implicitHeight: root.editing ? editCol.implicitHeight + 20 : 48
            radius: Math.min(8, theme.radius)
            color: hoverHandler.hovered && !root.editing ? Qt.alpha(theme.selection, 0.45) : root.cardSurface
            border.width: root.selected || root.editing ? 1.5 : 1
            border.color: root.editing ? theme.accent : root.subtleBorder

            Behavior on color { ColorAnimation { duration: 100 } }

            HoverHandler { id: hoverHandler }

            MouseArea {
                anchors.fill: parent
                enabled: !root.editing
                acceptedButtons: Qt.LeftButton
                onClicked: root.selectRequested()
                onDoubleClicked: root.editRequested()
            }

            // Standard display mode
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 10
                spacing: 10
                visible: !root.editing

                Rectangle {
                    width: 4
                    height: 24
                    radius: Math.min(2, theme.radius)
                    color: root.catColor
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Text {
                        text: rowData.note
                        color: theme.foreground
                        font.pixelSize: 14
                        font.weight: Font.Medium
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                // Tag badge (or + Tag prompt for untagged rows)
                Rectangle {
                    id: tagBadge
                    readonly property bool hasTag: rowData.category !== ""
                    implicitWidth: catText.implicitWidth + 14
                    implicitHeight: 22
                    radius: Math.min(4, theme.radius)
                    color: tagBadge.hasTag ? Qt.alpha(root.catColor, 0.16) : Qt.alpha(theme.foreground, 0.04)
                    border.width: 1
                    border.color: tagBadge.hasTag ? Qt.alpha(root.catColor, 0.35) : Qt.alpha(theme.foreground, 0.12)

                    Text {
                        id: catText
                        anchors.centerIn: parent
                        text: {
                            void(translator.language)
                            return tagBadge.hasTag ? rowData.categoryLabel : qsTr("+ Tag")
                        }
                        color: tagBadge.hasTag ? root.catColor : theme.darkForeground
                        font.pixelSize: 11
                        font.weight: tagBadge.hasTag ? Font.DemiBold : Font.Normal
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.editRequested()
                    }
                }

                // Amount
                Text {
                    text: {
                        void(translator.language)
                        return backend.formatAmount(rowData.cents)
                    }
                    color: theme.foreground
                    font.pixelSize: 14
                    font.weight: Font.Bold
                    font.family: "JetBrainsMono Nerd Font"
                    Layout.minimumWidth: 78
                    horizontalAlignment: Text.AlignRight
                }

                // Hover/selected quick actions
                RowLayout {
                    spacing: 4
                    visible: hoverHandler.hovered || root.selected

                    Rectangle {
                        width: 26
                        height: 26
                        radius: Math.min(4, theme.radius)
                        color: editBtnHover.hovered ? Qt.alpha(theme.foreground, 0.12) : "transparent"

                        Text {
                            anchors.centerIn: parent
                            text: "✎"
                            color: theme.lightForeground
                            font.pixelSize: 13
                        }
                        HoverHandler { id: editBtnHover }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.editRequested()
                        }
                    }

                    Rectangle {
                        width: 26
                        height: 26
                        radius: Math.min(4, theme.radius)
                        color: delBtnHover.hovered ? Qt.alpha(theme.red, 0.22) : "transparent"

                        Text {
                            anchors.centerIn: parent
                            text: "✕"
                            color: delBtnHover.hovered ? theme.red : theme.darkForeground
                            font.pixelSize: 12
                        }
                        HoverHandler { id: delBtnHover }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.deleteRequested()
                        }
                    }
                }
            }

            // Inline edit mode
            ColumnLayout {
                id: editCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 10
                spacing: 8
                visible: root.editing

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Rectangle {
                        Layout.preferredWidth: 104
                        height: 34
                        radius: Math.min(4, theme.radius)
                        color: theme.darkerBackground
                        border.width: 1
                        border.color: amountInput.activeFocus ? theme.accent : Qt.alpha(theme.foreground, 0.16)

                        TextInput {
                            id: amountInput
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            verticalAlignment: TextInput.AlignVCenter
                            color: theme.foreground
                            font.pixelSize: 13
                            font.family: "JetBrainsMono Nerd Font"
                            clip: true
                            selectByMouse: true
                            Keys.onReturnPressed: root.commitInlineEdit()
                            Keys.onEnterPressed: root.commitInlineEdit()
                            Keys.onEscapePressed: root.cancelEditRequested()
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 34
                        radius: Math.min(4, theme.radius)
                        color: theme.darkerBackground
                        border.width: 1
                        border.color: noteInput.activeFocus ? theme.accent : Qt.alpha(theme.foreground, 0.16)

                        TextInput {
                            id: noteInput
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            verticalAlignment: TextInput.AlignVCenter
                            color: theme.foreground
                            font.pixelSize: 13
                            clip: true
                            selectByMouse: true
                            Keys.onReturnPressed: root.commitInlineEdit()
                            Keys.onEnterPressed: root.commitInlineEdit()
                            Keys.onEscapePressed: root.cancelEditRequested()
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: 108
                        height: 34
                        radius: Math.min(4, theme.radius)
                        color: theme.darkerBackground
                        border.width: 1
                        border.color: dateInput.activeFocus ? theme.accent : Qt.alpha(theme.foreground, 0.16)

                        TextInput {
                            id: dateInput
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            verticalAlignment: TextInput.AlignVCenter
                            color: theme.lightForeground
                            font.pixelSize: 12
                            font.family: "JetBrainsMono Nerd Font"
                            clip: true
                            selectByMouse: true
                            Keys.onReturnPressed: root.commitInlineEdit()
                            Keys.onEnterPressed: root.commitInlineEdit()
                            Keys.onEscapePressed: root.cancelEditRequested()
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Flow {
                        Layout.fillWidth: true
                        spacing: 4

                        Rectangle {
                            readonly property bool active: root.editCategory === ""
                            implicitWidth: noneLabel.implicitWidth + 14
                            implicitHeight: 24
                            radius: Math.min(4, theme.radius)
                            color: active ? Qt.alpha(theme.foreground, 0.14) : Qt.alpha(theme.foreground, 0.04)
                            border.width: 1
                            border.color: active ? theme.lightForeground : Qt.alpha(theme.foreground, 0.1)

                            Text {
                                id: noneLabel
                                anchors.centerIn: parent
                                text: qsTr("None")
                                color: active ? theme.foreground : theme.darkForeground
                                font.pixelSize: 11
                                font.weight: active ? Font.DemiBold : Font.Normal
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.editCategory = ""
                            }
                        }

                        Repeater {
                            model: backend.categories
                            delegate: Rectangle {
                                id: editCatChip
                                required property var modelData
                                readonly property bool active: root.editCategory === modelData.id
                                readonly property color c: root.colorResolver(modelData.colorKey)
                                implicitWidth: cLabel.implicitWidth + 14
                                implicitHeight: 24
                                radius: Math.min(4, theme.radius)
                                color: editCatChip.active ? Qt.alpha(editCatChip.c, 0.25) : Qt.alpha(theme.foreground, 0.05)
                                border.width: 1
                                border.color: editCatChip.active ? editCatChip.c : Qt.alpha(theme.foreground, 0.1)

                                Text {
                                    id: cLabel
                                    anchors.centerIn: parent
                                    text: {
                                        void(translator.language)
                                        return backend.categoryLabel(modelData.id)
                                    }
                                    color: editCatChip.active ? editCatChip.c : theme.lightForeground
                                    font.pixelSize: 11
                                    font.weight: editCatChip.active ? Font.DemiBold : Font.Normal
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.editCategory = modelData.id
                                }
                            }
                        }
                    }

                    Rectangle {
                        implicitWidth: cancelTxt.implicitWidth + 20
                        implicitHeight: 28
                        radius: Math.min(4, theme.radius)
                        color: cancelHov.hovered ? Qt.alpha(theme.foreground, 0.1) : theme.darkerBackground
                        border.width: 1
                        border.color: Qt.alpha(theme.foreground, 0.12)
                        HoverHandler { id: cancelHov }
                        Text { id: cancelTxt; anchors.centerIn: parent; text: qsTr("Cancel"); color: theme.lightForeground; font.pixelSize: 12 }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.cancelEditRequested() }
                    }

                    Rectangle {
                        implicitWidth: saveTxt.implicitWidth + 22
                        implicitHeight: 28
                        radius: Math.min(4, theme.radius)
                        color: saveHov.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent
                        HoverHandler { id: saveHov }
                        Text { id: saveTxt; anchors.centerIn: parent; text: qsTr("Save"); color: theme.accentForeground; font.pixelSize: 12; font.weight: Font.Bold }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.commitInlineEdit() }
                    }
                }
            }
        }
    }
}
