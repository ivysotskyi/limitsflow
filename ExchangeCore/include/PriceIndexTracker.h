
#pragma once

#include <limits>
#include <cstdint>
#include <bit>

// Stores information about each price level.
// Information here should be synchronized with information in Order Book.
// Check if price level is busy, set/unset price level : O(1)
// Lookup the best price : O(N) in worst case but usually O(1) in practice in case of well filled order book and no huge gaps in price.
class PriceIndexTracker
{
    public:
        PriceIndexTracker() = default;

        inline void setPriceLevel(uint32_t priceIdx)
        {
            uint32_t bitIndex = priceIdx & 0x3f; //lower 6 bits represent position index in 64-bit word
            uint32_t wordIndex = priceIdx >> 6; //upper bits represent array index of the word
            _l0[wordIndex] |= 1ull << bitIndex; //left bit shift up to 63 - need 1ull to avoid integer overflow
            
            uint32_t l1BitIndex = wordIndex & 0x3f;
            uint32_t l1WordIndex = wordIndex >> 6;
            _l1[l1WordIndex] |= 1ull << l1BitIndex;
        }

        inline void clearPriceLevel(uint32_t priceIdx)
        {
            uint32_t bitIndex = priceIdx & 0x3f;
            uint32_t wordIndex = priceIdx >> 6;
            _l0[wordIndex] &= ~(1ull << bitIndex);

            if (_l0[wordIndex] == 0)
            {
                uint32_t l1BitIndex = wordIndex & 0x3f;
                uint32_t l1WordIndex = wordIndex >> 6;
                _l1[l1WordIndex] &= ~(1ull << l1BitIndex);
            }
        }

        inline bool isPriceLevelSet(uint32_t priceIdx) const
        {
            uint32_t bitIndex = priceIdx & 0x3f;
            uint32_t wordIndex = priceIdx >> 6;
            return (_l0[wordIndex] & (1ull << bitIndex)) != 0;
        }

        //returns next set price level - bigger or equal than priceIdx
        inline uint32_t findNextPriceLevel(uint32_t priceIdx) const
        {
            // reject out of tracker range before indexing
            const uint32_t maxPriceIdx = static_cast<uint32_t>(L0_WORDS * 64);
            if (priceIdx >= maxPriceIdx)
                return std::numeric_limits<uint32_t>::max();

            // first need to check the current word
            uint32_t bitIndex = priceIdx & 0x3f;
            uint32_t wordIndex = priceIdx >> 6;

            uint64_t currentWord = (_l0[wordIndex] >> bitIndex) << bitIndex;  //clear all lower bits after bitIndex
            if (currentWord != 0) {
                return std::countr_zero(currentWord) + (wordIndex << 6);
            }

            //all higher price levels in this L0 word are empty. Search next words by L0 levels
            //Optimization for cases of huge gaps in price levels - we would need lookup by L1 levels

            for (uint32_t nextWord = wordIndex + 1; nextWord < L0_WORDS; ++nextWord)
            {
                if (_l0[nextWord] != 0) { //then some bit is set for sure. Return this price level
                    return std::countr_zero(_l0[nextWord]) + (nextWord << 6);
                }
            }

            /* TODO implement L1 level lookup here in case of need of performance optimization for bigger gaps in price levels */

            return std::numeric_limits<uint32_t>::max();
        }

        inline uint32_t findPrevPriceLevel(uint32_t priceIdx) const
        {
            if (priceIdx >= L0_WORDS * 64) {
                return std::numeric_limits<uint32_t>::max();
            }
            
            // first need to check the current word
            uint32_t bitIndex = priceIdx & 0x3f;
            uint32_t wordIndex = priceIdx >> 6;

            uint64_t currentWord = (_l0[wordIndex] << (63 - bitIndex)) >> (63 - bitIndex);  //clear all higher bits before bitIndex
            if (currentWord != 0) {
                return (63 - std::countl_zero(currentWord)) + (wordIndex << 6);
            }

            // lookup previous price in lower price levels

            if (wordIndex == 0)
            {
                return std::numeric_limits<uint32_t>::max();
            }

            for (int32_t prevWord = static_cast<int32_t>(wordIndex) - 1; prevWord >= 0; --prevWord)
            {
                if (_l0[static_cast<uint32_t>(prevWord)] != 0) {
                    return (63 - std::countl_zero(_l0[static_cast<uint32_t>(prevWord)])) + (static_cast<uint32_t>(prevWord) << 6);
                }
            }

            return std::numeric_limits<uint32_t>::max();
        }
        
    private:
        //every bit represents price level. We could encode 64 bits/word * 4096 words = 262144 price levels
        static constexpr uint32_t L0_WORDS = 4096;

        //every bit represents a word in L0_WORDS (if some price level exists in L0_WORDS, then corresponding bit in L1_WORDS is set)
        static constexpr uint32_t L1_WORDS = L0_WORDS / 64;

        // hierarchical bitmap of price levels.
        // _l0[L0_WORDS] is a bitmap of price levels. It can be imagined as a very long array of bits,
        // where each bit represents a price level. _l0[0] represents price levels 0-63, _l0[1] represents price levels 64-127, and so on.
        // We can quickly check if any price level of 64-127 present by chekcing (_l0[1] != 0)
        // Example: When it is needed to set price level of 5780, it means that 5780th bit should be set (5780 / 64 = 90th word, 5780 % 64 = 44th bit in that word)
        uint64_t _l0[L0_WORDS] = {};

        // Upper level of bitmap to make searching for next/prev price level faster.
        // example: _l1[0] represents if any price level exists in _l0[0] to _l0[63].
        // If any bit is set in _l0[0] to _l0[63], then _l1[0] will be set.
        uint64_t _l1[L1_WORDS] = {};
};