#include "storage/state_store.hpp"

#include <cassert>
#include <iostream>
#include <string>

int main()
{
    cevix::StateStore store;

    // Test SET and GET
    store.set("clock:status", "running");
    store.set("clock:timezone", "UTC");

    auto status = store.get("clock:status");

    assert(status.has_value());
    assert(status.value() == "running");

    std::cout << "SET and GET test passed.\n";

    // Test updating an existing key
    store.set("clock:status", "stopped");

    status = store.get("clock:status");

    assert(status.has_value());
    assert(status.value() == "stopped");

    std::cout << "UPDATE test passed.\n";

    // Test missing key
    auto missing = store.get("clock:missing");

    assert(!missing.has_value());

    std::cout << "MISSING KEY test passed.\n";

    // Test EXISTS
    assert(store.exists("clock:status"));
    assert(!store.exists("clock:missing"));

    std::cout << "EXISTS test passed.\n";

    // Test DELETE
    assert(store.remove("clock:timezone"));
    assert(!store.remove("clock:timezone"));

    assert(!store.exists("clock:timezone"));

    std::cout << "DELETE test passed.\n";

    // Test SIZE
    assert(store.size() == 1);

    std::cout << "SIZE test passed.\n";

    // Test CLEAR
    store.clear();

    assert(store.size() == 0);

    std::cout << "CLEAR test passed.\n";

    std::cout << "\nAll StateStore tests passed.\n";

    return 0;
}