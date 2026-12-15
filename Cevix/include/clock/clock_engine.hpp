
#ifndef CEVIX_CLOCK_ENGINE_HPP
#define CEVIX_CLOCK_ENGINE_HPP

#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>

namespace cevix {

struct ClockSnapshot {
    std::string utcTime;
    std::int64_t unixMilliseconds;
};

class ClockEngine {
public:
    ClockSnapshot read() const;

    void start();
    void stop();

    bool isRunning() const;

    std::int64_t elapsed() const;

private:
    using SteadyClock = std::chrono::steady_clock;

    mutable std::mutex mutex_;

    bool running_ = false;

    SteadyClock::time_point startTime_;

    SteadyClock::duration accumulatedTime_{};
};

} // namespace cevix

#endif
