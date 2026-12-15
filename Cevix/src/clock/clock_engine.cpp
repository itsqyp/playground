
#include "clock/clock_engine.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace cevix {

ClockSnapshot ClockEngine::read() const {
    const auto now = std::chrono::system_clock::now();

    const auto milliseconds =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()
        ).count();

    const std::time_t time = std::chrono::system_clock::to_time_t(now);

    std::tm utcTime{};

#ifdef _WIN32
    gmtime_s(&utcTime, &time);
#else
    gmtime_r(&time, &utcTime);
#endif

    std::ostringstream formattedTime;

    formattedTime << std::put_time(
        &utcTime,
        "%Y-%m-%dT%H:%M:%SZ"
    );

    return {
        formattedTime.str(),
        milliseconds
    };
}

} // namespace cevix
