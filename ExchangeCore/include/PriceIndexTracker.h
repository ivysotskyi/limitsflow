
#pragma once

#include <cstdint>
#include <bit>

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

            /*uint32_t l1BitIndex = (wordIndex + 1) & 0x3f;
            uint32_t l1WordIndex = (wordIndex + 1) >> 6;
            for (uint32_t l1Word = l1WordIndex; l1Word < L1_WORDS; ++l1Word)
            {

            }*/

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
        static constexpr size_t L0_WORDS = 4096;

        //every bit represents a word in L0_WORDS (if some price level exists in L0_WORDS, then corresponding bit in L1_WORDS is set)
        static constexpr size_t L1_WORDS = L0_WORDS / 64;

        uint64_t _l0[L0_WORDS] = {};
        uint64_t _l1[L1_WORDS] = {};
};