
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

} // namespace cevix
