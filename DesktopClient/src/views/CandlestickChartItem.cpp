#include "views/CandlestickChartItem.h"

#include <QColor>
#include <QFont>
#include <QPainter>

#include <algorithm>
#include <cmath>

namespace
{
    // Dark theme colours, same as the former QML Canvas chart.
    const QColor backgroundColor("#101010");
    const QColor gridColor("#545454");
    const QColor gridLabelsColor("#767676");
    const QColor bullishColor("#2ecc71");
    const QColor bearishColor("#e74c3c");

    constexpr double marginYTop = 20;
    constexpr double marginYBottom = 20;
    // Space on the right reserved for price labels; candles end left of it.
    constexpr double marginXRight = 50;
    // Gap between neighbouring candle bodies, in pixels.
    constexpr double horizontalCandleSpacing = 1;
    constexpr int labelFontPixelSize = 12;
    constexpr int targetGridSteps = 10;
    // TODO: derive from the ticker's tick size instead of a fixed number of decimals.
    constexpr int priceLabelDecimals = 2;

    // Rounds the step between grid levels to 1, 2 or 5 times a power of ten, so labels read
    // like 100.5 / 101.0 / 101.5 instead of 100.37 / 101.12 / 101.87.
    double niceStep(double minValue, double maxValue, int targetSteps)
    {
        const double range = maxValue - minValue;
        if (range <= 0)
            return 1;

        const double roughStep = range / targetSteps;
        const double magnitude = std::pow(10.0, std::floor(std::log10(roughStep)));
        const double fraction = roughStep / magnitude;

        double niceFraction = 10;
        if (fraction <= 1)
            niceFraction = 1;
        else if (fraction <= 2)
            niceFraction = 2;
        else if (fraction <= 5)
            niceFraction = 5;

        return niceFraction * magnitude;
    }
} // namespace

CandlestickChartItem::CandlestickChartItem(QQuickItem* parent)
    : QQuickPaintedItem(parent)
    , _viewport(new ChartViewport(this))
{
    // QQuickPaintedItem clears the texture with this colour before calling paint().
    setFillColor(backgroundColor);
    // Without antialiasing 1px lines and candle edges land on whole pixels and stay sharp.
    setAntialiasing(false);

    // Any change of data or of the visible range needs a repaint. update() only schedules
    // it for the next frame, so several changes in one frame cause a single paint().
    connect(_viewport, &ChartViewport::viewportChanged, this, [this]()
            { update(); });
}

CandleChartDataModel* CandlestickChartItem::getModel() const
{
    return _model;
}

void CandlestickChartItem::setModel(CandleChartDataModel* model)
{
    if (model == _model)
        return;

    _model = model;
    _viewport->setModel(model);
    emit modelChanged();
}

ChartViewport* CandlestickChartItem::getViewport() const
{
    return _viewport;
}

void CandlestickChartItem::geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);

    // Replaces the QML Binding of the previous version: the item knows its own size.
    _viewport->setWidth(newGeometry.width() - marginXRight);
    // A height change does not touch the viewport, but the price scale must be redrawn.
    update();
}

double CandlestickChartItem::priceToY(double price) const
{
    const double minPrice = _viewport->getVisibleMinPrice();
    const double maxPrice = _viewport->getVisibleMaxPrice();
    const double priceRange = maxPrice - minPrice;
    const double drawHeight = height() - marginYTop - marginYBottom;

    if (priceRange <= 0)                    // edge case: open == high == low == close
        return marginYTop + drawHeight / 2; // center the price

    return marginYTop + (maxPrice - price) * drawHeight / priceRange;
}

void CandlestickChartItem::paint(QPainter* painter)
{
    // Nothing on screen: background only (no lone "0.00" grid level).
    if (!_model || _viewport->getLastVisibleIndex() < _viewport->getFirstVisibleIndex())
        return;

    drawPriceGrid(painter);
    drawCandles(painter);
}

void CandlestickChartItem::drawPriceGrid(QPainter* painter) const
{
    const double minPrice = _viewport->getVisibleMinPrice();
    const double maxPrice = _viewport->getVisibleMaxPrice();

    const double step = niceStep(minPrice, maxPrice, targetGridSteps);
    const double gridMin = std::floor(minPrice / step) * step;
    const double gridMax = std::ceil(maxPrice / step) * step;
    // Count the levels and compute each one as gridMin + k * step: adding step repeatedly
    // would accumulate floating-point error and could skip or duplicate the last level.
    const int levelsCount = static_cast<int>(std::lround((gridMax - gridMin) / step));

    QFont font = painter->font();
    font.setPixelSize(labelFontPixelSize);
    painter->setFont(font);

    for (int k = 0; k <= levelsCount; ++k)
    {
        const double level = gridMin + k * step;
        const double y = priceToY(level);

        painter->setPen(gridColor);
        painter->drawLine(QPointF(1, y), QPointF(width() - 1, y));

        painter->setPen(gridLabelsColor);
        painter->drawText(QPointF(width() - marginXRight, y - 2),
                          QString::number(level, 'f', priceLabelDecimals));
    }
}

void CandlestickChartItem::drawCandles(QPainter* painter) const
{
    const auto& candles = _model->candles();
    const double barSpacing = _viewport->getBarSpacing();
    const double bodyWidth = barSpacing - horizontalCandleSpacing;

    for (int i = _viewport->getFirstVisibleIndex(); i <= _viewport->getLastVisibleIndex(); ++i)
    {
        const auto& candle = candles[i];
        const bool bullish = candle.close >= candle.open;
        const QColor& color = bullish ? bullishColor : bearishColor;

        const double centerX = _viewport->indexToX(i);
        const double openY = priceToY(candle.open);
        const double closeY = priceToY(candle.close);

        // Wick: the full high-low range of the period.
        painter->setPen(color);
        painter->drawLine(QPointF(centerX, priceToY(candle.high)),
                          QPointF(centerX, priceToY(candle.low)));

        // Body: open to close. Screen Y grows downwards, so the higher price has the smaller Y.
        const double bodyTop = std::min(openY, closeY);
        // Keep at least 1px so a candle with open == close is still visible.
        const double bodyHeight = std::max(std::abs(openY - closeY), 1.0);
        painter->fillRect(QRectF(centerX - barSpacing / 2, bodyTop, bodyWidth, bodyHeight), color);
    }
}
