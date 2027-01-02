#include "storage/state_store.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

int main()
{
    cevix::StateStore store;

    // Key without TTL.
    store.set("permanent", "hello");

    assert(store.get("permanent") == "hello");

    // Key with TTL.
    store.set("temporary", "short-lived", std::chrono::seconds(1));

    assert(store.get("temporary") == "short-lived");

    std::this_thread::sleep_for(std::chrono::milliseconds(1200));

    assert(!store.get("temporary").has_value());
    assert(!store.exists("temporary"));

    // Expiration should not affect permanent keys.
    assert(store.get("permanent") == "hello");

    // Replacing a TTL key without TTL makes it permanent.
    store.set("replace", "temporary", std::chrono::seconds(1));
    store.set("replace", "permanent");

    std::this_thread::sleep_for(std::chrono::milliseconds(1200));

    assert(store.get("replace") == "permanent");

    // Invalid TTL.
    bool threw = false;

    try
    {
        store.set("invalid", "value", std::chrono::seconds(0));
    }
    catch (const std::invalid_argument &)
    {
        threw = true;
    }

    assert(threw);

    std::cout << "All TTL tests passed.\n";

    return 0;
}