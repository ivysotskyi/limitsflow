#pragma once

#include "models/CandleChartDataModel.h"
#include "models/ChartViewport.h"

#include <QPointer>
#include <QQuickPaintedItem>

class QPainter;

// A QML element that draws a candlestick chart with QPainter.
//
// QQuickPaintedItem is the simplest way to make a custom-drawn Qt Quick item: override
// paint(), call update() when something changed, and Qt renders the result into a texture
// that the scene graph shows. Compared to a QML Canvas the drawing code reads the candles
// straight from C++, with no QVariantMap/JS object per candle.
//
// The item owns its ChartViewport (zoom/scroll state), so two charts of the same model can
// show different ranges. The viewport is exposed for QML input handlers (zoom/pan).
class CandlestickChartItem : public QQuickPaintedItem
{
    Q_OBJECT

    Q_PROPERTY(CandleChartDataModel* model READ getModel WRITE setModel NOTIFY modelChanged)
    Q_PROPERTY(ChartViewport* viewport READ getViewport CONSTANT)

public:
    explicit CandlestickChartItem(QQuickItem* parent = nullptr);

    CandleChartDataModel* getModel() const;
    void setModel(CandleChartDataModel* model);
    ChartViewport* getViewport() const;

    // Called by the scene graph, possibly on the render thread. The GUI thread is blocked
    // meanwhile, so reading the model and viewport here needs no locking.
    void paint(QPainter* painter) override;

signals:
    void modelChanged();

protected:
    void geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry) override;

private:
    double priceToY(double price) const;
    void drawPriceGrid(QPainter* painter) const;
    void drawTimeAxis(QPainter* painter) const;
    void drawCandles(QPainter* painter) const;

    // QPointer becomes nullptr automatically if the model is destroyed before this item.
    QPointer<CandleChartDataModel> _model;
    // Child QObject: deleted together with this item.
    ChartViewport* _viewport = nullptr;
};
