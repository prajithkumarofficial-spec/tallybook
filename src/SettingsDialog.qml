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

    required property var colorResolver
    readonly property alias opened: dialog.visible

    property string activeTab: "general" // "general" | "tags"

    // General drafts
    property string draftSymbol: "$"
    property int draftDecimals: 2
    property bool draftSunday: false
    property string draftLanguage: "en"

    // Custom Tags tab state
    property string newTagColor: "accent"
    property string editingTagId: ""
    property string editingTagColor: "accent"

    function openDialog() {
        openGeneral()
    }

    function openGeneral() {
        draftSymbol = backend.currencySymbol
        draftDecimals = backend.currencyDecimals
        draftSunday = backend.weekStartsSunday
        draftLanguage = backend.appLanguage !== "" ? backend.appLanguage
                                                   : (translator.language === "de" ? "de" : "en")
        symbolField.text = backend.currencySymbol
        budgetField.text = backend.monthlyBudgetCents > 0
                ? backend.formatEditableNumber(backend.monthlyBudgetCents)
                : ""
        activeTab = "general"
        editingTagId = ""
        visible = true
        budgetField.forceActiveFocus()
    }

    function openTags() {
        draftSymbol = backend.currencySymbol
        draftDecimals = backend.currencyDecimals
        draftSunday = backend.weekStartsSunday
        draftLanguage = backend.appLanguage !== "" ? backend.appLanguage
                                                   : (translator.language === "de" ? "de" : "en")
        symbolField.text = backend.currencySymbol
        budgetField.text = backend.monthlyBudgetCents > 0
                ? backend.formatEditableNumber(backend.monthlyBudgetCents)
                : ""
        newTagField.text = ""
        newTagColor = "accent"
        editingTagId = ""
        activeTab = "tags"
        visible = true
        newTagField.forceActiveFocus()
    }

    function handleEscape() {
        if (editingTagId !== "") {
            editingTagId = ""
            return
        }
        visible = false
    }

    function saveGeneralAndClose() {
        backend.updateSettings(symbolField.text, draftDecimals, budgetField.text,
                               draftSunday, draftLanguage)
        visible = false
    }

    function addNewTag() {
        if (backend.addTag(newTagField.text, newTagColor)) {
            newTagField.text = ""
            newTagField.forceActiveFocus()
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: dialog.visible = false
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 560)
        height: Math.min(parent.height - 48,
                         Math.max(420, headerCol.implicitHeight + tabFlickable.contentHeight + footerRow.implicitHeight + 72))
        radius: theme.radius
        color: theme.background
        border.width: 1
        border.color: Qt.alpha(theme.foreground, 0.14)
        clip: true

        MouseArea { anchors.fill: parent }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 22
            spacing: 14

            // Header + Tab Switcher (General | Custom Tags)
            ColumnLayout {
                id: headerCol
                Layout.fillWidth: true
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: qsTr("Settings")
                        color: theme.foreground
                        font.pixelSize: 18
                        font.weight: Font.Bold
                        Layout.fillWidth: true
                    }

                    Rectangle {
                        width: 28
                        height: 28
                        radius: Math.min(4, theme.radius)
                        color: closeBtnHov.hovered ? Qt.alpha(theme.foreground, 0.1) : "transparent"
                        HoverHandler { id: closeBtnHov }
                        Text { anchors.centerIn: parent; text: "✕"; color: theme.darkForeground; font.pixelSize: 13 }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: dialog.visible = false }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 36
                    radius: Math.min(6, theme.radius)
                    color: theme.darkerBackground
                    border.width: 1
                    border.color: Qt.alpha(theme.foreground, 0.09)

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 3
                        spacing: 4

                        Repeater {
                            model: [
                                { id: "general", label: qsTr("General") },
                                { id: "tags", label: qsTr("Custom Tags") }
                            ]
                            delegate: Rectangle {
                                id: tabBtn
                                required property var modelData
                                readonly property bool active: dialog.activeTab === modelData.id
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                radius: Math.min(4, theme.radius)
                                color: tabBtn.active ? theme.accent : "transparent"

                                Text {
                                    anchors.centerIn: parent
                                    text: tabBtn.modelData.label
                                    color: tabBtn.active ? theme.accentForeground : theme.lightForeground
                                    font.pixelSize: 12
                                    font.weight: tabBtn.active ? Font.Bold : Font.Medium
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        dialog.activeTab = tabBtn.modelData.id
                                        dialog.editingTagId = ""
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Tab Body
            Flickable {
                id: tabFlickable
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: dialog.activeTab === "general" ? generalCol.implicitHeight : tagsCol.implicitHeight
                clip: true
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                // ── Tab 1: General ─────────────────────────────────────────────
                ColumnLayout {
                    id: generalCol
                    width: tabFlickable.width
                    visible: dialog.activeTab === "general"
                    spacing: 16

                    // Language selector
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
                                    Keys.onReturnPressed: dialog.saveGeneralAndClose()
                                    Keys.onEnterPressed: dialog.saveGeneralAndClose()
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
                                Keys.onReturnPressed: dialog.saveGeneralAndClose()
                                Keys.onEnterPressed: dialog.saveGeneralAndClose()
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

                    // Plain-text CSV & Markdown backup info
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: backupRow.implicitHeight + 18
                        radius: Math.min(6, theme.radius)
                        color: theme.darkerBackground
                        border.width: 1
                        border.color: Qt.alpha(theme.foreground, 0.1)

                        RowLayout {
                            id: backupRow
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    text: qsTr("Markdown Ledger")
                                    color: theme.lightForeground
                                    font.pixelSize: 12
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: backend.markdownBackupPath
                                    color: theme.darkForeground
                                    font.pixelSize: 11
                                    font.family: "JetBrainsMono Nerd Font"
                                    elide: Text.ElideMiddle
                                }
                            }

                            Rectangle {
                                implicitWidth: openDirTxt.implicitWidth + 18
                                height: 30
                                radius: Math.min(4, theme.radius)
                                color: openDirHov.hovered ? Qt.alpha(theme.accent, 0.2) : theme.darkBackground
                                border.width: 1
                                border.color: openDirHov.hovered ? theme.accent : Qt.alpha(theme.foreground, 0.14)
                                HoverHandler { id: openDirHov }

                                Text {
                                    id: openDirTxt
                                    anchors.centerIn: parent
                                    text: qsTr("Open Folder")
                                    color: openDirHov.hovered ? theme.accent : theme.foreground
                                    font.pixelSize: 12
                                    font.weight: Font.Medium
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: backend.openReadableFolder()
                                }
                            }
                        }
                    }
                }

                // ── Tab 2: Custom Tags ─────────────────────────────────────────
                ColumnLayout {
                    id: tagsCol
                    width: tabFlickable.width
                    visible: dialog.activeTab === "tags"
                    spacing: 12

                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: qsTr("Create, rename, recolor, or remove tags for manual sorting.")
                        color: theme.darkForeground
                        font.pixelSize: 12
                    }

                    // Add new tag card
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: newTagCol.implicitHeight + 18
                        radius: Math.min(6, theme.radius)
                        color: theme.darkerBackground
                        border.width: 1
                        border.color: newTagField.activeFocus ? theme.accent : Qt.alpha(theme.foreground, 0.12)

                        ColumnLayout {
                            id: newTagCol
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 8

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Item {
                                    Layout.fillWidth: true
                                    height: 32

                                    Text {
                                        anchors.fill: parent
                                        verticalAlignment: Text.AlignVCenter
                                        text: qsTr("New tag name (e.g. Things, Coffee)...")
                                        color: theme.darkForeground
                                        font.pixelSize: 12
                                        visible: newTagField.text.length === 0
                                        elide: Text.ElideRight
                                    }

                                    TextInput {
                                        id: newTagField
                                        anchors.fill: parent
                                        verticalAlignment: TextInput.AlignVCenter
                                        color: theme.foreground
                                        font.pixelSize: 13
                                        clip: true
                                        selectByMouse: true
                                        Keys.onReturnPressed: dialog.addNewTag()
                                        Keys.onEnterPressed: dialog.addNewTag()
                                        Keys.onEscapePressed: dialog.visible = false
                                    }
                                }

                                Rectangle {
                                    readonly property bool canAdd: newTagField.text.trim().length > 0
                                    implicitWidth: addTagLbl.implicitWidth + 20
                                    height: 30
                                    radius: Math.min(4, theme.radius)
                                    color: canAdd ? theme.accent : Qt.alpha(theme.foreground, 0.08)
                                    opacity: canAdd ? 1.0 : 0.45

                                    Text {
                                        id: addTagLbl
                                        anchors.centerIn: parent
                                        text: qsTr("+ Add Tag")
                                        color: parent.canAdd ? theme.accentForeground : theme.lightForeground
                                        font.pixelSize: 12
                                        font.weight: Font.Bold
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        enabled: parent.canAdd
                                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                        onClicked: dialog.addNewTag()
                                    }
                                }
                            }

                            // Color dot picker for new tag
                            RowLayout {
                                spacing: 8

                                Text {
                                    text: qsTr("Color:")
                                    color: theme.darkForeground
                                    font.pixelSize: 11
                                }

                                Repeater {
                                    model: backend.tagColors
                                    delegate: Rectangle {
                                        id: newDot
                                        required property string modelData
                                        readonly property bool active: dialog.newTagColor === modelData
                                        width: 18
                                        height: 18
                                        radius: 9
                                        color: dialog.colorResolver(modelData)
                                        border.width: newDot.active ? 2 : 0
                                        border.color: theme.foreground

                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: dialog.newTagColor = newDot.modelData
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        visible: backend.categories.length === 0
                        text: qsTr("No tags yet — add your first tag above.")
                        color: theme.darkForeground
                        font.pixelSize: 12
                    }

                    // Existing tags list (editable & removable)
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        Repeater {
                            model: backend.categories
                            delegate: Rectangle {
                                id: tagRow
                                required property var modelData
                                readonly property bool isEditing: dialog.editingTagId === modelData.id
                                readonly property color rowColor: dialog.colorResolver(modelData.colorKey)

                                Layout.fillWidth: true
                                implicitHeight: tagRow.isEditing ? tagEditCol.implicitHeight + 16 : 40
                                radius: Math.min(6, theme.radius)
                                color: theme.darkerBackground
                                border.width: 1
                                border.color: tagRow.isEditing ? theme.accent : Qt.alpha(theme.foreground, 0.09)

                                // Display row
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 8
                                    spacing: 10
                                    visible: !tagRow.isEditing

                                    Rectangle {
                                        width: 10
                                        height: 10
                                        radius: 5
                                        color: tagRow.rowColor
                                    }

                                    Text {
                                        text: {
                                            void(translator.language)
                                            return backend.categoryLabel(tagRow.modelData.id)
                                        }
                                        color: theme.foreground
                                        font.pixelSize: 13
                                        font.weight: Font.Medium
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }

                                    Rectangle {
                                        width: 28
                                        height: 28
                                        radius: Math.min(4, theme.radius)
                                        color: tEditHov.hovered ? Qt.alpha(theme.foreground, 0.1) : "transparent"
                                        HoverHandler { id: tEditHov }
                                        Text { anchors.centerIn: parent; text: "✎"; color: theme.lightForeground; font.pixelSize: 13 }
                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                dialog.editingTagId = tagRow.modelData.id
                                                dialog.editingTagColor = tagRow.modelData.colorKey
                                                editTagNameInput.text = backend.categoryLabel(tagRow.modelData.id)
                                                editTagNameInput.forceActiveFocus()
                                            }
                                        }
                                    }

                                    Rectangle {
                                        width: 28
                                        height: 28
                                        radius: Math.min(4, theme.radius)
                                        color: tDelHov.hovered ? Qt.alpha(theme.red, 0.2) : "transparent"
                                        HoverHandler { id: tDelHov }
                                        Text {
                                            anchors.centerIn: parent
                                            text: "✕"
                                            color: tDelHov.hovered ? theme.red : theme.darkForeground
                                            font.pixelSize: 12
                                        }
                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: backend.deleteTag(tagRow.modelData.id)
                                        }
                                    }
                                }

                                // Inline edit tag row
                                ColumnLayout {
                                    id: tagEditCol
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    anchors.margins: 8
                                    spacing: 8
                                    visible: tagRow.isEditing

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 8

                                        Rectangle {
                                            Layout.fillWidth: true
                                            height: 32
                                            radius: Math.min(4, theme.radius)
                                            color: theme.background
                                            border.width: 1
                                            border.color: editTagNameInput.activeFocus ? theme.accent : Qt.alpha(theme.foreground, 0.14)

                                            TextInput {
                                                id: editTagNameInput
                                                anchors.fill: parent
                                                anchors.leftMargin: 8
                                                anchors.rightMargin: 8
                                                verticalAlignment: TextInput.AlignVCenter
                                                color: theme.foreground
                                                font.pixelSize: 13
                                                clip: true
                                                selectByMouse: true
                                                Keys.onReturnPressed: {
                                                    if (backend.updateTag(tagRow.modelData.id, editTagNameInput.text, dialog.editingTagColor))
                                                        dialog.editingTagId = ""
                                                }
                                                Keys.onEnterPressed: {
                                                    if (backend.updateTag(tagRow.modelData.id, editTagNameInput.text, dialog.editingTagColor))
                                                        dialog.editingTagId = ""
                                                }
                                                Keys.onEscapePressed: dialog.editingTagId = ""
                                            }
                                        }

                                        Rectangle {
                                            implicitWidth: tCancelTxt.implicitWidth + 16
                                            height: 30
                                            radius: Math.min(4, theme.radius)
                                            color: theme.background
                                            border.width: 1
                                            border.color: Qt.alpha(theme.foreground, 0.12)
                                            Text { id: tCancelTxt; anchors.centerIn: parent; text: qsTr("Cancel"); color: theme.lightForeground; font.pixelSize: 11 }
                                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: dialog.editingTagId = "" }
                                        }

                                        Rectangle {
                                            implicitWidth: tSaveTxt.implicitWidth + 18
                                            height: 30
                                            radius: Math.min(4, theme.radius)
                                            color: theme.accent
                                            Text { id: tSaveTxt; anchors.centerIn: parent; text: qsTr("Save"); color: theme.accentForeground; font.pixelSize: 11; font.weight: Font.Bold }
                                            MouseArea {
                                                anchors.fill: parent
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: {
                                                    if (backend.updateTag(tagRow.modelData.id, editTagNameInput.text, dialog.editingTagColor))
                                                        dialog.editingTagId = ""
                                                }
                                            }
                                        }
                                    }

                                    RowLayout {
                                        spacing: 8
                                        Repeater {
                                            model: backend.tagColors
                                            delegate: Rectangle {
                                                id: editDot
                                                required property string modelData
                                                readonly property bool active: dialog.editingTagColor === modelData
                                                width: 18
                                                height: 18
                                                radius: 9
                                                color: dialog.colorResolver(modelData)
                                                border.width: editDot.active ? 2 : 0
                                                border.color: theme.foreground

                                                MouseArea {
                                                    anchors.fill: parent
                                                    cursorShape: Qt.PointingHandCursor
                                                    onClicked: dialog.editingTagColor = editDot.modelData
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

            // Footer actions
            RowLayout {
                id: footerRow
                Layout.fillWidth: true
                spacing: 8

                Item { Layout.fillWidth: true }

                Rectangle {
                    visible: dialog.activeTab === "general"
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
                    visible: dialog.activeTab === "general"
                    implicitWidth: dlgSaveTxt.implicitWidth + 24
                    implicitHeight: 32
                    radius: Math.min(4, theme.radius)
                    color: dlgSaveHov.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent
                    HoverHandler { id: dlgSaveHov }
                    Text { id: dlgSaveTxt; anchors.centerIn: parent; text: qsTr("Save"); color: theme.accentForeground; font.pixelSize: 12; font.weight: Font.Bold }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: dialog.saveGeneralAndClose() }
                }

                Rectangle {
                    visible: dialog.activeTab === "tags"
                    implicitWidth: dlgDoneTxt.implicitWidth + 26
                    implicitHeight: 32
                    radius: Math.min(4, theme.radius)
                    color: dlgDoneHov.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent
                    HoverHandler { id: dlgDoneHov }
                    Text { id: dlgDoneTxt; anchors.centerIn: parent; text: qsTr("Done"); color: theme.accentForeground; font.pixelSize: 12; font.weight: Font.Bold }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: dialog.visible = false }
                }
            }
        }
    }
}
