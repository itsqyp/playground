
#include "clock/clock_engine.hpp"

#include <atomic>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>

int main() {
    cevix::ClockEngine clock;

    std::atomic<bool> stopRequested{false};

    clock.start();

    std::cout << "CEVIX CLOCK\n";
    std::cout << "Press ENTER to stop the clock.\n\n";

    std::thread inputThread([&stopRequested]() {
        std::string input;
        std::getline(std::cin, input);
        stopRequested.store(true);
    });

    while (!stopRequested.load()) {
        const auto snapshot = clock.read();

        std::cout << "\rUTC: "
                  << snapshot.utcTime
                  << " | Elapsed: "
                  << clock.elapsed()
                  << " ms       "
                  << std::flush;

        std::this_thread::sleep_for(
            std::chrono::seconds(1)
        );
    }

    clock.stop();

    if (inputThread.joinable()) {
        inputThread.join();
    }

    std::cout << "\n\nClock stopped.\n";
    std::cout << "Final elapsed time: "
              << clock.elapsed()
              << " ms\n";

    return 0;
}
