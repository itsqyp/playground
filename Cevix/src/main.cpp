
#include "clock/clock_engine.hpp"

#include <iostream>
#include <thread>
#include <chrono>

int main() {
    cevix::ClockEngine clock;

    std::cout << "Starting Cevix clock...\n";

    clock.start();

    std::this_thread::sleep_for(
        std::chrono::seconds(2)
    );

    std::cout << "Running: "
              << clock.isRunning() << '\n';

    std::cout << "Elapsed: "
              << clock.elapsed()
              << " ms\n";

    std::cout << "\nStopping clock...\n";

    clock.stop();

    const auto stoppedElapsed = clock.elapsed();

    std::this_thread::sleep_for(
        std::chrono::seconds(2)
    );

    std::cout << "Running: "
              << clock.isRunning() << '\n';

    std::cout << "Elapsed after stopping: "
              << clock.elapsed()
              << " ms\n";

    std::cout << "\nRestarting clock...\n";

    clock.start();

    std::this_thread::sleep_for(
        std::chrono::seconds(1)
    );

    clock.stop();

    std::cout << "Final elapsed: "
              << clock.elapsed()
              << " ms\n";

    std::cout << "Elapsed before restart: "
              << stoppedElapsed
              << " ms\n";

    return 0;
}
