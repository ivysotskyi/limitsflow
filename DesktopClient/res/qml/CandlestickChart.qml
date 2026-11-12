import QtQuick 2.9

Item {

    Canvas {
        anchors.fill: parent
        id:mainChart
        onPaint: {

            const ctx = getContext("2d")

            ctx.fillStyle = "#101010"
            ctx.fillRect(0,0,width,height)

            ctx.lineWidth = 1

            var gridColor = "#545454"
            var gridLabelsColor = "#767676"

            var bullishColor = "#2ecc71"
            var bearishColor = "#e74c3c"
            var candleWidth = 20
            var horisontalCandleSpacing = 1
            var marginYTop = 20
            var marginYBottom = 20
            var marginXRight = 50

            function priceToY(price) {
                var priceRange = candleChartDataModel.maxPrice - candleChartDataModel.minPrice
                var drawHeight = parent.height - marginYBottom - marginYTop
                if (priceRange <= 0) // edge case: open == high == low == close
                    return marginYTop + drawHeight / 2 // center the price
                return marginYTop + (candleChartDataModel.maxPrice - price) * drawHeight / priceRange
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

            var gridStep = niceStep(candleChartDataModel.minPrice, candleChartDataModel.maxPrice, 10)
            var gridMin = Math.floor(candleChartDataModel.minPrice / gridStep) * gridStep
            var gridMax = Math.ceil(candleChartDataModel.maxPrice / gridStep) * gridStep

            for(var level = gridMin; level <= gridMax; level += gridStep)
                drawPriceLevel(level)

            // draw candles from the model
            var candlesCount = candleChartDataModel.count
            for(var i = 0; i < candlesCount; i++) {
                var candle = candleChartDataModel.getCandle(i)
                drawCandle(
                    candleWidth*i,
                    candleWidth - horisontalCandleSpacing,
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
        target: candleChartDataModel

        function onCandleChanged(index) {
            mainChart.requestPaint()
        }

        function onMinPriceChanged(index) {
            mainChart.requestPaint()
        }

        function onMaxPriceChanged(index) {
            mainChart.requestPaint()
        }
    }
}
