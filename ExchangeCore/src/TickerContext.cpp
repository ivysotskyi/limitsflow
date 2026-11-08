#include "TickerContext.h"
#include "TickerEngine.h"

#include <numeric>

TickerContext::TickerContext()
    : tickerEngine(std::make_unique<TickerEngine>())
{
}

TickerContext::TickerContext(uint32_t baseAssetId_, uint32_t quoteAssetId_, int64_t priceScale_, int64_t quantityScale_)
    : baseAssetId(baseAssetId_)
    , quoteAssetId(quoteAssetId_)
    , tickerEngine(std::make_unique<TickerEngine>())
    , priceScale(priceScale_)
    , quantityScale(quantityScale_)
{
}

TickerContext::~TickerContext() = default;

bool TickerContext::convertStrFloatNumToScaledInt(int64_t& outputNum, const std::string& numStr, int64_t scale)
{
    if (numStr.empty())
        return false;

    int64_t fractionalMultiplier = 1;
    int64_t resultNumber = 0;
    bool after_dot = false;

    // truncate trailing zeros after dot
    size_t max_i = numStr.size();
    {
        bool hasDot = false;
        bool countingTrailingZeros = true;
        for (size_t i = max_i; i > 0; --i)
        {
            char c = numStr[i - 1];
            if (c == '0')
            {
                if (countingTrailingZeros)
                    --max_i;
            }
            else
            {
                if (c == '.')
                {
                    hasDot = true;
                    break;
                }
                countingTrailingZeros = false; // just continue looking for dot
            }
        }
        if (!hasDot)
            max_i = numStr.size();
    }

    for (size_t i = 0; i < max_i; ++i)
    {
        char c = numStr[i];
        if (c == '-')
            return false; // negative number is not supported
        if (c == '.')
        {
            if (after_dot)
                return false; // multiple dots are not allowed
            after_dot = true;
        }
        else if (std::isdigit(c))
        {
            const int digit = c - '0';
            if (resultNumber > (std::numeric_limits<int64_t>::max() - digit) / 10)
                return false; // overflow
            resultNumber = resultNumber * 10 + digit;
            if (after_dot)
                fractionalMultiplier *= 10;
        }
        else
            return false; // invalid character
    }

    // reduce scale and fractional multiplier by their greatest common divisor to avoid overflow when multiplying resultNumber by scale
    int64_t g = std::gcd(scale, fractionalMultiplier);
    scale /= g;
    fractionalMultiplier /= g;

    if (resultNumber > (std::numeric_limits<int64_t>::max() / scale))
        return false; // overflow

    resultNumber *= scale;
    resultNumber /= fractionalMultiplier; // remove extra precision digits if they are less than supported by scale

    outputNum = resultNumber;
    return true;
}

double TickerContext::getTickSize() const
{
    return 1. / priceScale;
}

double TickerContext::getLotStep() const
{
    return 1. / quantityScale;
}
