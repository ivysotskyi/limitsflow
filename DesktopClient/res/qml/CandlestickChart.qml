import QtQuick 2.9
import LimitsFlow 1.0

// The chart is drawn in C++ (CandlestickChartItem, a QQuickPaintedItem registered in main.cpp).
// This file only places it; zoom/pan input handlers will be added here later.
Item {

    CandlestickChartItem {
        id: chart
        anchors.fill: parent
        model: candleChartDataModel
    }
}
