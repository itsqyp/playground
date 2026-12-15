#include "clock/clock_engine.hpp"
#include "network/clock_server.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        cevix::ClockEngine clock;

        clock.start();

        cevix::ClockServer server(clock, 8080);

        std::cout << "Starting Cevix Clock Server...\n";

        server.start();
    }
    catch (const std::exception& error) {
        std::cerr << "Server error: "
                  << error.what() << '\n';

        return 1;
    }

    return 0;
}