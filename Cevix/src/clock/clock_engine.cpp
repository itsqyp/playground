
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



void ClockEngine::start() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (running_) {
        return;
    }

    startTime_ = SteadyClock::now();
    running_ = true;
}

void ClockEngine::stop() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!running_) {
        return;
    }

    accumulatedTime_ += SteadyClock::now() - startTime_;
    running_ = false;
}

bool ClockEngine::isRunning() const {
    std::lock_guard<std::mutex> lock(mutex_);

    return running_;
}

std::int64_t ClockEngine::elapsed() const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto total = accumulatedTime_;

    if (running_) {
        total += SteadyClock::now() - startTime_;
    }

    return std::chrono::duration_cast<std::chrono::milliseconds>(
        total
    ).count();
}


} // namespace cevix
