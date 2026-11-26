// Unversioned import (Qt 6): "QtQuick 2.9" would hide the pointer handlers, added in 2.12/2.14.
import QtQuick
import LimitsFlow 1.0

// The chart is drawn in C++ (CandlestickChartItem, a QQuickPaintedItem registered in main.cpp).
// This file places it and turns mouse input into navigation calls on its viewport.
// The navigation math (anchoring, limits, follow mode) lives in C++ ChartViewport.
Item {

    // How much one mouse-wheel notch zooms. 120 is the angleDelta of one notch on most mice.
    readonly property real zoomPerWheelNotch: 1.2
    readonly property real wheelNotchAngle: 120

    // Same look as the header of Panel.qml.
    readonly property int toolbarHeight: 26
    readonly property color borderColor: "#444444"
    property Gradient headerGradient: Gradient {
        GradientStop { position: 0.1; color: "#333333" }
        GradientStop { position: 0.9; color: "#222222" }
    }
    property Gradient hoveredGradient: Gradient {
        GradientStop { position: 0.1; color: "#3b3b3b" }
        GradientStop { position: 0.9; color: "#2a2a2a" }
    }
    property Gradient selectedGradient: Gradient {
        GradientStop { position: 0.1; color: "#4a4a4a" }
        GradientStop { position: 0.9; color: "#363636" }
    }

    // Timeframe selector above the chart, styled like a Panel header.
    // The list and the selected value come from the model; QML only shows them.
    Rectangle {
        id: toolbar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: toolbarHeight
        gradient: headerGradient
        border.color: borderColor
        border.width: 1

        // Symbol name on the left, like the Panel title.
        Text {
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: candleChartDataModel.symbol
            color: "#bbbbbb"
            font.bold: true
        }

        // Timeframe buttons on the right.
        Row {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            // -1: neighbouring cells share one border line instead of drawing two.
            spacing: -1

            Repeater {
                model: candleChartDataModel.supportedTimeframes

                Rectangle {
                    readonly property bool selected: modelData.seconds === candleChartDataModel.timeframeSec

                    width: Math.max(40, label.implicitWidth + 16)
                    height: toolbar.height
                    gradient: selected ? selectedGradient
                                       : (mouseArea.containsMouse ? hoveredGradient : headerGradient)
                    border.color: borderColor
                    border.width: 1

                    Text {
                        id: label
                        anchors.centerIn: parent
                        text: modelData.label
                        color: parent.selected ? "#ecf0f1" : "#bbbbbb"
                        font.bold: true
                    }

                    MouseArea {
                        id: mouseArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: candleChartDataModel.timeframeSec = modelData.seconds
                    }
                }
            }
        }
    }

    CandlestickChartItem {
        id: chart
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: toolbar.bottom
        anchors.bottom: parent.bottom
        model: candleChartDataModel

        // Pointer handlers only report gestures; with target: null they don't move or
        // scale the item themselves, we interpret the gesture.

        // Wheel: zoom the time axis. Fractional notches (touchpads) give smooth zoom.
        WheelHandler {
            target: null
            onWheel: (event) => {
                const notches = event.angleDelta.y / wheelNotchAngle
                chart.viewport.zoomAt(point.position.x, Math.pow(zoomPerWheelNotch, notches))
            }
        }

        // Drag: pan through history. activeTranslation is the total movement since the
        // drag started, so only the change since the previous update is passed on.
        DragHandler {
            id: panHandler
            target: null
            cursorShape: Qt.ClosedHandCursor

            property real lastTranslationX: 0

            onActiveChanged: lastTranslationX = 0
            onActiveTranslationChanged: {
                if (!active)
                    return
                chart.viewport.panByPixels(activeTranslation.x - lastTranslationX)
                lastTranslationX = activeTranslation.x
            }
        }

        // Double-click: back to the newest candle with the default zoom.
        TapHandler {
            onDoubleTapped: chart.viewport.resetView()
        }
    }
}
