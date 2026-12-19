
#ifndef CEVIX_CLOCK_RECORD_HPP
#define CEVIX_CLOCK_RECORD_HPP

#include <cstdint>
#include <string>

namespace cevix
{

    struct ClockRecord
    {
        std::uint64_t version = 0;

        std::string utcTime;

        std::int64_t unixMilliseconds = 0;

        std::int64_t elapsedMilliseconds = 0;
    };

} // namespace cevix

#endif
