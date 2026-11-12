import QtQuick 2.9

Item {

    Canvas {
        anchors.fill: parent
        id:mainChart

        // Space on the right reserved for price labels; candles end left of it.
        readonly property int marginXRight: 50

        // The viewport needs the plot width to know how many bars fit on screen.
        Binding {
            target: chartViewport
            property: "width"
            value: mainChart.width - mainChart.marginXRight
        }

        onPaint: {

            const ctx = getContext("2d")

            ctx.fillStyle = "#101010"
            ctx.fillRect(0,0,width,height)

            ctx.lineWidth = 1

            var gridColor = "#545454"
            var gridLabelsColor = "#767676"

            var bullishColor = "#2ecc71"
            var bearishColor = "#e74c3c"
            var horisontalCandleSpacing = 1
            var marginYTop = 20
            var marginYBottom = 20

            // Y axis fits the candles on screen, not the whole history.
            var minPrice = chartViewport.visibleMinPrice
            var maxPrice = chartViewport.visibleMaxPrice

            function priceToY(price) {
                var priceRange = maxPrice - minPrice
                var drawHeight = parent.height - marginYBottom - marginYTop
                if (priceRange <= 0) // edge case: open == high == low == close
                    return marginYTop + drawHeight / 2 // center the price
                return marginYTop + (maxPrice - price) * drawHeight / priceRange
            }

            function niceStep(minValue, maxValue, targetSteps) {
                var range = maxValue - minValue

                if (range <= 0)
                    return 1

                var roughStep = range / targetSteps
                var exponent = Math.floor(Math.log10(roughStep))
                var fraction = roughStep / Math.pow(10, exponent)

                var niceFraction

                if (fraction <= 1)
                    niceFraction = 1
                else if (fraction <= 2)
                    niceFraction = 2
                else if (fraction <= 5)
                    niceFraction = 5
                else
                    niceFraction = 10

                return niceFraction * Math.pow(10, exponent)
            }


            function drawPriceLevel(price) {
                var priceY = priceToY(price)

                ctx.strokeStyle = gridColor
                ctx.beginPath()
                ctx.moveTo(1,priceY)
                ctx.lineTo(parent.width - 1,priceY)
                ctx.stroke()

                ctx.font = "12px sans-serif"
                ctx.fillStyle = gridLabelsColor
                ctx.fillText(price.toFixed(2), parent.width - marginXRight, priceY-2)
            }

            function drawCandle(timeX,timeW,openY,closeY,highY,lowY) {
                var bullishCandle = openY >= closeY

                var color = bullishCandle ? bullishColor : bearishColor
                var strokeX = timeX + timeW/2
                var rectY = bullishCandle ? closeY : openY
                var rectH = bullishCandle ? openY - closeY : closeY - openY
                if(rectH < 1) // avoid zero-height; make candle visible anyway
                    rectH = 1

                ctx.strokeStyle = color
                ctx.beginPath()
                ctx.moveTo(strokeX,highY)
                ctx.lineTo(strokeX,lowY)
                ctx.stroke()
                ctx.fillStyle = color
                ctx.fillRect(timeX,rectY,timeW,rectH)
            }

            // nothing on screen: no grid either (avoids a lone "0.00" level)
            if (chartViewport.lastVisibleIndex < chartViewport.firstVisibleIndex)
                return

            var gridStep = niceStep(minPrice, maxPrice, 10)
            var gridMin = Math.floor(minPrice / gridStep) * gridStep
            var gridMax = Math.ceil(maxPrice / gridStep) * gridStep

            for(var level = gridMin; level <= gridMax; level += gridStep)
                drawPriceLevel(level)

            // draw only the visible candles; x comes from the viewport (right-anchored)
            var barSpacing = chartViewport.barSpacing
            for(var i = chartViewport.firstVisibleIndex; i <= chartViewport.lastVisibleIndex; i++) {
                var candle = candleChartDataModel.getCandle(i)
                drawCandle(
                    chartViewport.indexToX(i) - barSpacing / 2,
                    barSpacing - horisontalCandleSpacing,
                    priceToY(candle.open),
                    priceToY(candle.close),
                    priceToY(candle.high),
                    priceToY(candle.low)
                )
            }
        }
    }

    Connections
    {
        // The viewport recalculates on every model change and on resize,
        // so it is the only signal the chart needs to repaint.
        target: chartViewport

        function onViewportChanged() {
            mainChart.requestPaint()
        }
    }
}
