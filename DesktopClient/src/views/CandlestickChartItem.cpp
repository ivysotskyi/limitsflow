#include "views/CandlestickChartItem.h"

#include <QColor>
#include <QDateTime>
#include <QFont>
#include <QFontMetricsF>
#include <QPainter>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace
{
    // Dark theme colours, same as the former QML Canvas chart.
    const QColor backgroundColor("#101010");
    const QColor gridColor("#545454");
    // Vertical lines of minor time ticks: dimmer, so the major ones stand out.
    const QColor minorGridColor("#2e2e2e");
    const QColor gridLabelsColor("#767676");
    const QColor bullishColor("#2ecc71");
    const QColor bearishColor("#e74c3c");

    // Time axis at the bottom: a line with two label rows under it.
    constexpr double timeAxisTickLength = 4;
    constexpr double timeAxisRowHeight = 15;
    constexpr double timeAxisHeight = timeAxisTickLength + 2 * timeAxisRowHeight;
    // Minimum distance between neighbouring minor ticks, so their labels don't collide.
    constexpr double minTimeTickSpacingPx = 60;
    // Free space between two labels on the same row.
    constexpr double timeLabelGapPx = 6;
    // A major tick is at least this many minor ticks apart.
    constexpr int64_t minMinorTicksPerMajor = 4;

    constexpr double marginYTop = 20;
    // Price area ends above the time axis.
    constexpr double marginYBottom = timeAxisHeight + 10;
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

    // Time tick steps in seconds that read well on an axis. Each one divides the
    // coarser steps used as its major level, so minor and major ticks line up.
    constexpr std::array<int64_t, 18> niceTimeSteps{
        5,
        10,
        15,
        30, // seconds
        60,
        120,
        300,
        600,
        900,
        1800, // minutes
        3600,
        7200,
        14400,
        28800,
        43200, // hours
        86400,
        172800,
        604800, // days, week
    };

    // Smallest nice step that is a whole number of candles and leaves enough room between
    // ticks at the current zoom. Zooming in automatically gives finer ticks.
    int64_t chooseMinorTimeStep(int64_t timeframeSec, double barSpacing)
    {
        for (const int64_t step : niceTimeSteps)
        {
            if (step % timeframeSec != 0)
                continue;
            if (static_cast<double>(step / timeframeSec) * barSpacing >= minTimeTickSpacingPx)
                return step;
        }
        return niceTimeSteps.back();
    }

    // Coarser level: smallest nice step that is a multiple of the minor one and spans
    // at least minMinorTicksPerMajor minor ticks (e.g. 15s -> 1m, 1m -> 5m, 1h -> 4h).
    int64_t chooseMajorTimeStep(int64_t minorStep)
    {
        for (const int64_t step : niceTimeSteps)
        {
            if (step >= minorStep * minMinorTicksPerMajor && step % minorStep == 0)
                return step;
        }
        return minorStep * minMinorTicksPerMajor;
    }

    // 90 -> "1m30s", 3600 -> "1h", 0 -> "".
    QString formatDuration(int64_t seconds)
    {
        struct Unit
        {
            int64_t seconds;
            const char* suffix;
        };
        constexpr std::array<Unit, 4> units{ { { 86400, "d" }, { 3600, "h" }, { 60, "m" }, { 1, "s" } } };

        QString text;
        for (const Unit& unit : units)
        {
            if (seconds >= unit.seconds)
            {
                text += QString::number(seconds / unit.seconds) + QLatin1String(unit.suffix);
                seconds %= unit.seconds;
            }
        }
        return text;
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

    QFont font = painter->font();
    font.setPixelSize(labelFontPixelSize);
    painter->setFont(font);

    // Grids first, so the candles are drawn on top of the lines.
    drawTimeAxis(painter);
    drawPriceGrid(painter);
    drawCandles(painter);
}

void CandlestickChartItem::drawTimeAxis(QPainter* painter) const
{
    const auto& candles = _model->candles();
    const int64_t timeframeSec = _model->getTimeframeSec();
    const int64_t minorStep = chooseMinorTimeStep(timeframeSec, _viewport->getBarSpacing());
    const int64_t majorStep = chooseMajorTimeStep(minorStep);

    // Labels are relative to the candle period that contains "now", so they are exact
    // multiples of the timeframe and only change when a new period starts.
    // Temporary: client clock. With server history this becomes server time / clock labels.
    const int64_t nowSec = QDateTime::currentSecsSinceEpoch();
    const int64_t currentPeriodStart = nowSec - nowSec % timeframeSec;

    const double axisY = height() - timeAxisHeight;
    const QFontMetricsF metrics(painter->font());
    const double minorBaseline = axisY + timeAxisTickLength + metrics.ascent();
    const double majorBaseline = minorBaseline + timeAxisRowHeight;

    painter->setPen(gridColor);
    painter->drawLine(QPointF(0, axisY), QPointF(width(), axisY));

    // Right edge of the last label drawn on each row, to skip overlapping labels.
    // Gaps in trading can squeeze ticks closer than the chosen step suggests.
    double minorRowEnd = -std::numeric_limits<double>::infinity();
    double majorRowEnd = -std::numeric_limits<double>::infinity();

    // The X axis counts candles, not seconds, so ticks are attached to candles whose start
    // falls on a step boundary (counted back from the current period).
    for (int i = _viewport->getFirstVisibleIndex(); i <= _viewport->getLastVisibleIndex(); ++i)
    {
        const int64_t age = currentPeriodStart - candles[i].timestamp;
        if (age < 0 || age % minorStep != 0)
            continue;

        const double x = _viewport->indexToX(i);
        if (x < 0 || x > width() - marginXRight)
            continue;

        const bool major = age % majorStep == 0;

        // Vertical grid line through the price area plus a short tick under the axis line.
        painter->setPen(major ? gridColor : minorGridColor);
        painter->drawLine(QPointF(x, 0), QPointF(x, axisY));
        painter->setPen(gridColor);
        painter->drawLine(QPointF(x, axisY), QPointF(x, axisY + timeAxisTickLength));

        // Major row: age from now ("-2m"). Minor row: offset from the next major tick to the
        // right, i.e. -45s -30s -15s before each "-1m", "-2m", ...
        QString text;
        if (major)
            text = age == 0 ? QStringLiteral("now") : QLatin1Char('-') + formatDuration(age);
        else
            text = QLatin1Char('-') + formatDuration(age % majorStep);

        const double textWidth = metrics.horizontalAdvance(text);
        const double left = x - textWidth / 2;
        double& rowEnd = major ? majorRowEnd : minorRowEnd;
        if (left < 0 || left + textWidth > width() || left < rowEnd + timeLabelGapPx)
            continue;

        painter->setPen(gridLabelsColor);
        painter->drawText(QPointF(left, major ? majorBaseline : minorBaseline), text);
        rowEnd = left + textWidth;
    }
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

    // The outer levels (rounded beyond the visible range) can land outside the price area:
    // skip those whose label would be cut at the top or that would cross the time axis.
    const double topLimit = QFontMetricsF(painter->font()).ascent() + 2;
    const double bottomLimit = height() - timeAxisHeight;

    for (int k = 0; k <= levelsCount; ++k)
    {
        const double level = gridMin + k * step;
        const double y = priceToY(level);
        if (y < topLimit || y > bottomLimit)
            continue;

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
