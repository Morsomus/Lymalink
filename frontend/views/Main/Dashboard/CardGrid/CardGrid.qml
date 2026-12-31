/////////////////////////////////////////////////////////
// File: CardGrid.qml
// Date: 2026-05-04
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Grid view for Dashboard. Displays tracked
//              content as cover cards in multiple sizes.
/////////////////////////////////////////////////////////

import Lymalink
import app.themes 1.0

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: id_root

    // Public ________________________________________________
    property string p_gridSize: "defaultCardGrid"   // "largeCardGrid" | "defaultCardGrid" | "smallCardGrid"
    property var p_targetModel: null
    property real p_scrollLocation: 0
    readonly property real p_contentWidth: id_flowContainer.width
    readonly property var p_scrollView: id_rootScrollView

    signal openTargetDetails(int appId, string targetType)
    signal backgroundClicked()

    // Internals _____________________________________________
    readonly property int cellW: id_root.p_gridSize === "largeCardGrid" ? 240 : id_root.p_gridSize === "defaultCardGrid" ? 200 : 152
    readonly property int cellH: id_root.p_gridSize === "largeCardGrid" ? 360 : id_root.p_gridSize === "defaultCardGrid" ? 300 : 228
    readonly property int cellSpacing: 16
    readonly property bool hasVerticalScroll: id_rootScrollView.ScrollBar.vertical.size < 1.0
    property bool restoringScrollLocation: false

    Component.onCompleted: Qt.callLater(id_root.restoreScrollLocation)

    function currentScrollLocation() {
        return id_rootScrollView.contentItem ? id_rootScrollView.contentItem.contentY : 0
    }

    function restoreScrollLocation(scrollLocation) {
        if (scrollLocation !== undefined) {
            id_root.p_scrollLocation = scrollLocation
        }

        if (!id_rootScrollView.contentItem) {
            return
        }

        id_root.restoringScrollLocation = true
        id_rootScrollView.contentItem.contentY = Math.max(
            0,
            Math.min(id_root.p_scrollLocation, id_rootScrollView.contentItem.contentHeight - id_rootScrollView.contentItem.height)
        )
        id_root.restoringScrollLocation = false
    }

    /////////////////////////////////////////////////////////////////////
    ////////////////////////////// LAYOUTS //////////////////////////////
    /////////////////////////////////////////////////////////////////////

    // Card components
    Component {
        id: id_largeCoverCard

        CardLarge {
            p_miniAchievementsBadgeEnabled: ctxSettings.showTotalAchievementsBadge
            p_targetTypeBadgeEnabled: ctxSettings.targetTypeBadgeColorStyle >= 0
            p_targetTypeBadgeColorStyle: ctxSettings.targetTypeBadgeColorStyle
            p_edgeProgressFrameEnabled: ctxSettings.progressFrameColorStyle !== -1
            p_edgeProgressFrameColorStyle: ctxSettings.progressFrameColorStyle
            p_edgeProgressFrameStaticGrayColor: ctxSettings.progressFrameColorStyle === -2
            p_edgeProgressFrameCompletionAnimation: ctxSettings.enableProgressFrameCompletionAnimation
            p_progressBarEnabled: ctxSettings.progressBarColorStyle >= 0
            p_progressBarColorStyle: ctxSettings.progressBarColorStyle
        }
    }

    Component {
        id: id_defaultCoverCard

        Card {
            p_miniAchievementsBadgeEnabled: ctxSettings.showTotalAchievementsBadge
            p_targetTypeBadgeEnabled: ctxSettings.targetTypeBadgeColorStyle >= 0
            p_targetTypeBadgeColorStyle: ctxSettings.targetTypeBadgeColorStyle
            p_edgeProgressFrameEnabled: ctxSettings.progressFrameColorStyle !== -1
            p_edgeProgressFrameColorStyle: ctxSettings.progressFrameColorStyle
            p_edgeProgressFrameStaticGrayColor: ctxSettings.progressFrameColorStyle === -2
            p_edgeProgressFrameCompletionAnimation: ctxSettings.enableProgressFrameCompletionAnimation
            p_progressBarEnabled: ctxSettings.progressBarColorStyle >= 0
            p_progressBarColorStyle: ctxSettings.progressBarColorStyle
        }
    }

    Component {
        id: id_smallCoverCard

        CardSmall {
            p_miniAchievementsBadgeEnabled: ctxSettings.showTotalAchievementsBadge
            p_targetTypeBadgeEnabled: ctxSettings.targetTypeBadgeColorStyle >= 0
            p_targetTypeBadgeColorStyle: ctxSettings.targetTypeBadgeColorStyle
            p_edgeProgressFrameEnabled: ctxSettings.progressFrameColorStyle !== -1
            p_edgeProgressFrameColorStyle: ctxSettings.progressFrameColorStyle
            p_edgeProgressFrameStaticGrayColor: ctxSettings.progressFrameColorStyle === -2
            p_edgeProgressFrameCompletionAnimation: ctxSettings.enableProgressFrameCompletionAnimation
            p_progressBarEnabled: ctxSettings.progressBarColorStyle >= 0
            p_progressBarColorStyle: ctxSettings.progressBarColorStyle
        }
    }

    /////////////////////////////////////////////////////////////////////
    ////////////////////////////// PUBLIC ///////////////////////////////
    /////////////////////////////////////////////////////////////////////

    ScrollView {
        id: id_rootScrollView
        
        anchors.fill: parent
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: CustomScrollBar {
            id: id_verticalScrollBar

            policy: ctxSettings.dashboardScrollableCardView ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
            visible: ctxSettings.dashboardScrollableCardView && size < 1.0
        }
        contentHeight: id_flowContainer.height  // explicit so ScrollView knows when to show the scrollbar
        clip: true

        Component.onCompleted: {
            contentItem.boundsBehavior = Flickable.StopAtBounds
            id_verticalScrollBar.parent = id_rootScrollView
            id_verticalScrollBar.anchors.top = id_rootScrollView.top
            id_verticalScrollBar.anchors.bottom = id_rootScrollView.bottom
            id_verticalScrollBar.anchors.right = id_rootScrollView.right
        }

        // Wraps Flow so we can animate implicitHeight changes (Flow's is read-only)
        Item {
            id: id_flowContainer

            width: id_rootScrollView.availableWidth - (ctxSettings.dashboardScrollableCardView && id_root.hasVerticalScroll ? 30 : 0)
            height: id_flow.implicitHeight + id_flow.topPadding

            Behavior on height {
                NumberAnimation {
                    duration: 220
                    easing.type: Easing.OutQuad
                }
            }

            // Flow preserves delegate identity across re-layouts, enabling move transitions
            Flow {
                id: id_flow

                width: parent.width
                spacing: id_root.cellSpacing
                topPadding: 6

                TapHandler {
                    acceptedButtons: Qt.LeftButton
                    onTapped: id_root.backgroundClicked()
                }

                // Slide cards to new positions on re-wrap
                move: Transition {
                    NumberAnimation {
                        properties: "x,y"
                        duration: 220
                        easing.type:
                        Easing.OutQuad
                    }
                }

                Repeater {
                    model: id_root.p_targetModel

                    Item {
                        width: id_root.cellW
                        height: id_root.cellH

                        Behavior on width  {
                            NumberAnimation {
                                duration: 200
                                easing.type: Easing.OutQuad
                            }
                        }

                        Behavior on height {
                            NumberAnimation {
                                duration: 200
                                easing.type: Easing.OutQuad
                            }
                        }

                        Loader {
                            id: id_cardLoader

                            anchors.fill: parent
                            sourceComponent: {
                                switch (id_root.p_gridSize) {
                                    case "largeCardGrid":
                                        return id_largeCoverCard
                                    case "defaultCardGrid":
                                        return id_defaultCoverCard
                                    case "smallCardGrid":
                                        return id_smallCoverCard
                                    default:
                                        return id_defaultCoverCard
                                }
                            }

                            onLoaded: {
                                item.p_appId            = model.id
                                item.p_title            = model.title
                                item.p_coverSource      = id_root.p_gridSize === "largeCardGrid"
                                    ? model.coverSourceCardLarge
                                    : id_root.p_gridSize === "smallCardGrid"
                                        ? model.coverSourceCardSmall
                                        : model.coverSourceCard
                                item.p_coverSourceScaled = model.coverSourceScaled
                                item.p_achievementCount = model.achievementCount
                                item.p_achievementTotal = model.achievementTotal
                                item.p_targetType       = model.targetType
                                item.p_installationStatus   = model.status
                                item.p_lastPlayed       = model.lastPlayed
                                item.p_recentUnlock     = model.recentUnlock
                                item.p_isLoading        = model.isLoading
                                item.openTargetDetails.connect(id_root.openTargetDetails)
                            }
                        }

                        Binding {
                            target: id_cardLoader.item
                            property: "p_isLoading"
                            value: model.isLoading
                            when: id_cardLoader.status === Loader.Ready
                        }
                    }
                }
            }
        }
    }
}
