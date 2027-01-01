
#ifndef CEVIX_HYPERLOGLOG_HPP
#define CEVIX_HYPERLOGLOG_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace cevix
{

    class HyperLogLog
    {
    public:
        explicit HyperLogLog(std::uint8_t precision = 14);

        void add(const std::string &value);

        double estimate() const;

        void clear();

        std::size_t registerCount() const;

        void merge(const HyperLogLog &other);

    private:
        std::uint8_t precision_;

        std::size_t registerCount_;

        std::vector<std::uint8_t> registers_;

        std::uint64_t hash(const std::string &value) const;
    };

} // namespace cevix

#endif
