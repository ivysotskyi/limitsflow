#pragma once

#include <QObject>

class CandleChartDataModel;

// Describes which part of the candle history is on screen and the price range of that part.
//
// Trading charts use the bar *index* as the X axis, not time, so periods without trades
// (nights, weekends, quiet minutes) take no space. The view then needs only two numbers:
//  - barSpacing:  pixels per bar. Zoom changes only this.
//  - rightOffset: distance in bars between the last candle and the right edge. Pan changes
//                 only this. 0 pins the newest candle to the right edge ("follow mode"),
//                 negative means the user scrolled back into history, positive leaves
//                 empty space on the right.
// Everything else (visible index range, visible min/max price) is derived from them.
class ChartViewport : public QObject
{
    Q_OBJECT

    // One NOTIFY signal for all properties: they change together and the chart
    // repaints as a whole anyway.
    Q_PROPERTY(double width READ getWidth WRITE setWidth NOTIFY viewportChanged)
    Q_PROPERTY(double barSpacing READ getBarSpacing WRITE setBarSpacing NOTIFY viewportChanged)
    Q_PROPERTY(double rightOffset READ getRightOffset WRITE setRightOffset NOTIFY viewportChanged)
    Q_PROPERTY(int firstVisibleIndex READ getFirstVisibleIndex NOTIFY viewportChanged)
    Q_PROPERTY(int lastVisibleIndex READ getLastVisibleIndex NOTIFY viewportChanged)
    Q_PROPERTY(double visibleMinPrice READ getVisibleMinPrice NOTIFY viewportChanged)
    Q_PROPERTY(double visibleMaxPrice READ getVisibleMaxPrice NOTIFY viewportChanged)

public:
    static constexpr double defaultBarSpacing = 20.0;
    // Zoom limits. Below ~2px a candle is just a vertical line; above ~100px only a handful
    // of candles fit on screen.
    static constexpr double minBarSpacing = 2.0;
    static constexpr double maxBarSpacing = 100.0;
    // Pan limits: never scroll so far into history that fewer than this many candles remain,
    // and leave at most this fraction of the width empty on the right.
    static constexpr int minVisibleBars = 5;
    static constexpr double maxEmptyRightFraction = 0.5;

    explicit ChartViewport(QObject* parent = nullptr);

    // The model is set after construction because the owning chart item is created by
    // QML with a default constructor and gets its model later as a property.
    // nullptr is allowed and means "no data".
    void setModel(const CandleChartDataModel* model);
    const CandleChartDataModel* getModel() const;

    double getWidth() const;
    void setWidth(double width);
    double getBarSpacing() const;
    void setBarSpacing(double barSpacing);
    double getRightOffset() const;
    void setRightOffset(double rightOffset);

    int getFirstVisibleIndex() const;
    int getLastVisibleIndex() const;
    double getVisibleMinPrice() const;
    double getVisibleMaxPrice() const;

    // X coordinate of the center of the candle with the given index.
    Q_INVOKABLE double indexToX(int index) const;

    // Navigation, called from QML input handlers. QML turns input into intent
    // ("zoom 1.2x at x"); the math lives here.

    // Multiplies barSpacing by factor (> 1 zooms in). In follow mode the right edge stays
    // fixed so live candles keep coming in; when scrolled back into history the candle under
    // x stays under x.
    Q_INVOKABLE void zoomAt(double x, double factor);
    // Drag by dx pixels: positive dx (drag to the right) reveals older candles.
    Q_INVOKABLE void panByPixels(double dx);
    // Back to the newest candle at the right edge with the default zoom.
    Q_INVOKABLE void resetView();

signals:
    void viewportChanged();

private:
    void onCountChanged();
    void onCandlesReset();
    void recalculate();
    void clampRightOffset();
    int candlesCount() const;
    // Fractional bar index that sits at the right edge of the chart.
    double rightEdgeIndex() const;

    const CandleChartDataModel* _model = nullptr;
    int _knownCount = 0;

    double _width = 0;
    double _barSpacing = defaultBarSpacing;
    double _rightOffset = 0;

    // Empty range by default: first > last.
    int _firstVisibleIndex = 0;
    int _lastVisibleIndex = -1;
    double _visibleMinPrice = 0;
    double _visibleMaxPrice = 0;
};
