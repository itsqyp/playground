
#include "storage/state_store.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>

int main()
{
    cevix::StateStore store;

    // Background cleanup should remove expired keys.
    store.set("temporary", "value", std::chrono::seconds(1));
    store.set("permanent", "value");

    assert(store.get("temporary") == "value");

    std::this_thread::sleep_for(std::chrono::milliseconds(2500));

    assert(!store.get("temporary").has_value());
    assert(store.get("permanent") == "value");

    // TTL command behavior at the storage level.
    store.set("session", "abc123", std::chrono::seconds(10));

    auto remaining = store.ttl("session");

    assert(remaining >= 0);
    assert(remaining <= 10);

    store.set("permanent2", "hello");

    assert(store.ttl("permanent2") == -1);
    assert(store.ttl("missing") == -2);

    std::cout << "All background expiration tests passed.\n";

    return 0;
}
