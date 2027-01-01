
#include "analytics/hyperloglog.hpp"

#include <algorithm>
#include <stdexcept>

namespace cevix
{

    HyperLogLog::HyperLogLog(std::uint8_t precision)
        : precision_(precision),
          registerCount_(std::size_t{1} << precision),
          registers_(registerCount_, 0)
    {
        if (precision < 4 || precision > 18)
        {
            throw std::invalid_argument(
                "HyperLogLog precision must be between 4 and 18.");
        }
    }

    std::uint64_t HyperLogLog::hash(
        const std::string &value) const
    {
        constexpr std::uint64_t offsetBasis =
            14695981039346656037ULL;

        constexpr std::uint64_t prime =
            1099511628211ULL;

        std::uint64_t result = offsetBasis;

        for (unsigned char byte : value)
        {
            result ^= byte;
            result *= prime;
        }

        return result;
    }

    void HyperLogLog::add(const std::string &value)
    {
        const std::uint64_t hashedValue = hash(value);

        // Select the register using the first precision_ bits.
        const std::size_t index =
            hashedValue >> (64 - precision_);

        // Keep the remaining 64 - precision_ bits.
        const std::uint64_t remainingBits =
            hashedValue << precision_;

        // Calculate the leading-zero rank.
        std::uint8_t rank = 1;

        if (remainingBits == 0)
        {
            rank = 64 - precision_ + 1;
        }
        else
        {
            const std::uint64_t mask =
                std::uint64_t{1} << 63;

            std::uint64_t bits = remainingBits;

            while ((bits & mask) == 0)
            {
                ++rank;
                bits <<= 1;
            }
        }

        // Keep the maximum rank observed in this register.
        registers_[index] = std::max(
            registers_[index],
            rank);
    }

    void HyperLogLog::clear()
    {
        std::fill(registers_.begin(), registers_.end(), 0);
    }

    std::size_t HyperLogLog::registerCount() const
    {
        return registerCount_;
    }

} // namespace cevix
