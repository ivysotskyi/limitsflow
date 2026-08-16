import QtQuick 2.9

Item {
    width:600
    height:400

    Canvas {
        anchors.fill: parent
        id:mainChart
        onPaint: {

            const ctx = getContext("2d")

            ctx.fillStyle = "#101010"
            ctx.fillRect(0,0,width,height)

            ctx.lineWidth = 1

            var bullishColor = "#2ecc71"
            var bearishColor = "#e74c3c"
            var candleWidth = 20
            var marginYTop = 20
            var marginYBottom = 20

            function priceToY(price) {
                return marginYTop + (candleChartDataModel.maxPrice - price) * (parent.height - marginYBottom - marginYTop) / (candleChartDataModel.maxPrice - candleChartDataModel.minPrice)
            }


            function drawCandle(timeX,timeW,openY,closeY,highY,lowY) {
                var bullishCandle = openY >= closeY

                var color = bullishCandle ? bullishColor : bearishColor
                var strokeX = timeX + timeW/2
                var rectY = bullishCandle ? closeY : openY
                var rectH = bullishCandle ? openY - closeY : closeY - openY

                ctx.strokeStyle = color
                ctx.beginPath()
                ctx.moveTo(strokeX,highY)
                ctx.lineTo(strokeX,lowY)
                ctx.stroke()
                ctx.fillStyle = color
                ctx.fillRect(timeX,rectY,timeW,rectH)
            }

            // draw candles form the model
            var candlesCount = candleChartDataModel.count
            for(var i = 0; i < candlesCount; i++) {
                var candle = candleChartDataModel.getCandle(i)
                drawCandle(
                    candleWidth*i,
                    candleWidth,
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
