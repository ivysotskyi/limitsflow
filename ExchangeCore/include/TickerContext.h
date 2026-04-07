#pragma once

#include <memory>
#include <stdint.h>
#include <string>

class TickerEngine;

struct TickerContext
{
    TickerContext();
    TickerContext(int64_t priceScale_, int64_t quantityScale_);
    TickerContext(const TickerContext&) = delete;
    TickerContext& operator=(const TickerContext&) = delete;
    TickerContext(TickerContext&&) = default;
    TickerContext& operator=(TickerContext&&) = default;
    ~TickerContext();

    static bool convertStrFloatNumToScaledInt(int64_t& outputNum, const std::string& numStr, int64_t scale);

    double getTickSize() const;

    double getLotStep() const;

    //unique_ptr, because internal atomics are non-copiable, non-movable
    std::unique_ptr<TickerEngine> tickerEngine;

    //priceScale = 1/tick_size. If price tick size (price step) is 0.1 USD - then priceScale is 10
    int64_t priceScale = 1;

    //quantityScale = 1/lot_step. If lot step is 0.001 of trading instrument - then quantityScale is 1000
    int64_t quantityScale = 1;
};