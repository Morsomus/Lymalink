/////////////////////////////////////////////////////////
// File: CustomSlider.qml
// Date: 2026-12-30
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Horizontal slider with a numeric value.
/////////////////////////////////////////////////////////

import app.themes 1.0

import QtQuick
import QtQuick.Templates as T

T.Slider {
    id: id_root

    // Public ________________________________________________
    property int p_valuePosition: Qt.RightEdge // Qt.LeftEdge | Qt.RightEdge
    property int p_decimals: id_root.stepSize > 0 ? (id_root.stepSize.toString().split(".")[1] || "").length : 2

    // Internals _____________________________________________
    readonly property int handleSize: 20
    readonly property int trackHeight: 6
    readonly property int valueSpacing: 10
    readonly property real valueWidth: Math.max(id_value.implicitWidth,
        id_valueMetrics.advanceWidth(id_root.from.toLocaleString(Qt.locale(), 'f', id_root.p_decimals)),
        id_valueMetrics.advanceWidth(id_root.to.toLocaleString(Qt.locale(), 'f', id_root.p_decimals)))
    readonly property real trackWidth: Math.max(0, id_root.availableWidth - id_root.handleSize)
    readonly property real trackLeft: id_root.leftPadding + id_root.handleSize / 2

    implicitWidth: 180
    implicitHeight: Math.max(32, id_value.implicitHeight)
    leftPadding: id_root.p_valuePosition === Qt.LeftEdge ? id_root.valueWidth + id_root.valueSpacing : 0
    rightPadding: id_root.p_valuePosition === Qt.LeftEdge ? 0 : id_root.valueWidth + id_root.valueSpacing
    orientation: Qt.Horizontal
    snapMode: T.Slider.SnapAlways
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true

    /////////////////////////////////////////////////////////////////////
    ////////////////////////////// PUBLIC ///////////////////////////////
    /////////////////////////////////////////////////////////////////////

    background: Rectangle {
        x: id_root.trackLeft
        y: (id_root.height - height) / 2
        width: id_root.trackWidth
        height: id_root.trackHeight
        radius: height / 2
        color: id_root.enabled ? Themes.customSlider.colors.track : Themes.customSlider.colors.trackDisabled

        Rectangle {
            x: id_root.mirrored ? parent.width - width : 0
            width: parent.width * id_root.position
            height: parent.height
            radius: parent.radius
            color: id_root.enabled ? Themes.customSlider.colors.fill : Themes.customSlider.colors.trackDisabled
        }
    }

    handle: Rectangle {
        x: id_root.trackLeft + id_root.visualPosition * id_root.trackWidth - width / 2
        y: (id_root.height - height) / 2
        width: id_root.handleSize
        height: width
        radius: width / 2
        color: !id_root.enabled
            ? Themes.customSlider.colors.handleDisabled
            : id_root.pressed
                ? Themes.customSlider.colors.handlePressed
                : id_root.hovered
                    ? Themes.customSlider.colors.handleHover
                    : Themes.customSlider.colors.handle
        border.width: id_root.visualFocus ? 2 : 1
        border.color: id_root.visualFocus ? Themes.customSlider.colors.focus : Themes.customSlider.colors.border
    }

    Text {
        id: id_value

        x: id_root.p_valuePosition === Qt.LeftEdge ? 0 : id_root.width - width
        anchors.verticalCenter: parent.verticalCenter
        width: id_root.valueWidth
        text: id_root.value.toLocaleString(Qt.locale(), 'f', id_root.p_decimals)
        horizontalAlignment: Text.AlignHCenter
        color: id_root.enabled ? Themes.customSlider.colors.text : Themes.customSlider.colors.textDisabled
        font.pixelSize: Themes.customSlider.fontSizes.text
    }

    FontMetrics {
        id: id_valueMetrics

        font: id_value.font
    }
}
