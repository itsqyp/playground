
#include "analytics/hyperloglog.hpp"

#include <algorithm>
#include <stdexcept>
#include <cmath>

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

        // FNV-1a hashing.
        for (unsigned char byte : value)
        {
            result ^= byte;
            result *= prime;
        }

        // MurmurHash3 64-bit finalizer.
        result ^= result >> 33;
        result *= 0xff51afd7ed558ccdULL;

        result ^= result >> 33;
        result *= 0xc4ceb9fe1a85ec53ULL;

        result ^= result >> 33;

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

    double HyperLogLog::estimate() const
    {
        const double m = static_cast<double>(registerCount_);

        double sum = 0.0;

        std::size_t zeroRegisters = 0;

        // Calculate the harmonic sum and count empty registers.
        for (const std::uint8_t rank : registers_)
        {
            sum += std::pow(2.0, -static_cast<double>(rank));

            if (rank == 0)
            {
                ++zeroRegisters;
            }
        }

        // Calculate the alpha correction constant.
        double alpha;

        if (registerCount_ == 16)
        {
            alpha = 0.673;
        }
        else if (registerCount_ == 32)
        {
            alpha = 0.697;
        }
        else if (registerCount_ == 64)
        {
            alpha = 0.709;
        }
        else
        {
            alpha = 0.7213 / (1.0 + 1.079 / m);
        }

        // Raw HyperLogLog estimate.
        const double rawEstimate =
            alpha * m * m / sum;

        // Apply linear counting for small cardinalities.
        if (rawEstimate <= 2.5 * m && zeroRegisters > 0)
        {
            return m * std::log(
                           m / static_cast<double>(zeroRegisters));
        }

        return rawEstimate;
    }

    void HyperLogLog::merge(const HyperLogLog &other)
    {
        if (precision_ != other.precision_)
        {
            throw std::invalid_argument(
                "Cannot merge HyperLogLog instances with different precision");
        }

        for (std::size_t i = 0; i < registerCount_; ++i)
        {
            registers_[i] = std::max(registers_[i], other.registers_[i]);
        }
    }

} // namespace cevix
