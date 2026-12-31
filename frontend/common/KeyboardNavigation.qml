/////////////////////////////////////////////////////////
// File: KeyboardNavigation.qml
// Date: 2026-12-31
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Keyboard Navigation
/////////////////////////////////////////////////////////

import QtQuick
import QtQuick.Controls
import QtQuick.Templates as T
import QtQuick.Window

Item {
    id: id_root

    // Public ________________________________________________
    property var p_scrollView: null
    property bool p_scrollingEnabled: true
    property bool p_pagingEnabled: false
    property bool p_blocked: false

    signal pageRequested(int direction)

    // Internals _____________________________________________
    readonly property var hostWindow: id_root.Window.window
    readonly property var flickable: p_scrollView instanceof T.ScrollView ? p_scrollView.contentItem : p_scrollView
    readonly property var scrollBar: p_scrollView ? p_scrollView.ScrollBar.vertical : null
    readonly property bool navigationEnabled: visible && enabled && hostWindow !== null && hostWindow.active && !p_blocked && focusAllowsNavigation()
    readonly property bool scrollingEnabled: navigationEnabled && p_scrollingEnabled && flickable !== null && scrollBar !== null && scrollBar.size > 0 && scrollBar.size < 1
    property real scrollTarget: 0
    property real scrollOffset: 0
    property real appliedScrollOffset: 0

    onVisibleChanged: id_root.releaseInactiveFocus()
    onEnabledChanged: id_root.releaseInactiveFocus()
    onP_scrollViewChanged: id_root.resetScrollTarget()
    onNavigationEnabledChanged: id_root.stopScrolling()
    onScrollingEnabledChanged: id_root.stopScrolling()
    onScrollOffsetChanged: id_root.applyScrollOffset()

    function focusAllowsNavigation() {
        let item = id_root.hostWindow.activeFocusItem
        const overlay = Overlay.overlay
        while (item) {
            if (item === overlay || item instanceof TextInput || item instanceof TextEdit
                || (item instanceof T.AbstractButton && !(item instanceof T.Button)) || item instanceof T.ComboBox
                || item instanceof T.SpinBox || item instanceof T.Slider
                || item instanceof T.RangeSlider || item instanceof T.Dial
                || item instanceof T.Tumbler || item instanceof T.ScrollBar
                || item instanceof T.TabBar || item instanceof T.MenuBar
                || (item instanceof Flickable && item !== id_root.flickable)) {
                return false
            }
            item = item.parent
        }
        return true
    }

    function releaseInactiveFocus() {
        id_root.stopScrolling()
        if ((id_root.visible && id_root.enabled) || !id_root.hostWindow) {
            return
        }

        let item = id_root.hostWindow.activeFocusItem
        while (item) {
            if (item === id_root.parent) {
                id_root.hostWindow.contentItem.forceActiveFocus(Qt.OtherFocusReason)
                return
            }
            item = item.parent
        }
    }

    function clearStaleFocus() {
        if (!id_root.hostWindow) {
            return
        }

        const item = id_root.hostWindow.activeFocusItem
        if (item && (!item.visible || !item.enabled)) {
            id_root.hostWindow.contentItem.forceActiveFocus(Qt.OtherFocusReason)
        }
    }

    function resetScrollTarget() {
        id_root.stopScrolling()
        Qt.callLater(id_root.clearStaleFocus)
    }

    function stopScrolling() {
        if (id_scrollAnimation) {
            id_scrollAnimation.stop()
        }
    }

    function handleWheel(event) {
        id_root.stopScrolling()
        event.accepted = false
    }

    function changePage(direction) {
        id_root.stopScrolling()
        id_root.pageRequested(direction)
    }

    function applyScrollOffset() {
        const delta = id_root.scrollOffset - id_root.appliedScrollOffset
        id_root.appliedScrollOffset = id_root.scrollOffset
        if (delta === 0 || !id_root.scrollBar || !id_root.flickable || id_root.flickable.height <= 0) {
            return
        }

        // ListView may revise its estimated extent while delegates and section labels load
        const bar = id_root.scrollBar
        const position = bar.position + delta * bar.size / id_root.flickable.height
        bar.position = Math.max(0, Math.min(position, 1 - bar.size))
    }

    function scrollBy(distance, viewportStep) {
        if (!id_root.scrollingEnabled || id_root.flickable.height <= 0) {
            return
        }

        const bar = id_root.scrollBar
        const delta = viewportStep ? distance * id_root.flickable.height : distance
        const continuing = id_scrollAnimation.running && delta * (id_root.scrollTarget - id_root.scrollOffset) > 0
        const remaining = continuing ? id_root.scrollTarget - id_root.scrollOffset : 0
        const extent = id_root.flickable.height / bar.size
        const destination = Math.max(-bar.position * extent,
            Math.min(remaining + delta, (1 - bar.size - bar.position) * extent))

        id_root.stopScrolling()
        id_root.flickable.cancelFlick()
        id_root.appliedScrollOffset = 0
        id_root.scrollOffset = 0
        id_root.scrollTarget = destination
        if (destination === 0) {
            return
        }

        id_scrollAnimation.from = 0
        id_scrollAnimation.to = destination
        id_scrollAnimation.start()
    }

    /////////////////////////////////////////////////////////////////////
    ////////////////////////////// PUBLIC ///////////////////////////////
    /////////////////////////////////////////////////////////////////////

    Shortcut {
        sequence: "Up"
        context: Qt.WindowShortcut
        enabled: id_root.scrollingEnabled
        autoRepeat: true
        onActivated: id_root.scrollBy(-40, false)
    }

    Shortcut {
        sequence: "Down"
        context: Qt.WindowShortcut
        enabled: id_root.scrollingEnabled
        autoRepeat: true
        onActivated: id_root.scrollBy(40, false)
    }

    Shortcut {
        sequence: "PgUp"
        context: Qt.WindowShortcut
        enabled: id_root.scrollingEnabled
        autoRepeat: true
        onActivated: id_root.scrollBy(-1, true)
    }

    Shortcut {
        sequence: "PgDown"
        context: Qt.WindowShortcut
        enabled: id_root.scrollingEnabled
        autoRepeat: true
        onActivated: id_root.scrollBy(1, true)
    }

    Shortcut {
        sequence: "Left"
        context: Qt.WindowShortcut
        enabled: id_root.navigationEnabled && id_root.p_pagingEnabled
        autoRepeat: true
        onActivated: id_root.changePage(-1)
    }

    Shortcut {
        sequence: "Right"
        context: Qt.WindowShortcut
        enabled: id_root.navigationEnabled && id_root.p_pagingEnabled
        autoRepeat: true
        onActivated: id_root.changePage(1)
    }

    NumberAnimation {
        id: id_scrollAnimation

        target: id_root
        property: "scrollOffset"
        duration: 160
        easing.type: Easing.OutCubic
    }

    Connections {
        target: id_root.flickable

        function onDraggingChanged() { id_root.stopScrolling() }
        function onFlickStarted() { id_root.stopScrolling() }
        function onWidthChanged() { id_root.stopScrolling() }
        function onHeightChanged() { id_root.stopScrolling() }
    }

    Connections {
        target: id_root.flickable instanceof ListView || id_root.flickable instanceof GridView ? id_root.flickable : null

        function onModelChanged() { id_root.stopScrolling() }
    }

    Connections {
        target: id_root.scrollBar

        function onPressedChanged() { id_root.stopScrolling() }
    }

    WheelHandler {
        parent: id_root.parent
        target: null
        enabled: id_root.visible && id_root.enabled
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: (event) => id_root.handleWheel(event)
    }

    TapHandler {
        parent: id_root.parent
        enabled: id_root.visible && id_root.enabled
        acceptedButtons: Qt.AllButtons
        onPressedChanged: id_root.stopScrolling()
    }
}
