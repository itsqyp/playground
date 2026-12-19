
#include "replication/replication_cluster.hpp"

#include <cassert>
#include <iostream>
#include <memory>

int main()
{
    cevix::ReplicationCluster cluster;

    // Create three independent nodes.
    auto node1 = std::make_shared<cevix::ClockNode>("node-1");
    auto node2 = std::make_shared<cevix::ClockNode>("node-2");
    auto node3 = std::make_shared<cevix::ClockNode>("node-3");

    // Register the nodes.
    assert(cluster.addNode(node1));
    assert(cluster.addNode(node2));
    assert(cluster.addNode(node3));

    // Verify cluster size.
    assert(cluster.size() == 3);

    // Duplicate node IDs should be rejected.
    auto duplicate = std::make_shared<cevix::ClockNode>("node-1");
    assert(!cluster.addNode(duplicate));

    // Retrieve a node.
    auto retrieved = cluster.getNode("node-2");

    assert(retrieved != nullptr);
    assert(retrieved->id() == "node-2");

    // Unknown node should return nullptr.
    assert(cluster.getNode("node-4") == nullptr);

    // Retrieve all nodes.
    const auto nodes = cluster.getNodes();

    assert(nodes.size() == 3);

    // Simulate a node becoming unavailable.
    node3->setAvailable(false);

    assert(!node3->isAvailable());
    assert(node1->isAvailable());
    assert(node2->isAvailable());

    // Restore all nodes before testing quorum writes.
    node3->setAvailable(true);

    // Configure quorum.
    const cevix::QuorumConfig config{
        3, // N
        2, // R
        2  // W
    };

    assert(cluster.configureQuorum(config));

    // Create a clock record.
    const cevix::ClockRecord record{
        1,
        "2026-12-19T10:00:00Z",
        1797674400000,
        1000};

    // All three nodes are initially available.
    assert(cluster.quorumWrite(record) == 3);

    // Verify that all nodes received version 1.
    assert(node1->read()->version == 1);
    assert(node2->read()->version == 1);
    assert(node3->read()->version == 1);

    // Make node 3 unavailable.
    node3->setAvailable(false);

    const cevix::ClockRecord secondRecord{
        2,
        "2026-12-19T10:00:01Z",
        1797674401000,
        2000};

    // Two successful writes still satisfy W = 2.
    assert(cluster.quorumWrite(secondRecord) == 2);

    assert(node1->read()->version == 2);
    assert(node2->read()->version == 2);

    // Node 3 retained its previous version.
    node3->setAvailable(true);

    assert(node3->read()->version == 1);

    std::cout << "Replication cluster tests passed.\n";

    return 0;
}
