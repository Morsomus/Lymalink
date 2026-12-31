/////////////////////////////////////////////////////////
// File: Emulator.qml
// Date: 2026-05-17
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Emulator Target for active tracking
/////////////////////////////////////////////////////////

import Lymalink
import app.themes 1.0

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtCore

Item {
    id: id_root

    // Public ________________________________________________
    signal targetAdded(int appId)
    signal busyChanged(bool busy)

    // Internals _____________________________________________
    property var searchResults: []
    property bool isSearching: false
    property bool suppressNextCancelStatus: false
    property string statusText: ""
    property bool statusIsError: false
    property string targetStatusText: ""
    property bool targetStatusIsError: false
    property bool isCreatingTarget: false
    property bool targetCreated: false
    property bool appIdFolderFindLoading: false
    property var appIdFolderFindResults: []
    property string appIdFolderFoundStatusText: ""
    property bool appIdFolderFindStatusIsError: false
    property bool hideExistingAppIdFolderResults: false
    readonly property var visibleAppIdFolderFindResults: appIdFolderFindResults.filter(function(result) {
        return !id_root.hideExistingAppIdFolderResults || !result.targetExists
    })
    property int selectedAppId: 0
    property string selectedName: ""
    property int addedDate: Math.floor(Date.now() / 1000)
    property bool manualGameEntry: false
    property bool installationDirScanEnabled: false
    property bool manualAchievementData: false
    property bool achievementLocationIsFolder: true
    property string customAchievementFolder: ""
    property string customAchievementFile: ""
    readonly property var emulatorTypeOptions: [
        { label: qsTr("CODEX / RUNE"), value: "CODEX", filePattern: "*.ini" },
        { label: qsTr("Goldberg"), value: "GOLDBERG", filePattern: "*.json" },
        { label: qsTr("Reloaded"), value: "RLD", filePattern: "*.ini" },
        { label: qsTr("SmartSteamEmu"), value: "SmartSteamEmu", filePattern: "*.bin" },
        { label: qsTr("Tenoke"), value: "Tenoke", filePattern: "*.ini" },
        { label: qsTr("SOVEREIGN"), value: "SOVEREIGN", filePattern: "*.ini" },
        { label: qsTr("ALI213"), value: "ALI213", filePattern: "*.Bin" },
        { label: qsTr("NemirtingasGalaxyEmulator"), value: "GOG-N", filePattern: "*.json" }
    ]
    property var detectedSteamAppIds: []
    property bool detectedGogConfig: false
    readonly property color themedProgressColor: Themes.globalStyle.progressColor(ctxSettings.globalColorStyle)
    readonly property color themedCompletionColor: Themes.globalStyle.completionColor(ctxSettings.globalColorStyle)
    readonly property string notificationFlatpakLdPreload: "LD_PRELOAD=/usr/lib/extensions/vulkan/lymalink/lib/x86_64-linux-gnu/lymalink-overlay-preloader.so:/usr/lib/extensions/vulkan/lymalink/lib/i386-linux-gnu/lymalink-overlay-preloader.so"
    readonly property string notificationNativeLdPreloadTemplate: "LD_PRELOAD=/home/<user>/.local/lib/lymalink-overlay-preloader.so:/home/<user>/.local/lib/i386-linux-gnu/lymalink-overlay-preloader.so"
    readonly property string notificationHomePath: StandardPaths.writableLocation(StandardPaths.HomeLocation)
    readonly property string notificationHomeUsername: id_root.usernameFromHomePath(notificationHomePath)
    readonly property bool notificationHasHomeUsername: notificationHomeUsername.length > 0
    readonly property string notificationNativeLdPreload: notificationHasHomeUsername
        ? notificationNativeLdPreloadTemplate.split("<user>").join(notificationHomeUsername)
        : notificationNativeLdPreloadTemplate
    readonly property string notificationWineCommand: "lymalink-overlay wine \"game.exe\""
    readonly property string notificationSteamLaunchOption: "lymalink-overlay %command%"
    readonly property string installDirectoryPlaceholder: OS_WIN
        ? qsTr("e.g. C:\\Games\\GwentTheWitcherCardGame")
        : qsTr("e.g. /home/user/Games/GwentTheWitcherCardGame")
    readonly property bool detectedSteamAppIdMismatch: {
        if (id_root.selectedAppId <= 0 || id_root.detectedSteamAppIds.length === 0) {
            return false
        }
        const selectedId = id_root.selectedAppId.toString()
        for (let i = 0; i < id_root.detectedSteamAppIds.length; ++i) {
            if (id_root.detectedSteamAppIds[i].toString() === selectedId) {
                return false
            }
        }
        return true
    }
    readonly property bool prefixWarning: {
        if (OS_WIN) return false

        const t = id_prefixLocationField.text.trim()
        if (t.length === 0) return false
        
        const folderName = t.split("/").pop()
        return !folderName.startsWith("drive_") && !folderName.startsWith("Prefixes")
    }

    ButtonGroup {
        id: id_achievementSourceGroup
    }

    ButtonGroup {
        id: id_achievementLocationTypeGroup
    }

    Connections {
        target: ctxLymalink

        function onSignalSteamAppIdsSearchReady(success, cancelled, results) {
            if (!id_root.isSearching && !cancelled) {
                return
            }

            id_root.isSearching = false

            if (cancelled) {
                if (id_root.suppressNextCancelStatus) {
                    id_root.suppressNextCancelStatus = false
                    return
                }

                id_root.searchResults = []
                id_root.statusText = qsTr("Search cancelled")
                id_root.statusIsError = false
                return
            }

            id_root.searchResults = results
            id_root.statusIsError = !success
            id_root.statusText = !success
                ? qsTr("Couldn't connect to API service")
                : (id_root.searchResults.length === 0
                    ? qsTr("No results")
                    : (id_root.searchResults.length === 10
                        ? qsTr("%1 results - Limited to max 10 results").arg(id_root.searchResults.length)
                        : qsTr("%1 results").arg(id_root.searchResults.length)))
        }

        function onSignalEmulatorAppIdFolderFindFinished(success, results, error) {
            if (!id_root.appIdFolderFindLoading) {
                return
            }

            id_root.appIdFolderFindLoading = false
            id_root.appIdFolderFindResults = results
            id_root.appIdFolderFindStatusIsError = !success
            if (!success && error.length > 0) {
                id_root.appIdFolderFoundStatusText = error
                return
            }

            const resultCount = id_root.appIdFolderFindResults.length
            if (resultCount === 0) {
                id_root.appIdFolderFoundStatusText = error.length > 0
                    ? error
                    : qsTr("No AppId folders found")
                return
            }

            id_root.appIdFolderFoundStatusText = error.length > 0
                ? qsTr("%1 AppId folder(s) found. %2").arg(resultCount).arg(error)
                : qsTr("%1 AppId folder(s) found").arg(resultCount)
        }
    }

    Component.onDestruction: {
        id_root.cancelSearch(false)
        id_root.setAddBusy(false)
    }

    function fileUrlToPath(fileUrl) {
        if (OS_WIN) {
            return decodeURIComponent(fileUrl.toString().replace(/^file:\/\/\//, ""))
        }

        return decodeURIComponent(fileUrl.toString().replace("file://", ""))
    }

    function copyNotificationValue(value) {
        id_clipboardProxy.text = value
        id_clipboardProxy.forceActiveFocus()
        id_clipboardProxy.selectAll()
        id_clipboardProxy.copy()
    }

    function usernameFromHomePath(homePath) {
        const match = homePath.match(/\/home\/([^\/]+)/)
        return match ? match[1] : ""
    }

    function searchGames() {
        if (id_root.isSearching) {
            return
        }

        const term = id_searchField.text.trim()
        if (term.length === 0) {
            id_root.statusText = qsTr("Enter game name")
            id_root.statusIsError = false
            id_root.searchResults = []
            return
        }

        id_root.isSearching = true
        id_root.suppressNextCancelStatus = false
        id_root.statusIsError = false
        id_root.statusText = qsTr("Searching...")
        id_root.searchResults = []
        ctxLymalink.SearchSteamAppIds(term)
    }

    function cancelSearch(showStatus) {
        if (!id_root.isSearching) {
            return
        }

        id_root.isSearching = false
        id_root.suppressNextCancelStatus = !showStatus
        ctxLymalink.CancelSteamAppIdSearch()

        if (showStatus) {
            id_root.statusText = qsTr("Search cancelled")
            id_root.statusIsError = false
        }
    }

    function scrollToBottom() {
        Qt.callLater(function() {
            id_parentFlickable.contentY = Math.max(0, id_parentFlickable.contentHeight - id_parentFlickable.height)
        })
    }

    function selectGame(result) {
        id_root.selectedAppId = result.id
        id_root.selectedName = result.name
        id_root.addedDate = Math.floor(Date.now() / 1000)
        id_root.targetCreated = false
        id_root.targetStatusText = ""
        id_root.targetStatusIsError = false
        id_root.scrollToBottom()
    }

    function inspectSelectedExecutableFolder(executablePath) {
        const inspectResult = ctxLymalink.InspectExecutableFolder(executablePath)
        id_root.detectedSteamAppIds = inspectResult.steamAppIds || []
        id_root.detectedGogConfig = inspectResult.hasGogConfig || false
    }

    function startAppIdFolderFind(rootPath) {
        if (id_root.appIdFolderFindLoading) {
            return
        }

        id_root.appIdFolderFindResults = []
        id_root.appIdFolderFoundStatusText = qsTr("Searching AppId folders...")
        id_root.appIdFolderFindStatusIsError = false
        id_root.appIdFolderFindLoading = true
        ctxLymalink.FindEmulatorAppIdFolders(rootPath || "")
    }

    function selectAppIdFolderResult(result) {
        if (!result.gameName || result.gameName.length === 0) {
            return
        }

        id_root.selectGame({
            id: parseInt(result.appId),
            name: result.gameName
        })
    }

    function setManualGameEntry(enabled) {
        id_root.cancelSearch(false)
        id_root.manualGameEntry = enabled
        id_root.targetCreated = false
        id_root.searchResults = []
        id_root.statusText = ""
        id_root.statusIsError = false
        id_root.targetStatusText = ""
        id_root.targetStatusIsError = false
    }

    function setAddBusy(busy) {
        if (id_root.isCreatingTarget === busy) {
            return
        }

        id_root.isCreatingTarget = busy
        id_root.busyChanged(busy)
    }

    function canConfirmTarget() {
        let targetCanBeConfirmed = false

        // Validate fields shared by both achievement source modes
        if (id_root.selectedAppId <= 0 || id_root.selectedName.trim().length === 0 || id_installLocationField.text.trim().length === 0 || id_root.targetCreated || id_root.isCreatingTarget) {
            return targetCanBeConfirmed
        }

        // Validate manual emulator and achievement location selection
        if (id_root.manualAchievementData) {
            const achievementDataLocation = id_root.achievementLocationIsFolder
                ? id_root.customAchievementFolder
                : id_root.customAchievementFile
            const emulatorTypeSelected = id_emulatorTypeCombo.currentIndex >= 0
            const achievementDataLocationSelected = achievementDataLocation.trim().length > 0
            targetCanBeConfirmed = emulatorTypeSelected && achievementDataLocationSelected

            return targetCanBeConfirmed
        }

        // Validate fields used by automatic detection
        const installationDirectorySelected = !id_root.installationDirScanEnabled || id_installDirField.text.trim().length > 0
        const prefixLocationSelected = OS_WIN || id_prefixLocationField.text.trim().length > 0
        targetCanBeConfirmed = installationDirectorySelected && prefixLocationSelected

        return targetCanBeConfirmed
    }

    function createTarget() {
        if (id_root.isCreatingTarget || !id_confirmTarget.canConfirm) {
            return
        }

        id_root.setAddBusy(true)
        id_root.targetCreated = false
        id_root.targetStatusText = qsTr("Creating target...")
        id_root.targetStatusIsError = false

        // Save only fields used by selected achievement source mode
        const achievementDataLocation = id_root.achievementLocationIsFolder
            ? id_root.customAchievementFolder
            : id_root.customAchievementFile
        const emulatorType = id_emulatorTypeCombo.model[id_emulatorTypeCombo.currentIndex].value
        const success = ctxLymalink.CreateNewSteamEmuTarget(
            id_root.selectedAppId,
            id_root.selectedName,
            id_installLocationField.text,
            id_root.manualAchievementData ? achievementDataLocation : id_prefixLocationField.text,
            !id_root.manualAchievementData && id_root.installationDirScanEnabled ? id_installDirField.text : "",
            id_root.manualAchievementData,
            id_root.manualAchievementData ? emulatorType : ""
        )

        id_root.targetStatusIsError = !success
        id_root.targetStatusText = success ? qsTr("Target created") : ctxLymalink.GetLastOperationError()

        if (success) {
            id_root.targetCreated = true
            ctxLymalink.EnqueueSteamHydrationTask(id_root.selectedAppId, true, "Emulator")
            id_root.setAddBusy(false)
            id_root.targetAdded(id_root.selectedAppId)
        } else {
            id_root.setAddBusy(false)
        }
    }

    /////////////////////////////////////////////////////////////////////
    //////////////////////////// COMPONENTS /////////////////////////////
    /////////////////////////////////////////////////////////////////////

    component C_RadioButton: RadioButton {
        id: id_radioButton

        indicator: Rectangle {
            implicitWidth: 18
            implicitHeight: 18
            x: id_radioButton.leftPadding
            y: id_radioButton.topPadding + (id_radioButton.availableHeight - height) / 2
            radius: width / 2
            color: id_radioButton.checked
                ? Themes.customCheckBox.colors.backgroundChecked
                : Themes.customCheckBox.colors.background
            border.width: 1
            border.color: id_radioButton.visualFocus
                ? Themes.customCheckBox.colors.borderFocus
                : (id_radioButton.checked
                    ? Themes.customCheckBox.colors.borderChecked
                    : Themes.customCheckBox.colors.border)

            Rectangle {
                anchors.centerIn: parent
                width: 8
                height: 8
                radius: width / 2
                visible: id_radioButton.checked
                color: Themes.customCheckBox.colors.mark
            }
        }

        contentItem: Text {
            text: id_radioButton.text
            leftPadding: id_radioButton.indicator.width + 8
            color: Themes.customCheckBox.colors.text
            font.pixelSize: Themes.customCheckBox.fontSizes.text
            verticalAlignment: Text.AlignVCenter
        }
    }

    /////////////////////////////////////////////////////////////////////
    ////////////////////////////// PUBLIC ///////////////////////////////
    /////////////////////////////////////////////////////////////////////

    FileDialog {
        id: id_exeFileDialog

        title: qsTr("Select Game Executable")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Executable files (*.exe)")]
        onAccepted: {
            const executablePath = id_root.fileUrlToPath(selectedFile)
            id_installLocationField.text = executablePath
            id_root.inspectSelectedExecutableFolder(executablePath)
            id_root.targetStatusText = ""
            id_root.targetStatusIsError = false
        }
    }

    FolderDialog {
        id: id_prefixFolderDialog

        title: qsTr("Select Prefix Location (drive_c or equivalent)")
        onAccepted: {
            id_prefixLocationField.text = id_root.fileUrlToPath(selectedFolder)
            id_root.targetStatusText = ""
            id_root.targetStatusIsError = false
        }
    }

    FolderDialog {
        id: id_installFolderDialog

        title: qsTr("Select Game Installation Directory")
        onAccepted: {
            id_installDirField.text = id_root.fileUrlToPath(selectedFolder)
            id_root.targetStatusText = ""
            id_root.targetStatusIsError = false
        }
    }

    FolderDialog {
        id: id_achievementDataFolderDialog

        title: qsTr("Select Achievement Data Folder")
        onAccepted: {
            // Trailing slash marks custom folder locations in database
            const folderPath = id_root.fileUrlToPath(selectedFolder).replace(/[\\/]+$/, "")
            id_root.customAchievementFolder = folderPath + "/"
            id_root.targetStatusText = ""
            id_root.targetStatusIsError = false
        }
    }

    FileDialog {
        id: id_achievementDataFileDialog

        title: qsTr("Select Achievement File")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Achievement files (%1)").arg(id_root.emulatorTypeOptions[id_emulatorTypeCombo.currentIndex].filePattern)]
        onAccepted: {
            id_root.customAchievementFile = id_root.fileUrlToPath(selectedFile)
            id_root.targetStatusText = ""
            id_root.targetStatusIsError = false
        }
    }

    FolderDialog {
        id: id_appIdFolderFindRootDialog

        title: qsTr("Select Folder to Search")
        onAccepted: id_root.startAppIdFolderFind(id_root.fileUrlToPath(selectedFolder))
    }

    TextEdit {
        id: id_clipboardProxy

        width: 1
        height: 1
        opacity: 0
    }

    KeyboardNavigation {
        p_scrollView: id_parentFlickable
    }

    Item {
        id: id_scrollView

        readonly property real availableWidth: width
        readonly property real availableHeight: height

        anchors.fill: parent
        clip: true

        // Flickable for better scroll control
        Flickable {
            id: id_parentFlickable

            width: id_scrollView.availableWidth
            height: id_scrollView.availableHeight
            contentWidth: width
            contentHeight: id_content.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            interactive: !id_appIdFolderResultsHover.hovered

            ScrollBar.vertical: CustomScrollBar {
                policy: ScrollBar.AsNeeded
            }

            ColumnLayout {
                id: id_content

                property int sideMargin: 20
                x: Math.max(sideMargin, (id_parentFlickable.width - width) / 2)
                width: Math.max(0, Math.min(id_parentFlickable.width - sideMargin * 2, 760))

                // Info block
                Rectangle {
                    id: id_infoBlock

                    property bool hoverActive: false
                    Layout.fillWidth: true
                    Layout.topMargin: 20
                    radius: 6
                    color: id_infoBlock.hoverActive
                        ? Themes.emulatorTarget.colors.infoBlockBackgroundHover
                        : Themes.emulatorTarget.colors.infoBlockBackground
                    border.width: 1
                    border.color: id_infoBlock.hoverActive
                        ? Themes.emulatorTarget.colors.infoBlockBorderHover
                        : Themes.emulatorTarget.colors.infoBlockBorder

                    implicitHeight: id_infoBlock.hoverActive
                        ? id_infoHeaderRow.implicitHeight + id_infoExpandable.implicitHeight + 32
                        : id_infoHeaderRow.implicitHeight + 28

                    Behavior on implicitHeight {
                        NumberAnimation {
                            duration: 180
                            easing.type: Easing.InOutQuad
                        }
                    }
                    Behavior on color {
                        ColorAnimation {
                            duration: 120
                        }
                    }
                    Behavior on border.color {
                        ColorAnimation {
                            duration: 120
                        }
                    }

                    Timer {
                        id: id_infoBlockHoverTimer
                        interval: 200
                        repeat: false
                        onTriggered: id_infoBlock.hoverActive = true
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.ArrowCursor
                        onEntered: id_infoBlockHoverTimer.start()
                        onExited: {
                            id_infoBlockHoverTimer.stop()
                            id_infoBlock.hoverActive = false
                        }
                    }

                    ColumnLayout {
                        anchors {
                            left: parent.left
                            right: parent.right
                            top: parent.top
                            margins: 14
                        }
                        spacing: 0

                        // Info Header row
                        RowLayout {
                            id: id_infoHeaderRow
                            Layout.fillWidth: true
                            spacing: 8

                            Rectangle {
                                width: 16
                                height: 16
                                radius: 8
                                color: "transparent"
                                border.width: 1
                                border.color: Themes.emulatorTarget.colors.infoIconBorder

                                Text {
                                    anchors.centerIn: parent
                                    text: "i"
                                    font.pixelSize: Themes.emulatorTarget.fontSizes.infoIcon
                                    font.italic: true
                                    font.bold: true
                                    color: Themes.emulatorTarget.colors.infoIconText
                                }
                            }

                            Text {
                                text: OS_WIN ? qsTr("How detection works & Supported Emulators (hover to expand)") : qsTr("How detection works & Prefix Location & Supported Emulators (hover to expand)")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.label
                                font.bold: true
                                color: id_infoBlock.hoverActive
                                    ? Themes.emulatorTarget.colors.labelText
                                    : Themes.emulatorTarget.colors.infoHeaderInactiveText

                                Behavior on color {
                                    ColorAnimation { duration: 120 }
                                }
                            }
                        }

                        // Expandable content
                        ColumnLayout {
                            id: id_infoExpandable

                            Layout.fillWidth: true
                            Layout.topMargin: 10
                            spacing: 6
                            opacity: id_infoBlock.hoverActive ? 1.0 : 0.0

                            Behavior on opacity {
                                NumberAnimation {
                                    duration: 140
                                    easing.type: Easing.InOutQuad
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Game detection")
                                    font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                    font.bold: true
                                    color: Themes.emulatorTarget.colors.labelText
                                    wrapMode: Text.Wrap
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Lymalink monitors the selected game executable. Features like playtime tracking, achievement scanning, and the in-game overlay are only active while the game process is running.")
                                    font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                    color: Themes.emulatorTarget.colors.descriptionText
                                    wrapMode: Text.Wrap
                                }
                            }

                            ColumnLayout {
                                visible: !OS_WIN
                                Layout.fillWidth: true
                                Layout.topMargin: 4
                                spacing: 4

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("Prefix location")
                                    font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                    font.bold: true
                                    color: Themes.emulatorTarget.colors.labelText
                                    wrapMode: Text.Wrap
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("The prefix is where the emulator writes achievement data. After Lymalink finds data for the selected game ID, it saves the exact achievement file path and monitors it for changes to detect achievement unlocks.")
                                    font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                    color: Themes.emulatorTarget.colors.descriptionText
                                    wrapMode: Text.Wrap
                                }
                            }

                            Text {
                                visible: !OS_WIN
                                Layout.fillWidth: true
                                Layout.topMargin: 4
                                text: qsTr("Prefix examples")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                font.bold: true
                                color: Themes.emulatorTarget.colors.labelText
                                wrapMode: Text.Wrap
                            }

                            ColumnLayout {
                                visible: !OS_WIN
                                Layout.fillWidth: true
                                spacing: 4

                                Repeater {
                                    model: [
                                        {
                                            label: qsTr("Wine"),
                                            value: "/home/<user>/.wine/drive_c"
                                        },
                                        {
                                            label: qsTr("Flatpak Bottles"),
                                            value: "/home/<user>/.var/app/com.usebottles.bottles/data/bottles/bottles/games/drive_c"
                                        },
                                        {
                                            label: qsTr("Heroic"),
                                            value: "/home/<user>/Games/Heroic/Prefixes/Helltaker/drive_c"
                                        },
                                        {
                                            label: qsTr("Heroic all prefixes"),
                                            value: "/home/<user>/Games/Heroic/Prefixes"
                                        }
                                    ]

                                    delegate: RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 8

                                        Text {
                                            Layout.preferredWidth: 112
                                            text: modelData.label
                                            font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                            font.bold: true
                                            color: Themes.emulatorTarget.colors.descriptionText
                                            wrapMode: Text.Wrap
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.value
                                            font.family: "monospace"
                                            font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                            color: Themes.emulatorTarget.colors.prefixWarningText
                                            wrapMode: Text.WrapAnywhere
                                        }
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                Layout.topMargin: 4
                                text: qsTr("Supported Emulators")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                font.bold: true
                                color: Themes.emulatorTarget.colors.labelText
                                wrapMode: Text.Wrap
                            }

                            Repeater {
                                model: [
                                    {
                                        label: qsTr("CODEX / RUNE"),
                                        value: "Reads generated 'achievements.ini' file for unlocked achievements"
                                    },
                                    {
                                        label: qsTr("GOLDBERG"),
                                        value: "Reads generated 'achievements.json' file for unlocked achievements"
                                    },
                                    {
                                        label: qsTr("RELOADED"),
                                        value: "Reads generated 'achievements.ini' file for unlocked achievements"
                                    },
                                    {
                                        label: qsTr("SmartSteamEmu"),
                                        value: "Reads generated 'stats.bin' file for unlocked achievements"
                                    },
                                    {
                                        label: qsTr("Tenoke"),
                                        value: "Reads generated 'user_stats.ini' file for unlocked achievements"
                                    },
                                    {
                                        label: qsTr("SOVEREIGN"),
                                        value: "Reads generated 'SOVEREIGN.ini' or 'achievements.ini' file for unlocked achievements"
                                    },
                                    {
                                        label: qsTr("ALI213"),
                                        value: "Reads generated 'Achievements.Bin' file for unlocked achievements"
                                    },
                                    {
                                        label: qsTr("NemirtingasGalaxyEmulator 1.4.2"),
                                        value: "GOG Games - Reads generated 'achievements.json' file for unlocked achievements"
                                    }
                                ]

                                delegate: RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Text {
                                        Layout.preferredWidth: 112
                                        text: modelData.label
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                        font.bold: true
                                        color: Themes.emulatorTarget.colors.descriptionText
                                        wrapMode: Text.Wrap
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.value
                                        font.family: "monospace"
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                        color: Themes.emulatorTarget.colors.prefixWarningText
                                        wrapMode: Text.WrapAnywhere
                                    }
                                }
                            }
                        }
                    }
                }

                // Notification overlay note
                Rectangle {
                    id: id_notificationBlock

                    property bool hoverActive: false
                    visible: !OS_WIN
                    Layout.fillWidth: true
                    radius: 6
                    color: id_notificationBlock.hoverActive
                        ? Themes.emulatorTarget.colors.infoBlockBackgroundHover
                        : Themes.emulatorTarget.colors.infoBlockBackground
                    border.width: 1
                    border.color: id_notificationBlock.hoverActive
                        ? Themes.emulatorTarget.colors.infoBlockBorderHover
                        : Themes.emulatorTarget.colors.infoBlockBorder

                    implicitHeight: id_notificationBlock.hoverActive
                        ? id_notificationHeaderRow.implicitHeight + id_notificationExpandable.implicitHeight + 32
                        : id_notificationHeaderRow.implicitHeight + 28

                    Behavior on implicitHeight {
                        NumberAnimation {
                            duration: 180
                            easing.type: Easing.InOutQuad
                        }
                    }
                    Behavior on color {
                        ColorAnimation {
                            duration: 120
                        }
                    }
                    Behavior on border.color {
                        ColorAnimation {
                            duration: 120
                        }
                    }

                    Timer {
                        id: id_notificationBlockHoverTimer
                        interval: 200
                        repeat: false
                        onTriggered: id_notificationBlock.hoverActive = true
                    }

                    HoverHandler {
                        onHoveredChanged: {
                            if (hovered) {
                                id_notificationBlockHoverTimer.start()
                                return
                            }

                            id_notificationBlockHoverTimer.stop()
                            id_notificationBlock.hoverActive = false
                        }
                    }

                    ColumnLayout {
                        id: id_notificationInfoColumn

                        anchors {
                            left: parent.left
                            right: parent.right
                            top: parent.top
                            margins: 14
                        }
                        spacing: 0

                        // Notification header row
                        RowLayout {
                            id: id_notificationHeaderRow
                            Layout.fillWidth: true
                            spacing: 8

                            Rectangle {
                                width: 16
                                height: 16
                                radius: 8
                                color: "transparent"
                                border.width: 1
                                border.color: Themes.emulatorTarget.colors.infoIconBorder

                                Text {
                                    anchors.centerIn: parent
                                    text: "i"
                                    font.pixelSize: Themes.emulatorTarget.fontSizes.infoIcon
                                    font.italic: true
                                    font.bold: true
                                    color: Themes.emulatorTarget.colors.infoIconText
                                }
                            }

                            Text {
                                text: qsTr("IMPORTANT: Configure Achievement Notifications Overlay (hover to expand)")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.label
                                font.bold: true
                                color: Themes.emulatorTarget.colors.prefixWarningText

                                Behavior on color {
                                    ColorAnimation { duration: 120 }
                                }
                            }
                        }

                        // Expandable content
                        ColumnLayout {
                            id: id_notificationExpandable

                            Layout.fillWidth: true
                            Layout.topMargin: 10
                            spacing: 6
                            opacity: id_notificationBlock.hoverActive ? 1.0 : 0.0

                            Behavior on opacity {
                                NumberAnimation {
                                    duration: 140
                                    easing.type: Easing.InOutQuad
                                }
                            }

                            Text {
                                id: id_notificationInfoText

                                Layout.fillWidth: true
                                text: qsTr("Achievement notifications use an in-game overlay. To make sure notifications appear, configure your launcher/run with correct environment variables / settings listed below:")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                color: Themes.emulatorTarget.colors.descriptionText
                                wrapMode: Text.Wrap
                            }

                            Text {
                                id: id_notificationBestNoteText

                                Layout.fillWidth: true
                                text: id_root.notificationHasHomeUsername
                                    ? qsTr("Best tested compatibility is currently with the Flatpak version of Heroic Launcher.\nClicking a value copies it to the clipboard.")
                                    : qsTr("Best tested compatibility is currently with the Flatpak version of Heroic Launcher.\nReplace `<user>` with your home directory username. Clicking a value copies it to the clipboard.")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                color: Themes.emulatorTarget.colors.descriptionText
                                wrapMode: Text.Wrap
                            }

                            Repeater {
                                model: [
                                    {
                                        type: qsTr("NATIVE"),
                                        launcher: qsTr("Wine command line"),
                                        action: qsTr("Run"),
                                        value: id_root.notificationWineCommand
                                    },
                                    {
                                        type: qsTr("NATIVE"),
                                        launcher: qsTr("Steam"),
                                        action: qsTr("Add launch option"),
                                        value: id_root.notificationSteamLaunchOption
                                    },
                                    {
                                        type: qsTr("FLATPAK"),
                                        launcher: qsTr("Heroic / Bottles / Any other Flatpak"),
                                        action: qsTr("Add environment variable"),
                                        value: id_root.notificationFlatpakLdPreload
                                    },
                                    {
                                        type: qsTr("NATIVE"),
                                        launcher: qsTr("Heroic / Lutris / Any other native"),
                                        action: qsTr("Add environment variable"),
                                        value: id_root.notificationNativeLdPreload
                                    }
                                ]

                                delegate: ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.topMargin: index === 0 ? 4 : 2
                                    spacing: 4

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 8

                                        Rectangle {
                                            Layout.preferredWidth: 58
                                            Layout.preferredHeight: 18
                                            radius: 4
                                            color: Themes.emulatorTarget.colors.infoBlockBackgroundHover
                                            border.width: 1
                                            border.color: Themes.emulatorTarget.colors.infoBlockBorderHover

                                            Text {
                                                anchors.centerIn: parent
                                                text: modelData.type
                                                font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                                font.bold: true
                                                color: Themes.emulatorTarget.colors.prefixWarningText
                                            }
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.launcher + " - " + modelData.action
                                            font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                            color: Themes.emulatorTarget.colors.labelText
                                            wrapMode: Text.Wrap
                                        }
                                    }

                                    Rectangle {
                                        Layout.fillWidth: true
                                        implicitHeight: id_notificationValueText.implicitHeight + 12
                                        radius: 5
                                        color: id_notificationValueMouseArea.pressed
                                            ? Themes.emulatorTarget.colors.resultBackgroundPressed
                                            : (id_notificationValueMouseArea.containsMouse
                                                ? Themes.emulatorTarget.colors.resultBackgroundHover
                                                : Themes.emulatorTarget.colors.resultBackground)
                                        border.width: 1
                                        border.color: id_notificationValueMouseArea.containsMouse
                                            ? Themes.emulatorTarget.colors.resultBorderSelected
                                            : Themes.emulatorTarget.colors.resultBorder

                                        Text {
                                            id: id_notificationValueText

                                            anchors {
                                                left: parent.left
                                                right: parent.right
                                                verticalCenter: parent.verticalCenter
                                                margins: 8
                                            }
                                            text: modelData.value
                                            font.family: "monospace"
                                            font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                            color: Themes.emulatorTarget.colors.prefixWarningText
                                            wrapMode: Text.WrapAnywhere
                                        }

                                        MouseArea {
                                            id: id_notificationValueMouseArea

                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: id_root.copyNotificationValue(modelData.value)
                                        }
                                    }
                                }
                            }

                            Text {
                                id: id_notificationRestartText

                                Layout.fillWidth: true
                                text: qsTr("After changing launch options or environment variables, restart Steam, Heroic, Bottles, Wine (wineserver -k), or any other launcher so the changes take effect.")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                color: Themes.emulatorTarget.colors.descriptionText
                                wrapMode: Text.Wrap
                            }
                        }
                    }
                }

                // Section 1: Search game
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        Layout.topMargin: 20
                        text: qsTr("1. Search game info")
                        font.pixelSize: Themes.emulatorTarget.fontSizes.title
                        font.bold: true
                        color: Themes.emulatorTarget.colors.titleText
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        CustomTextField {
                            id: id_searchField

                            Layout.fillWidth: true
                            placeholderText: qsTr("Game name")
                            font.pixelSize: Themes.emulatorTarget.fontSizes.input
                            onAccepted: {
                                id_root.searchResults = []
                                id_root.searchGames()
                            }
                        }

                        CustomButton {
                            text: qsTr("Search")
                            enabled: !id_root.isSearching
                            onClicked: {
                                id_root.searchResults = []
                                id_root.searchGames()
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            text: id_root.statusText
                            font.pixelSize: Themes.emulatorTarget.fontSizes.description
                            color: id_root.statusIsError
                                ? Themes.emulatorTarget.colors.errorText
                                : Themes.emulatorTarget.colors.descriptionText
                        }
                    }

                    CustomBusyIndicator {
                        Layout.alignment: Qt.AlignHCenter
                        visible: p_running
                        p_indicatorSize: 40
                        p_running: id_root.isSearching
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Repeater {
                            model: id_root.searchResults

                            delegate: Rectangle {
                                id: id_resultRow

                                Layout.fillWidth: true
                                height: 44
                                radius: 6
                                color: id_resultRowMouseArea.pressed
                                    ? Themes.emulatorTarget.colors.resultBackgroundPressed
                                    : id_resultRowMouseArea.containsMouse
                                        ? Themes.emulatorTarget.colors.resultBackgroundHover
                                        : Themes.emulatorTarget.colors.resultBackground
                                border.width: 1
                                border.color: id_root.selectedAppId === modelData.id
                                    ? Themes.emulatorTarget.colors.resultBorderSelected
                                    : Themes.emulatorTarget.colors.resultBorder

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    spacing: 12

                                    Text {
                                        text: modelData.id
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                        color: Themes.emulatorTarget.colors.descriptionText
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.name
                                        elide: Text.ElideRight
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.label
                                        color: Themes.emulatorTarget.colors.labelText
                                    }
                                }

                                MouseArea {
                                    id: id_resultRowMouseArea

                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        id_root.selectGame(modelData)
                                        id_searchField.focus = false
                                    }
                                }
                            }
                        }
                    }
                }

                // Divider
                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: Themes.emulatorTarget.colors.divider
                }

                // AppId folder finder
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        Layout.topMargin: 10
                        Layout.fillWidth: true
                        text: qsTr("Scan system (Optional)")
                        font.pixelSize: Math.round(Themes.emulatorTarget.fontSizes.title * 0.58)
                        font.bold: true
                        color: Themes.emulatorTarget.colors.titleText
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Scan your system for existing emulator data that may have already been established.")
                        font.pixelSize: Themes.emulatorTarget.fontSizes.description
                        color: Themes.emulatorTarget.colors.descriptionText
                        wrapMode: Text.Wrap
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Note: This scanner only detects data created by supported emulators. Emulators that store data in game installation directory are not supported by this scanner.")
                        font.pixelSize: Themes.emulatorTarget.fontSizes.description
                        color: Themes.emulatorTarget.colors.descriptionText
                        wrapMode: Text.Wrap
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("If expected data is not found, the emulator may not have generated it yet. Try starting the game at least once to create the initial data.")
                        font.pixelSize: Themes.emulatorTarget.fontSizes.description
                        color: Themes.emulatorTarget.colors.descriptionText
                        wrapMode: Text.Wrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            Layout.maximumWidth: 360
                            text: id_root.appIdFolderFoundStatusText
                            font.pixelSize: Themes.emulatorTarget.fontSizes.description
                            color: id_root.appIdFolderFindStatusIsError
                                ? Themes.emulatorTarget.colors.errorText
                                : Themes.emulatorTarget.colors.descriptionText
                            elide: Text.ElideRight
                        }

                        Item {
                            Layout.fillWidth: true
                        }

                        CustomBusyIndicator {
                            visible: p_running
                            p_indicatorSize: 24
                            p_running: id_root.appIdFolderFindLoading
                        }

                        RowLayout {
                            visible: id_root.appIdFolderFoundStatusText !== ""
                            spacing: 8

                            CustomCheckBox {
                                text: qsTr("hide existing in library")
                                labelOnLeft: true
                                checked: id_root.hideExistingAppIdFolderResults
                                onToggled: id_root.hideExistingAppIdFolderResults = checked
                            }
                        }

                        CustomButton {
                            text: OS_WIN ? qsTr("Scan system") : qsTr("Scan prefix(es)")
                            enabled: !id_root.appIdFolderFindLoading
                            onClicked: {
                                if (OS_WIN) {
                                    id_root.startAppIdFolderFind("")
                                } else {
                                    id_appIdFolderFindRootDialog.open()
                                }
                            }
                        }
                    }

                    // AppId results
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        visible: id_root.visibleAppIdFolderFindResults.length > 0
                        Layout.preferredHeight: 270

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: 6
                            color: Themes.emulatorTarget.colors.resultBackground
                            border.width: 1
                            border.color: Themes.emulatorTarget.colors.resultBorder

                            ListView {
                                id: id_appIdFolderResultsList

                                readonly property int rowScrollbarReserve: id_root.visibleAppIdFolderFindResults.length >= 5 ? 25 : 0

                                anchors.fill: parent
                                anchors.margins: 6
                                clip: true
                                model: id_root.visibleAppIdFolderFindResults
                                spacing: 8
                                boundsBehavior: Flickable.StopAtBounds

                                HoverHandler {
                                    id: id_appIdFolderResultsHover
                                }

                                ScrollBar.vertical: CustomScrollBar {
                                    policy: ScrollBar.AsNeeded
                                }

                                delegate: Rectangle {
                                    id: id_appIdFolderResultRow

                                    required property var modelData
                                    readonly property bool canSelect: modelData.gameName && modelData.gameName.length > 0

                                    width: id_appIdFolderResultsList.width - id_appIdFolderResultsList.rowScrollbarReserve
                                    height: 56
                                    radius: 6
                                    opacity: canSelect ? 1.0 : 0.45
                                    color: id_appIdFolderResultMouseArea.pressed
                                        ? Themes.emulatorTarget.colors.resultBackgroundPressed
                                        : (id_appIdFolderResultMouseArea.containsMouse
                                            ? Themes.emulatorTarget.colors.resultBackgroundHover
                                            : Themes.emulatorTarget.colors.resultBackground)
                                    border.width: 1
                                    border.color: id_root.selectedAppId.toString() === modelData.appId.toString()
                                        ? Themes.emulatorTarget.colors.resultBorderSelected
                                        : Themes.emulatorTarget.colors.resultBorder

                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 12
                                        anchors.topMargin: 7
                                        anchors.bottomMargin: 7
                                        spacing: 3

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 10

                                            Text {
                                                Layout.fillWidth: true
                                                text: modelData.gameName && modelData.gameName.length > 0
                                                    ? qsTr("%1 - %2").arg(modelData.appId).arg(modelData.gameName)
                                                    : modelData.appId
                                                font.pixelSize: Themes.emulatorTarget.fontSizes.label
                                                font.bold: true
                                                color: Themes.emulatorTarget.colors.labelText
                                                elide: Text.ElideRight
                                            }

                                            Text {
                                                text: modelData.targetExists
                                                    ? qsTr("%1 · in library").arg(modelData.emulatorLabel || "-")
                                                    : (modelData.emulatorLabel || "-")
                                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                                color: Themes.emulatorTarget.colors.prefixWarningText
                                            }
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.path
                                            font.family: "monospace"
                                            font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                            color: Themes.emulatorTarget.colors.descriptionText
                                            elide: Text.ElideMiddle
                                        }
                                    }

                                    MouseArea {
                                        id: id_appIdFolderResultMouseArea

                                        anchors.fill: parent
                                        enabled: id_appIdFolderResultRow.canSelect
                                        hoverEnabled: enabled
                                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                        onClicked: id_root.selectAppIdFolderResult(modelData)
                                    }
                                }
                            }
                        }
                    }
                }

                // Divider
                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: Themes.emulatorTarget.colors.divider
                }

                // Section 2: Target details
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    RowLayout {
                        Layout.topMargin: 20
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("2. Target details")
                            font.pixelSize: Themes.emulatorTarget.fontSizes.title
                            font.bold: true
                            color: Themes.emulatorTarget.colors.titleText
                        }

                        CustomCheckBox {
                            text: qsTr("enter manually")
                            labelOnLeft: true
                            checked: id_root.manualGameEntry
                            onToggled: id_root.setManualGameEntry(checked)
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 14
                        rowSpacing: 10
                        enabled: id_root.manualGameEntry || id_root.selectedAppId > 0
                        opacity: enabled ? 1.0 : 0.45

                        // Achievement data source
                        Text {
                            Layout.preferredWidth: 200
                            text: qsTr("Achievement data source")
                            color: Themes.emulatorTarget.colors.descriptionText
                            font.pixelSize: Themes.emulatorTarget.fontSizes.label
                            wrapMode: Text.Wrap
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 24

                            C_RadioButton {
                                text: qsTr("Automatic detection")
                                checked: !id_root.manualAchievementData
                                ButtonGroup.group: id_achievementSourceGroup
                                onClicked: {
                                    id_root.manualAchievementData = false
                                    id_root.targetStatusText = ""
                                    id_root.targetStatusIsError = false
                                }
                            }

                            C_RadioButton {
                                text: qsTr("Specify achievement file manually (Advanced)")
                                checked: id_root.manualAchievementData
                                ButtonGroup.group: id_achievementSourceGroup
                                onClicked: {
                                    id_root.manualAchievementData = true
                                    id_root.targetStatusText = ""
                                    id_root.targetStatusIsError = false
                                }
                            }
                        }

                        Rectangle {
                            visible: id_root.manualAchievementData
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            implicitHeight: id_manualAchievementNotice.implicitHeight + 28
                            radius: 6
                            color: Themes.emulatorTarget.colors.infoBlockBackground
                            border.width: 1
                            border.color: Themes.emulatorTarget.colors.infoBlockBorder

                            RowLayout {
                                id: id_manualAchievementNotice

                                anchors.fill: parent
                                anchors.margins: 14
                                spacing: 10

                                Rectangle {
                                    Layout.alignment: Qt.AlignTop
                                    width: 18
                                    height: 18
                                    radius: width / 2
                                    color: "transparent"
                                    border.width: 1
                                    border.color: Themes.emulatorTarget.colors.infoIconBorder

                                    Text {
                                        anchors.centerIn: parent
                                        text: "i"
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.infoIcon
                                        font.italic: true
                                        font.bold: true
                                        color: Themes.emulatorTarget.colors.infoIconText
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 5

                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Manual achievement data source")
                                        color: Themes.emulatorTarget.colors.labelText
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.label
                                        font.bold: true
                                        wrapMode: Text.Wrap
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Overrides automatic detection. Select the corresponding emulator to ensure proper data parsing.")
                                        color: Themes.emulatorTarget.colors.descriptionText
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                        wrapMode: Text.Wrap
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("File: Select a specific achievement data file directly.")
                                        color: Themes.emulatorTarget.colors.descriptionText
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                        wrapMode: Text.Wrap
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Folder: Select a directory to monitor for the default file, including files created in the future.")
                                        color: Themes.emulatorTarget.colors.descriptionText
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                        wrapMode: Text.Wrap
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        Layout.topMargin: 2
                                        text: qsTr("Using a folder? Expected file names and formats are displayed in the information box at the top of this view.")
                                        color: Themes.emulatorTarget.colors.descriptionMutedText
                                        font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                        wrapMode: Text.Wrap
                                    }
                                }
                            }
                        }

                        // ID
                        Text {
                            Layout.preferredWidth: 200
                            text: qsTr("ID")
                            color: Themes.emulatorTarget.colors.descriptionText
                            font.pixelSize: Themes.emulatorTarget.fontSizes.label
                            wrapMode: Text.Wrap
                        }

                        CustomTextField {
                            id: id_appIdField

                            Layout.fillWidth: true
                            readOnly: !id_root.manualGameEntry
                            selectByMouse: id_root.manualGameEntry
                            focusPolicy: id_root.manualGameEntry ? Qt.StrongFocus : Qt.NoFocus
                            text: id_root.selectedAppId > 0 ? id_root.selectedAppId.toString() : ""
                            validator: IntValidator { bottom: 1 }
                            onTextEdited: {
                                id_root.selectedAppId = text.length > 0 ? parseInt(text) : 0
                                id_root.targetStatusText = ""
                                id_root.targetStatusIsError = false
                            }
                        }

                        // Name
                        Text {
                            Layout.preferredWidth: 200
                            text: qsTr("Name")
                            color: Themes.emulatorTarget.colors.descriptionText
                            font.pixelSize: Themes.emulatorTarget.fontSizes.label
                            wrapMode: Text.Wrap
                        }

                        CustomTextField {
                            Layout.fillWidth: true
                            readOnly: !id_root.manualGameEntry
                            selectByMouse: id_root.manualGameEntry
                            focusPolicy: id_root.manualGameEntry ? Qt.StrongFocus : Qt.NoFocus
                            text: id_root.selectedName
                            onTextEdited: {
                                id_root.selectedName = text
                                id_root.targetStatusText = ""
                                id_root.targetStatusIsError = false
                            }
                        }

                        // Emulator type
                        Text {
                            visible: id_root.manualAchievementData
                            Layout.preferredWidth: 200
                            text: qsTr("Emulator type")
                            color: Themes.emulatorTarget.colors.descriptionText
                            font.pixelSize: Themes.emulatorTarget.fontSizes.label
                            wrapMode: Text.Wrap
                        }

                        CustomComboBox {
                            id: id_emulatorTypeCombo

                            visible: id_root.manualAchievementData
                            Layout.fillWidth: true
                            model: id_root.emulatorTypeOptions
                            currentIndex: 0
                            p_textFromValue: function(value) {
                                return value.label
                            }
                            onActivated: {
                                id_root.targetStatusText = ""
                                id_root.targetStatusIsError = false
                            }
                        }

                        // Location type
                        Text {
                            visible: id_root.manualAchievementData
                            Layout.preferredWidth: 200
                            text: qsTr("Location type")
                            color: Themes.emulatorTarget.colors.descriptionText
                            font.pixelSize: Themes.emulatorTarget.fontSizes.label
                            wrapMode: Text.Wrap
                        }

                        RowLayout {
                            visible: id_root.manualAchievementData
                            Layout.fillWidth: true
                            spacing: 24

                            C_RadioButton {
                                text: qsTr("Folder")
                                checked: id_root.achievementLocationIsFolder
                                ButtonGroup.group: id_achievementLocationTypeGroup
                                onClicked: {
                                    id_root.achievementLocationIsFolder = true
                                    id_root.targetStatusText = ""
                                    id_root.targetStatusIsError = false
                                }
                            }

                            C_RadioButton {
                                text: qsTr("File")
                                checked: !id_root.achievementLocationIsFolder
                                ButtonGroup.group: id_achievementLocationTypeGroup
                                onClicked: {
                                    id_root.achievementLocationIsFolder = false
                                    id_root.targetStatusText = ""
                                    id_root.targetStatusIsError = false
                                }
                            }
                        }

                        // Achievement data location
                        Text {
                            visible: id_root.manualAchievementData
                            Layout.preferredWidth: 200
                            text: id_root.achievementLocationIsFolder
                                ? qsTr("Achievement data folder")
                                : qsTr("Achievement file")
                            color: Themes.emulatorTarget.colors.descriptionText
                            font.pixelSize: Themes.emulatorTarget.fontSizes.label
                            wrapMode: Text.Wrap
                        }

                        CustomTextField {
                            visible: id_root.manualAchievementData
                            Layout.fillWidth: true
                            readOnly: true
                            selectByMouse: false
                            text: id_root.achievementLocationIsFolder
                                ? id_root.customAchievementFolder
                                : id_root.customAchievementFile
                            placeholderText: id_root.achievementLocationIsFolder
                                ? qsTr("Path to achievement data folder")
                                : qsTr("Path to achievement file")

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: id_root.achievementLocationIsFolder
                                    ? id_achievementDataFolderDialog.open()
                                    : id_achievementDataFileDialog.open()
                            }
                        }

                        // Prefix Location
                        ColumnLayout {
                            visible: !id_root.manualAchievementData && !OS_WIN
                            Layout.preferredWidth: 200
                            spacing: 2

                            Text {
                                text: qsTr("Prefix Location")
                                color: Themes.emulatorTarget.colors.descriptionText
                                font.pixelSize: Themes.emulatorTarget.fontSizes.label
                                wrapMode: Text.Wrap
                            }

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Select the drive_c or equivalent folder\ninside your Wine/Proton/Bottle prefix")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                color: Themes.emulatorTarget.colors.descriptionMutedText
                                wrapMode: Text.Wrap
                            }
                        }

                        ColumnLayout {
                            visible: !id_root.manualAchievementData && !OS_WIN
                            Layout.fillWidth: true
                            spacing: 4

                            CustomTextField {
                                id: id_prefixLocationField

                                Layout.fillWidth: true
                                readOnly: true
                                selectByMouse: false
                                placeholderText: qsTr("e.g. /home/user/prefix/drive_c")

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: id_prefixFolderDialog.open()
                                }
                            }

                            Text {
                                visible: id_root.prefixWarning
                                Layout.fillWidth: true
                                text: qsTr("⚠ Expected a drive_c or equivalent folder. Make sure the selected folder contains or will contain a subdirectory matching the game ID (%1). This is required for achievement detection to work.").arg(id_root.selectedAppId > 0
                                    ? id_root.selectedAppId.toString()
                                    : qsTr("not set"))
                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                color: Themes.emulatorTarget.colors.prefixWarningText
                                wrapMode: Text.Wrap
                            }
                        }

                        // Game Executable
                        ColumnLayout {
                            Layout.preferredWidth: 200
                            spacing: 2

                            Text {
                                text: qsTr("Game Executable")
                                color: Themes.emulatorTarget.colors.descriptionText
                                font.pixelSize: Themes.emulatorTarget.fontSizes.label
                                wrapMode: Text.Wrap
                            }

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Used to track activity")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                color: Themes.emulatorTarget.colors.descriptionMutedText
                                wrapMode: Text.Wrap
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            CustomTextField {
                                id: id_installLocationField

                                Layout.fillWidth: true
                                readOnly: true
                                selectByMouse: false
                                placeholderText: qsTr("Path to game executable (.exe)")

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: id_exeFileDialog.open()
                                }
                            }

                            Text {
                                visible: id_root.detectedSteamAppIdMismatch
                                Layout.fillWidth: true
                                text: qsTr("Detected Steam app ID(s) inside executable path: %1. Selected ID is %2. Make sure the ID is correct. Edit manually if needed. You can check IDs on steamdb.info.").arg(id_root.detectedSteamAppIds.join(", ")).arg(id_root.selectedAppId.toString())
                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                color: Themes.emulatorTarget.colors.prefixWarningText
                                wrapMode: Text.Wrap
                            }
                        }

                        // Installation Directory
                        ColumnLayout {
                            visible: !id_root.manualAchievementData
                            Layout.preferredWidth: 200
                            spacing: 2

                            Text {
                                text: qsTr("Game Installation Directory")
                                color: Themes.emulatorTarget.colors.descriptionText
                                font.pixelSize: Themes.emulatorTarget.fontSizes.label
                                wrapMode: Text.Wrap
                            }

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Used for scanning install-dir based emulators like NemirtingasGalaxyEmulator, Tenoke, SOVEREIGN and ALI213")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.descriptionSubtle
                                color: Themes.emulatorTarget.colors.descriptionMutedText
                                wrapMode: Text.Wrap
                            }

                            CustomCheckBox {
                                Layout.topMargin: 4
                                text: qsTr("Install-dir emulator used")
                                checked: id_root.installationDirScanEnabled
                                onToggled: {
                                    id_root.installationDirScanEnabled = checked
                                    id_root.targetStatusText = ""
                                    id_root.targetStatusIsError = false
                                }
                            }
                        }

                        ColumnLayout {
                            visible: !id_root.manualAchievementData
                            Layout.fillWidth: true
                            spacing: 4

                            CustomTextField {
                                id: id_installDirField

                                Layout.fillWidth: true
                                enabled: id_root.installationDirScanEnabled
                                opacity: enabled ? 1.0 : 0.55
                                readOnly: true
                                selectByMouse: false
                                placeholderText: id_root.installDirectoryPlaceholder

                                MouseArea {
                                    anchors.fill: parent
                                    enabled: id_root.installationDirScanEnabled
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: id_installFolderDialog.open()
                                }
                            }

                            Text {
                                visible: id_root.detectedGogConfig
                                Layout.fillWidth: true
                                text: qsTr("GOG files detected inside executable path. If you use a GOG emulator, enable 'Install-dir emulator used' if needed.")
                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                color: Themes.emulatorTarget.colors.prefixWarningText
                                wrapMode: Text.Wrap
                            }
                        }

                        Item {
                            Layout.fillWidth: true
                        }

                        // Confirm row
                        RowLayout {
                            spacing: 12
                            Layout.topMargin: 4

                            Item {
                                Layout.fillWidth: true
                            }

                            Text {
                                Layout.preferredWidth: 420
                                Layout.maximumWidth: 420
                                visible: id_root.targetStatusText.length > 0
                                text: id_root.targetStatusText
                                font.pixelSize: Themes.emulatorTarget.fontSizes.description
                                color: id_root.targetStatusIsError
                                    ? Themes.emulatorTarget.colors.errorText
                                    : Themes.emulatorTarget.colors.descriptionText
                                wrapMode: Text.Wrap
                                horizontalAlignment: Text.AlignRight
                                verticalAlignment: Text.AlignVCenter
                            }

                            CustomBusyIndicator {
                                Layout.alignment: Qt.AlignVCenter
                                visible: p_running
                                p_indicatorSize: 22
                                p_running: id_root.isCreatingTarget
                            }

                            Rectangle {
                                id: id_confirmTarget

                                readonly property bool canConfirm: id_root.canConfirmTarget()

                                implicitHeight: 32
                                implicitWidth: id_confirmTargetLabel.implicitWidth + 60
                                radius: 6
                                enabled: canConfirm
                                opacity: enabled ? 1.0 : 0.45

                                color: id_confirmTargetMouseArea.pressed
                                    ? Themes.globalStyle.withAlpha(id_root.themedCompletionColor, 0.35)
                                    : id_confirmTargetMouseArea.containsMouse
                                        ? Themes.globalStyle.withAlpha(id_root.themedProgressColor, 0.26)
                                        : Themes.globalStyle.withAlpha(id_root.themedProgressColor, 0.10)

                                border.width: 1
                                border.color: id_confirmTargetMouseArea.pressed
                                    ? Themes.globalStyle.withAlpha(id_root.themedCompletionColor, 0.90)
                                    : id_confirmTargetMouseArea.containsMouse
                                        ? Themes.globalStyle.withAlpha(id_root.themedCompletionColor, 0.75)
                                        : Themes.globalStyle.withAlpha(id_root.themedCompletionColor, 0.62)

                                Behavior on color {
                                    ColorAnimation {
                                        duration: 120
                                    }
                                }

                                Text {
                                    id: id_confirmTargetLabel

                                    anchors.centerIn: parent
                                    text: qsTr("Confirm")
                                    color: id_root.themedCompletionColor
                                    font.pixelSize: Themes.emulatorTarget.fontSizes.confirmButton
                                }

                                MouseArea {
                                    id: id_confirmTargetMouseArea
                                    
                                    anchors.fill: parent
                                    enabled: id_confirmTarget.canConfirm
                                    hoverEnabled: enabled
                                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor

                                    onClicked: id_root.createTarget()
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
