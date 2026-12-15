
#ifndef CEVIX_CLOCK_ENGINE_HPP
#define CEVIX_CLOCK_ENGINE_HPP

#include <cstdint>
#include <string>

namespace cevix {

struct ClockSnapshot {
    std::string utcTime;
    std::int64_t unixMilliseconds;
};

class ClockEngine {
public:
    ClockSnapshot read() const;
};

} // namespace cevix

#endif
