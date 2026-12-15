
#include "clock/clock_engine.hpp"

#include <iostream>

int main() {
    cevix::ClockEngine clock;

    const auto snapshot = clock.read();

    std::cout << "==============================\n";
    std::cout << "          CEVIX CLOCK\n";
    std::cout << "==============================\n";

    std::cout << "UTC Time: " << snapshot.utcTime << '\n';

    std::cout << "Unix Time: "
              << snapshot.unixMilliseconds
              << " ms\n";

    std::cout << "==============================\n";

    return 0;
}
