
#include "replication/replication_cluster.hpp"
#include "replication/clock_node.hpp"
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

    // Test node availability.
    node3->setAvailable(false);

    assert(!node3->isAvailable());
    assert(node1->isAvailable());
    assert(node2->isAvailable());

    // Restore all nodes.
    node3->setAvailable(true);

    // Configure quorum: N = 3, R = 2, W = 2.
    const cevix::QuorumConfig config{
        3,
        2,
        2};

    assert(cluster.configureQuorum(config));

    // ---------------------------------
    // QUORUM WRITE TESTS
    // ---------------------------------

    // First clock record.
    const cevix::ClockRecord record{
        1,
        "2026-12-19T10:00:00Z",
        1797674400000,
        1000};

    // All three nodes should receive version 1.
    assert(cluster.quorumWrite(record) == 3);

    assert(node1->read()->version == 1);
    assert(node2->read()->version == 1);
    assert(node3->read()->version == 1);

    // Make node 3 unavailable.
    node3->setAvailable(false);

    // Second clock record.
    const cevix::ClockRecord secondRecord{
        2,
        "2026-12-19T10:00:01Z",
        1797674401000,
        2000};

    // Two successful writes satisfy W = 2.
    assert(cluster.quorumWrite(secondRecord) == 2);

    assert(node1->read()->version == 2);
    assert(node2->read()->version == 2);

    // Node 3 still has version 1.
    node3->setAvailable(true);

    assert(node3->read()->version == 1);

    // ---------------------------------
    // QUORUM READ TESTS
    // ---------------------------------

    // Test 1: Read from all three available nodes.
    auto readResult = cluster.quorumRead();

    assert(readResult.quorumReached);
    assert(readResult.responses == 3);
    assert(readResult.record.has_value());

    // The newest record should be version 2.
    assert(readResult.record->version == 2);

    // Read repair should update node 3 from version 1 to version 2.
    assert(node3->read().has_value());
    assert(node3->read()->version == 2);

    // Test 2: Read with one unavailable node.
    node3->setAvailable(false);

    readResult = cluster.quorumRead();

    assert(readResult.quorumReached);
    assert(readResult.responses == 2);
    assert(readResult.record.has_value());
    assert(readResult.record->version == 2);

    // Test 3: Read with fewer than two available nodes.
    node2->setAvailable(false);

    readResult = cluster.quorumRead();

    assert(!readResult.quorumReached);
    assert(readResult.responses == 1);
    assert(!readResult.record.has_value());

    // Restore nodes.
    node2->setAvailable(true);
    node3->setAvailable(true);

    // Test 4 and 5: Quorum read when available nodes have no records.
    cevix::ReplicationCluster emptyCluster;

    auto emptyNode1 =
        std::make_shared<cevix::ClockNode>("empty-node-1");

    auto emptyNode2 =
        std::make_shared<cevix::ClockNode>("empty-node-2");

    auto emptyNode3 =
        std::make_shared<cevix::ClockNode>("empty-node-3");

    assert(emptyCluster.addNode(emptyNode1));
    assert(emptyCluster.addNode(emptyNode2));
    assert(emptyCluster.addNode(emptyNode3));

    assert(emptyCluster.configureQuorum(config));

    // Two available nodes respond without records.
    emptyNode3->setAvailable(false);

    const auto emptyReadResult = emptyCluster.quorumRead();

    assert(emptyReadResult.quorumReached);
    assert(emptyReadResult.responses == 2);
    assert(!emptyReadResult.record.has_value());

    // Test 5: All three empty nodes can respond successfully.
    emptyNode3->setAvailable(true);

    const auto allEmptyReadResult = emptyCluster.quorumRead();

    assert(allEmptyReadResult.quorumReached);
    assert(allEmptyReadResult.responses == 3);
    assert(!allEmptyReadResult.record.has_value());

    std::cout << "Replication cluster tests passed.\n";

    return 0;
}
