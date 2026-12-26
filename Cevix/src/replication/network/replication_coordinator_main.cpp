
#include "replication/replication_cluster.hpp"
#include "replication/network/remote_clock_node.hpp"

#include <chrono>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>

int main()
{
    using namespace cevix;

    // Create the replication coordinator.
    ReplicationCluster cluster;

    // Register three remote nodes.
    auto node1 = std::make_shared<RemoteClockNode>(
        "node-1", "127.0.0.1", 9001);

    auto node2 = std::make_shared<RemoteClockNode>(
        "node-2", "127.0.0.1", 9002);

    auto node3 = std::make_shared<RemoteClockNode>(
        "node-3", "127.0.0.1", 9003);

    if (!cluster.addNode(node1) ||
        !cluster.addNode(node2) ||
        !cluster.addNode(node3))
    {
        std::cerr << "Failed to register replication nodes.\n";
        return 1;
    }

    std::cout << "Registered " << cluster.size()
              << " remote nodes.\n";

    // Configure quorum: N=3, R=2, W=2.
    const QuorumConfig config{
        3,
        2,
        2};

    if (!cluster.configureQuorum(config))
    {
        std::cerr << "Failed to configure quorum.\n";
        return 1;
    }

    std::cout << "Quorum configured: N=3, R=2, W=2.\n";

    // Generate a clock record.
    const auto now = std::chrono::system_clock::now();

    const auto unixMilliseconds =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch())
            .count();

    const std::time_t timeValue =
        std::chrono::system_clock::to_time_t(now);

    std::tm utcTime{};

    gmtime_s(&utcTime, &timeValue);

    std::ostringstream timestamp;

    timestamp << std::put_time(
        &utcTime,
        "%Y-%m-%dT%H:%M:%S");

    ClockRecord record{
        static_cast<std::uint64_t>(unixMilliseconds),
        timestamp.str(),
        unixMilliseconds,
        0};

    // Perform a quorum write.
    std::cout << "\nWriting clock record...\n";

    const std::size_t successfulWrites =
        cluster.quorumWrite(record);

    std::cout << "Successful writes: "
              << successfulWrites << "/3\n";

    if (successfulWrites < config.writeQuorum)
    {
        std::cerr << "Write quorum was not reached.\n";
        return 1;
    }

    std::cout << "Write quorum reached.\n";

    // Perform a quorum read.
    std::cout << "\nReading clock record...\n";

    const QuorumReadResult result = cluster.quorumRead();

    if (!result.quorumReached)
    {
        std::cerr << "Read quorum was not reached.\n";
        return 1;
    }

    std::cout << "Successful responses: "
              << result.responses << "/3\n";

    if (!result.record)
    {
        std::cout << "No clock record exists.\n";
        return 0;
    }

    std::cout << "\nLatest replicated record:\n";
    std::cout << "Version: "
              << result.record->version << '\n';

    std::cout << "UTC: "
              << result.record->utcTime << '\n';

    std::cout << "Unix milliseconds: "
              << result.record->unixMilliseconds << '\n';

    std::cout << "Elapsed milliseconds: "
              << result.record->elapsedMilliseconds << '\n';

    std::cout << "\nReplication coordinator completed successfully.\n";

    return 0;
}
