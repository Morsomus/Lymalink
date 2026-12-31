/////////////////////////////////////////////////////////
// File: Dashboard.qml
// Date: 2026-05-02
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Dashboard displaying tracked content.
/////////////////////////////////////////////////////////

import Lymalink
import app.themes 1.0
import app.settings 1.0

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: id_root

    // Internals _____________________________________________
    property string activeLayout: ctxSettings.dashboardToolbarLayout // list, detailedList, smallCardGrid, defaultCardGrid, largeCardGrid
    property bool noTargetsAvailable: false
    property var pendingTargetDetails: null
    property bool showingTargetDetails: false
    property bool showingAddTarget: false
    property bool addTargetBusy: false
    property real dashboardScrollLocation: 0
    property var loadingTargetAppIds: []
    property var filteredTargets: []
    property int currentPage: 1
    readonly property int pageSize: calculatePageSize()
    property int appliedPageSize: 0
    property int totalPages: 1
    property int totalTargetCount: 0
    property bool targetsReleasedToTray: false
    property string activeSort: ctxSettings.dashboardToolbarSort
    property bool activeSortDescending: ctxSettings.dashboardToolbarSortDescending
    property var activeFilters: ctxSettings.dashboardToolbarFilters.length > 0 ? ctxSettings.dashboardToolbarFilters : ["none"]
    property string activeSearch: ""
    property var targetDetailsAchievements: []
    property string targetDetailsActiveSearch: ""
    property string targetDetailsActiveSort: "unlockDate"
    property bool targetDetailsSortDescending: false
    property var targetDetailsActiveFilters: ["all"]
    property bool showAllHiddenAchievements: false
    property var pendingLocalAchievementScanAppIds: []
    property bool localAchievementScanActive: false
    property int localAchievementScanAppId: 0
    property int hydrationCompletionScanAppId: 0
    property bool hydrationCompletionScanStarted: false
    property int detailsRefreshScanAppId: 0
    readonly property int requiredWindowMinimumWidth: activeLayout === "detailedList" || showingTargetDetails ? 1280 : 900
    readonly property bool backendServiceReady: typeof ctxBackendService !== "undefined" && ctxBackendService !== null
    readonly property bool backendServiceUsable: backendServiceReady && ctxBackendService.serviceAvailable && ctxBackendService.serviceActive
    readonly property var activeTargetIds: backendServiceReady ? ctxBackendService.activeTargetIds : []
    readonly property bool anyTargetIsActive: activeTargetIds.length > 0

    onPageSizeChanged: id_layoutRefreshTimer.restart()
    onShowingTargetDetailsChanged: {
        id_dashboardToolbar.closeOpenPanels()
        if (!showingTargetDetails) {
            id_root.showAllHiddenAchievements = false
            id_root.cancelDetailsRefreshScan()
        }
    }
    onShowingAddTargetChanged: id_dashboardToolbar.closeOpenPanels()
    onBackendServiceUsableChanged: {
        if (!backendServiceUsable && hydrationCompletionScanAppId > 0) {
            id_root.finishHydrationCompletionScan(hydrationCompletionScanAppId, false, true)
        } else if (backendServiceUsable && !ctxLymalink.steamHydrationBusy) {
            id_root.processPendingLocalAchievementScan()
        }
    }

    KeyboardNavigation {
        id: id_keyboardNavigation

        enabled: !id_root.showingAddTarget && !id_root.targetsReleasedToTray
        p_scrollView: enabled && id_cardLayoutLoader.status === Loader.Ready ? id_cardLayoutLoader.item.p_scrollView : null
        p_scrollingEnabled: id_root.showingTargetDetails || (id_root.activeLayout === "list" || id_root.activeLayout === "detailedList" ? ctxSettings.dashboardScrollableListDetailsView : ctxSettings.dashboardScrollableCardView)
        p_pagingEnabled: !id_root.showingTargetDetails && id_root.totalTargetCount > 0
        p_blocked: id_dashboardToolbar.p_keyboardNavigationBlocked || id_errorPopup.visible
        onPageRequested: (direction) => id_root.goToPage(id_root.currentPage + direction)
    }

    ListModel {
        id: id_targetModel
    }

    ListModel {
        id: id_targetDetailsAchievementModel
    }

    Timer {
        id: id_searchRefreshTimer

        interval: 250
        repeat: false
        onTriggered: id_root.refreshTargets()
    }

    Timer {
        id: id_layoutRefreshTimer

        interval: 250
        repeat: false
        onTriggered: {
            if (!id_root.targetsReleasedToTray && !id_root.showingTargetDetails && !id_root.showingAddTarget && id_root.pageSize !== id_root.appliedPageSize) {
                id_root.recalculatePaging(false)
            }
        }
    }

    Timer {
        id: id_localAchievementScanTimer

        interval: 1000
        repeat: false
        onTriggered: id_root.processPendingLocalAchievementScan()
    }

    Timer {
        id: id_detailsRefreshScanFallbackTimer

        interval: 32000
        repeat: false
        onTriggered: id_root.finishDetailsRefreshScan(id_root.detailsRefreshScanAppId)
    }

    Timer {
        id: id_hydrationCompletionScanFallbackTimer

        interval: 32000
        repeat: false
        onTriggered: id_root.finishHydrationCompletionScan(id_root.hydrationCompletionScanAppId, true, true)
    }

    ErrorPopup {
        id: id_errorPopup
    }

    Component.onCompleted: refreshTargets()

    TapHandler {
        acceptedButtons: Qt.LeftButton
        onTapped: function(eventPoint) {
            const toolbarPoint = id_dashboardToolbar.mapFromItem(id_root, eventPoint.position.x, eventPoint.position.y)
            id_dashboardToolbar.closeOpenPanelsIfOutsideSelection(toolbarPoint.x, toolbarPoint.y)
        }
    }

    Connections {
        target: ctxSettings

        function onSignalDefaultsReset() {
            id_root.activeLayout = ctxSettings.dashboardToolbarLayout
            id_root.activeSort = ctxSettings.dashboardToolbarSort
            id_root.activeSortDescending = ctxSettings.dashboardToolbarSortDescending
            id_root.activeFilters = ctxSettings.dashboardToolbarFilters.length > 0 ? ctxSettings.dashboardToolbarFilters : ["none"]
            id_root.targetDetailsActiveSort = "unlockDate"
            id_root.targetDetailsSortDescending = false
            id_root.targetDetailsActiveFilters = ["all"]
            id_root.targetDetailsActiveSearch = ""
            id_root.refreshTargets()
            id_root.refreshTargetDetailsAchievements()
        }
    }

    function calculatePageSize() {
        const isList = id_root.activeLayout === "list" || id_root.activeLayout === "detailedList"
        const cardWidth = id_root.activeLayout === "largeCardGrid" ? 240 : id_root.activeLayout === "smallCardGrid" ? 152 : 200
        const rowHeight = isList
            ? (id_root.activeLayout === "detailedList" ? 136 : 64)
            : (id_root.activeLayout === "largeCardGrid" ? 360 : id_root.activeLayout === "smallCardGrid" ? 228 : 300)
        const spacing = isList ? 6 : 16
        const availableWidth = id_cardLayoutLoader.item && !isList && typeof id_cardLayoutLoader.item.p_contentWidth === "number"
            ? id_cardLayoutLoader.item.p_contentWidth
            : id_cardLayoutLoader.width
        const columns = isList ? 1 : Math.max(1, Math.floor((availableWidth + spacing) / (cardWidth + spacing)))
        const scrollable = isList ? ctxSettings.dashboardScrollableListDetailsView : ctxSettings.dashboardScrollableCardView
        if (scrollable) {
            const rowsPerPage = isList ? ctxSettings.dashboardListDetailsRowsPerPage : ctxSettings.dashboardCardRowsPerPage
            return columns * rowsPerPage
        }

        // Measure the existing layout without depending on pager visibility
        const availableHeight = id_dashboardLayout.height - id_dashboardToolbar.height - 1 - 2 * id_dashboardLayout.spacing
        const padding = isList ? 0 : 12 // Flow top padding plus the original container padding
        let rows = Math.max(1, Math.floor((availableHeight - padding + spacing) / (rowHeight + spacing)))
        if (id_root.totalTargetCount > columns * rows) {
            rows = Math.max(1, Math.floor((availableHeight - 36 - id_dashboardLayout.spacing - padding + spacing) / (rowHeight + spacing)))
        }
        return columns * rows
    }

    function recalculatePaging(resetScroll) {
        id_layoutRefreshTimer.stop()
        id_root.totalPages = Math.max(1, Math.ceil(id_root.totalTargetCount / id_root.pageSize))
        id_root.currentPage = Math.max(1, Math.min(id_root.currentPage, id_root.totalPages))
        id_root.rebuildTargetPage()
        id_root.appliedPageSize = id_root.pageSize

        if (resetScroll) {
            id_root.resetDashboardScroll()
        }
    }

    function refreshTargets() {
        id_root.targetsReleasedToTray = false

        const targets = ctxLymalink.FetchDashboardTargets()
        const filteredTargets = id_root.filterTargets(targets)
        id_root.sortTargets(filteredTargets)

        for (let i = 0; i < filteredTargets.length; ++i) {
            filteredTargets[i].isLoading = id_root.isTargetLoading(filteredTargets[i].id, filteredTargets[i].targetType)
        }

        id_root.filteredTargets = filteredTargets
        id_root.totalTargetCount = filteredTargets.length
        id_root.recalculatePaging(false)
        id_root.noTargetsAvailable = id_root.totalTargetCount === 0
    }

    function probeRuntimeWriteAccess() {
        return ctxLymalink.ProbeDatabaseRuntimeWriteAccess()
    }

    function rebuildTargetPage() {
        id_keyboardNavigation.stopScrolling()
        id_targetModel.clear()

        const startIndex = (id_root.currentPage - 1) * id_root.pageSize
        const endIndex = Math.min(startIndex + id_root.pageSize, id_root.totalTargetCount)
        for (let i = startIndex; i < endIndex; ++i) {
            const target = id_root.filteredTargets[i]
            target.rowLayout = id_root.activeLayout === "detailedList" ? "detailedList" : "list"
            target.isLoading = id_root.isTargetLoading(target.id, target.targetType)
            id_targetModel.append(target)
        }
    }

    function resetDashboardScroll() {
        id_keyboardNavigation.stopScrolling()
        id_root.dashboardScrollLocation = 0
        if (id_cardLayoutLoader.status === Loader.Ready
            && id_cardLayoutLoader.item
            && typeof id_cardLayoutLoader.item.restoreScrollLocation === "function") {
            id_cardLayoutLoader.item.restoreScrollLocation(0)
        }
    }

    function goToPage(page) {
        const nextPage = Math.max(1, Math.min(page, id_root.totalPages))
        if (nextPage === id_root.currentPage) {
            return
        }

        id_root.currentPage = nextPage
        id_root.resetDashboardScroll()
        id_root.rebuildTargetPage()
    }

    function pagerItems() {
        const pages = []
        if (id_root.totalPages <= 7) {
            for (let page = 1; page <= id_root.totalPages; ++page) {
                pages.push({ label: page.toString(), page: page, isEllipsis: false })
            }
            return pages
        }

        function appendPage(page) {
            pages.push({ label: page.toString(), page: page, isEllipsis: false })
        }

        function appendEllipsis() {
            pages.push({ label: "...", page: -1, isEllipsis: true })
        }

        appendPage(1)

        const middleStart = Math.max(2, id_root.currentPage - 1)
        const middleEnd = Math.min(id_root.totalPages - 1, id_root.currentPage + 1)

        if (middleStart > 2) {
            appendEllipsis()
        }

        for (let page = middleStart; page <= middleEnd; ++page) {
            appendPage(page)
        }

        if (middleEnd < id_root.totalPages - 1) {
            appendEllipsis()
        }

        appendPage(id_root.totalPages)
        return pages
    }

    function pageRangeLabel() {
        if (id_root.totalTargetCount === 0) {
            return qsTr("Page 0 of 0 - 0 of 0")
        }

        const start = ((id_root.currentPage - 1) * id_root.pageSize) + 1
        const end = Math.min(id_root.currentPage * id_root.pageSize, id_root.totalTargetCount)
        return qsTr("Page %1 of %2 - %3-%4 of %5")
            .arg(id_root.currentPage)
            .arg(id_root.totalPages)
            .arg(start)
            .arg(end)
            .arg(id_root.totalTargetCount)
    }

    function showingDashboardTargets() {
        return !id_root.targetsReleasedToTray
            && !id_root.showingTargetDetails
            && !id_root.showingAddTarget
            && !id_root.noTargetsAvailable
    }

    function releaseVisibleTargetsForTray() {
        id_layoutRefreshTimer.stop()
        id_searchRefreshTimer.stop()
        id_targetModel.clear()
        id_root.targetsReleasedToTray = true
    }

    function restoreVisibleTargetsFromTray() {
        if (id_root.targetsReleasedToTray) {
            id_root.refreshTargets()
        }
    }

    function matchesFilter(target, filter) {
        const achievementCount = Number(target.achievementCount ?? 0)
        const achievementTotal = Number(target.achievementTotal ?? 0)
        const targetType = (target.targetType ?? "").toString().toLocaleLowerCase()
        const status = (target.status ?? "").toString().toLocaleLowerCase()
        const isInstallableTarget = targetType !== "steam"

        switch (filter) {
            case "none":         return true
            case "completed":    return achievementTotal > 0 && achievementCount >= achievementTotal
            case "uncompleted":  return achievementTotal <= 0 || achievementCount < achievementTotal
            case "custom":       return targetType === "custom"
            case "emulator":     return targetType === "emulator"
            case "steam":        return targetType === "steam"
            case "hidden":       return Boolean(target.targetHidden)
            case "installed":    return isInstallableTarget && status === "installed"
            case "notInstalled": return isInstallableTarget && status === "not installed"
            default:             return true
        }
    }

    function filterTargets(targets) {
        const filters = id_root.activeFilters
        const showingHiddenTargets = filters.indexOf("hidden") !== -1
        const searchTerms = id_root.activeSearch
            .trim()
            .toLocaleLowerCase()
            .split(/\s+/)
            .filter(function(term) { return term.length > 0 })

        return targets.filter(function(target) {
            if (filters.indexOf("none") !== -1) {
                if (Boolean(target.targetHidden)) {
                    return false
                }
            } else if (!showingHiddenTargets && Boolean(target.targetHidden)) {
                return false
            }

            if (filters.indexOf("none") === -1) {
                let filterMatched = false
                for (let i = 0; i < filters.length; ++i) {
                    if (id_root.matchesFilter(target, filters[i])) {
                        filterMatched = true
                        break
                    }
                }

                if (!filterMatched) {
                    return false
                }
            }

            return id_root.matchesSearch(target, searchTerms)
        })
    }

    function matchesSearch(target, searchTerms) {
        if (searchTerms.length === 0) {
            return true
        }

        const searchableText = [
            target.title,
            target.targetType,
            target.status,
            target.id
        ].map(function(value) {
            return (value ?? "").toString().toLocaleLowerCase()
        }).join(" ")

        for (let i = 0; i < searchTerms.length; ++i) {
            if (searchableText.indexOf(searchTerms[i]) === -1) {
                return false
            }
        }

        return true
    }

    function sortValue(target, sort) {
        switch (sort) {
            case "title":        return (target.title ?? "").toString().toLocaleLowerCase()
            case "progress":     return Number(target.progressValue ?? 0)
            case "recentUnlock": return Number(target.recentUnlockTimestamp ?? 0)
            case "playtime":     return Number(target.playtimeSeconds ?? 0)
            case "lastPlayed":   return Number(target.lastPlayedTimestamp ?? 0)
            case "dateAdded":    return Number(target.dateAddedTimestamp ?? 0)
            default:             return (target.title ?? "").toString().toLocaleLowerCase()
        }
    }

    function sortTargets(targets) {
        const sort = id_root.activeSort
        const direction = id_root.activeSortDescending ? -1 : 1

        targets.sort(function(left, right) {
            const leftValue = id_root.sortValue(left, sort)
            const rightValue = id_root.sortValue(right, sort)

            if (leftValue < rightValue) return -1 * direction
            if (leftValue > rightValue) return 1 * direction

            const leftTitle = (left.title ?? "").toString().toLocaleLowerCase()
            const rightTitle = (right.title ?? "").toString().toLocaleLowerCase()
            if (leftTitle < rightTitle) return -1
            if (leftTitle > rightTitle) return 1
            return 0
        })
    }

    function matchesTargetDetailsFilter(achievement, filter) {
        switch (filter) {
            case "all":      return true
            case "unlocked": return Boolean(achievement.unlocked)
            case "locked":   return !Boolean(achievement.unlocked) && !Boolean(achievement.achievementHidden)
            case "hidden":   return !Boolean(achievement.unlocked) && Boolean(achievement.achievementHidden)
            default:         return true
        }
    }

    function filterTargetDetailsAchievements(achievements) {
        const filters = id_root.targetDetailsActiveFilters
        const searchTerms = id_root.targetDetailsActiveSearch
            .trim()
            .toLocaleLowerCase()
            .split(/\s+/)
            .filter(function(term) { return term.length > 0 })

        return achievements.filter(function(achievement) {
            if (filters.indexOf("all") === -1) {
                let filterMatched = false
                for (let i = 0; i < filters.length; ++i) {
                    if (id_root.matchesTargetDetailsFilter(achievement, filters[i])) {
                        filterMatched = true
                        break
                    }
                }

                if (!filterMatched) {
                    return false
                }
            }

            return id_root.matchesTargetDetailsSearch(achievement, searchTerms)
        })
    }

    function matchesTargetDetailsSearch(achievement, searchTerms) {
        if (searchTerms.length === 0) {
            return true
        }

        const searchableText = [
            achievement.achievementName,
            achievement.achievementDescription
        ].map(function(value) {
            return (value ?? "").toString().toLocaleLowerCase()
        }).join(" ")

        for (let i = 0; i < searchTerms.length; ++i) {
            if (searchableText.indexOf(searchTerms[i]) === -1) {
                return false
            }
        }

        return true
    }

    function targetDetailsSectionRank(sectionKey) {
        switch (sectionKey) {
            case "unlocked":          return 0
            case "locked":            return 1
            case "achievementHidden": return 2
            default:                  return 3
        }
    }

    function targetDetailsSortValue(achievement, sort) {
        switch (sort) {
            case "name":             return (achievement.achievementName ?? "").toString().toLocaleLowerCase()
            case "unlockDate":       return Number(achievement.unlockTimestamp ?? 0)
            case "globalPercentage": return Number(achievement.globalUnlockPercentage ?? 0)
            default:                 return (achievement.achievementName ?? "").toString().toLocaleLowerCase()
        }
    }

    function sortTargetDetailsAchievements(achievements) {
        const sort = id_root.targetDetailsActiveSort
        const descending = sort === "unlockDate"
            ? !id_root.targetDetailsSortDescending
            : id_root.targetDetailsSortDescending
        const direction = descending ? -1 : 1

        achievements.sort(function(left, right) {
            const leftSection = id_root.targetDetailsSectionRank(left.sectionKey)
            const rightSection = id_root.targetDetailsSectionRank(right.sectionKey)
            if (leftSection < rightSection) return -1
            if (leftSection > rightSection) return 1

            const leftValue = id_root.targetDetailsSortValue(left, sort)
            const rightValue = id_root.targetDetailsSortValue(right, sort)
            if (leftValue < rightValue) return -1 * direction
            if (leftValue > rightValue) return 1 * direction

            const leftName = (left.achievementName ?? "").toString().toLocaleLowerCase()
            const rightName = (right.achievementName ?? "").toString().toLocaleLowerCase()
            if (leftName < rightName) return -1
            if (leftName > rightName) return 1
            return 0
        })
    }

    function refreshTargetDetailsAchievements() {
        id_targetDetailsAchievementModel.clear()

        const achievements = id_root.filterTargetDetailsAchievements(id_root.targetDetailsAchievements.slice())
        id_root.sortTargetDetailsAchievements(achievements)
        for (let i = 0; i < achievements.length; ++i) {
            id_targetDetailsAchievementModel.append(achievements[i])
        }
    }

    function syncTargetRowLayout() {
        const rowLayout = id_root.activeLayout === "detailedList" ? "detailedList" : "list"
        for (let i = 0; i < id_targetModel.count; ++i) {
            id_targetModel.setProperty(i, "rowLayout", rowLayout)
        }
    }

    function targetKey(appId, targetType) {
        return appId + ":" + (targetType ?? "Emulator")
    }

    function isTargetLoading(appId, targetType) {
        return loadingTargetAppIds.indexOf(id_root.targetKey(appId, targetType)) !== -1
    }

    function setTargetLoading(appId, targetType, loading) {
        const key = id_root.targetKey(appId, targetType)
        const index = loadingTargetAppIds.indexOf(key)
        if (loading && index === -1) {
            loadingTargetAppIds = loadingTargetAppIds.concat([key])
        } else if (!loading && index !== -1) {
            const nextIds = loadingTargetAppIds.slice()
            nextIds.splice(index, 1)
            loadingTargetAppIds = nextIds
        }

        for (let i = 0; i < id_root.filteredTargets.length; ++i) {
            const target = id_root.filteredTargets[i]
            if (id_root.targetKey(target.id, target.targetType) === key) {
                target.isLoading = loading
                break
            }
        }

        for (let i = 0; i < id_targetModel.count; ++i) {
            const target = id_targetModel.get(i)
            if (id_root.targetKey(target.id, target.targetType) === key) {
                id_targetModel.setProperty(i, "isLoading", loading)
                break
            }
        }
    }

    function saveDashboardScrollLocation() {
        if (id_cardLayoutLoader.status === Loader.Ready
            && id_cardLayoutLoader.item
            && typeof id_cardLayoutLoader.item.currentScrollLocation === "function") {
            id_root.dashboardScrollLocation = id_cardLayoutLoader.item.currentScrollLocation()
        }
    }

    function onTargetSelected(appId, targetType) {
        id_root.saveDashboardScrollLocation()

        if (!id_root.probeRuntimeWriteAccess()) {
            return
        }

        if (id_root.backendServiceUsable) {
            id_root.scheduleLocalAchievementScan(appId, targetType)
        }

        const details = ctxLymalink.FetchTargetDetails(appId, targetType)

        id_root.targetDetailsAchievements = details.achievements ?? []
        id_root.targetDetailsActiveSearch = ""
        id_root.refreshTargetDetailsAchievements()

        id_root.pendingTargetDetails = details
        id_root.showAllHiddenAchievements = false
        id_root.showingTargetDetails = true
    }

    function reloadTargetDetails(appId, targetType) {
        if (!id_root.pendingTargetDetails || id_root.pendingTargetDetails.id !== appId || id_root.pendingTargetDetails.targetType !== targetType) {
            return
        }

        const details = ctxLymalink.FetchTargetDetails(appId, targetType)
        id_root.targetDetailsAchievements = details.achievements ?? []
        id_root.refreshTargetDetailsAchievements()
        id_root.pendingTargetDetails = details
        id_root.refreshTargets()
    }

    function reloadBackendTargets() {
        if (typeof ctxBackendService !== "undefined" && ctxBackendService !== null) {
            ctxBackendService.ReloadAllTargets()
        }
    }

    function refreshSelectedTargetDetails(appId, targetType) {
        if (!id_root.probeRuntimeWriteAccess()) {
            return
        }

        if (targetType === "Emulator" && id_root.backendServiceUsable) {
            id_root.startDetailsRefreshScan(appId)
        } else {
            id_root.reloadTargetDetails(appId, targetType)
        }
    }

    function startDetailsRefreshScan(appId) {
        if (appId <= 0 || id_root.detailsRefreshScanAppId > 0 || ctxLymalink.steamHydrationBusy || !id_root.backendServiceUsable || id_root.anyTargetIsActive) {
            return
        }

        if (!ctxLymalink.ResetTargetAchievementDataLocation(appId)) {
            id_errorPopup.showError(qsTr("Couldn't Rescan Achievement Data"), ctxLymalink.GetLastOperationError())
            return
        }

        id_root.detailsRefreshScanAppId = appId
        id_detailsRefreshScanFallbackTimer.restart()
        ctxBackendService.StartManualAchievementDataScan(appId)
    }

    function finishDetailsRefreshScan(appId) {
        if (id_root.detailsRefreshScanAppId !== appId) {
            return
        }

        id_detailsRefreshScanFallbackTimer.stop()
        id_root.detailsRefreshScanAppId = 0
    }

    function cancelDetailsRefreshScan() {
        if (id_root.detailsRefreshScanAppId <= 0) {
            return
        }

        const appId = id_root.detailsRefreshScanAppId
        if (id_root.backendServiceReady) {
            ctxBackendService.CancelManualAchievementDataScan(appId)
        }
        id_root.finishDetailsRefreshScan(appId)
    }

    function scheduleLocalAchievementScan(appId, targetType) {
        if (targetType !== "Emulator" || appId <= 0) {
            return
        }

        if (id_root.pendingLocalAchievementScanAppIds.indexOf(appId) === -1) {
            id_root.pendingLocalAchievementScanAppIds = id_root.pendingLocalAchievementScanAppIds.concat([appId])
        }
        id_root.processPendingLocalAchievementScan()
    }

    function processPendingLocalAchievementScan() {
        if (id_root.localAchievementScanActive || id_root.pendingLocalAchievementScanAppIds.length === 0) {
            return
        }

        // Hydration completion scans own the backend until the worker queue is explicitly continued - Leave unrelated scans queued without polling
        if (ctxLymalink.steamHydrationBusy) {
            return
        }

        if (!id_root.backendServiceUsable || id_root.anyTargetIsActive) {
            id_localAchievementScanTimer.restart()
            return
        }

        const appId = id_root.pendingLocalAchievementScanAppIds[0]
        const remaining = id_root.pendingLocalAchievementScanAppIds.slice()
        remaining.shift()
        id_root.pendingLocalAchievementScanAppIds = remaining

        id_root.localAchievementScanActive = true
        id_root.localAchievementScanAppId = appId
        ctxBackendService.StartManualAchievementDataScan(appId)
    }

    function startHydrationCompletionScan(appId) {
        if (appId <= 0) {
            ctxLymalink.ContinueSteamHydration()
            return
        }

        id_root.hydrationCompletionScanAppId = appId
        id_root.requestHydrationCompletionScan()
    }

    function requestHydrationCompletionScan() {
        const appId = id_root.hydrationCompletionScanAppId
        if (appId <= 0 || id_root.hydrationCompletionScanStarted) {
            return
        }

        if (!id_root.backendServiceUsable) {
            id_root.finishHydrationCompletionScan(appId, false, true)
            return
        }

        // A user-triggered scan already owns the backend - Keep hydration paused until that scan reports completion, then request this task's scan
        if (id_root.localAchievementScanActive || id_root.detailsRefreshScanAppId > 0) {
            return
        }

        id_root.hydrationCompletionScanStarted = true
        id_root.localAchievementScanActive = true
        id_root.localAchievementScanAppId = appId
        id_hydrationCompletionScanFallbackTimer.restart()
        ctxBackendService.StartManualAchievementDataScan(appId)
    }

    function finishHydrationCompletionScan(appId, cancelBackend, continueQueue) {
        if (appId <= 0 || id_root.hydrationCompletionScanAppId !== appId) {
            return false
        }

        id_hydrationCompletionScanFallbackTimer.stop()
        id_root.hydrationCompletionScanAppId = 0
        id_root.hydrationCompletionScanStarted = false
        if (id_root.localAchievementScanAppId === appId) {
            id_root.localAchievementScanActive = false
            id_root.localAchievementScanAppId = 0
        }

        if (cancelBackend && id_root.backendServiceReady) {
            ctxBackendService.CancelManualAchievementDataScan(appId)
        }
        if (continueQueue) {
            ctxLymalink.ContinueSteamHydration()
        }
        return true
    }

    function applyAchievementImportResult(addedTargets) {
        id_root.showingTargetDetails = false
        id_root.showingAddTarget = false
        id_root.pendingTargetDetails = null
        id_root.targetDetailsAchievements = []
        id_root.reloadBackendTargets()

        const targets = addedTargets || []
        for (let i = 0; i < targets.length; ++i) {
            const target = targets[i] || {}
            const appId = Number(target.id || 0)
            const targetType = (target.targetType || "Emulator").toString()
            if (appId <= 0) {
                continue
            }

            id_root.setTargetLoading(appId, targetType, true)
            ctxLymalink.EnqueueSteamHydrationTask(appId, true, targetType)
        }

        id_root.refreshTargets()
    }

    Connections {
        target: ctxLymalink

        function onSignalSteamHydrationTaskStarted(appId, targetType) {
            id_root.setTargetLoading(appId, targetType, true)
        }

        function onSignalSteamHydrationTaskFinished(appId, targetType, success, cancelled) {
            id_root.setTargetLoading(appId, targetType, false)
            id_root.refreshTargets()
            if (success && !cancelled) {
                if (targetType === "Emulator") {
                    id_root.reloadBackendTargets()
                    id_root.startHydrationCompletionScan(appId)
                    return
                }
            }
            ctxLymalink.ContinueSteamHydration()
        }

        function onSignalSteamHydrationQueueFinished() {
            if (id_root.hydrationCompletionScanAppId > 0) {
                id_root.finishHydrationCompletionScan(
                    id_root.hydrationCompletionScanAppId,
                    id_root.hydrationCompletionScanStarted,
                    false
                )
            }
            id_root.processPendingLocalAchievementScan()
        }

        function onSignalSteamHydrationBusyChanged() {
            if (!ctxLymalink.steamHydrationBusy && id_root.hydrationCompletionScanAppId <= 0) {
                id_root.processPendingLocalAchievementScan()
            }
        }
    }

    Connections {
        target: typeof ctxBackendService !== "undefined" ? ctxBackendService : null

        function onSignalAchievementUnlocked(appId, achievementKey) {
            if (id_root.pendingTargetDetails) {
                id_root.reloadTargetDetails(appId, id_root.pendingTargetDetails.targetType)
            }
        }

        function onSignalTargetDataChanged(appId) {
            id_root.finishDetailsRefreshScan(appId)

            if (id_root.pendingTargetDetails && id_root.pendingTargetDetails.id === appId) {
                id_root.reloadTargetDetails(appId, id_root.pendingTargetDetails.targetType)
                return
            }

            id_root.refreshTargets()
        }

        function onSignalManualAchievementDataScanFinished(appId, found, reason) {
            const hydrationScanFinished = id_root.hydrationCompletionScanStarted && id_root.finishHydrationCompletionScan(appId, false, true)
            if (!hydrationScanFinished && id_root.localAchievementScanAppId === appId) {
                id_root.localAchievementScanActive = false
                id_root.localAchievementScanAppId = 0
            }
            id_root.finishDetailsRefreshScan(appId)

            if (id_root.pendingTargetDetails && id_root.pendingTargetDetails.id === appId) {
                id_root.reloadTargetDetails(appId, id_root.pendingTargetDetails.targetType)
            } else {
                id_root.refreshTargets()
            }

            if (!hydrationScanFinished && id_root.hydrationCompletionScanAppId > 0) {
                id_root.requestHydrationCompletionScan()
            }

            if (!ctxLymalink.steamHydrationBusy && id_root.pendingLocalAchievementScanAppIds.length > 0) {
                id_localAchievementScanTimer.restart()
            }
        }
    }

    /////////////////////////////////////////////////////////////////////
    ////////////////////////////// LAYOUTS //////////////////////////////
    /////////////////////////////////////////////////////////////////////

    Component {
        id: id_cardGridLayout

        CardGrid {
            p_gridSize: id_root.activeLayout
            p_targetModel: id_targetModel
            p_scrollLocation: id_root.dashboardScrollLocation

            onBackgroundClicked: id_dashboardToolbar.closeOpenPanels()
        }
    }

    Component {
        id: id_cardListLayout
        
        CardList {
            p_listMode: id_root.activeLayout
            p_targetModel: id_targetModel
            p_scrollLocation: id_root.dashboardScrollLocation

            onBackgroundClicked: id_dashboardToolbar.closeOpenPanels()
        }
    }

    Component {
        id: id_targetDetailsLayout

        TargetDetails {
            p_appId: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.id : 0
            p_targetType: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.targetType : ""
            p_title: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.title : ""
            p_coverSource: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.coverSourceTargetDetails : ""
            p_coverSourceMedium: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.coverSourceTargetDetailsMedium : ""
            p_coverSourceLarge: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.coverSourceTargetDetailsLarge : ""
            p_coverSourceScaled: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.coverSourceScaled : ""
            p_achievementCount: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.achievementCount : 0
            p_achievementTotal: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.achievementTotal : 0
            p_installationStatus: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.installationStatus : ""
            p_lastPlayed: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.lastPlayed : ""
            p_recentUnlock: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.recentUnlock : ""
            p_playtime: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.playtime : ""
            p_appIdDirFound: id_root.pendingTargetDetails ? Boolean(id_root.pendingTargetDetails.appIdDirFound) : false
            p_achievementDataStatus: id_root.pendingTargetDetails ? Number(id_root.pendingTargetDetails.achievementDataStatus || 0) : 0
            p_emulatorType: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.emulatorType : ""
            p_customAchievementLocation: id_root.pendingTargetDetails ? Boolean(id_root.pendingTargetDetails.customAchievementLocation) : false
            p_globalColorStyle: ctxSettings.globalColorStyle
            p_achievementModel: id_targetDetailsAchievementModel
            p_showAllHiddenAchievements: id_root.showAllHiddenAchievements

            onAchievementStateChanged: function(appId) {
                id_root.reloadTargetDetails(appId, "Emulator")
            }

            onBackgroundClicked: id_dashboardToolbar.closeOpenPanels()
        }
    }

    Component {
        id: id_newTargetLayout

        NewTarget {
            onTargetAdded: function(appId, targetType) {
                id_root.showingAddTarget = false
                id_root.showingTargetDetails = false
                id_root.refreshTargets()
                id_root.reloadBackendTargets()
                id_root.setTargetLoading(appId, targetType, true)
                if (targetType !== "Emulator") {
                    ctxLymalink.EnqueueSteamHydrationTask(appId, true, targetType)
                }
            }
            onSteamImportsApplied: function(loadingAppIds) {
                id_root.addTargetBusy = false
                id_root.showingAddTarget = false
                id_root.showingTargetDetails = false
                id_root.refreshTargets()
                for (let i = 0; i < loadingAppIds.length; ++i) {
                    id_root.setTargetLoading(loadingAppIds[i], "Steam", true)
                }
            }
            onBusyChanged: function(busy) {
                id_root.addTargetBusy = busy
            }
        }
    }

    /////////////////////////////////////////////////////////////////////
    ////////////////////////////// PUBLIC ///////////////////////////////
    /////////////////////////////////////////////////////////////////////

    ColumnLayout {
        id: id_dashboardLayout

        anchors.fill: parent
        anchors.margins: 40
        anchors.topMargin: 48
        spacing: 12

        // Dashboard Title and dynamic Toolbar
        DashboardToolbar {
            id: id_dashboardToolbar

            Layout.fillWidth: true
            p_toolbarTitle: id_root.showingAddTarget
                ? qsTr("Add Target")
                : id_root.showingTargetDetails
                    ? id_root.pendingTargetDetails.title
                    : qsTr("Dashboard")
            p_targetDetailsVisible: id_root.showingTargetDetails ? true : false
            p_addTargetVisible: id_root.showingAddTarget ? true : false
            p_appId: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.id : 0
            p_targetType: id_root.pendingTargetDetails ? id_root.pendingTargetDetails.targetType : ""
            p_targetHidden: id_root.pendingTargetDetails ? Boolean(id_root.pendingTargetDetails.targetHidden) : false
            p_activeLayout: id_root.activeLayout
            p_returnLocked: id_root.addTargetBusy
            p_detailsRefreshBusy: id_root.detailsRefreshScanAppId > 0
            p_showAllHiddenAchievements: id_root.showAllHiddenAchievements

            // Layout selection
            onLayoutSelected: function(size) {
                id_root.activeLayout = size
                ctxSettings.SaveValue(Settings.DashboardToolbarLayout, size)
                id_root.refreshTargets()
            }

            // Return from Target Details / Add Target
            onReturnClicked: {
                if (id_root.addTargetBusy) {
                    return
                }
                const wasShowingAddTarget = id_root.showingAddTarget
                id_root.showingTargetDetails = false
                id_root.showingAddTarget = false
                id_root.addTargetBusy = false
                if (wasShowingAddTarget) {
                    id_root.refreshTargets()
                    id_root.reloadBackendTargets()
                }
            }

            // Add target
            onAddTargetClicked: {
                id_root.showingTargetDetails = false
                id_root.showingAddTarget = true
                id_root.addTargetBusy = false
            }

            onMissingMetadataReloadQueued: function(targets) {
                for (let i = 0; i < targets.length; ++i) {
                    const target = targets[i]
                    const appId = Number(target.id)
                    const targetType = target.targetType
                    id_root.setTargetLoading(appId, targetType, true)
                }
                id_root.refreshTargets()
            }

            onTargetsVisibilityChanged: {
                id_root.refreshTargets()
            }

            onRefreshClicked: {
                if (id_root.showingTargetDetails && id_root.pendingTargetDetails) {
                    id_root.refreshSelectedTargetDetails(
                        id_root.pendingTargetDetails.id,
                        id_root.pendingTargetDetails.targetType
                    )
                } else {
                    id_root.refreshTargets()
                }
            }

            onSortSelected: function(sort) {
                id_root.activeSort = sort
                id_root.refreshTargets()
            }

            onSortOrderSelected: function(descending) {
                id_root.activeSortDescending = descending
                id_root.refreshTargets()
            }

            onFiltersSelected: function(filters) {
                id_root.activeFilters = filters
                id_root.refreshTargets()
            }

            onSearchTextChanged: function(text) {
                id_root.activeSearch = text
                id_searchRefreshTimer.restart()
            }

            onTargetDetailsSearchChanged: function(text) {
                id_root.targetDetailsActiveSearch = text
                id_root.refreshTargetDetailsAchievements()
            }

            onTargetDetailsSortSelected: function(sort) {
                id_root.targetDetailsActiveSort = sort
                id_root.refreshTargetDetailsAchievements()
            }

            onTargetDetailsSortOrderSelected: function(descending) {
                id_root.targetDetailsSortDescending = descending
                id_root.refreshTargetDetailsAchievements()
            }

            onTargetDetailsFiltersSelected: function(filters) {
                id_root.targetDetailsActiveFilters = filters
                id_root.refreshTargetDetailsAchievements()
            }

            onShowAllHiddenAchievementsChanged: function(show) {
                id_root.showAllHiddenAchievements = show
            }

            onReloadAssetsRequested: function(appId, targetType) {
                id_root.setTargetLoading(appId, targetType, true)
                id_root.showingTargetDetails = false
                id_root.showingAddTarget = false
            }

            onTargetDataUpdated: function(appId, targetType) {
                id_root.reloadTargetDetails(appId, targetType)
                id_root.reloadBackendTargets()
            }

            onLocationSettingsApplied: function(appId, targetType) {
                id_root.reloadBackendTargets()
                id_root.refreshSelectedTargetDetails(appId, targetType)
            }

            onTargetHiddenChanged: function(appId, targetType, hidden) {
                if (id_root.pendingTargetDetails && id_root.pendingTargetDetails.id === appId && id_root.pendingTargetDetails.targetType === targetType) {
                    id_root.pendingTargetDetails = Object.assign({}, id_root.pendingTargetDetails, { targetHidden: hidden })
                }
                id_root.refreshTargets()
            }

            onTargetDeleted: function(appId, targetType) {
                id_root.showingTargetDetails = false
                id_root.showingAddTarget = false
                id_root.pendingTargetDetails = null
                id_root.targetDetailsAchievements = []
                id_root.refreshTargets()
                id_root.reloadBackendTargets()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Themes.dashboard.colors.divider
        }

        // Empty state
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: id_root.noTargetsAvailable && !id_root.showingAddTarget && !id_root.showingTargetDetails

            Column {
                anchors.centerIn: parent
                width: Math.min(parent.width, 520)
                spacing: 18

                CustomBusyIndicator {
                    anchors.horizontalCenter: parent.horizontalCenter
                    p_indicatorSize: 80
                    p_speed: 8400
                    p_running: id_root.noTargetsAvailable
                    opacity: 0.5
                }

                Label {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("All quiet here, nothing to show.")
                    font.pixelSize: Themes.dashboard.fontSizes.emptyTitle
                    font.bold: true
                    color: Themes.dashboard.colors.titleText
                    opacity: 0.4
                }
            }
        }

        // Main content: CardGrid or CardList
        Loader {
            id: id_cardLayoutLoader

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !id_root.noTargetsAvailable || id_root.showingAddTarget || id_root.showingTargetDetails
            sourceComponent: {
                if (id_root.showingAddTarget) {
                    return id_newTargetLayout
                } else if (id_root.showingTargetDetails) {
                    return id_targetDetailsLayout
                } else if (id_root.activeLayout === "list" || id_root.activeLayout === "detailedList") {
                    return id_cardListLayout
                } else if (id_root.activeLayout === "smallCardGrid" || id_root.activeLayout === "defaultCardGrid" || id_root.activeLayout === "largeCardGrid") {
                    return id_cardGridLayout
                } else {
                    console.error("Dashboard - sourceComponent not defined")
                }  
            }

            onLoaded: {
                if (typeof item.openTargetDetails !== "undefined") {
                    item.openTargetDetails.connect(id_root.onTargetSelected)
                }
                id_layoutRefreshTimer.restart()
            }
        }

        // Dashboard pager
        Item {
            id: id_pager

            Layout.fillWidth: true
            implicitHeight: id_pager.visible ? 36 : 0
            visible: id_root.showingDashboardTargets() && id_root.totalPages > 1

            RowLayout {
                anchors.centerIn: parent
                spacing: 8

                Rectangle {
                    id: id_previousPage

                    implicitWidth: 34
                    implicitHeight: 32
                    radius: 16
                    enabled: id_root.currentPage > 1
                    opacity: enabled ? 1.0 : 0.38
                    color: id_previousPageMouseArea.pressed
                        ? Themes.dashboardToolbar.colors.pillPressed
                        : id_previousPageMouseArea.containsMouse
                            ? Themes.dashboardToolbar.colors.pillHover
                            : Themes.dashboardToolbar.colors.pillBackground
                    border.width: 1
                    border.color: Themes.dashboardToolbar.colors.pillBorder

                    Text {
                        anchors.centerIn: parent
                        text: "<"
                        color: Themes.dashboardToolbar.colors.pillValueActive
                        font.pixelSize: Themes.dashboardToolbar.fontSizes.pillValue
                    }

                    MouseArea {
                        id: id_previousPageMouseArea

                        anchors.fill: parent
                        enabled: id_previousPage.enabled
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: id_root.goToPage(id_root.currentPage - 1)
                    }
                }

                Repeater {
                    model: id_root.pagerItems()

                    Rectangle {
                        required property var modelData

                        implicitWidth: modelData.isEllipsis ? 24 : 34
                        implicitHeight: 32
                        radius: 16
                        enabled: !modelData.isEllipsis
                        color: modelData.page === id_root.currentPage
                            ? Themes.dashboardToolbar.colors.segmentActive
                            : id_pageMouseArea.pressed
                                ? Themes.dashboardToolbar.colors.pillPressed
                                : id_pageMouseArea.containsMouse
                                    ? Themes.dashboardToolbar.colors.pillHover
                                    : Themes.dashboardToolbar.colors.pillBackground
                        border.width: modelData.isEllipsis ? 0 : 1
                        border.color: modelData.page === id_root.currentPage
                            ? Themes.dashboardToolbar.colors.pillBorderOpen
                            : Themes.dashboardToolbar.colors.pillBorder

                        Text {
                            anchors.centerIn: parent
                            text: modelData.label
                            color: modelData.page === id_root.currentPage
                                ? Themes.dashboardToolbar.colors.segmentLabelActive
                                : Themes.dashboardToolbar.colors.pillLabel
                            font.pixelSize: Themes.dashboardToolbar.fontSizes.pillValue
                        }

                        MouseArea {
                            id: id_pageMouseArea

                            anchors.fill: parent
                            enabled: !modelData.isEllipsis
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: id_root.goToPage(modelData.page)
                        }
                    }
                }

                Rectangle {
                    id: id_nextPage

                    implicitWidth: 34
                    implicitHeight: 32
                    radius: 16
                    enabled: id_root.currentPage < id_root.totalPages
                    opacity: enabled ? 1.0 : 0.38
                    color: id_nextPageMouseArea.pressed
                        ? Themes.dashboardToolbar.colors.pillPressed
                        : id_nextPageMouseArea.containsMouse
                            ? Themes.dashboardToolbar.colors.pillHover
                            : Themes.dashboardToolbar.colors.pillBackground
                    border.width: 1
                    border.color: Themes.dashboardToolbar.colors.pillBorder

                    Text {
                        anchors.centerIn: parent
                        text: ">"
                        color: Themes.dashboardToolbar.colors.pillValueActive
                        font.pixelSize: Themes.dashboardToolbar.fontSizes.pillValue
                    }

                    MouseArea {
                        id: id_nextPageMouseArea

                        anchors.fill: parent
                        enabled: id_nextPage.enabled
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: id_root.goToPage(id_root.currentPage + 1)
                    }
                }

                Label {
                    text: id_root.pageRangeLabel()
                    color: Themes.dashboardToolbar.colors.pillLabel
                    font.pixelSize: Themes.dashboardToolbar.fontSizes.pillValue
                }
            }
        }

        // Binding {
        //     when: !id_root.showingTargetDetails
        //         && id_root.activeLayout !== "list"
        //         && id_root.activeLayout !== "detailedList"
        //         && id_cardLayoutLoader.status === Loader.Ready
        //         && id_cardLayoutLoader.sourceComponent === id_cardGridLayout
        //     target: id_cardLayoutLoader.item
        //     property: "p_gridSize"
        //     value: id_root.activeLayout
        // }
    }
}
