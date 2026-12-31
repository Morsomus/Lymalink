/////////////////////////////////////////////////////////
// File: Settings.qml
// Date: 2026-05-02
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Settings page.
/////////////////////////////////////////////////////////

import Lymalink
import app.themes 1.0
import app.settings 1.0

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Window
import QtCore as QtCore

Item {
    id: id_root

    // Internals _____________________________________________
    property string pendingSteamWebApiKey: ""
    property string aiAssistantApiKeyStatus: ""
    property string aiAssistantTranscriptionApiKeyStatus: ""
    property string achievementTransportStatus: ""
    property string pendingAchievementImportPath: ""
    property string customDatabasePathStatus: ""
    property var achievementImportConflicts: []
    readonly property bool backendServiceReady: typeof ctxBackendService !== "undefined" && ctxBackendService !== null
    readonly property bool backendServiceStarting: backendServiceReady && ctxBackendService.serviceStarting
    readonly property bool backendServiceHealthy: backendServiceReady && ctxBackendService.serviceActive && ctxBackendService.serviceAvailable
    readonly property bool backendServiceEnabled: backendServiceReady && ctxBackendService.serviceEnabled
    readonly property int backendServiceState: backendServiceStarting ? 3 : (backendServiceHealthy ? (backendServiceEnabled ? 2 : 1) : 0)
    readonly property var activeTargetIds: backendServiceReady ? ctxBackendService.activeTargetIds : []
    readonly property bool hasActiveTarget: activeTargetIds.length > 0
    readonly property var overlayPositionValues: ["top-left", "top-center", "top-right", "bottom-right", "bottom-center", "bottom-left"]
    readonly property var overlayPositionLabels: [qsTr("Top-left"), qsTr("Top-center"), qsTr("Top-right"), qsTr("Bottom-right"), qsTr("Bottom-center"), qsTr("Bottom-left")]
    readonly property var overlayExitAnimationValues: ["slide-out", "fade-out"]
    readonly property var overlayExitAnimationLabels: [qsTr("Slide out"), qsTr("Fade out")]
    readonly property var aiAssistantLanguageOptions: [
        { value: "auto", answer: "auto", label: qsTr("Auto") },
        { value: "en", answer: "English", label: qsTr("English") },
        { value: "fi", answer: "Finnish", label: qsTr("Finnish") },
        { value: "sv", answer: "Swedish", label: qsTr("Swedish") },
        { value: "no", answer: "Norwegian", label: qsTr("Norwegian") },
        { value: "da", answer: "Danish", label: qsTr("Danish") },
        { value: "de", answer: "German", label: qsTr("German") },
        { value: "fr", answer: "French", label: qsTr("French") },
        { value: "es", answer: "Spanish", label: qsTr("Spanish") },
        { value: "pt", answer: "Portuguese", label: qsTr("Portuguese") },
        { value: "it", answer: "Italian", label: qsTr("Italian") },
        { value: "nl", answer: "Dutch", label: qsTr("Dutch") },
        { value: "pl", answer: "Polish", label: qsTr("Polish") },
        { value: "uk", answer: "Ukrainian", label: qsTr("Ukrainian") },
        { value: "ru", answer: "Russian", label: qsTr("Russian") },
        { value: "tr", answer: "Turkish", label: qsTr("Turkish") },
        { value: "ar", answer: "Arabic", label: qsTr("Arabic") },
        { value: "hi", answer: "Hindi", label: qsTr("Hindi") },
        { value: "zh", answer: "Chinese", label: qsTr("Chinese") },
        { value: "ja", answer: "Japanese", label: qsTr("Japanese") },
        { value: "ko", answer: "Korean", label: qsTr("Korean") }
    ]
    readonly property var steamImportAutoSyncIntervalOptions: [15, 30, 60, 180, 360, 720, 1440]
    readonly property var aiAssistantApiKeyDurationOptions: [1, 3, 7, 14, 30, 60]
    readonly property var emulatorTargetDetailsMetaOptions: [
        { value: "status", label: qsTr("Status") },
        { value: "type", label: qsTr("Type") },
        { value: "playtime", label: qsTr("Playtime") },
        { value: "lastPlayed", label: qsTr("Last played") },
        { value: "recentUnlock", label: qsTr("Recent unlock") },
        { value: "customPath", label: qsTr("Custom path") },
        { value: "achievementData", label: qsTr("Achievement data") }
    ]
    readonly property var steamTargetDetailsMetaOptions: [
        { value: "type", label: qsTr("Type") },
        { value: "playtime", label: qsTr("Playtime") },
        { value: "lastPlayed", label: qsTr("Last played") },
        { value: "recentUnlock", label: qsTr("Recent unlock") }
    ]

    signal achievementImportCompleted(var addedTargets)

    function saveAIAssistantSetting(key, value) {
        const saved = ctxSettings.SaveValue(key, value)
        if (saved && backendServiceReady) {
            ctxBackendService.ReloadConfig()
        }
        return saved
    }

    function saveAIAssistantMaxTokens() {
        if (id_aiAssistantMaxTokens.text === "" || id_aiAssistantMaxTokens.acceptableInput) {
            if (id_aiAssistantMaxTokens.text !== ctxSettings.aiAssistantMaxTokens) {
                id_root.saveAIAssistantSetting(Settings.AIAssistantMaxTokens, id_aiAssistantMaxTokens.text)
            }
        }
        id_aiAssistantMaxTokens.text = Qt.binding(function() { return ctxSettings.aiAssistantMaxTokens })
    }

    function saveAIAssistantOverlayWidth() {
        if (id_aiAssistantOverlayWidth.acceptableInput) {
            const value = Math.max(380, Math.min(1000, Number(id_aiAssistantOverlayWidth.text)))
            if (value !== ctxSettings.aiAssistantOverlayWidth) {
                id_root.saveAIAssistantSetting(Settings.AIAssistantOverlayWidth, value)
            }
        }
        id_aiAssistantOverlayWidth.text = Qt.binding(function() { return String(ctxSettings.aiAssistantOverlayWidth) })
    }

    function saveAIAssistantOverlayHeight() {
        if (id_aiAssistantOverlayHeight.acceptableInput) {
            const value = Math.max(340, Math.min(900, Number(id_aiAssistantOverlayHeight.text)))
            if (value !== ctxSettings.aiAssistantOverlayHeight) {
                id_root.saveAIAssistantSetting(Settings.AIAssistantOverlayHeight, value)
            }
        }
        id_aiAssistantOverlayHeight.text = Qt.binding(function() { return String(ctxSettings.aiAssistantOverlayHeight) })
    }

    function saveAIAssistantOverlayDuration() {
        if (id_aiAssistantOverlayDuration.acceptableInput) {
            const value = Math.max(1, Math.min(600, Number(id_aiAssistantOverlayDuration.text))) * 1000
            if (value !== ctxSettings.aiAssistantOverlayDurationMs) {
                id_root.saveAIAssistantSetting(Settings.AIAssistantOverlayDurationMs, value)
            }
        }
        id_aiAssistantOverlayDuration.text = Qt.binding(function() { return String(Math.round(ctxSettings.aiAssistantOverlayDurationMs / 1000)) })
    }

    function beginAIAssistantShortcutCapture() {
        if (id_aiAssistantShortcut.captureRequested) {
            return
        }
        id_aiAssistantShortcut.captureRequested = true
        id_aiAssistantShortcut.capturing = false
        id_aiAssistantShortcut.candidate = ""
        id_aiAssistantShortcut.candidateKey = 0
        id_aiAssistantShortcut.candidateDown = false
        id_aiAssistantShortcut.forceActiveFocus()
        ctxBackendService.SetAIAssistantShortcutCapture(true)
    }

    function cancelAIAssistantShortcutCapture() {
        if (!id_aiAssistantShortcut.captureRequested) {
            return
        }
        id_aiAssistantShortcut.captureRequested = false
        id_aiAssistantShortcut.capturing = false
        id_aiAssistantShortcut.candidate = ""
        id_aiAssistantShortcut.candidateDown = false
        if (backendServiceHealthy) {
            ctxBackendService.SetAIAssistantShortcutCapture(false)
        }
    }

    function saveSteamWebApiKey(apiKey, passcode) {
        ctxSettings.SetTempEncryptionKey(passcode)
        if (ctxSettings.SaveValue(Settings.SteamWebApiKey, apiKey)) {
            id_webApiKeyInput.completeApply(apiKey)
        }
    }

    function saveAIAssistantApiKey(apiKey, transcription) {
        const statusProperty = transcription ? "aiAssistantTranscriptionApiKeyStatus" : "aiAssistantApiKeyStatus"
        const duration = transcription ? id_aiAssistantTranscriptionApiKeyDuration : id_aiAssistantApiKeyDuration
        const input = transcription ? id_aiAssistantTranscriptionApiKeyInput : id_aiAssistantApiKeyInput
        id_root[statusProperty] = ""
        if (apiKey.trim().length > 0 && duration.currentIndex < 0) {
            id_root[statusProperty] = qsTr("Select when the saved key expires in Lymalink.")
            return
        }

        const value = apiKey.trim().length === 0 ? "reset" : {
            "apiKey": apiKey,
            "durationDays": aiAssistantApiKeyDurationOptions[duration.currentIndex]
        }
        if (!saveAIAssistantSetting(transcription ? Settings.AIAssistantTranscriptionApiKey : Settings.AIAssistantApiKey, value)) {
            id_root[statusProperty] = qsTr("API key could not be saved.")
            return
        }

        input.completeApply(apiKey.trim())
        duration.currentIndex = -1
    }

    function aiAssistantApiKeyExpiryText(transcription) {
        const expiresAt = transcription ? ctxSettings.aiAssistantTranscriptionApiKeyExpiresAt : ctxSettings.aiAssistantApiKeyExpiresAt
        if (expiresAt <= 0) {
            return ""
        }
        if (expiresAt <= Date.now() / 1000) {
            return qsTr("Expired. Enter the API key again.")
        }
        return qsTr("Active until %1.").arg(Qt.formatDateTime(new Date(expiresAt * 1000), Qt.DefaultLocaleShortDate))
    }

    function steamImportAutoSyncExpiryText() {
        if (!ctxSettings.steamImportAutoSyncEnabled || ctxSettings.steamImportAutoSyncExpiresAt <= 0) {
            return ""
        }

        const expires = new Date(ctxSettings.steamImportAutoSyncExpiresAt * 1000)
        return qsTr("Active until %1.").arg(Qt.formatDateTime(expires, Qt.DefaultLocaleShortDate))
    }

    function steamImportAutoSyncLastSyncText() {
        if (!ctxSettings.steamImportAutoSyncEnabled || ctxSettings.steamImportAutoSyncLastSyncedAt <= 0) {
            return ""
        }

        const syncedAt = new Date(ctxSettings.steamImportAutoSyncLastSyncedAt * 1000)
        return qsTr("Last sync %1.").arg(Qt.formatDateTime(syncedAt, Qt.DefaultLocaleShortDate))
    }

    function steamImportAutoSyncIntervalLabel(value) {
        if (value < 60) {
            return qsTr("%1 minutes").arg(value)
        }

        const hours = value / 60
        return hours === 1 ? qsTr("1 hour") : qsTr("%1 hours").arg(hours)
    }

    function fileUrlToPath(fileUrl) {
        if (OS_WIN) {
            return decodeURIComponent(fileUrl.toString().replace(/^file:\/\/\//, ""))
        }

        return decodeURIComponent(fileUrl.toString().replace("file://", ""))
    }

    function defaultAchievementExportName() {
        const today = new Date()
        const year = today.getFullYear()
        const month = String(today.getMonth() + 1).padStart(2, "0")
        const day = String(today.getDate()).padStart(2, "0")
        return "lymalink-achievements-export-%1-%2-%3.json".arg(year).arg(month).arg(day)
    }

    function setAchievementTransportStatus(message) {
        achievementTransportStatus = message
    }

    function setCustomDatabasePathStatus(message) {
        customDatabasePathStatus = message
    }

    function verifyCustomDatabasePath() {
        const path = id_customDatabasePathInput.text.trim()
        const result = ctxSettings.VerifyCustomDatabasePath(path)
        if (result.success) {
            setCustomDatabasePathStatus(result.databaseExists ? qsTr("Database found at the custom location and verified successfully.") : qsTr("Custom database location is valid and ready for a new database."))
        } else {
            setCustomDatabasePathStatus(qsTr("Database verification failed: %1").arg(result.error))
        }
        return result.success
    }

    function applyCustomDatabasePath() {
        const path = id_customDatabasePathInput.text.trim()
        if (path.length > 0 && !verifyCustomDatabasePath()) {
            return
        }

        ctxLymalink.CancelSteamHydration()

        if (path.length > 0 && !ctxLymalink.InitializeCustomDatabasePath(path)) {
            setCustomDatabasePathStatus(qsTr("Couldn't initialize database location: %1").arg(ctxLymalink.GetLastOperationError()))
            return
        }

        if (ctxSettings.SaveCustomDatabasePath(path)) {
            setCustomDatabasePathStatus(qsTr("Database location saved. Restarting Lymalink and the background service..."))
            id_customDatabaseRestartTimer.restart()
        } else {
            setCustomDatabasePathStatus(qsTr("Couldn't save database location."))
        }
    }

    function exportAchievements(filePath) {
        const result = ctxDataTransporter.ExportAchievements(filePath)
        if (result.success) {
            setAchievementTransportStatus(qsTr("Exported %1 games and %2 achievements to %3")
                .arg(result.exportedGameCount)
                .arg(result.exportedAchievementCount)
                .arg(result.filePath))
        } else {
            setAchievementTransportStatus(qsTr("Export failed: %1").arg(result.error))
        }
    }

    function previewAchievementImport(filePath) {
        achievementImportConflicts = []
        pendingAchievementImportPath = ""

        const result = ctxDataTransporter.PreviewAchievementImport(filePath)
        if (!result.success) {
            setAchievementTransportStatus(qsTr("Import failed: %1").arg(result.error))
            return
        }

        pendingAchievementImportPath = filePath
        achievementImportConflicts = result.conflicts || []
        if (achievementImportConflicts.length === 0) {
            importAchievements(filePath, [])
            return
        }

        id_achievementImportConflictPopup.openConflicts(achievementImportConflicts)
    }

    function importAchievements(filePath, decisions) {
        const result = ctxDataTransporter.ImportAchievements(filePath, decisions)
        if (result.success) {
            pendingAchievementImportPath = ""
            achievementImportConflicts = []
            setAchievementTransportStatus(qsTr("Imported %1 targets and %2 achievements. Added %3, merged %4, replaced %5.")
                .arg(result.importedGameCount)
                .arg(result.importedAchievementCount)
                .arg(result.addedGameCount)
                .arg(result.mergedGameCount)
                .arg(result.replacedGameCount))
            id_root.achievementImportCompleted(result.addedTargets || [])
        } else {
            setAchievementTransportStatus(qsTr("Import failed: %1").arg(result.error))
        }
    }

    function overlayPositionIndex(value) {
        for (let i = 0; i < overlayPositionValues.length; ++i) {
            if (overlayPositionValues[i] === value) {
                return i
            }
        }
        return 3
    }

    function overlayExitAnimationIndex(value) {
        for (let i = 0; i < overlayExitAnimationValues.length; ++i) {
            if (overlayExitAnimationValues[i] === value) {
                return i
            }
        }
        return 0
    }

    function colorStyleLabel(value) {
        switch (value) {
            case -2: return qsTr("Grayscale")
            case -1: return qsTr("Disabled")
            case 0: return qsTr("Gold")
            case 1: return qsTr("Blue")
            case 2: return qsTr("Purple")
            case 3: return qsTr("Emerald")
            case 4: return qsTr("Ember")
            case 5: return qsTr("Frost")
        }
        return qsTr("Blue")
    }

    function saveProgressBarSelection(value) {
        ctxSettings.SaveValue(Settings.ProgressBarColorStyle, value)
    }

    function saveProgressFrameSelection(value) {
        ctxSettings.SaveValue(Settings.ProgressFrameColorStyle, value)
    }

    function saveTargetTypeBadgeSelection(value) {
        ctxSettings.SaveValue(Settings.TargetTypeBadgeColorStyle, value)
    }

    function saveDashboardRowsPerPage(slider, key, savedValue) {
        const rowCount = Math.round(slider.value)
        if (!slider.pressed && rowCount !== savedValue) {
            ctxSettings.SaveValue(key, rowCount)
        }
    }

    function targetDetailsMetaFieldEnabled(targetType, field) {
        const fields = targetType === "Steam"
            ? ctxSettings.targetDetailsSteamMetaFields
            : ctxSettings.targetDetailsEmulatorMetaFields
        return fields.indexOf(field) !== -1
    }

    function setTargetDetailsMetaFieldEnabled(targetType, field, enabled) {
        const fields = (targetType === "Steam"
            ? ctxSettings.targetDetailsSteamMetaFields
            : ctxSettings.targetDetailsEmulatorMetaFields).slice()
        const index = fields.indexOf(field)
        if (enabled && index === -1) {
            fields.push(field)
        } else if (!enabled && index !== -1) {
            fields.splice(index, 1)
        } else {
            return
        }

        ctxSettings.SaveValue(targetType === "Steam" ? Settings.TargetDetailsSteamMetaFields : Settings.TargetDetailsEmulatorMetaFields, fields)
    }

    Connections {
        target: id_root.Window.window

        function onActiveChanged() {
            if (!id_root.Window.window.active) {
                id_root.cancelAIAssistantShortcutCapture()
            }
        }
    }

    Connections {
        target: ctxBackendService

        function onSignalAIAssistantInputStateChanged() {
            if (!id_aiAssistantShortcut.captureRequested) {
                return
            }
            if (ctxBackendService.aiAssistantShortcutCapture) {
                id_aiAssistantShortcut.capturing = true
            } else if (id_aiAssistantShortcut.capturing) {
                id_aiAssistantShortcut.captureRequested = false
                id_aiAssistantShortcut.capturing = false
                id_aiAssistantShortcut.candidate = ""
            }
        }
    }

    /////////////////////////////////////////////////////////////////////
    //////////////////////////// COMPONENTS /////////////////////////////
    /////////////////////////////////////////////////////////////////////

    // Component - Section header component
    component C_SettingsSection: ColumnLayout {
        id: id_sectionRoot

        property string title: ""
        property string infoText: ""
        property bool fullRowMode: false
        default property alias content: id_contentHost.data

        Layout.fillWidth: true
        spacing: 14

        RowLayout {
            spacing: 10

            // Section title
            Label {
                text: id_sectionRoot.title.toUpperCase()
                color: Themes.settings.colors.sectionTitle
                font.pixelSize: Themes.settings.fontSizes.sectionTitle
                font.bold: true
                font.letterSpacing: 1.2
            }

            // Section title tail
            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Themes.settings.colors.divider
            }
        }

        // Info text below section title
        Label {
            visible: id_sectionRoot.infoText !== ""
            text: id_sectionRoot.infoText
            Layout.fillWidth: true
            color: Themes.settings.colors.sectionInfo
            font.pixelSize: Themes.settings.fontSizes.sectionInfo
            wrapMode: Text.WordWrap
        }

        Item {
            id: id_contentHost
            
            visible: false
        }

        // Two columns on same row (2 x C_SettingRow)
        GridLayout {
            id: id_contentGrid

            visible: !id_sectionRoot.fullRowMode
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 64
            rowSpacing: 12
        }

        // Single column on same row (1 x C_SettingRow)
        ColumnLayout {
            id: id_rowSectionContent

            visible: id_sectionRoot.fullRowMode
            Layout.fillWidth: true
            spacing: 12
        }

        function applyContentLayout() {
            const target = id_sectionRoot.fullRowMode ? id_rowSectionContent : id_contentGrid
            const childrenToMove = id_contentHost.children.slice()
            for (let i = 0; i < childrenToMove.length; ++i) {
                childrenToMove[i].parent = target
            }
        }

        Component.onCompleted: Qt.callLater(applyContentLayout)
        onFullRowModeChanged: applyContentLayout()
    }

    // Component - Row for Single Settings Option
    component C_SettingRow: RowLayout {
        id: id_rowRoot

        property string label: ""
        property string tooltip: ""
        property int fixedWidthInt: 0

        Layout.preferredWidth: fixedWidthInt
        spacing: 12

        Label {
            visible: id_rowRoot.label !== ""
            text: id_rowRoot.label
            color: Themes.settings.colors.labelText
            font.pixelSize: Themes.settings.fontSizes.labelText
            
            Layout.fillWidth: visible && id_rowRoot.fixedWidthInt === 0
            Layout.minimumWidth: visible && fixedWidthInt !== 0 ? fixedWidthInt / 5 : 0
            
            elide: Text.ElideRight

            HoverHandler {
                id: id_labelHover
            }

            CustomTooltip {
                p_active: id_rowRoot.tooltip !== "" && id_labelHover.hovered
                p_delay: 600
                p_text: id_rowRoot.tooltip
            }
        }
    }

    // Component - Divider between setting rows
    component C_SettingDivider: Item {
        id: id_dividerRoot

        property int topPadding: 2
        property int bottomPadding: 2

        Layout.fillWidth: true
        Layout.columnSpan: 2
        Layout.preferredHeight: id_dividerRoot.topPadding + id_dividerLine.height + id_dividerRoot.bottomPadding

        Rectangle {
            id: id_dividerLine

            anchors {
                left: parent.left
                right: parent.right
                verticalCenter: parent.verticalCenter
            }
            height: 1
            color: Themes.settings.colors.subDivider
        }
    }

    // Component - Info box
    component C_InfoBox: ColumnLayout {
        id: id_infoBoxRoot

        // Optional legend rows: list of { color, opacity, label } objects
        // e.g. [ { color: "#4caf50", opacity: Themes.serviceIndicator.opacity.solid, label: "Active" }, ... ]
        property var legend: []
        property alias text: id_infoLabel.text

        Layout.fillWidth: true
        spacing: 0

        // Box body
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: id_infoBoxInner.implicitHeight + 20
            radius: 6
            color: Themes.settings.colors.infoBoxBackground
            border.width: 1
            border.color: Themes.settings.colors.infoBoxBorder

            ColumnLayout {
                id: id_infoBoxInner

                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    leftMargin: 14
                    rightMargin: 14
                    topMargin: 10
                }
                spacing: 12

                Label {
                    id: id_infoLabel
                    
                    Layout.fillWidth: true
                    color: Themes.settings.colors.sectionInfo
                    font.pixelSize: Themes.settings.fontSizes.sectionInfo
                    wrapMode: Text.WordWrap
                    lineHeight: 1.45
                }

                // Legend rows - rendered when legend is non-empty
                ColumnLayout {
                    visible: id_infoBoxRoot.legend.length > 0
                    Layout.fillWidth: true
                    spacing: 6

                    // Divider
                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: Themes.settings.colors.infoBoxBorder
                    }

                    Repeater {
                        model: id_infoBoxRoot.legend

                        RowLayout {
                            width: parent.width
                            spacing: 10

                            // Status dot
                            Rectangle {
                                id: id_infoLegendDot

                                Layout.preferredWidth: 12
                                Layout.preferredHeight: 12
                                Layout.alignment: Qt.AlignTop
                                Layout.topMargin: 2
                                radius: 6
                                color: modelData.color
                                opacity: modelData.hasOwnProperty("opacity") ? modelData.opacity : Themes.serviceIndicator.opacity.solid

                                SequentialAnimation on opacity {
                                    running: modelData.hasOwnProperty("breathing") && modelData.breathing
                                    loops: Animation.Infinite
                                    NumberAnimation {
                                        to: Themes.serviceIndicator.opacity.breathingLow
                                        duration: Themes.serviceIndicator.animation.breathingDuration
                                        easing.type: Easing.InOutSine
                                    }
                                    NumberAnimation {
                                        to: Themes.serviceIndicator.opacity.solid
                                        duration: Themes.serviceIndicator.animation.breathingDuration
                                        easing.type: Easing.InOutSine
                                    }
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                text: modelData.label
                                color: Themes.settings.colors.sectionInfo
                                font.pixelSize: Themes.settings.fontSizes.sectionInfo
                                wrapMode: Text.WordWrap
                                lineHeight: 1.35
                            }
                        }
                    }

                    Item {
                        Layout.preferredHeight: 2
                    }
                }
            }
        }
    }

    component C_TextField: CustomTextField {
        Keys.onReturnPressed: focus = false
        Keys.onEnterPressed: focus = false
        Keys.onEscapePressed: focus = false
    }

    // Component - Input field
    component C_ApplyInput: RowLayout {
        id: id_maskedInputRoot

        property alias inputText: id_input.text
        property bool enableMasking: false
        property bool initiallyMasked: false
        property string maskedText: "**********"
        property int fieldWidth: 280
        property int fieldHeight: 32
        property int flashDuration: 550
        property bool completeOnApply: true
        signal applyClicked(string text)

        spacing: 8
        onInitiallyMaskedChanged: {
            if (!initiallyMasked) {
                id_input.text = ""
                id_inputFrame.masked = false
            }
        }

        Rectangle {
            id: id_inputFrame

            property bool masked: id_maskedInputRoot.initiallyMasked
            property real flashOpacity: 0.0

            function beginEditing() {
                masked = false
                id_input.forceActiveFocus()
            }

            Layout.preferredWidth: id_maskedInputRoot.fieldWidth
            Layout.preferredHeight: id_maskedInputRoot.fieldHeight
            radius: 6
            color: "transparent"
            border.width: 1
            border.color: Themes.settings.colors.divider
            clip: true

            TextInput {
                id: id_input

                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                verticalAlignment: TextInput.AlignVCenter
                color: Themes.settings.colors.labelText
                font.pixelSize: Themes.settings.fontSizes.labelText
                selectByMouse: true
                visible: !id_inputFrame.masked
                clip: true
                Keys.onReturnPressed: focus = false
                Keys.onEnterPressed: focus = false
                Keys.onEscapePressed: focus = false
            }

            Label {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                verticalAlignment: Text.AlignVCenter
                color: Themes.settings.colors.labelText
                font.pixelSize: Themes.settings.fontSizes.labelText
                text: id_maskedInputRoot.maskedText
                visible: id_inputFrame.masked
            }

            TapHandler {
                enabled: id_inputFrame.masked
                onTapped: id_inputFrame.beginEditing()
            }

            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: Themes.settings.colors.applyFlash
                opacity: id_inputFrame.flashOpacity
            }
        }

        function completeApply(submittedText) {
            if (id_maskedInputRoot.enableMasking && submittedText.length > 0) {
                id_input.text = ""
                id_inputFrame.masked = true
                id_flashAnim.restart()
            } else {
                id_inputFrame.masked = false
                id_flashAnim.restart()
            }
        }

        CustomButton {
            text: qsTr("Apply")
            onClicked: {
                const submittedText = id_input.text
                id_maskedInputRoot.applyClicked(submittedText)

                if (id_maskedInputRoot.completeOnApply) {
                    id_maskedInputRoot.completeApply(submittedText)
                }
            }
        }

        NumberAnimation {
            id: id_flashAnim

            target: id_inputFrame
            property: "flashOpacity"
            from: 0.45
            to: 0.0
            duration: id_maskedInputRoot.flashDuration
        }
    }

    /////////////////////////////////////////////////////////////////////
    ////////////////////////////// PUBLIC ///////////////////////////////
    /////////////////////////////////////////////////////////////////////

    // Confirmation popup for API key passcode
    ConfirmationPopup {
        id: id_apiKeyConfirmationPopup

        p_title: qsTr("Protect API Key")
        p_description: qsTr("Set a passcode to encrypt this Steam Web API key before saving it.\n\nThe API key will be saved to: %1").arg(ctxSettings.GetConfigFilePath())
        p_confirmText: qsTr("Encrypt and Save")
        p_verificationMode: true
        onCanceled: id_root.pendingSteamWebApiKey = ""
        onClosed: id_root.pendingSteamWebApiKey = ""
        onConfirmed: (passcode) => {
            id_root.saveSteamWebApiKey(id_root.pendingSteamWebApiKey, passcode)
            id_root.pendingSteamWebApiKey = ""
        }
    }

    SteamImportAutoSyncPopup {
        id: id_steamImportAutoSyncActivationPopup

        onActivationCanceled: ctxSettings.SaveValue(Settings.SteamImportAutoSyncEnabled, false)
    }

    MarkdownDocumentPopup {
        id: id_markdownDocumentPopup
    }

    ConflictResolutionPopup {
        id: id_achievementImportConflictPopup

        p_title: qsTr("Import Existing Targets")
        p_description: qsTr("The imported data contains targets that already exist in your library.\nChoose how each target should be handled:\n\n" +
            "Merge: Adds missing achievements, raises progress only, unlocks locked achievements, keeps existing unlock dates, and updates playtime only when imported playtime is higher.\n\n" +
            "Replace: Removes all existing achievements, metadata, including playtime and replaces them with the imported data.")
        p_mergeText: qsTr("Merge")
        p_replaceText: qsTr("Replace")
        p_cancelText: qsTr("Cancel")
        p_confirmText: qsTr("Import")

        onCanceled: {
            ctxDataTransporter.ClearAchievementImportPreview()
            id_root.pendingAchievementImportPath = ""
            id_root.achievementImportConflicts = []
            id_root.setAchievementTransportStatus("")
            id_achievementImportConflictPopup.reset()
        }

        onConfirmed: function(decisions) {
            const path = id_root.pendingAchievementImportPath
            id_root.achievementImportConflicts = []
            id_achievementImportConflictPopup.reset()
            id_root.importAchievements(path, decisions)
        }
    }

    FileDialog {
        id: id_customNotificationSoundDialog

        title: qsTr("Select notification sound")
        fileMode: FileDialog.OpenFile
        nameFilters: OS_WIN
            ? [qsTr("Audio files (*.ogg *.wav *.mp3 *.flac)")]
            : [qsTr("Audio files (*.ogg *.wav)")]
        onAccepted: {
            const soundPath = id_root.fileUrlToPath(selectedFile)
            if (ctxSettings.SaveValue(Settings.CustomNotificationSoundPath, soundPath) && id_root.backendServiceReady) {
                ctxBackendService.ReloadConfig()
            }
        }
    }

    FolderDialog {
        id: id_customDatabasePathDialog

        title: qsTr("Select folder for custom database location")
        onAccepted: {
            id_customDatabasePathInput.text = id_root.fileUrlToPath(selectedFolder)
            id_root.setCustomDatabasePathStatus("")
        }
    }

    Timer {
        id: id_customDatabaseRestartTimer

        interval: 800
        repeat: false
        onTriggered: {
            if (id_root.backendServiceReady) {
                ctxBackendService.StopService(true)
            }
            if (!ctxLymalink.RestartApplication()) {
                id_root.setCustomDatabasePathStatus(qsTr("Database location saved, but Lymalink could not restart automatically. Please restart Lymalink and the background service manually."))
            }
        }
    }

    FileDialog {
        id: id_achievementExportDialog

        title: qsTr("Export emulator achievements")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        currentFile: QtCore.StandardPaths.writableLocation(QtCore.StandardPaths.DocumentsLocation) + "/" + id_root.defaultAchievementExportName()
        nameFilters: [qsTr("JSON files (*.json)")]
        onAccepted: id_root.exportAchievements(id_root.fileUrlToPath(selectedFile))
    }

    FileDialog {
        id: id_achievementImportDialog

        title: qsTr("Import emulator achievements")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("JSON files (*.json)")]
        onAccepted: id_root.previewAchievementImport(id_root.fileUrlToPath(selectedFile))
    }

    // Fixed page header
    Item {
        id: id_fixedHeader

        anchors.top: parent.top
        anchors.topMargin: 48
        anchors.left: parent.left
        anchors.right: parent.right
        height: id_fixedHeaderLayout.implicitHeight

        ColumnLayout {
            id: id_fixedHeaderLayout

            anchors.left: parent.left
            anchors.leftMargin: 40
            anchors.right: parent.right
            anchors.rightMargin: 40
            spacing: 20

            Label {
                Layout.fillWidth: true
                text: qsTr("Settings")
                font.pixelSize: Themes.dashboardToolbar.fontSizes.title
                font.bold: true
                color: Themes.dashboardToolbar.colors.titleText
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Themes.dashboard.colors.divider
            }
        }
    }

    KeyboardNavigation {
        p_scrollView: id_settingsScrollView
    }

    // Page
    ScrollView {
        id: id_settingsScrollView

        anchors.top: id_fixedHeader.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: CustomScrollBar {
            id: id_verticalScrollBar

            policy: ScrollBar.AsNeeded
            p_rightMargin: 10
        }
        contentHeight: id_contentLayout.height
        clip: true

        Component.onCompleted: {
            contentItem.boundsBehavior = Flickable.StopAtBounds
            id_verticalScrollBar.parent = id_settingsScrollView
            id_verticalScrollBar.anchors.top = id_settingsScrollView.top
            id_verticalScrollBar.anchors.bottom = id_settingsScrollView.bottom
            id_verticalScrollBar.anchors.right = id_settingsScrollView.right
        }

        Item {
            width: parent.width
            height: id_contentLayout.implicitHeight

            ColumnLayout {
                id: id_contentLayout

                // Pin to left with fixed margins, cap width on the right
                anchors.left: parent.left
                anchors.leftMargin: 40
                anchors.right: parent.right
                anchors.rightMargin: Math.max(60, parent.width - 40 - 1020)

                Item {
                    Layout.preferredHeight: 24
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 36

                    // Appearance
                    C_SettingsSection {
                        title: qsTr("Appearance")

                        C_SettingRow {
                            label: qsTr("Theme")
                            tooltip: qsTr("Controls the application's color theme")
                            CustomComboBox {
                                p_tooltipText: qsTr("Controls the application's color theme")
                                model: ["system", "dark", "light"]
                                currentIndex: Math.max(0, model.indexOf(ctxSettings.theme))
                                implicitWidth: 140
                                p_textFromValue: function(value, index) {
                                    switch (value) {
                                        case "system": return qsTr("System")
                                        case "dark": return qsTr("Dark")
                                        case "light": return qsTr("Light")
                                    }
                                    return qsTr("System")
                                }
                                onActivated: (index) => ctxSettings.SaveValue(Settings.Theme, model[index])
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Color theme")
                            tooltip: qsTr("Select color theme for the application")
                            CustomComboBox {
                                p_tooltipText: qsTr("Select color theme for the application")
                                model: [0, 1, 2, 3, 4, 5]
                                currentIndex: Math.max(0, model.indexOf(ctxSettings.globalColorStyle))
                                implicitWidth: 150
                                p_textFromValue: function(value, index) {
                                    switch (value) {
                                        case 0: return qsTr("Gold")
                                        case 1: return qsTr("Blue")
                                        case 2: return qsTr("Purple")
                                        case 3: return qsTr("Emerald")
                                        case 4: return qsTr("Ember")
                                        case 5: return qsTr("Frost")
                                    }
                                    return qsTr("Gold")
                                }
                                onActivated: (index) => ctxSettings.SaveValue(Settings.GlobalColorStyle, model[index])
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Language")
                            tooltip: qsTr("Sets the application's display language")
                            CustomComboBox {
                                p_tooltipText: qsTr("Sets the application's display language")
                                model: ["English"] //, "Finnish", "Svenska"]
                                currentIndex: Math.max(0, model.indexOf(ctxSettings.language))
                                implicitWidth: 140
                                onActivated: (index) => ctxSettings.SaveValue(Settings.Language, model[index])
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Lymalink Logo")
                            tooltip: qsTr("Show or hide the Lymalink logo in the sidebar")
                            CustomSwitch {
                                checked: ctxSettings.showLymalinkLogo
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_logoSwitchHover }
                                CustomTooltip {
                                    p_active: id_logoSwitchHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Show or hide the Lymalink logo in the sidebar")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.ShowLymalinkLogo, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Window size")
                            tooltip: qsTr("Reset the main window size to its default dimensions")

                            CustomButton {
                                Layout.preferredWidth: 140
                                text: qsTr("Reset to default")
                                p_tooltipText: qsTr("Reset the main window size to its default dimensions")
                                onClicked: {
                                    const win = id_root.Window.window
                                    if (!win) {
                                        return
                                    }
                                    win.showNormal()
                                    win.width = ctxSettings.windowSizeXDefault
                                    win.height = ctxSettings.windowSizeYDefault
                                }
                            }
                        }
                    }

                    // Interface
                    C_SettingsSection {
                        title: qsTr("Interface")

                        C_SettingRow {
                            label: qsTr("Close to tray")
                            tooltip: qsTr("When closing the window, minimize the application to the system tray instead of exiting")
                            ColumnLayout {
                                spacing: 4

                                CustomSwitch {
                                    enabled: ctxSysTray.available
                                    checked: ctxSettings.closeToTray && ctxSysTray.available
                                    text: checked && enabled ? qsTr("Enabled") : qsTr("Disabled")
                                    HoverHandler { id: id_trayHover }
                                    CustomTooltip {
                                        p_active: id_trayHover.hovered
                                        p_delay: 600
                                        p_text: ctxSysTray.available
                                            ? qsTr("When closing the window, minimize the application to the system tray instead of exiting")
                                            : qsTr("System tray is not available in this desktop session")
                                    }
                                    onToggled: ctxSettings.SaveValue(Settings.CloseToTray, checked)
                                }

                                Label {
                                    visible: !ctxSysTray.available
                                    Layout.maximumWidth: 260
                                    text: qsTr("System tray is unavailable. On GNOME, enable an AppIndicator/KStatusNotifier extension first.")
                                    color: Themes.settings.colors.sectionInfo
                                    font.pixelSize: Themes.settings.fontSizes.sectionInfo
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Collapse button")
                            tooltip: qsTr("Show a button for collapsing the sidebar")
                            CustomSwitch {
                                checked: ctxSettings.showCollapseButton
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_collapseButtonHover }
                                CustomTooltip {
                                    p_active: id_collapseButtonHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Show a button for collapsing the sidebar")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.ShowCollapseButton, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Close to tray notification")
                            tooltip: qsTr("Show system notification while closing to tray")
                            CustomSwitch {
                                enabled: ctxSettings.closeToTray && ctxSysTray.available
                                checked: ctxSettings.closeToTrayToast && enabled
                                text: checked && enabled ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_trayToastHover }
                                CustomTooltip {
                                    p_active: id_trayToastHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Show system notification while closing to tray")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.CloseToTrayToast, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Collapse border button")
                            tooltip: qsTr("Enable a hidden hover button on the edge of the sidebar for collapsing it")
                            CustomSwitch {
                                checked: ctxSettings.enableCollapseBorderButton
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_collapseBorderHover }
                                CustomTooltip {
                                    p_active: id_collapseBorderHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Enable a hidden hover button on the edge of the sidebar for collapsing it")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.EnableCollapseBorderButton, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Tooltips")
                            tooltip: qsTr("Show tooltips")
                            CustomSwitch {
                                checked: ctxSettings.showTooltips
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_tooltipsHover }
                                CustomTooltip {
                                    p_active: id_tooltipsHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Show tooltips")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.ShowTooltips, checked)
                            }
                        }
                    }

                    // Dashboard
                    C_SettingsSection {
                        title: qsTr("Dashboard")

                        C_SettingRow {
                            label: qsTr("Total achievements badge")
                            tooltip: qsTr("Show a badge in the top-right corner of a card displaying the total number of achievements")
                            CustomSwitch {
                                checked: ctxSettings.showTotalAchievementsBadge
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_achieveBadgeHover }
                                CustomTooltip {
                                    p_active: id_achieveBadgeHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Show a badge in the top-right corner of a card displaying the total number of achievements")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.ShowTotalAchievementsBadge, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Installation status badge")
                            tooltip: qsTr("Show a warning badge in the top-left corner of a card if the installation cannot be found")
                            CustomSwitch {
                                checked: ctxSettings.showInstallationStatusBadge
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_installIconHover }
                                CustomTooltip {
                                    p_active: id_installIconHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Show a warning badge in the top-left corner of a card if the installation cannot be found")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.ShowInstallationStatusBadge, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Target type badge")
                            // tooltip: qsTr("Show a badge on cards indicating whether the target is Custom, Steam Import, or Emulator")
                            tooltip: qsTr("Show a badge on cards indicating whether the target is Steam Import or Emulator")
                            CustomComboBox {
                                // p_tooltipText: qsTr("Show a badge on cards indicating whether the target is Custom, Steam Import, or Emulator")
                                p_tooltipText: qsTr("Show a badge on cards indicating whether the target is Steam Import or Emulator")
                                model: [-1, 0, 1, 2, 3, 4, 5]
                                currentIndex: Math.max(0, model.indexOf(ctxSettings.targetTypeBadgeColorStyle))
                                implicitWidth: 150
                                p_textFromValue: function(value, index) { return id_root.colorStyleLabel(value) }
                                onActivated: (index) => id_root.saveTargetTypeBadgeSelection(model[index])
                            }
                        }

                        C_SettingDivider {}

                        C_SettingRow {
                            label: qsTr("Progress frame")
                            tooltip: qsTr("Select color theme for the card progress frame, grayscale mode, or disable it")
                            CustomComboBox {
                                p_tooltipText: qsTr("Select color theme for the card progress frame, grayscale mode, or disable it")
                                model: [-1, -2, 0, 1, 2, 3, 4, 5]
                                currentIndex: Math.max(0, model.indexOf(ctxSettings.progressFrameColorStyle))
                                implicitWidth: 150
                                p_textFromValue: function(value, index) { return id_root.colorStyleLabel(value) }
                                onActivated: (index) => id_root.saveProgressFrameSelection(model[index])
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Progress frame completion animation")
                            tooltip: qsTr("Play a subtle breath animation on completed card progress frame - not available in grayscale mode")
                            CustomSwitch {
                                enabled: ctxSettings.progressFrameColorStyle >= 0
                                checked: ctxSettings.enableProgressFrameCompletionAnimation && enabled
                                text: checked && enabled ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_progressAnimHover }
                                CustomTooltip {
                                    p_active: id_progressAnimHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Play a subtle breath animation on completed card progress frame - not available in grayscale mode")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.EnableProgressFrameCompletionAnimation, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Progress bar")
                            tooltip: qsTr("Select color theme for the card progress bar, or disable it")
                            CustomComboBox {
                                p_tooltipText: qsTr("Select color theme for the card progress bar, or disable it")
                                model: [-1, 0, 1, 2, 3, 4, 5]
                                currentIndex: Math.max(0, model.indexOf(ctxSettings.progressBarColorStyle))
                                implicitWidth: 150
                                p_textFromValue: function(value, index) { return id_root.colorStyleLabel(value) }
                                onActivated: (index) => id_root.saveProgressBarSelection(model[index])
                            }
                        }

                        C_SettingDivider {}

                        C_SettingRow {
                            label: qsTr("Scrollable Card View")
                            tooltip: qsTr("Enable scrolling in card views. When disabled, each page fits complete rows into the window.")

                            CustomSwitch {
                                checked: ctxSettings.dashboardScrollableCardView
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                onToggled: ctxSettings.SaveValue(Settings.DashboardScrollableCardView, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Card rows per page")
                            tooltip: qsTr("Visible rows per page for all card views when scrolling is enabled")

                            CustomSlider {
                                id: id_dashboardCardRowsPerPage

                                from: 2
                                to: 15
                                stepSize: 1
                                value: ctxSettings.dashboardCardRowsPerPage
                                enabled: ctxSettings.dashboardScrollableCardView
                                Accessible.name: qsTr("Card rows per page")

                                onMoved: id_root.saveDashboardRowsPerPage(id_dashboardCardRowsPerPage, Settings.DashboardCardRowsPerPage, ctxSettings.dashboardCardRowsPerPage)
                                onPressedChanged: id_root.saveDashboardRowsPerPage(id_dashboardCardRowsPerPage, Settings.DashboardCardRowsPerPage, ctxSettings.dashboardCardRowsPerPage)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Scrollable List/Details View")
                            tooltip: qsTr("Enable scrolling in List and Details views. When disabled, each page fits complete rows into the window.")

                            CustomSwitch {
                                checked: ctxSettings.dashboardScrollableListDetailsView
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                onToggled: ctxSettings.SaveValue(Settings.DashboardScrollableListDetailsView, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Rows per page")
                            tooltip: qsTr("Visible rows per page for List and Details views when scrolling is enabled")

                            CustomSlider {
                                id: id_dashboardListDetailsRowsPerPage

                                from: 2
                                to: 50
                                stepSize: 1
                                value: ctxSettings.dashboardListDetailsRowsPerPage
                                enabled: ctxSettings.dashboardScrollableListDetailsView
                                Accessible.name: qsTr("List and Details rows per page")

                                onMoved: id_root.saveDashboardRowsPerPage(id_dashboardListDetailsRowsPerPage, Settings.DashboardListDetailsRowsPerPage, ctxSettings.dashboardListDetailsRowsPerPage)
                                onPressedChanged: id_root.saveDashboardRowsPerPage(id_dashboardListDetailsRowsPerPage, Settings.DashboardListDetailsRowsPerPage, ctxSettings.dashboardListDetailsRowsPerPage)
                            }
                        }
                    }

                    // Target Details
                    C_SettingsSection {
                        title: qsTr("Target details")

                        C_SettingRow {
                            label: qsTr("Cover size")
                            tooltip: qsTr("Select cover image size on the Target Details page")

                            CustomComboBox {
                                p_tooltipText: qsTr("Select cover image size on the Target Details page")
                                model: ["default", "medium", "large"]
                                currentIndex: Math.max(0, model.indexOf(ctxSettings.targetDetailsCoverSize))
                                implicitWidth: 140
                                p_textFromValue: function(value, index) {
                                    if (value === "medium") {
                                        return qsTr("Medium")
                                    }
                                    return value === "large" ? qsTr("Large") : qsTr("Default")
                                }
                                onActivated: (index) => ctxSettings.SaveValue(Settings.TargetDetailsCoverSize, model[index])
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Info panel style")
                            tooltip: qsTr("Select how Target Details information is displayed")

                            CustomComboBox {
                                p_tooltipText: qsTr("Select how Target Details information is displayed")
                                model: ["text", "panel", "expandable"]
                                currentIndex: model.indexOf(ctxSettings.targetDetailsInfoPanelStyle)
                                implicitWidth: 240
                                p_textFromValue: function(value, index) {
                                    if (value === "text") {
                                        return qsTr("Text info panel")
                                    }
                                    return value === "expandable" ? qsTr("Expandable info panel") : qsTr("Info panel")
                                }
                                onActivated: (index) => ctxSettings.SaveValue(Settings.TargetDetailsInfoPanelStyle, model[index])
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Dynamic achievement rows")
                            tooltip: qsTr("Achievement rows resize automatically to use available window space")
                            CustomSwitch {
                                checked: ctxSettings.enableDynamicAchievementRows
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_dynamicAchievementRows }
                                CustomTooltip {
                                    p_active: id_dynamicAchievementRows.hovered
                                    p_delay: 600
                                    p_text: qsTr("Achievement rows resize automatically to use available window space")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.EnableDynamicAchievementRows, checked)
                            }
                        }

                        C_SettingRow {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Label {
                                    text: qsTr("Emulator info fields")
                                    color: Themes.settings.colors.labelText
                                    font.pixelSize: Themes.settings.fontSizes.labelText
                                }

                                Flow {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: childrenRect.height
                                    spacing: 10

                                    Repeater {
                                        model: id_root.emulatorTargetDetailsMetaOptions

                                        CustomCheckBox {
                                            required property var modelData
                                            text: modelData.label
                                            checked: id_root.targetDetailsMetaFieldEnabled("Emulator", modelData.value)
                                            onToggled: id_root.setTargetDetailsMetaFieldEnabled("Emulator", modelData.value, checked)
                                        }
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Label {
                                    text: qsTr("Steam info fields")
                                    color: Themes.settings.colors.labelText
                                    font.pixelSize: Themes.settings.fontSizes.labelText
                                }

                                Flow {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: childrenRect.height
                                    spacing: 10

                                    Repeater {
                                        model: id_root.steamTargetDetailsMetaOptions

                                        CustomCheckBox {
                                            required property var modelData
                                            text: modelData.label
                                            checked: id_root.targetDetailsMetaFieldEnabled("Steam", modelData.value)
                                            onToggled: id_root.setTargetDetailsMetaFieldEnabled("Steam", modelData.value, checked)
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Updates
                    C_SettingsSection {
                        title: qsTr("Updates")

                        C_SettingRow {
                            label: qsTr("Check for updates automatically")
                            tooltip: qsTr("Check for available updates when the application starts")
                            CustomSwitch {
                                checked: ctxSettings.automaticUpdateChecksEnabled
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_automaticUpdateChecksHover }
                                CustomTooltip {
                                    p_active: id_automaticUpdateChecksHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Check for available updates when the application starts")
                                }
                                onToggled: ctxSettings.SaveValue(Settings.AutomaticUpdateChecksEnabled, checked)
                            }
                        }

                        C_SettingRow {}
                    }

                    // AI Assistant API
                    C_SettingsSection {
                        title: qsTr("AI Assistant API")

                        C_InfoBox {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true

                            text: qsTr(
                                    qsTr("Connect to local or external AI and speech transcription services for voice controlled AI assistance and web search.\n") +
                                    qsTr("Configure each service's API protocol, address, model and authentication as required.\n") +
                                    qsTr("Currently works on the desktop and over windowed applications.")
                                )
                        }

                        C_SettingRow {
                            label: qsTr("AI Assistant API")
                            tooltip: qsTr("Enable the voice assistant.")
                            CustomSwitch {
                                checked: ctxSettings.aiAssistantEnabled
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onToggled: id_root.saveAIAssistantSetting(Settings.AIAssistantEnabled, checked)
                            }
                        }

                        C_SettingRow {}

                        C_SettingDivider {
                            visible: ctxSettings.aiAssistantEnabled
                        }

                        C_SettingRow {
                            label: qsTr("AI API protocol")
                            tooltip: qsTr("API format supported by the AI service: Ollama Native or OpenAI Compatible.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomComboBox {
                                model: ["Ollama Native", "OpenAI Compatible"]
                                p_tooltipText: parent.tooltip
                                currentIndex: ctxSettings.aiAssistantProtocol === "openai" ? 1 : 0
                                implicitWidth: 180
                                onActivated: (index) => {
                                    const protocol = index === 0 ? "ollama" : "openai"
                                    ctxSettings.SaveValue(Settings.AIAssistantProtocol, protocol)
                                    ctxSettings.SaveValue(Settings.AIAssistantBaseUrl, index === 0 ? "http://localhost:11434/api" : "http://localhost:11434/v1")
                                    if (id_root.backendServiceReady) {
                                        ctxBackendService.ReloadConfig()
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Transcript API protocol")
                            tooltip: qsTr("API format supported by the transcription service.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomComboBox {
                                model: ["whisper.cpp", "OpenAI Compatible"]
                                currentIndex: ctxSettings.aiAssistantTranscriptionProtocol === "openai" ? 1 : 0
                                p_tooltipText: parent.tooltip
                                implicitWidth: 180
                                onActivated: (index) => {
                                    ctxSettings.SaveValue(Settings.AIAssistantTranscriptionProtocol, index === 0 ? "whispercpp" : "openai")
                                    ctxSettings.SaveValue(Settings.AIAssistantTranscriptionUrl, index === 0 ? "http://127.0.0.1:8080/inference" : "http://127.0.0.1:8080/v1/audio/transcriptions")
                                    if (index === 0) {
                                        ctxSettings.SaveValue(Settings.AIAssistantTranscriptionModel, "")
                                    } else if (ctxSettings.aiAssistantTranscriptionModel === "") {
                                        ctxSettings.SaveValue(Settings.AIAssistantTranscriptionModel, "whisper-1")
                                    }
                                    if (id_root.backendServiceReady) {
                                        ctxBackendService.ReloadConfig()
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("AI API address")
                            tooltip: qsTr("Base URL of the AI service. Common paths are /v1 for OpenAI Compatible and /api for Ollama Native.")
                            visible: ctxSettings.aiAssistantEnabled
                            C_TextField {
                                implicitWidth: 230
                                text: ctxSettings.aiAssistantBaseUrl
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onEditingFinished: {
                                    if (text !== ctxSettings.aiAssistantBaseUrl) {
                                        id_root.saveAIAssistantSetting(Settings.AIAssistantBaseUrl, text)
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Transcript API address")
                            tooltip: qsTr("Complete transcription URL, including /inference for whisper.cpp or /audio/transcriptions for OpenAI Compatible.")
                            visible: ctxSettings.aiAssistantEnabled
                            C_TextField {
                                implicitWidth: 230
                                text: ctxSettings.aiAssistantTranscriptionUrl
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onEditingFinished: {
                                    if (text !== ctxSettings.aiAssistantTranscriptionUrl) {
                                        id_root.saveAIAssistantSetting(Settings.AIAssistantTranscriptionUrl, text)
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("AI API key")
                            tooltip: qsTr("Authentication key for the AI service. Not required by services without authentication.")
                            visible: ctxSettings.aiAssistantEnabled
                            ColumnLayout {
                                spacing: 4

                                C_ApplyInput {
                                    id: id_aiAssistantApiKeyInput

                                    fieldWidth: 200
                                    enableMasking: true
                                    completeOnApply: false
                                    initiallyMasked: ctxSettings.aiAssistantApiKey !== ""
                                    onApplyClicked: (text) => id_root.saveAIAssistantApiKey(text, false)
                                }

                                Label {
                                    text: id_root.aiAssistantApiKeyStatus || id_root.aiAssistantApiKeyExpiryText(false)
                                    visible: text.length > 0
                                    color: Themes.settings.colors.sectionInfo
                                    font.pixelSize: Themes.settings.fontSizes.sectionInfo
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Transcript API key")
                            tooltip: qsTr("Authentication key for the transcription service. Leave empty when authentication is not required.")
                            visible: ctxSettings.aiAssistantEnabled
                            ColumnLayout {
                                spacing: 4
                                C_ApplyInput {
                                    id: id_aiAssistantTranscriptionApiKeyInput

                                    fieldWidth: 200
                                    enableMasking: true
                                    completeOnApply: false
                                    initiallyMasked: ctxSettings.aiAssistantTranscriptionApiKey !== ""
                                    onApplyClicked: (text) => id_root.saveAIAssistantApiKey(text, true)
                                }
                                Label {
                                    text: id_root.aiAssistantTranscriptionApiKeyStatus || id_root.aiAssistantApiKeyExpiryText(true)
                                    visible: text.length > 0
                                    color: Themes.settings.colors.sectionInfo
                                    font.pixelSize: Themes.settings.fontSizes.sectionInfo
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("AI API key expiry")
                            tooltip: qsTr("Time until Lymalink removes the saved key. Does not revoke the key at the AI service.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomComboBox {
                                id: id_aiAssistantApiKeyDuration

                                model: id_root.aiAssistantApiKeyDurationOptions
                                currentIndex: -1
                                displayText: currentIndex >= 0 ? qsTr("%1 days").arg(model[currentIndex]) : qsTr("Duration")
                                p_textFromValue: function(value, index) { return qsTr("%1 days").arg(value) }
                                p_tooltipText: parent.tooltip
                                implicitWidth: 180
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Transcript API key expiry")
                            tooltip: qsTr("Time until Lymalink removes the saved transcription key. Does not revoke the key at the service.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomComboBox {
                                id: id_aiAssistantTranscriptionApiKeyDuration

                                model: id_root.aiAssistantApiKeyDurationOptions
                                currentIndex: -1
                                displayText: currentIndex >= 0 ? qsTr("%1 days").arg(model[currentIndex]) : qsTr("Duration")
                                p_textFromValue: function(value, index) { return qsTr("%1 days").arg(value) }
                                p_tooltipText: parent.tooltip
                                implicitWidth: 180
                            }
                        }

                        C_SettingRow {
                            label: qsTr("AI Model")
                            tooltip: qsTr("Model name or ID accepted by the AI service.")
                            visible: ctxSettings.aiAssistantEnabled
                            C_TextField {
                                implicitWidth: 230
                                text: ctxSettings.aiAssistantModel
                                onEditingFinished: {
                                    if (text !== ctxSettings.aiAssistantModel) {
                                        id_root.saveAIAssistantSetting(Settings.AIAssistantModel, text)
                                    }
                                }
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Transcript Model")
                            tooltip: qsTr("Transcription model ID. whisper.cpp uses its server-loaded model.")
                            visible: ctxSettings.aiAssistantEnabled
                            C_TextField {
                                implicitWidth: 230
                                enabled: ctxSettings.aiAssistantTranscriptionProtocol === "openai"
                                text: ctxSettings.aiAssistantTranscriptionModel
                                placeholderText: enabled ? "whisper-1" : qsTr("Server-selected")
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onEditingFinished: {
                                    if (text !== ctxSettings.aiAssistantTranscriptionModel) {
                                        id_root.saveAIAssistantSetting(Settings.AIAssistantTranscriptionModel, text)
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("AI max tokens")
                            tooltip: qsTr("Maximum generated tokens per AI response. Leave empty for the service default. Must fit the model's supported limit.")
                            visible: ctxSettings.aiAssistantEnabled
                            C_TextField {
                                id: id_aiAssistantMaxTokens

                                implicitWidth: 80
                                text: ctxSettings.aiAssistantMaxTokens
                                placeholderText: qsTr("Default")
                                validator: RegularExpressionValidator { regularExpression: /^[1-9][0-9]*$/ }
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onEditingFinished: id_root.saveAIAssistantMaxTokens()
                                onActiveFocusChanged: {
                                    if (!activeFocus) {
                                        id_root.saveAIAssistantMaxTokens()
                                    }
                                }
                            }
                        }

                        C_SettingRow {}

                        C_SettingDivider {
                            visible: ctxSettings.aiAssistantEnabled
                        }

                        C_SettingRow {
                            label: qsTr("Microphone")
                            tooltip: qsTr("Recording device. Auto uses the system default, also used if the selected microphone is unavailable.")
                            visible: ctxSettings.aiAssistantEnabled
                            Timer {
                                interval: 5000
                                repeat: true
                                triggeredOnStart: true
                                running: ctxSettings.aiAssistantEnabled && id_root.visible && id_root.backendServiceHealthy
                                onTriggered: ctxBackendService.RequestAIAssistantInputState()
                            }
                            CustomComboBox {
                                implicitWidth: 230
                                enabled: id_root.backendServiceHealthy && ctxBackendService.aiAssistantInputAvailable
                                model: {
                                    const devices = [{ id: "", name: qsTr("Auto (system default)") }]
                                    if (id_root.backendServiceHealthy) {
                                        for (const device of ctxBackendService.aiAssistantMicrophones) {
                                            devices.push(device)
                                        }
                                    }
                                    return devices
                                }
                                currentIndex: {
                                    for (let i = 0; i < model.length; ++i) {
                                        if (model[i].id === ctxSettings.aiAssistantMicrophone) {
                                            return i
                                        }
                                    }
                                    return 0
                                }
                                p_textFromValue: function(value, index) { return value.name }
                                p_tooltipText: currentIndex === 0 && ctxSettings.aiAssistantMicrophone !== "" ? qsTr("The selected microphone is unavailable. The system default will be used.") : parent.tooltip
                                onActivated: (index) => id_root.saveAIAssistantSetting(Settings.AIAssistantMicrophone, model[index].id)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Push to Talk Key")
                            tooltip: qsTr("Hold to record a voice request - release to submit.")
                            visible: ctxSettings.aiAssistantEnabled
                            C_TextField {
                                id: id_aiAssistantShortcut

                                property bool captureRequested: false
                                property bool capturing: false
                                property string candidate: ""
                                property int candidateKey: 0
                                property bool candidateDown: false

                                implicitWidth: 230
                                enabled: ctxSettings.aiAssistantEnabled && id_root.backendServiceHealthy && ctxBackendService.aiAssistantInputAvailable
                                readOnly: true
                                selectByMouse: false
                                activeFocusOnPress: false
                                text: captureRequested ? (capturing ? (candidate || qsTr("Press push-to-talk key…"))
                                    : qsTr("Preparing key capture…"))
                                    : (ctxBackendService.aiAssistantShortcutDescription|| ctxBackendService.aiAssistantShortcutStatus || ctxSettings.aiAssistantHotkey)

                                onActiveFocusChanged: {
                                    if (!activeFocus) {
                                        id_root.cancelAIAssistantShortcutCapture()
                                    }
                                }
                                onVisibleChanged: {
                                    if (!visible) {
                                        id_root.cancelAIAssistantShortcutCapture()
                                    }
                                }
                                onEnabledChanged: {
                                    if (!enabled) {
                                        id_root.cancelAIAssistantShortcutCapture()
                                    }
                                }
                                Component.onDestruction: id_root.cancelAIAssistantShortcutCapture()

                                Timer {
                                    interval: 15000
                                    running: id_aiAssistantShortcut.captureRequested
                                    onTriggered: id_root.cancelAIAssistantShortcutCapture()
                                }

                                TapHandler {
                                    onTapped: id_root.beginAIAssistantShortcutCapture()
                                }

                                Keys.priority: Keys.BeforeItem
                                Keys.onShortcutOverride: (event) => { event.accepted = captureRequested }
                                Keys.onPressed: (event) => {
                                    if (!captureRequested) {
                                        event.accepted = false
                                        return
                                    }
                                    event.accepted = true
                                    if (event.isAutoRepeat) {
                                        return
                                    }
                                    if (event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab) {
                                        id_root.cancelAIAssistantShortcutCapture()
                                        event.accepted = false
                                        return
                                    }
                                    if (capturing && candidate === "") {
                                        candidate = ctxSettings.ShortcutFromKey(event.key, event.modifiers)
                                        if (candidate !== "") {
                                            candidateKey = event.key
                                            candidateDown = true
                                        }
                                    }
                                }
                                Keys.onReleased: (event) => {
                                    if (!capturing) {
                                        event.accepted = captureRequested
                                        return
                                    }
                                    event.accepted = true
                                    if (event.isAutoRepeat) {
                                        return
                                    }
                                    if (event.key === candidateKey) {
                                        candidateDown = false
                                    }
                                    const modifiers = Qt.ControlModifier | Qt.AltModifier | Qt.ShiftModifier | Qt.MetaModifier
                                    let heldModifiers = event.modifiers & modifiers
                                    if (event.key === Qt.Key_Control) {
                                        heldModifiers &= ~Qt.ControlModifier
                                    }
                                    if (event.key === Qt.Key_Alt) {
                                        heldModifiers &= ~Qt.AltModifier
                                    }
                                    if (event.key === Qt.Key_Shift) {
                                        heldModifiers &= ~Qt.ShiftModifier
                                    }
                                    if (event.key === Qt.Key_Meta) {
                                        heldModifiers &= ~Qt.MetaModifier
                                    }
                                    if (candidate !== "" && !candidateDown && heldModifiers === 0) {
                                        if (id_root.saveAIAssistantSetting(Settings.AIAssistantHotkey, candidate)) {
                                            id_root.cancelAIAssistantShortcutCapture()
                                            focus = false
                                        }
                                    }
                                }

                                HoverHandler { id: id_aiAssistantShortcutHover }
                                CustomTooltip {
                                    p_active: id_aiAssistantShortcutHover.hovered
                                    p_delay: 600
                                    p_text: (ctxBackendService.aiAssistantShortcutDescription === ""
                                        && ctxBackendService.aiAssistantShortcutStatus !== ""
                                        ? ctxBackendService.aiAssistantShortcutStatus + "\n" : "")
                                        + qsTr("Click, then press F1–F12, A–Z or 0–9 with optional Ctrl/Alt/Shift/Meta. Escape cancels.")
                                }

                            }
                        }

                        C_SettingRow {
                            label: qsTr("Spoken language")
                            tooltip: qsTr("Language used for speech recognition. Auto detects the spoken language.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomComboBox {
                                implicitWidth: 230
                                model: id_root.aiAssistantLanguageOptions
                                currentIndex: {
                                    for (let i = 0; i < model.length; ++i) {
                                        if (model[i].value === ctxSettings.aiAssistantSpokenLanguage) {
                                            return i
                                        }
                                    }
                                    return 0
                                }
                                p_textFromValue: function(value, index) { return value.label }
                                p_tooltipText: parent.tooltip
                                onActivated: (index) => id_root.saveAIAssistantSetting(Settings.AIAssistantSpokenLanguage, model[index].value)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Answer language")
                            tooltip: qsTr("Language of AI responses. Auto uses the language of the request.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomComboBox {
                                implicitWidth: 230
                                model: id_root.aiAssistantLanguageOptions
                                currentIndex: {
                                    for (let i = 0; i < model.length; ++i) {
                                        if (model[i].answer === ctxSettings.aiAssistantLanguage) {
                                            return i
                                        }
                                    }
                                    return 0
                                }
                                p_textFromValue: function(value, index) { return value.label }
                                p_tooltipText: parent.tooltip
                                onActivated: (index) => id_root.saveAIAssistantSetting(Settings.AIAssistantLanguage, model[index].answer)
                            }
                        }

                        C_SettingDivider {
                            visible: ctxSettings.aiAssistantEnabled
                        }

                        C_SettingRow {
                            label: qsTr("Web search")
                            tooltip: qsTr("Enable web searches and page reading for AI responses.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomSwitch {
                                checked: ctxSettings.aiAssistantWebEnabled
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onToggled: id_root.saveAIAssistantSetting(Settings.AIAssistantWebEnabled, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Show errors")
                            visible: ctxSettings.aiAssistantEnabled
                            tooltip: qsTr("Show errors in the assistant window.")
                            CustomSwitch {
                                checked: ctxSettings.aiAssistantShowErrors
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onToggled: id_root.saveAIAssistantSetting(Settings.AIAssistantShowErrors, checked)
                            }
                        }

                        C_SettingDivider {
                            visible: ctxSettings.aiAssistantEnabled
                        }

                        C_SettingRow {
                            label: qsTr("Overlay position")
                            tooltip: qsTr("Overlay position of the assistant window.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomComboBox {
                                model: id_root.overlayPositionValues
                                currentIndex: id_root.overlayPositionIndex(ctxSettings.aiAssistantOverlayPosition)
                                p_tooltipText: parent.tooltip
                                implicitWidth: 180
                                p_textFromValue: function(value, index) { return id_root.overlayPositionLabels[index] }
                                onActivated: (index) => id_root.saveAIAssistantSetting(Settings.AIAssistantOverlayPosition, model[index])
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Overlay theme")
                            tooltip: qsTr("Overlay color scheme.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomComboBox {
                                model: ["blue", "charcoal"]
                                p_tooltipText: parent.tooltip
                                currentIndex: ctxSettings.aiAssistantOverlayTheme === "charcoal" ? 1 : 0
                                implicitWidth: 180
                                p_textFromValue: function(value, index) { return index === 1 ? qsTr("Charcoal") : qsTr("Blue") }
                                onActivated: (index) => id_root.saveAIAssistantSetting(Settings.AIAssistantOverlayTheme, model[index])
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Overlay width (px)")
                            visible: ctxSettings.aiAssistantEnabled
                            tooltip: qsTr("Overlay width in logical pixels, limited to available screen space.")
                            C_TextField {
                                id: id_aiAssistantOverlayWidth

                                implicitWidth: 80
                                text: ctxSettings.aiAssistantOverlayWidth
                                validator: RegularExpressionValidator { regularExpression: /^-?[0-9]+$/ }
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onEditingFinished: id_root.saveAIAssistantOverlayWidth()
                                onActiveFocusChanged: {
                                    if (!activeFocus) {
                                        id_root.saveAIAssistantOverlayWidth()
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Maximum overlay height (px)")
                            visible: ctxSettings.aiAssistantEnabled
                            tooltip: qsTr("Maximum window height for responses and errors. Longer content scrolls within the window.")
                            C_TextField {
                                id: id_aiAssistantOverlayHeight

                                implicitWidth: 80
                                text: ctxSettings.aiAssistantOverlayHeight
                                validator: RegularExpressionValidator { regularExpression: /^-?[0-9]+$/ }
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onEditingFinished: id_root.saveAIAssistantOverlayHeight()
                                onActiveFocusChanged: {
                                    if (!activeFocus) {
                                        id_root.saveAIAssistantOverlayHeight()
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Autoscroll")
                            tooltip: qsTr("Automatically scroll answers after 3 seconds. Hovering stops scrolling.")
                            visible: ctxSettings.aiAssistantEnabled
                            CustomSwitch {
                                checked: ctxSettings.aiAssistantOverlayAutoScroll
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onToggled: id_root.saveAIAssistantSetting(Settings.AIAssistantOverlayAutoScroll, checked)
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Answer visibility (seconds)")
                            tooltip: qsTr("Display duration after automatic scrolling ends. Hovering pauses the countdown.")
                            visible: ctxSettings.aiAssistantEnabled
                            C_TextField {
                                id: id_aiAssistantOverlayDuration

                                implicitWidth: 80
                                text: Math.round(ctxSettings.aiAssistantOverlayDurationMs / 1000)
                                validator: RegularExpressionValidator { regularExpression: /^-?[0-9]+$/ }
                                CustomTooltip {
                                    p_active: parent.hovered
                                    p_delay: 600
                                    p_text: parent.parent.tooltip
                                }
                                onEditingFinished: id_root.saveAIAssistantOverlayDuration()
                                onActiveFocusChanged: {
                                    if (!activeFocus) {
                                        id_root.saveAIAssistantOverlayDuration()
                                    }
                                }
                            }
                        }
                    }

                    // Backend Service
                    C_SettingsSection {
                        title: qsTr("Background Service")

                        C_InfoBox {
                            Layout.columnSpan: 2 // span both grid columns
                            Layout.fillWidth: true

                            text: qsTr(
                                "Background Service controls achievement tracking in the background. When 'Track in Background' option is enabled, " +
                                "a system service keeps tracking and notifications active even after Lymalink is closed. " +
                                "When disabled, service is running and tracking achievements only while Lymalink is open."
                            )

                            legend: [
                                { color: Themes.serviceIndicator.colors.running, opacity: Themes.serviceIndicator.opacity.solid, label: qsTr("Background service is running independently. Achievement tracking and notifications work even when Lymalink is closed.") },
                                { color: Themes.serviceIndicator.colors.running, opacity: Themes.serviceIndicator.opacity.solid, breathing: true, label: qsTr("Background service is active and responding. Achievement tracking and notifications work only when Lymalink is open.") },
                                { color: Themes.serviceIndicator.colors.starting, opacity: Themes.serviceIndicator.opacity.solid, label: qsTr("Background service is starting. Tracking will resume when the service responds.") },
                                { color: Themes.serviceIndicator.colors.error, opacity: Themes.serviceIndicator.opacity.solid, label: qsTr("Error: Background service did not respond. Achievement tracking is unavailable.") }
                            ]
                        }

                        C_SettingRow {
                            label: qsTr("Track in Background")
                            tooltip: qsTr("Keep tracking active even when the application is closed")

                            CustomSwitch {
                                id: id_backendServiceSwitch

                                enabled: id_root.backendServiceReady
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_backendServiceHover }
                                CustomTooltip {
                                    p_active: id_backendServiceHover.hovered; p_delay: 600
                                    p_text: qsTr("Keep tracking active even when the application is closed")
                                }
                                Binding on checked {
                                    value: id_root.backendServiceEnabled
                                }
                                onToggled: {
                                    const intendedEnabled = checked
                                    if (id_root.backendServiceReady) {
                                        ctxBackendService.SetServiceEnabled(intendedEnabled)
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Service status")
                            tooltip: qsTr("Current system service state")

                            RowLayout {
                                spacing: 10

                                Rectangle {
                                    id: id_serviceStatusDot

                                    readonly property bool breathing: id_root.backendServiceState === 1

                                    Layout.preferredWidth: 12
                                    Layout.preferredHeight: 12
                                    radius: 6
                                    color: id_root.backendServiceState === 3
                                        ? Themes.serviceIndicator.colors.starting
                                        : (id_root.backendServiceState === 1 || id_root.backendServiceState === 2
                                            ? Themes.serviceIndicator.colors.running
                                            : Themes.serviceIndicator.colors.error)
                                    onBreathingChanged: if (!breathing) opacity = Themes.serviceIndicator.opacity.solid

                                    SequentialAnimation on opacity {
                                        running: id_serviceStatusDot.breathing
                                        loops: Animation.Infinite
                                        NumberAnimation {
                                            to: Themes.serviceIndicator.opacity.breathingLow
                                            duration: Themes.serviceIndicator.animation.breathingDuration
                                            easing.type: Easing.InOutSine
                                        }
                                        NumberAnimation {
                                            to: Themes.serviceIndicator.opacity.solid
                                            duration: Themes.serviceIndicator.animation.breathingDuration
                                            easing.type: Easing.InOutSine
                                        }
                                    }
                                }

                                Label {
                                    Layout.preferredWidth: 60
                                    text: id_root.backendServiceState === 3
                                        ? qsTr("Starting")
                                        : (id_root.backendServiceState === 1 || id_root.backendServiceState === 2
                                            ? (id_root.backendServiceState === 2 ? qsTr("Running") : qsTr("Running"))
                                            : qsTr("Error"))
                                    color: Themes.settings.colors.labelText
                                    font.pixelSize: Themes.settings.fontSizes.labelText
                                }

                                CustomButton {
                                    text: id_root.backendServiceStarting ? qsTr("Starting...") : qsTr("Restart")
                                    p_tooltipText: id_root.backendServiceStarting
                                        ? qsTr("Background service is already starting")
                                        : qsTr("Restart the background service")
                                    enabled: id_root.backendServiceReady && !id_root.backendServiceStarting
                                    onClicked: ctxBackendService.RestartService()
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Overlay position")
                            tooltip: qsTr("Select where achievement overlay notifications appear")

                            CustomComboBox {
                                id: id_overlayPositionCombo
                                p_tooltipText: qsTr("Select where achievement overlay notifications appear")

                                model: id_root.overlayPositionLabels
                                currentIndex: id_root.overlayPositionIndex(ctxSettings.overlayNotificationPosition)
                                implicitWidth: 140

                                onActivated: (index) => {
                                    const position = id_root.overlayPositionValues[index]
                                    if (ctxSettings.SaveValue(Settings.OverlayNotificationPosition, position) && id_root.backendServiceReady) {
                                        ctxBackendService.ReloadConfig()
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Exit animation")
                            tooltip: qsTr("Select how achievement overlay notifications disappear")

                            CustomComboBox {
                                id: id_overlayExitAnimationCombo
                                p_tooltipText: qsTr("Select how achievement overlay notifications disappear")

                                model: id_root.overlayExitAnimationLabels
                                currentIndex: id_root.overlayExitAnimationIndex(ctxSettings.overlayNotificationExitAnimation)
                                implicitWidth: 140

                                onActivated: (index) => {
                                    const animation = id_root.overlayExitAnimationValues[index]
                                    if (ctxSettings.SaveValue(Settings.OverlayNotificationExitAnimation, animation) && id_root.backendServiceReady) {
                                        ctxBackendService.ReloadConfig()
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Overlay notification")
                            tooltip: id_root.hasActiveTarget
                                ? qsTr("Send a test overlay notification to a running tracked target")
                                : qsTr("Start at least one tracked target before sending a test overlay notification")

                            RowLayout {
                                spacing: 22

                                // Overlay Notification Info box
                                Rectangle {
                                    id: id_overlayTestInfoIcon

                                    width: 16
                                    height: 16
                                    radius: 8
                                    color: "transparent"
                                    border.width: 1
                                    border.color: Themes.settings.colors.labelText
                                    Layout.alignment: Qt.AlignVCenter

                                    Text {
                                        anchors.centerIn: parent
                                        text: "i"
                                        font.pixelSize: 11
                                        font.italic: true
                                        font.bold: true
                                        color: Themes.settings.colors.labelText
                                    }

                                    HoverHandler {
                                        id: id_overlayTestInfoHover
                                    }

                                    CustomTooltip {
                                        p_active: id_overlayTestInfoHover.hovered
                                        p_alwaysVisible: true
                                        p_delay: 200
                                        p_maxLineCount: 6
                                        p_text: qsTr(
                                            qsTr("Sends a test overlay notification to verify that overlay is working correctly.\n") +
                                            qsTr("1. Make sure game you are tracking is running.\n") +
                                            qsTr("2. Press 'Send test'.\n") +
                                            qsTr("3. Notification appears inside game window and a sound will be played.")
                                        )
                                    }
                                }

                                // Send overlay notification test button
                                CustomButton {
                                    Layout.preferredWidth: 140
                                    text: qsTr("Send test")
                                    p_tooltipText: id_root.hasActiveTarget
                                        ? qsTr("Send a test overlay notification to a running tracked target")
                                        : qsTr("Start at least one tracked target before sending a test overlay notification")
                                    enabled: id_root.backendServiceReady && id_root.backendServiceHealthy && id_root.hasActiveTarget
                                    onClicked: ctxBackendService.TestToast()
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Startup Notification")
                            tooltip: qsTr("Show an overlay notification shortly after a tracked game starts")

                            CustomSwitch {
                                checked: ctxSettings.startupNotification
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                HoverHandler { id: id_startupNotificationHover }
                                CustomTooltip {
                                    p_active: id_startupNotificationHover.hovered
                                    p_delay: 600
                                    p_text: qsTr("Show an overlay notification shortly after a tracked game starts")
                                }
                                onToggled: {
                                    if (ctxSettings.SaveValue(Settings.StartupNotification, checked) && id_root.backendServiceReady) {
                                        ctxBackendService.ReloadConfig()
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Notification sound")
                            tooltip: qsTr("Select the achievement notification sound")

                            RowLayout {
                                spacing: 8

                                CustomButton {
                                    text: qsTr("Test")
                                    p_tooltipText: qsTr("Play the currently selected notification sound")
                                    enabled: id_root.backendServiceReady && id_root.backendServiceHealthy
                                        && (id_notificationSoundCombo.count > 0 || ctxSettings.customNotificationSound)
                                    onClicked: ctxBackendService.TestSound()
                                }

                                CustomComboBox {
                                    id: id_notificationSoundCombo
                                    p_tooltipText: qsTr("Select the achievement notification sound")

                                    model: ctxSettings.notificationSounds
                                    enabled: count > 0 && !ctxSettings.customNotificationSound
                                    currentIndex: Math.max(0, model.indexOf(ctxSettings.notificationSound))
                                    implicitWidth: 140
                                    p_visibleRows: 7
                                    p_rowHeight: 32
                                    p_textFromValue: function(value, index) { return qsTr("Sound %1").arg(index + 1) }
                                    displayText: enabled ? qsTr("Sound %1").arg(currentIndex + 1) : qsTr("No sounds")
                                    onActivated: (index) => {
                                        if (ctxSettings.SaveValue(Settings.NotificationSound, model[index]) && id_root.backendServiceReady) {
                                            ctxBackendService.ReloadConfig()
                                        }
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            label: OS_WIN
                                ? qsTr("Custom notification sound (.ogg, .wav, .mp3, .flac)")
                                : qsTr("Custom notification sound (.ogg, .wav)")
                            tooltip: OS_WIN
                                ? qsTr("Use a custom .ogg, .wav, .mp3, or .flac sound file instead of the bundled notification sound")
                                : qsTr("Use a custom .ogg or .wav sound file instead of the bundled notification sound")

                            CustomSwitch {
                                checked: ctxSettings.customNotificationSound
                                text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                onToggled: {
                                    if (ctxSettings.SaveValue(Settings.CustomNotificationSound, checked) && id_root.backendServiceReady) {
                                        ctxBackendService.ReloadConfig()
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true

                            RowLayout {
                                Layout.fillWidth: true
                                enabled: ctxSettings.customNotificationSound
                                spacing: 8

                                C_TextField {
                                    id: id_customNotificationSoundPathField

                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 120
                                    readOnly: true
                                    text: ctxSettings.customNotificationSoundPath
                                    placeholderText: OS_WIN
                                        ? qsTr("Select .ogg, .wav, .mp3, or .flac file")
                                        : qsTr("Select .ogg or .wav file")
                                }

                                CustomButton {
                                    text: qsTr("Browse")
                                    p_tooltipText: OS_WIN
                                        ? qsTr("Choose a custom .ogg, .wav, .mp3, or .flac notification sound file")
                                        : qsTr("Choose a custom .ogg or .wav notification sound file")
                                    onClicked: id_customNotificationSoundDialog.open()
                                }
                            }
                        }
                    }

                    // Steam API
                    C_SettingsSection {
                        title: qsTr("Steam Web API")

                        C_InfoBox {
                            Layout.columnSpan: 2 // span both grid columns
                            Layout.fillWidth: true

                            text: qsTr(
                                "The Steam Web API can be used to import your Steam achievement progress into Lymalink.\n" +
                                "When saving an API key, you will be asked to create a passcode with at least 6 characters. " +
                                "The API key will be encrypted with that passcode before being stored locally."
                            )
                        }

                        C_SettingRow {
                            Layout.columnSpan: 2
                            label: qsTr("Steam ID")
                            tooltip: qsTr("Steam ID is a long numeric account identifier - You can find it on your Steam Account page")
                            fixedWidthInt: 500

                            C_ApplyInput {
                                inputText: ctxSettings.steamId
                                onApplyClicked: (text) => ctxSettings.SaveValue(Settings.SteamId, text)
                            }
                        }

                        C_SettingRow {
                            Layout.columnSpan: 2
                            label: qsTr("Web API Key")
                            tooltip: qsTr("Get your Steam Web API key from https://steamcommunity.com/dev/apikey")
                            fixedWidthInt: 500

                            C_ApplyInput {
                                id: id_webApiKeyInput

                                enableMasking: true
                                completeOnApply: false
                                initiallyMasked: ctxSettings.steamWebApiKey !== ""
                                onApplyClicked: (text) => {
                                    if (text === "") {
                                        ctxSettings.SaveValue(Settings.SteamWebApiKey, "reset")
                                        id_webApiKeyInput.completeApply(text)
                                        return
                                    }

                                    id_root.pendingSteamWebApiKey = text
                                    id_apiKeyConfirmationPopup.open()
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Automatic Steam progress sync")
                            tooltip: qsTr("Periodically sync imported Steam progress from Steam")

                            ColumnLayout {
                                spacing: 4

                                CustomSwitch {
                                    id: id_steamImportAutoSyncSwitch

                                    enabled: ctxSettings.steamId.trim().length > 0 && ctxSettings.steamWebApiKey !== ""
                                    text: checked ? qsTr("Enabled") : qsTr("Disabled")
                                    Binding on checked {
                                        value: ctxSettings.steamImportAutoSyncEnabled
                                    }
                                    HoverHandler { id: id_steamImportAutoSyncHover }
                                    CustomTooltip {
                                        p_active: id_steamImportAutoSyncHover.hovered
                                        p_delay: 600
                                        p_text: qsTr("Periodically sync imported Steam progress from Steam")
                                    }
                                    onToggled: {
                                        if (checked) {
                                            id_steamImportAutoSyncActivationPopup.openActivation()
                                        } else {
                                            ctxSettings.SaveValue(Settings.SteamImportAutoSyncEnabled, false)
                                        }
                                    }
                                }

                                Label {
                                    visible: ctxSettings.steamImportAutoSyncEnabled && id_root.steamImportAutoSyncExpiryText().length > 0
                                    text: id_root.steamImportAutoSyncExpiryText()
                                    color: Themes.settings.colors.sectionInfo
                                    font.pixelSize: Themes.settings.fontSizes.sectionInfo
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }

                        C_SettingRow {
                            label: qsTr("Sync interval")
                            tooltip: qsTr("How often automatic Steam progress sync checks for changes")

                            ColumnLayout {
                                spacing: 4

                                CustomComboBox {
                                    enabled: ctxSettings.steamImportAutoSyncEnabled
                                    p_tooltipText: qsTr("How often automatic Steam progress sync checks for changes")
                                    model: id_root.steamImportAutoSyncIntervalOptions
                                    currentIndex: Math.max(0, model.indexOf(ctxSettings.steamImportAutoSyncIntervalMinutes))
                                    implicitWidth: 150
                                    p_textFromValue: function(value, index) {
                                        return id_root.steamImportAutoSyncIntervalLabel(value)
                                    }
                                    onActivated: function(index) {
                                        ctxSettings.SaveValue(Settings.SteamImportAutoSyncIntervalMinutes, model[index])
                                    }
                                }

                                Label {
                                    visible: ctxSettings.steamImportAutoSyncEnabled && id_root.steamImportAutoSyncLastSyncText().length > 0
                                    text: id_root.steamImportAutoSyncLastSyncText()
                                    color: Themes.settings.colors.sectionInfo
                                    font.pixelSize: Themes.settings.fontSizes.sectionInfo
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }

                    // Database Location
                    C_SettingsSection {
                        title: qsTr("Database Location")

                        C_InfoBox {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true

                            text: qsTr(
                                "Choose where Lymalink stores its database. Feature can be used for sharing the same achievement progress between operating systems or computers, for example from a shared drive or external device.\n" +
                                "If the selected path already contains a database named 'lymalink_database', Lymalink will use that database. Otherwise, Apply checks write access and creates a new initialized database before restart.\n\n" +
                                "NOTE: Only one Lymalink instance should access the database at a time."
                            ) + (Qt.platform.os === "linux" ? qsTr("\nNOTE: If you experience database errors using a network location (e.g., SMB/Samba share), ensure your mount configuration (like /etc/fstab) includes the correct permissions and file locking parameters.") : "")
                        }

                        C_SettingRow {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            label: qsTr("Current DB path")
                            tooltip: qsTr("Currently active database path")

                            C_TextField {
                                Layout.fillWidth: true
                                readOnly: true
                                text: ctxSettings.activeDatabasePath
                            }
                        }

                        C_SettingRow {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            label: qsTr("Custom location")
                            tooltip: qsTr("Choose a custom location for the database")

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                C_TextField {
                                    id: id_customDatabasePathInput

                                    Layout.fillWidth: true
                                    text: ctxSettings.databaseCustomPath
                                    placeholderText: qsTr("Use default database location")
                                    onTextEdited: id_root.setCustomDatabasePathStatus("")
                                }

                                CustomButton {
                                    text: qsTr("Browse")
                                    p_tooltipText: qsTr("Choose a custom location for the database")
                                    onClicked: id_customDatabasePathDialog.open()
                                }
                            }
                        }

                        C_SettingRow {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true

                            RowLayout {
                                spacing: 8

                                CustomButton {
                                    text: qsTr("Verify")
                                    p_tooltipText: qsTr("Verify selected database path")
                                    enabled: !id_root.hasActiveTarget && id_customDatabasePathInput.text.trim().length > 0
                                    onClicked: id_root.verifyCustomDatabasePath()
                                }

                                CustomButton {
                                    text: qsTr("Apply")
                                    p_tooltipText: qsTr("Save custom database location")
                                    enabled: !id_root.hasActiveTarget && id_customDatabasePathInput.text.trim().length > 0 && id_customDatabasePathInput.text.trim() !== ctxSettings.databaseCustomPath.trim()
                                    onClicked: id_root.applyCustomDatabasePath()
                                }

                                CustomButton {
                                    text: qsTr("Reset to default")
                                    p_tooltipText: qsTr("Use the default database location")
                                    enabled: !id_root.hasActiveTarget && ctxSettings.databaseCustomPath.trim().length > 0
                                    onClicked: {
                                        id_customDatabasePathInput.text = ""
                                        id_root.applyCustomDatabasePath()
                                    }
                                }
                            }
                        }

                        C_SettingRow {
                            visible: id_root.customDatabasePathStatus !== ""
                            Layout.columnSpan: 2
                            Layout.fillWidth: true

                            Label {
                                Layout.fillWidth: true
                                text: id_root.customDatabasePathStatus
                                color: Themes.settings.colors.sectionInfo
                                font.pixelSize: Themes.settings.fontSizes.sectionInfo
                                wrapMode: Text.WordWrap
                            }
                        }
                    }

                    // Import / Export
                    C_SettingsSection {
                        fullRowMode: true
                        title: qsTr("Import / Export")
                        infoText: "Export or import Emulator achievement data.\nNote: Hidden exported targets will remain hidden after being imported."

                        C_SettingRow {
                            fixedWidthInt: 500

                            RowLayout {
                                spacing: 8

                                CustomButton {
                                    text: qsTr("Import")
                                    p_tooltipText: qsTr("Import Emulator achievement data from a JSON export file")
                                    onClicked: id_achievementImportDialog.open()
                                }

                                CustomButton {
                                    text: qsTr("Export")
                                    p_tooltipText: qsTr("Export Emulator achievement data to a JSON file")
                                    onClicked: id_achievementExportDialog.open()
                                }
                            }
                        }

                        C_SettingRow {
                            visible: id_root.achievementTransportStatus !== ""
                            Layout.fillWidth: true
                            Layout.columnSpan: 2

                            Label {
                                Layout.fillWidth: true
                                text: id_root.achievementTransportStatus
                                color: Themes.settings.colors.sectionInfo
                                font.pixelSize: Themes.settings.fontSizes.sectionInfo
                                wrapMode: Text.WordWrap
                            }
                        }

                    }

                    // Defaults
                    C_SettingsSection {
                        fullRowMode: true

                        C_SettingRow {
                            RowLayout {
                                spacing: 8

                                CustomButton {
                                    text: qsTr("License")
                                    onClicked: id_markdownDocumentPopup.openDocument(qsTr("Lymalink License"), LICENSE_MD_TEXT)
                                }

                                CustomButton {
                                    text: qsTr("Third-Party Licenses")
                                    onClicked: id_markdownDocumentPopup.openDocument(qsTr("Third-Party Licenses"), THIRD_PARTY_LICENSES_MD_TEXT)
                                }

                                CustomButton {
                                    text: qsTr("Credits")
                                    onClicked: id_markdownDocumentPopup.openDocument(qsTr("Credits"), CREDITS_MD_TEXT)
                                }
                            }

                            Item {
                                Layout.fillWidth: true
                            }

                            CustomButton {
                                text: qsTr("User Guide")
                                onClicked: id_markdownDocumentPopup.openDocument(qsTr("User Guide"), USER_GUIDE_MD_TEXT)
                            }

                            CustomButton {
                                Layout.preferredWidth: 140
                                text: qsTr("Reset Defaults")
                                p_tooltipText: qsTr("Reset all settings and restore the default window size")

                                onClicked: {
                                    if (ctxSettings.ResetDefaults() && id_root.backendServiceReady) {
                                        ctxBackendService.ReloadConfig()
                                    }

                                    // Also reset window size
                                    const win = id_root.Window.window
                                    if (!win) {
                                        return
                                    }
                                    win.showNormal()
                                    win.width = ctxSettings.windowSizeXDefault
                                    win.height = ctxSettings.windowSizeYDefault
                                }
                            }
                        }
                    }
                }

                Item {
                    Layout.preferredHeight: 48
                }
            }
        }
    }
}
