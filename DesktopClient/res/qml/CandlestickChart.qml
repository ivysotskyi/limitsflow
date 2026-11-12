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

    CandlestickChartItem {
        id: chart
        anchors.fill: parent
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
