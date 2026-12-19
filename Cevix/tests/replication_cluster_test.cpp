
#include "replication/replication_cluster.hpp"

#include <cassert>
#include <iostream>
#include <memory>

int main() {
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

    std::cout << "Replication cluster tests passed.\n";

    return 0;
}
