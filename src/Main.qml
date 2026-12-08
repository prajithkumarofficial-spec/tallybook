import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1160
    height: 820
    minimumWidth: 900
    minimumHeight: 620
    visible: true
    title: qsTr("TallyBook")
    color: "transparent"

    Material.theme: theme.isLight ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property string selectedCategory: ""
    property int selectedIndex: -1
    property string editingId: ""

    readonly property bool typing: quickInput.activeFocus || searchInput.activeFocus
                                   || editingId !== "" || settingsDialog.opened

    readonly property var parsedPreview: {
        void(translator.language)
        return backend.previewInput(quickInput.text, selectedCategory)
    }

    function resolveColor(key) {
        switch (key) {
        case "green": return theme.green
        case "cyan": return theme.cyan
        case "blue": return theme.blue
        case "magenta": return theme.magenta
        case "orange": return theme.orange
        case "yellow": return theme.yellow
        case "red": return theme.red
        case "muted": return theme.muted
        default: return theme.accent
        }
    }

    function submitQuickInput() {
        if (backend.addQuickExpense(quickInput.text, selectedCategory)) {
            quickInput.text = ""
            selectedCategory = ""
        }
    }

    function moveSelection(delta) {
        const count = backend.expenses.length
        if (count === 0) {
            selectedIndex = -1
            return
        }
        if (selectedIndex < 0)
            selectedIndex = delta > 0 ? 0 : count - 1
        else
            selectedIndex = Math.max(0, Math.min(count - 1, selectedIndex + delta))
        expenseList.positionViewAtIndex(selectedIndex, ListView.Contain)
    }

    function editSelectedExpense() {
        const rows = backend.expenses
        if (selectedIndex >= 0 && selectedIndex < rows.length)
            editingId = rows[selectedIndex].id
    }

    function deleteSelectedExpense() {
        const rows = backend.expenses
        if (selectedIndex >= 0 && selectedIndex < rows.length) {
            const targetId = rows[selectedIndex].id
            if (editingId === targetId)
                editingId = ""
            backend.deleteExpense(targetId)
        }
    }

    Connections {
        target: backend
        function onStateChanged() {
            const rows = backend.expenses
            if (rows.length === 0) {
                win.selectedIndex = -1
            } else if (win.selectedIndex >= rows.length) {
                win.selectedIndex = rows.length - 1
            }
            if (win.editingId !== "") {
                let found = false
                for (let i = 0; i < rows.length; ++i) {
                    if (rows[i].id === win.editingId) {
                        found = true
                        break
                    }
                }
                if (!found)
                    win.editingId = ""
            }
            if (win.selectedCategory !== "") {
                let catFound = false
                const cats = backend.categories
                for (let i = 0; i < cats.length; ++i) {
                    if (cats[i].id === win.selectedCategory) {
                        catFound = true
                        break
                    }
                }
                if (!catFound)
                    win.selectedCategory = ""
            }
        }
        function onStatusChanged() {
            if (backend.statusMessage !== "")
                statusTimer.restart()
        }
    }

    Timer {
        id: statusTimer
        interval: 4500
        onTriggered: backend.clearStatus()
    }

    Component.onCompleted: quickInput.forceActiveFocus()

    // Global shortcuts (active even while typing)
    Shortcut { sequence: "Ctrl+Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+N"; context: Qt.ApplicationShortcut; onActivated: quickInput.forceActiveFocus() }
    Shortcut { sequence: "Ctrl+E"; context: Qt.ApplicationShortcut; onActivated: backend.exportCsvViaPortal() }
    Shortcut { sequence: "Ctrl+O"; context: Qt.ApplicationShortcut; onActivated: backend.importViaPortal() }
    Shortcut { sequence: "Ctrl+B"; context: Qt.ApplicationShortcut; onActivated: settingsDialog.openDialog() }
    Shortcut { sequence: "Ctrl+,"; context: Qt.ApplicationShortcut; onActivated: settingsDialog.openDialog() }
    Shortcut {
        sequences: [StandardKey.Undo]
        context: Qt.ApplicationShortcut
        enabled: !win.typing || quickInput.text === ""
        onActivated: backend.undo()
    }
    Shortcut {
        sequences: [StandardKey.Redo]
        context: Qt.ApplicationShortcut
        enabled: !win.typing || quickInput.text === ""
        onActivated: backend.redo()
    }
    Shortcut {
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: {
            if (win.helpVisible) {
                win.helpVisible = false
            } else if (settingsDialog.opened) {
                settingsDialog.handleEscape()
            } else if (win.editingId !== "") {
                win.editingId = ""
            } else if (searchInput.activeFocus) {
                if (searchInput.text !== "")
                    searchInput.text = ""
                else
                    rootItem.forceActiveFocus()
            } else if (quickInput.activeFocus) {
                if (quickInput.text !== "")
                    quickInput.text = ""
                else
                    rootItem.forceActiveFocus()
            } else if (backend.searchQuery !== "") {
                backend.searchQuery = ""
            } else {
                win.selectedIndex = -1
            }
        }
    }

    // Navigation & single-key shortcuts (paused while typing)
    Shortcut {
        sequence: "?"
        context: Qt.ApplicationShortcut
        enabled: !win.typing
        onActivated: win.helpVisible = !win.helpVisible
    }
    Shortcut {
        sequence: "Q"
        context: Qt.ApplicationShortcut
        enabled: !win.typing && !win.helpVisible
        onActivated: Qt.quit()
    }
    Shortcut {
        sequence: "Space"
        context: Qt.ApplicationShortcut
        enabled: !win.typing && !win.helpVisible
        onActivated: quickInput.forceActiveFocus()
    }
    Shortcut {
        sequence: "N"
        context: Qt.ApplicationShortcut
        enabled: !win.typing && !win.helpVisible
        onActivated: quickInput.forceActiveFocus()
    }
    Shortcut {
        sequence: "/"
        context: Qt.ApplicationShortcut
        enabled: !win.typing && !win.helpVisible
        onActivated: searchInput.forceActiveFocus()
    }
    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: backend.scope = "day" }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: backend.scope = "week" }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: backend.scope = "month" }
    Shortcut { sequence: "4"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: backend.scope = "all" }
    Shortcut { sequence: "T"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: backend.selectToday() }
    Shortcut { sequence: "H"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: backend.stepDay(-1) }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: backend.stepDay(1) }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: backend.stepDay(-1) }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: backend.stepDay(1) }
    Shortcut { sequence: "J"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: win.moveSelection(1) }
    Shortcut { sequence: "K"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: win.moveSelection(-1) }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: win.moveSelection(1) }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: win.moveSelection(-1) }
    Shortcut { sequence: "E"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: win.editSelectedExpense() }
    Shortcut { sequence: "Return"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: win.editSelectedExpense() }
    Shortcut { sequence: "Delete"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: win.deleteSelectedExpense() }
    Shortcut { sequence: "Backspace"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.helpVisible; onActivated: win.deleteSelectedExpense() }

    // Full-window canvas so Omarchy's Glassy Windows toggle switches smoothly
    // between solid opaque fills and translucent frosted glass.
    Rectangle {
        id: windowBackdrop
        anchors.fill: parent
        color: theme.windowSurface
        gradient: theme.isGlassy ? windowGlassGradient : null

        Gradient {
            id: windowGlassGradient
            GradientStop { position: 0.0; color: theme.windowTopSheen }
            GradientStop { position: 1.0; color: theme.windowSurface }
        }

        Rectangle {
            visible: theme.isGlassy
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 1
            color: Qt.alpha(theme.foreground, theme.isLight ? 0.25 : 0.1)
        }
    }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        id: rootItem
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true
        focus: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12

            // ─── Top Bar ────────────────────────────────────────────────────────
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                // Brand mark (4 rising bars)
                Rectangle {
                    width: 30
                    height: 30
                    radius: Math.min(6, theme.radius)
                    color: theme.accent

                    Row {
                        anchors.centerIn: parent
                        spacing: 2.5

                        Rectangle { width: 3; height: 8; y: 8; radius: 1; color: theme.accentForeground }
                        Rectangle { width: 3; height: 13; y: 3; radius: 1; color: theme.accentForeground }
                        Rectangle { width: 3; height: 10; y: 6; radius: 1; color: theme.accentForeground }
                        Rectangle { width: 3; height: 16; y: 0; radius: 1; color: theme.accentForeground }
                    }
                }

                Text {
                    text: qsTr("TallyBook")
                    color: theme.foreground
                    font.pixelSize: 18
                    font.weight: Font.Bold
                }

                // Date Navigator Pill
                Rectangle {
                    implicitHeight: 32
                    implicitWidth: navRow.implicitWidth + 12
                    radius: theme.radius
                    color: theme.panelSurface
                    border.width: 1
                    border.color: theme.panelBorder
                    Layout.leftMargin: 6

                    RowLayout {
                        id: navRow
                        anchors.centerIn: parent
                        spacing: 4

                        Rectangle {
                            width: 24
                            height: 24
                            radius: Math.min(4, theme.radius)
                            color: prevDayHov.hovered ? Qt.alpha(theme.foreground, 0.1) : "transparent"
                            Text { anchors.centerIn: parent; text: "‹"; color: theme.lightForeground; font.pixelSize: 15 }
                            HoverHandler { id: prevDayHov }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.stepDay(-1) }
                        }

                        Text {
                            text: {
                                void(translator.language)
                                return backend.selectedDateLabel
                            }
                            color: theme.foreground
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                            Layout.leftMargin: 4
                            Layout.rightMargin: 4
                        }

                        Rectangle {
                            width: 24
                            height: 24
                            radius: Math.min(4, theme.radius)
                            color: nextDayHov.hovered ? Qt.alpha(theme.foreground, 0.1) : "transparent"
                            Text { anchors.centerIn: parent; text: "›"; color: theme.lightForeground; font.pixelSize: 15 }
                            HoverHandler { id: nextDayHov }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.stepDay(1) }
                        }
                    }
                }

                // Jump to Today pill
                Rectangle {
                    visible: !backend.isSelectedToday
                    implicitHeight: 30
                    implicitWidth: todayLbl.implicitWidth + 18
                    radius: theme.radius
                    color: Qt.alpha(theme.accent, 0.16)
                    border.width: 1
                    border.color: Qt.alpha(theme.accent, 0.5)

                    Text {
                        id: todayLbl
                        anchors.centerIn: parent
                        text: qsTr("Today")
                        color: theme.accent
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.selectToday()
                    }
                }

                Item { Layout.fillWidth: true }

                // Undo / Redo
                RowLayout {
                    spacing: 4

                    Rectangle {
                        implicitWidth: 32
                        implicitHeight: 32
                        radius: theme.radius
                        color: undoHov.hovered && backend.canUndo ? Qt.alpha(theme.foreground, 0.12) : theme.panelSurface
                        border.width: 1
                        border.color: theme.panelBorder
                        opacity: backend.canUndo ? 1.0 : 0.4

                        Text { anchors.centerIn: parent; text: "↶"; color: theme.foreground; font.pixelSize: 15 }
                        HoverHandler { id: undoHov }
                        ToolTip.visible: undoHov.hovered && backend.canUndo
                        ToolTip.text: qsTr("Undo: %1 (Ctrl+Z)").arg(backend.undoLabel)
                        MouseArea {
                            anchors.fill: parent
                            enabled: backend.canUndo
                            cursorShape: backend.canUndo ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: backend.undo()
                        }
                    }

                    Rectangle {
                        implicitWidth: 32
                        implicitHeight: 32
                        radius: theme.radius
                        color: redoHov.hovered && backend.canRedo ? Qt.alpha(theme.foreground, 0.12) : theme.panelSurface
                        border.width: 1
                        border.color: theme.panelBorder
                        opacity: backend.canRedo ? 1.0 : 0.4

                        Text { anchors.centerIn: parent; text: "↷"; color: theme.foreground; font.pixelSize: 15 }
                        HoverHandler { id: redoHov }
                        ToolTip.visible: redoHov.hovered && backend.canRedo
                        ToolTip.text: qsTr("Redo: %1 (Ctrl+Shift+Z)").arg(backend.redoLabel)
                        MouseArea {
                            anchors.fill: parent
                            enabled: backend.canRedo
                            cursorShape: backend.canRedo ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: backend.redo()
                        }
                    }
                }

                // Settings button (Language, Currency, Monthly Budget, Week Start)
                Rectangle {
                    id: settingsButton
                    implicitHeight: 32
                    implicitWidth: cfgRow.implicitWidth + 18
                    radius: theme.radius
                    color: cfgHov.hovered ? Qt.alpha(theme.foreground, 0.12) : theme.panelSurface
                    border.width: 1
                    border.color: theme.panelBorder

                    HoverHandler { id: cfgHov }
                    ToolTip.visible: cfgHov.hovered
                    ToolTip.text: qsTr("Settings (Ctrl+,)")

                    RowLayout {
                        id: cfgRow
                        anchors.centerIn: parent
                        spacing: 6

                        Text {
                            text: "⚙"
                            color: theme.accent
                            font.pixelSize: 13
                        }

                        Text {
                            text: qsTr("Settings")
                            color: theme.lightForeground
                            font.pixelSize: 12
                            font.weight: Font.Medium
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: settingsDialog.openDialog()
                    }
                }

                // Import / Export CSV
                Rectangle {
                    implicitHeight: 32
                    implicitWidth: impLbl.implicitWidth + 16
                    radius: theme.radius
                    color: impHov.hovered ? Qt.alpha(theme.foreground, 0.12) : theme.panelSurface
                    border.width: 1
                    border.color: theme.panelBorder

                    HoverHandler { id: impHov }
                    ToolTip.visible: impHov.hovered
                    ToolTip.text: qsTr("Import CSV, Markdown, or JSON (Ctrl+O)")

                    Text { id: impLbl; anchors.centerIn: parent; text: qsTr("Import"); color: theme.lightForeground; font.pixelSize: 12 }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.importViaPortal() }
                }

                Rectangle {
                    implicitHeight: 32
                    implicitWidth: expLbl.implicitWidth + 16
                    radius: theme.radius
                    color: expHov.hovered ? Qt.alpha(theme.foreground, 0.12) : theme.panelSurface
                    border.width: 1
                    border.color: theme.panelBorder

                    HoverHandler { id: expHov }
                    ToolTip.visible: expHov.hovered
                    ToolTip.text: qsTr("Export CSV (Ctrl+E)")

                    Text { id: expLbl; anchors.centerIn: parent; text: qsTr("Export CSV"); color: theme.lightForeground; font.pixelSize: 12 }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.exportCsvViaPortal() }
                }

                // Help (?)
                Rectangle {
                    width: 32
                    height: 32
                    radius: theme.radius
                    color: helpHov.hovered ? Qt.alpha(theme.foreground, 0.12) : theme.panelSurface
                    border.width: 1
                    border.color: theme.panelBorder

                    HoverHandler { id: helpHov }
                    ToolTip.visible: helpHov.hovered
                    ToolTip.text: qsTr("Shortcuts (?)")

                    Text { anchors.centerIn: parent; text: "?"; color: theme.accent; font.pixelSize: 14; font.weight: Font.Bold }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: win.helpVisible = !win.helpVisible }
                }
            }

            // ─── Hero Summary Trio: Daily • Weekly Sum • Monthly Sum ────────────
            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                // Card 1: Daily Expense Sum
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 108
                    radius: theme.radius
                    color: theme.panelSurface
                    border.width: backend.scope === "day" ? 1.5 : 1
                    border.color: backend.scope === "day" ? theme.accent : theme.panelBorder

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.scope = "day"
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true

                            Text {
                                text: backend.isSelectedToday ? qsTr("Today") : qsTr("Selected Day")
                                color: theme.lightForeground
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                Layout.fillWidth: true
                            }

                            Rectangle {
                                implicitWidth: dayBadge.implicitWidth + 10
                                implicitHeight: 18
                                radius: Math.min(4, theme.radius)
                                color: Qt.alpha(theme.accent, 0.16)
                                visible: backend.scope === "day"

                                Text {
                                    id: dayBadge
                                    anchors.centerIn: parent
                                    text: qsTr("Active")
                                    color: theme.accent
                                    font.pixelSize: 10
                                    font.weight: Font.Bold
                                }
                            }
                        }

                        Text {
                            text: {
                                void(translator.language)
                                return backend.formatAmount(backend.daySumCents)
                            }
                            color: theme.foreground
                            font.pixelSize: 28
                            font.weight: Font.Bold
                            font.family: "JetBrainsMono Nerd Font"
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Text {
                                text: {
                                    void(translator.language)
                                    return qsTr("%n expenses", "", backend.dayCount)
                                }
                                color: theme.mutedForeground
                                font.pixelSize: 11
                                Layout.fillWidth: true
                            }

                            Text {
                                visible: backend.monthDailyAvgCents > 0
                                text: {
                                    void(translator.language)
                                    return qsTr("Avg %1/d").arg(backend.formatAmount(backend.monthDailyAvgCents))
                                }
                                color: theme.mutedForeground
                                font.pixelSize: 11
                            }
                        }
                    }
                }

                // Card 2: Weekly Expense Sum
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 108
                    radius: theme.radius
                    color: theme.panelSurface
                    border.width: backend.scope === "week" ? 1.5 : 1
                    border.color: backend.scope === "week" ? theme.accent : theme.panelBorder

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.scope = "week"
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            Text {
                                text: qsTr("Weekly Sum")
                                color: theme.lightForeground
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                            }

                            Text {
                                text: {
                                    void(translator.language)
                                    return "· " + backend.weekRangeLabel
                                }
                                color: theme.mutedForeground
                                font.pixelSize: 11
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }

                            Rectangle {
                                width: 20; height: 20; radius: Math.min(4, theme.radius)
                                color: pwHov.hovered ? Qt.alpha(theme.foreground, 0.12) : "transparent"
                                Text { anchors.centerIn: parent; text: "‹"; color: theme.lightForeground; font.pixelSize: 14 }
                                HoverHandler { id: pwHov }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.stepWeek(-1) }
                            }
                            Rectangle {
                                width: 20; height: 20; radius: Math.min(4, theme.radius)
                                color: nwHov.hovered ? Qt.alpha(theme.foreground, 0.12) : "transparent"
                                Text { anchors.centerIn: parent; text: "›"; color: theme.lightForeground; font.pixelSize: 14 }
                                HoverHandler { id: nwHov }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.stepWeek(1) }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Text {
                                text: {
                                    void(translator.language)
                                    return backend.formatAmount(backend.weekSumCents)
                                }
                                color: theme.foreground
                                font.pixelSize: 28
                                font.weight: Font.Bold
                                font.family: "JetBrainsMono Nerd Font"
                                Layout.fillWidth: true
                            }

                            // Micro 7-bar sparkline inside the weekly card
                            Row {
                                spacing: 3
                                Layout.alignment: Qt.AlignBottom
                                Layout.bottomMargin: 4

                                Repeater {
                                    model: backend.weekDailySeries
                                    delegate: Rectangle {
                                        required property var modelData
                                        width: 5
                                        height: modelData.cents > 0 ? Math.max(5, Math.round(22 * modelData.ratio)) : 3
                                        anchors.bottom: parent.bottom
                                        radius: Math.min(2, theme.radius)
                                        color: modelData.isSelected ? theme.accent
                                               : (modelData.cents > 0 ? Qt.alpha(theme.accent, 0.5)
                                                                      : Qt.alpha(theme.foreground, 0.14))
                                    }
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Text {
                                text: {
                                    void(translator.language)
                                    return qsTr("%n expenses", "", backend.weekCount)
                                }
                                color: theme.mutedForeground
                                font.pixelSize: 11
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }

                            Text {
                                visible: backend.prevWeekSumCents > 0
                                readonly property int pct: backend.prevWeekSumCents > 0
                                    ? Math.round(((backend.weekSumCents - backend.prevWeekSumCents) * 100.0) / backend.prevWeekSumCents)
                                    : 0
                                text: {
                                    void(translator.language)
                                    return (pct > 0 ? "↑ " + pct + "%" : (pct < 0 ? "↓ " + Math.abs(pct) + "%" : "— 0%"))
                                           + " " + qsTr("vs last wk")
                                }
                                color: pct > 0 ? theme.orange : (pct < 0 ? theme.green : theme.mutedForeground)
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                        }
                    }
                }

                // Card 3: Monthly Expense Sum
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 108
                    radius: theme.radius
                    color: theme.panelSurface
                    border.width: backend.scope === "month" ? 1.5 : 1
                    border.color: backend.scope === "month" ? theme.accent : theme.panelBorder

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.scope = "month"
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            Text {
                                text: qsTr("Monthly Sum")
                                color: theme.lightForeground
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                            }

                            Text {
                                text: {
                                    void(translator.language)
                                    return "· " + backend.monthLabel
                                }
                                color: theme.mutedForeground
                                font.pixelSize: 11
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }

                            Rectangle {
                                width: 20; height: 20; radius: Math.min(4, theme.radius)
                                color: pmHov.hovered ? Qt.alpha(theme.foreground, 0.12) : "transparent"
                                Text { anchors.centerIn: parent; text: "‹"; color: theme.lightForeground; font.pixelSize: 14 }
                                HoverHandler { id: pmHov }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.stepMonth(-1) }
                            }
                            Rectangle {
                                width: 20; height: 20; radius: Math.min(4, theme.radius)
                                color: nmHov.hovered ? Qt.alpha(theme.foreground, 0.12) : "transparent"
                                Text { anchors.centerIn: parent; text: "›"; color: theme.lightForeground; font.pixelSize: 14 }
                                HoverHandler { id: nmHov }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.stepMonth(1) }
                            }
                        }

                        Text {
                            text: {
                                void(translator.language)
                                return backend.formatAmount(backend.monthSumCents)
                            }
                            color: theme.foreground
                            font.pixelSize: 28
                            font.weight: Font.Bold
                            font.family: "JetBrainsMono Nerd Font"
                        }

                        // Optional budget bar OR pace comparison
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 3

                            Rectangle {
                                visible: backend.monthlyBudgetCents > 0
                                Layout.fillWidth: true
                                height: 4
                                radius: Math.min(2, theme.radius)
                                color: Qt.alpha(theme.foreground, 0.08)

                                readonly property real ratio: backend.monthlyBudgetCents > 0
                                    ? Math.min(1.0, backend.monthSumCents / backend.monthlyBudgetCents)
                                    : 0.0

                                Rectangle {
                                    width: parent.width * parent.ratio
                                    height: parent.height
                                    radius: parent.radius
                                    color: backend.monthSumCents >= backend.monthlyBudgetCents ? theme.red
                                           : (parent.ratio >= 0.75 ? theme.yellow : theme.green)
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Text {
                                    text: {
                                        void(translator.language)
                                        if (backend.monthlyBudgetCents > 0) {
                                            const left = backend.monthlyBudgetCents - backend.monthSumCents
                                            const total = backend.formatAmount(backend.monthlyBudgetCents)
                                            return left >= 0
                                                ? qsTr("%1 left of %2").arg(backend.formatAmount(left), total)
                                                : qsTr("%1 over %2 budget").arg(backend.formatAmount(-left), total)
                                        }
                                        return qsTr("%n expenses", "", backend.monthCount)
                                    }
                                    color: backend.monthlyBudgetCents > 0 && backend.monthSumCents > backend.monthlyBudgetCents
                                           ? theme.red : theme.mutedForeground
                                    font.pixelSize: 11
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }

                                Text {
                                    visible: backend.monthProjectedCents > 0 && backend.monthlyBudgetCents === 0
                                    text: {
                                        void(translator.language)
                                        return qsTr("Pace %1").arg(backend.formatAmount(backend.monthProjectedCents))
                                    }
                                    color: theme.mutedForeground
                                    font.pixelSize: 11
                                }
                            }
                        }
                    }
                }
            }

            // ─── Quick-Entry Command Dock ───────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: dockCol.implicitHeight + 20
                radius: theme.radius
                color: theme.elevatedSurface
                border.width: quickInput.activeFocus ? 1.5 : 1
                border.color: quickInput.activeFocus ? theme.accent : theme.elevatedBorder

                ColumnLayout {
                    id: dockCol
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "+"
                            color: theme.accent
                            font.pixelSize: 20
                            font.weight: Font.Bold
                        }

                        Item {
                            Layout.fillWidth: true
                            height: 30

                            Text {
                                anchors.fill: parent
                                verticalAlignment: Text.AlignVCenter
                                text: qsTr("Add expense — e.g. 14.50 coffee, 45/3 dinner #food @yesterday")
                                color: theme.mutedForeground
                                font.pixelSize: 14
                                visible: quickInput.text.length === 0
                                elide: Text.ElideRight
                            }

                            TextInput {
                                id: quickInput
                                anchors.fill: parent
                                verticalAlignment: TextInput.AlignVCenter
                                color: theme.foreground
                                font.pixelSize: 15
                                clip: true
                                selectByMouse: true
                                Keys.onReturnPressed: win.submitQuickInput()
                                Keys.onEnterPressed: win.submitQuickInput()
                            }
                        }

                        // Live Parsed Preview Chips
                        RowLayout {
                            spacing: 6
                            visible: quickInput.text.trim().length > 0 && win.parsedPreview.valid

                            Rectangle {
                                implicitWidth: amtChip.implicitWidth + 16
                                implicitHeight: 26
                                radius: Math.min(4, theme.radius)
                                color: Qt.alpha(theme.accent, 0.2)
                                border.width: 1
                                border.color: Qt.alpha(theme.accent, 0.55)

                                Text {
                                    id: amtChip
                                    anchors.centerIn: parent
                                    text: "= " + win.parsedPreview.formattedAmount
                                    color: theme.accent
                                    font.pixelSize: 12
                                    font.weight: Font.Bold
                                    font.family: "JetBrainsMono Nerd Font"
                                }
                            }

                            Rectangle {
                                id: catPreviewBadge
                                visible: win.parsedPreview.category !== ""
                                readonly property color c: win.resolveColor(backend.categoryColorKey(win.parsedPreview.category))
                                implicitWidth: catChip.implicitWidth + 14
                                implicitHeight: 26
                                radius: Math.min(4, theme.radius)
                                color: Qt.alpha(catPreviewBadge.c, 0.16)
                                border.width: 1
                                border.color: Qt.alpha(catPreviewBadge.c, 0.4)

                                Text {
                                    id: catChip
                                    anchors.centerIn: parent
                                    text: win.parsedPreview.categoryLabel
                                    color: catPreviewBadge.c
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                }
                            }

                            Rectangle {
                                visible: win.parsedPreview.dateExplicit || !backend.isSelectedToday
                                implicitWidth: dateChip.implicitWidth + 12
                                implicitHeight: 26
                                radius: Math.min(4, theme.radius)
                                color: theme.insetSurface
                                border.width: 1
                                border.color: theme.elevatedBorder

                                Text {
                                    id: dateChip
                                    anchors.centerIn: parent
                                    text: win.parsedPreview.dateIso
                                    color: theme.lightForeground
                                    font.pixelSize: 11
                                    font.family: "JetBrainsMono Nerd Font"
                                }
                            }
                        }

                        Rectangle {
                            implicitWidth: addBtnTxt.implicitWidth + 24
                            implicitHeight: 30
                            radius: Math.min(4, theme.radius)
                            color: win.parsedPreview.valid
                                   ? (addBtnHov.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent)
                                   : Qt.alpha(theme.foreground, 0.08)
                            opacity: win.parsedPreview.valid ? 1.0 : 0.45

                            HoverHandler { id: addBtnHov }
                            Text {
                                id: addBtnTxt
                                anchors.centerIn: parent
                                text: qsTr("Add")
                                color: win.parsedPreview.valid ? theme.accentForeground : theme.lightForeground
                                font.pixelSize: 12
                                font.weight: Font.Bold
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: win.parsedPreview.valid
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: win.submitQuickInput()
                            }
                        }
                    }

                    // Manual tag pills + Custom Tags tab trigger (replacing Auto & Other)
                    Flow {
                        Layout.fillWidth: true
                        spacing: 5

                        Repeater {
                            model: backend.categories
                            delegate: Rectangle {
                                id: catPill
                                required property var modelData
                                readonly property bool active: win.selectedCategory === modelData.id
                                readonly property color c: win.resolveColor(modelData.colorKey)
                                implicitWidth: pillRow.implicitWidth + 12
                                implicitHeight: 24
                                radius: Math.min(4, theme.radius)
                                color: active ? Qt.alpha(catPill.c, 0.22) : Qt.alpha(theme.foreground, 0.04)
                                border.width: 1
                                border.color: active ? catPill.c : Qt.alpha(theme.foreground, 0.09)

                                RowLayout {
                                    id: pillRow
                                    anchors.centerIn: parent
                                    spacing: 4

                                    Rectangle { width: 6; height: 6; radius: 3; color: catPill.c }
                                    Text {
                                        text: {
                                            void(translator.language)
                                            return backend.categoryLabel(modelData.id)
                                        }
                                        color: catPill.active ? catPill.c : theme.lightForeground
                                        font.pixelSize: 11
                                        font.weight: catPill.active ? Font.DemiBold : Font.Normal
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: win.selectedCategory = (catPill.active ? "" : modelData.id)
                                }
                            }
                        }

                        // Custom tab trigger right where "Other" used to be
                        Rectangle {
                            id: customTagsPill
                            implicitWidth: customRow.implicitWidth + 14
                            implicitHeight: 24
                            radius: Math.min(4, theme.radius)
                            color: customHov.hovered ? Qt.alpha(theme.accent, 0.16) : "transparent"
                            border.width: 1
                            border.color: customHov.hovered ? theme.accent : Qt.alpha(theme.foreground, 0.18)

                            HoverHandler { id: customHov }

                            RowLayout {
                                id: customRow
                                anchors.centerIn: parent
                                spacing: 4

                                Text {
                                    text: "+"
                                    color: theme.accent
                                    font.pixelSize: 12
                                    font.weight: Font.Bold
                                }
                                Text {
                                    text: qsTr("Custom")
                                    color: customHov.hovered ? theme.accent : theme.lightForeground
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: settingsDialog.openTags()
                            }
                        }
                    }

                    // Frequent Quick-Repeats row (separate line so German pills never collide)
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6
                        visible: backend.frequentExpenses.length > 0

                        Item {
                            implicitWidth: repTitle.implicitWidth
                            height: 24
                            Text {
                                id: repTitle
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("Repeat:")
                                color: theme.mutedForeground
                                font.pixelSize: 11
                            }
                        }

                        Repeater {
                            model: backend.frequentExpenses
                            delegate: Rectangle {
                                id: repChip
                                required property var modelData
                                readonly property color c: win.resolveColor(modelData.colorKey)
                                implicitWidth: Math.min(210, repRow.implicitWidth + 14)
                                implicitHeight: 24
                                radius: Math.min(4, theme.radius)
                                color: repHov.hovered ? Qt.alpha(repChip.c, 0.22) : theme.insetSurface
                                border.width: 1
                                border.color: Qt.alpha(repChip.c, 0.35)
                                clip: true

                                HoverHandler { id: repHov }
                                RowLayout {
                                    id: repRow
                                    anchors.fill: parent
                                    anchors.leftMargin: 7
                                    anchors.rightMargin: 7
                                    spacing: 4

                                    Text {
                                        text: "↻"
                                        color: repChip.c
                                        font.pixelSize: 11
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: {
                                            void(translator.language)
                                            return backend.formatAmount(modelData.cents) + " " + modelData.note
                                        }
                                        color: theme.lightForeground
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: backend.addExpense(modelData.cents, modelData.note, modelData.category,
                                                                  backend.selectedDateIso)
                                }
                            }
                        }
                    }
                }
            }

            // ─── Main Split Workspace ───────────────────────────────────────────
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 12

                // Left: Expense Stream
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 58
                    radius: theme.radius
                    color: theme.elevatedSurface
                    border.width: 1
                    border.color: theme.panelBorder

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        // Stream Toolbar
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            RowLayout {
                                spacing: 4
                                Repeater {
                                    model: [
                                        { id: "day", label: qsTr("Day") },
                                        { id: "week", label: qsTr("Week") },
                                        { id: "month", label: qsTr("Month") },
                                        { id: "all", label: qsTr("All") }
                                    ]
                                    delegate: Rectangle {
                                        required property var modelData
                                        readonly property bool active: backend.scope === modelData.id
                                        implicitWidth: scTxt.implicitWidth + 16
                                        implicitHeight: 28
                                        radius: Math.min(4, theme.radius)
                                        color: active ? theme.accent : theme.insetSurface
                                        border.width: 1
                                        border.color: active ? theme.accent : theme.panelBorder

                                        Text {
                                            id: scTxt
                                            anchors.centerIn: parent
                                            text: modelData.label
                                            color: active ? theme.accentForeground : theme.lightForeground
                                            font.pixelSize: 12
                                            font.weight: active ? Font.Bold : Font.Medium
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: backend.scope = modelData.id
                                        }
                                    }
                                }
                            }

                            // Search box
                            Rectangle {
                                Layout.fillWidth: true
                                height: 28
                                radius: Math.min(4, theme.radius)
                                color: theme.insetSurface
                                border.width: 1
                                border.color: searchInput.activeFocus ? theme.accent : theme.panelBorder

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    spacing: 6

                                    Text { text: "⌕"; color: theme.mutedForeground; font.pixelSize: 13 }

                                    Item {
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true

                                        Text {
                                            anchors.fill: parent
                                            verticalAlignment: Text.AlignVCenter
                                            text: qsTr("Filter (/)")
                                            color: theme.mutedForeground
                                            font.pixelSize: 12
                                            visible: searchInput.text.length === 0
                                        }

                                        TextInput {
                                            id: searchInput
                                            anchors.fill: parent
                                            verticalAlignment: TextInput.AlignVCenter
                                            color: theme.foreground
                                            font.pixelSize: 12
                                            clip: true
                                            selectByMouse: true
                                            onTextChanged: backend.searchQuery = text
                                        }
                                    }

                                    Text {
                                        visible: searchInput.text.length > 0
                                        text: "✕"
                                        color: theme.mutedForeground
                                        font.pixelSize: 11
                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: searchInput.text = ""
                                        }
                                    }
                                }
                            }

                            // Filtered sum pill
                            Text {
                                text: {
                                    void(translator.language)
                                    return backend.formatAmount(backend.filteredSumCents)
                                }
                                color: theme.lightForeground
                                font.pixelSize: 12
                                font.weight: Font.Bold
                                font.family: "JetBrainsMono Nerd Font"
                            }
                        }

                        // Empty state
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            visible: backend.expenses.length === 0

                            ColumnLayout {
                                anchors.centerIn: parent
                                width: Math.min(parent.width - 32, 380)
                                spacing: 10

                                Text {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: backend.searchQuery !== "" ? qsTr("No matching expenses")
                                                                     : qsTr("Nothing logged here yet")
                                    color: theme.foreground
                                    font.pixelSize: 16
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.alignment: Qt.AlignHCenter
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    wrapMode: Text.WordWrap
                                    text: backend.searchQuery !== ""
                                        ? qsTr("Press Esc to clear your filter or switch to Week / Month view.")
                                        : qsTr("Type an amount and description above, or try one of these shortcuts:")
                                    color: theme.mutedForeground
                                    font.pixelSize: 12
                                }

                                Flow {
                                    visible: backend.searchQuery === ""
                                    Layout.alignment: Qt.AlignHCenter
                                    Layout.topMargin: 4
                                    spacing: 8

                                    Repeater {
                                        model: [
                                            qsTr("4.50 coffee"),
                                            qsTr("28 groceries #food"),
                                            qsTr("45/3 dinner")
                                        ]
                                        delegate: Rectangle {
                                            required property string modelData
                                            implicitWidth: exLbl.implicitWidth + 16
                                            implicitHeight: 28
                                            radius: Math.min(4, theme.radius)
                                            color: theme.insetSurface
                                            border.width: 1
                                            border.color: Qt.alpha(theme.accent, 0.4)

                                            Text {
                                                id: exLbl
                                                anchors.centerIn: parent
                                                text: modelData
                                                color: theme.accent
                                                font.pixelSize: 12
                                                font.family: "JetBrainsMono Nerd Font"
                                            }
                                            MouseArea {
                                                anchors.fill: parent
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: {
                                                    quickInput.text = modelData
                                                    quickInput.forceActiveFocus()
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // Expense ListView
                        ListView {
                            id: expenseList
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            visible: backend.expenses.length > 0
                            clip: true
                            spacing: 4
                            model: backend.expenses
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                            delegate: ExpenseRow {
                                required property var modelData
                                required property int index
                                rowData: modelData
                                rowIndex: index
                                selected: index === win.selectedIndex
                                editing: modelData.id === win.editingId
                                colorResolver: win.resolveColor
                                onSelectRequested: {
                                    win.selectedIndex = index
                                    rootItem.forceActiveFocus()
                                }
                                onEditRequested: {
                                    win.selectedIndex = index
                                    win.editingId = modelData.id
                                }
                                onCancelEditRequested: {
                                    win.editingId = ""
                                    rootItem.forceActiveFocus()
                                }
                                onDeleteRequested: backend.deleteExpense(modelData.id)
                            }
                        }
                    }
                }

                // Right: Pulse & Breakdown Rail
                PulseRail {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 42
                    colorResolver: win.resolveColor
                }
            }
        }

        // ─── Bottom Status / Undo Toast ─────────────────────────────────────────
        Rectangle {
            id: statusToast
            visible: backend.statusMessage !== ""
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 24
            implicitWidth: toastRow.implicitWidth + 24
            implicitHeight: 38
            radius: theme.radius
            color: theme.toastSurface
            border.width: 1
            border.color: backend.statusIsError ? theme.red : theme.accent
            z: 30

            RowLayout {
                id: toastRow
                anchors.centerIn: parent
                spacing: 10

                Text {
                    text: backend.statusMessage
                    color: backend.statusIsError ? theme.red : theme.foreground
                    font.pixelSize: 12
                    font.weight: Font.Medium
                }

                Rectangle {
                    visible: !backend.statusIsError && backend.canUndo
                    implicitWidth: undoToastTxt.implicitWidth + 12
                    implicitHeight: 24
                    radius: Math.min(4, theme.radius)
                    color: Qt.alpha(theme.accent, 0.2)

                    Text {
                        id: undoToastTxt
                        anchors.centerIn: parent
                        text: qsTr("Undo")
                        color: theme.accent
                        font.pixelSize: 11
                        font.weight: Font.Bold
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.undo()
                    }
                }
            }
        }

        ShortcutOverlay {
            id: shortcutOverlay
            visible: win.helpVisible
            onCloseRequested: win.helpVisible = false
        }

        SettingsDialog {
            id: settingsDialog
            objectName: "settingsDialogObj"
            colorResolver: win.resolveColor
        }
    }
}
