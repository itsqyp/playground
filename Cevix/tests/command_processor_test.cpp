#include "storage/command_processor.hpp"
#include "storage/state_store.hpp"

#include <cassert>
#include <iostream>

int main()
{
    cevix::StateStore store;
    cevix::CommandProcessor processor(store);

    // SET
    assert(processor.execute("SET clock:status running") == "OK");

    std::cout << "SET test passed.\n";

    // GET
    assert(processor.execute("GET clock:status") == "running");

    std::cout << "GET test passed.\n";

    // UPDATE
    assert(processor.execute("SET clock:status stopped") == "OK");
    assert(processor.execute("GET clock:status") == "stopped");

    std::cout << "UPDATE test passed.\n";

    // EXISTS
    assert(processor.execute("EXISTS clock:status") == "1");
    assert(processor.execute("EXISTS clock:missing") == "0");

    std::cout << "EXISTS test passed.\n";

    // DEL
    assert(processor.execute("DEL clock:status") == "1");
    assert(processor.execute("DEL clock:status") == "0");
    assert(processor.execute("SET ttlkey value EX 10") == "OK");
    assert(processor.execute("TTL ttlkey") == "10" ||
           processor.execute("TTL ttlkey") == "9");

    assert(processor.execute("SET permanent value") == "OK");
    assert(processor.execute("TTL permanent") == "-1");

    assert(processor.execute("TTL missing") == "-2");
    assert(processor.execute("TTL") == "ERROR: Usage: TTL key");

    std::cout << "DEL test passed.\n";

    // Missing key
    assert(processor.execute("GET clock:missing") == "(nil)");

    std::cout << "MISSING KEY test passed.\n";

    // Invalid commands
    assert(processor.execute("") == "ERROR: Empty command");
    assert(processor.execute("UNKNOWN key") == "ERROR: Unknown command");
    assert(processor.execute("SET key") == "ERROR: Usage: SET key value");
    assert(processor.execute("GET") == "ERROR: Usage: GET key");

    std::cout << "ERROR HANDLING test passed.\n";

    std::cout << "\nAll CommandProcessor tests passed.\n";

    return 0;
}