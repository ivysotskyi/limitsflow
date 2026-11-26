#include "models/ChartViewport.h"

#include "models/CandleChartDataModel.h"

#include <algorithm>
#include <cmath>

ChartViewport::ChartViewport(QObject* parent)
    : QObject(parent)
{
}

void ChartViewport::setModel(const CandleChartDataModel* model)
{
    if (model == _model)
        return;

    // Stop listening to the old model, or its signals would still recalculate this viewport.
    if (_model)
        disconnect(_model, nullptr, this, nullptr);

    _model = model;
    _knownCount = candlesCount();

    if (_model)
    {
        connect(_model, &CandleChartDataModel::countChanged, this, &ChartViewport::onCountChanged);
        // The last candle changes on every price update; its high/low can move the visible range.
        connect(_model, &CandleChartDataModel::candleChanged, this, &ChartViewport::recalculate);
        // New data set (e.g. timeframe switch): the old scroll position and zoom meant
        // nothing for it, start again in follow mode.
        connect(_model, &CandleChartDataModel::candlesReset, this, &ChartViewport::onCandlesReset);
        // If the model is destroyed first (e.g. at shutdown), drop the dangling pointer.
        connect(_model, &QObject::destroyed, this, [this]()
                { setModel(nullptr); });
    }

    recalculate();
}

const CandleChartDataModel* ChartViewport::getModel() const
{
    return _model;
}

int ChartViewport::candlesCount() const
{
    return _model ? _model->candlesCount() : 0;
}

double ChartViewport::getWidth() const
{
    return _width;
}

void ChartViewport::setWidth(double width)
{
    if (width == _width)
        return;

    _width = width;
    recalculate();
}

double ChartViewport::getBarSpacing() const
{
    return _barSpacing;
}

void ChartViewport::setBarSpacing(double barSpacing)
{
    barSpacing = std::clamp(barSpacing, minBarSpacing, maxBarSpacing);
    if (barSpacing == _barSpacing)
        return;

    _barSpacing = barSpacing;
    recalculate();
}

double ChartViewport::getRightOffset() const
{
    return _rightOffset;
}

void ChartViewport::setRightOffset(double rightOffset)
{
    if (rightOffset == _rightOffset)
        return;

    _rightOffset = rightOffset;
    recalculate();
}

int ChartViewport::getFirstVisibleIndex() const
{
    return _firstVisibleIndex;
}

int ChartViewport::getLastVisibleIndex() const
{
    return _lastVisibleIndex;
}

double ChartViewport::getVisibleMinPrice() const
{
    return _visibleMinPrice;
}

double ChartViewport::getVisibleMaxPrice() const
{
    return _visibleMaxPrice;
}

double ChartViewport::rightEdgeIndex() const
{
    return candlesCount() - 1 + _rightOffset;
}

double ChartViewport::indexToX(int index) const
{
    // The bar at rightEdgeIndex has its center half a bar left of the right edge;
    // every bar further left is one barSpacing further left.
    return _width - (rightEdgeIndex() - index + 0.5) * _barSpacing;
}

void ChartViewport::zoomAt(double x, double factor)
{
    if (factor <= 0 || _width <= 0)
        return;

    const double newSpacing = std::clamp(_barSpacing * factor, minBarSpacing, maxBarSpacing);
    if (newSpacing == _barSpacing)
        return;

    // Follow mode: keep rightOffset as is, so the newest candle stays at the right edge
    // and the chart keeps scrolling with live data.
    if (_rightOffset >= 0)
    {
        _barSpacing = newSpacing;
        recalculate();
        return;
    }

    // Scrolled back: keep the candle under the cursor where it is.
    // Inverting indexToX gives the fractional bar index under x:
    //   x = width - (r - i + 0.5) * spacing   =>   i = r + 0.5 - (width - x) / spacing
    // With the new spacing, solve for the r that puts the same i under the same x.
    x = std::clamp(x, 0.0, _width);
    const double anchorIndex = rightEdgeIndex() + 0.5 - (_width - x) / _barSpacing;
    _barSpacing = newSpacing;
    const double newRightEdgeIndex = anchorIndex - 0.5 + (_width - x) / _barSpacing;
    _rightOffset = newRightEdgeIndex - (candlesCount() - 1);
    recalculate();
}

void ChartViewport::panByPixels(double dx)
{
    // Content follows the mouse: dragging right moves candles right, so the right edge
    // shows an older bar, i.e. rightOffset decreases.
    setRightOffset(_rightOffset - dx / _barSpacing);
}

void ChartViewport::resetView()
{
    _barSpacing = defaultBarSpacing;
    _rightOffset = 0;
    recalculate();
}

void ChartViewport::clampRightOffset()
{
    // Into history: rightEdgeIndex >= (bars to keep) - 1. With fewer candles than
    // minVisibleBars this is 0, i.e. no scrolling back at all.
    const int count = candlesCount();
    const double minOffset = std::min(count, minVisibleBars) - count;

    // Into the future: at most maxEmptyRightFraction of the screen left empty.
    const double maxOffset = _width > 0 ? _width / _barSpacing * maxEmptyRightFraction : 0;

    _rightOffset = std::clamp(_rightOffset, minOffset, std::max(minOffset, maxOffset));
}

void ChartViewport::onCandlesReset()
{
    // The count changed by replacement, not by appending: nothing to shift.
    _knownCount = candlesCount();
    resetView();
}

void ChartViewport::onCountChanged()
{
    const int count = candlesCount();
    const int added = count - _knownCount;
    _knownCount = count;

    // rightOffset is relative to the last candle, so with offset >= 0 new candles push the
    // chart left by themselves (follow mode). When the user scrolled back into history
    // (offset < 0), shift the offset by the new candles so the view stays where it was.
    if (_rightOffset < 0)
        _rightOffset -= added;

    recalculate();
}

void ChartViewport::recalculate()
{
    const int count = candlesCount();

    // Every change (pan, zoom, resize, new data) passes through here, so this is the single
    // place that keeps rightOffset inside the allowed range.
    clampRightOffset();

    _firstVisibleIndex = 0;
    _lastVisibleIndex = -1;
    _visibleMinPrice = 0;
    _visibleMaxPrice = 0;

    if (count > 0 && _width > 0)
    {
        // Bar i spans x in [width - (r - i + 1) * spacing, width - (r - i) * spacing],
        // where r = rightEdgeIndex(). It is visible if any part of it is in [0, width]:
        //   right side > 0      <=>  i > r - width / spacing
        //   left side  < width  <=>  i < r + 1
        const double r = rightEdgeIndex();
        const int first = static_cast<int>(std::floor(r - _width / _barSpacing)) + 1;
        const int last = static_cast<int>(std::ceil(r));

        _firstVisibleIndex = std::max(first, 0);
        _lastVisibleIndex = std::min(last, count - 1);

        // Y axis auto-fits to the candles on screen only, not the whole history.
        // Otherwise one old spike would squash every visible candle into a thin line.
        // count > 0 implies _model is set
        const auto& candles = _model->candles();
        for (int i = _firstVisibleIndex; i <= _lastVisibleIndex; ++i)
        {
            const auto& candle = candles[i];
            if (i == _firstVisibleIndex)
            {
                _visibleMinPrice = candle.low;
                _visibleMaxPrice = candle.high;
                continue;
            }
            _visibleMinPrice = std::min(_visibleMinPrice, candle.low);
            _visibleMaxPrice = std::max(_visibleMaxPrice, candle.high);
        }
    }

    emit viewportChanged();
}
