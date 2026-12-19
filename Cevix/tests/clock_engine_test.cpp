
#include "clock/clock_engine.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>

namespace
{

    void check(bool condition, const char *message)
    {
        if (!condition)
        {
            std::cerr << "[FAIL] " << message << '\n';
            std::exit(EXIT_FAILURE);
        }

        std::cout << "[PASS] " << message << '\n';
    }

    void testInitialState()
    {
        cevix::ClockEngine clock;

        check(!clock.isRunning(),
              "Clock initially stopped");

        check(clock.elapsed() == 0,
              "Initial elapsed time is zero");
    }

    void testStartAndStop()
    {
        cevix::ClockEngine clock;

        clock.start();

        check(clock.isRunning(),
              "Clock starts successfully");

        std::this_thread::sleep_for(
            std::chrono::milliseconds(150));

        const auto elapsed = clock.elapsed();

        check(elapsed >= 100,
              "Elapsed time increases while running");

        clock.stop();

        check(!clock.isRunning(),
              "Clock stops successfully");
    }

    void testIdempotentStart()
    {
        cevix::ClockEngine clock;

        clock.start();

        std::this_thread::sleep_for(
            std::chrono::milliseconds(150));

        const auto firstElapsed = clock.elapsed();

        clock.start();

        std::this_thread::sleep_for(
            std::chrono::milliseconds(150));

        const auto secondElapsed = clock.elapsed();

        check(secondElapsed >= firstElapsed + 100,
              "Starting an already running clock does not reset it");

        clock.stop();
    }

    void testStoppedClockDoesNotAdvance()
    {
        cevix::ClockEngine clock;

        clock.start();

        std::this_thread::sleep_for(
            std::chrono::milliseconds(150));

        clock.stop();

        const auto stoppedElapsed = clock.elapsed();

        std::this_thread::sleep_for(
            std::chrono::milliseconds(150));

        check(clock.elapsed() == stoppedElapsed,
              "Elapsed time remains unchanged while stopped");
    }

    void testRestart()
    {
        cevix::ClockEngine clock;

        clock.start();

        std::this_thread::sleep_for(
            std::chrono::milliseconds(150));

        clock.stop();

        const auto firstPeriod = clock.elapsed();

        clock.start();

        std::this_thread::sleep_for(
            std::chrono::milliseconds(150));

        clock.stop();

        const auto totalElapsed = clock.elapsed();

        check(totalElapsed >= firstPeriod + 100,
              "Restart accumulates elapsed time");

        check(!clock.isRunning(),
              "Clock stops after restart");
    }

} // namespace

int main()
{
    std::cout << "CEVIX CLOCK LIFECYCLE TESTS\n\n";

    testInitialState();
    testStartAndStop();
    testIdempotentStart();
    testStoppedClockDoesNotAdvance();
    testRestart();

    std::cout << "\nAll lifecycle tests passed.\n";

    return EXIT_SUCCESS;
}
