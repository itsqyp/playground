
#ifndef CEVIX_REPLICATION_CLUSTER_HPP
#define CEVIX_REPLICATION_CLUSTER_HPP

#include "replication/clock_node.hpp"
#include "replication/quorum_config.hpp"

#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <cstddef>
#include <optional>

namespace cevix
{

    struct QuorumReadResult
    {
        bool quorumReached;

        std::optional<ClockRecord> record;

        std::size_t responses;
    };

    class ReplicationCluster
    {
    public:
        bool addNode(std::shared_ptr<ClockNode> node);

        std::shared_ptr<ClockNode> getNode(
            const std::string &id) const;

        std::vector<std::shared_ptr<ClockNode>> getNodes() const;

        std::size_t size() const;
        bool configureQuorum(const QuorumConfig &config);

        QuorumConfig quorumConfig() const;
        std::size_t quorumWrite(const ClockRecord &record);
        QuorumReadResult quorumRead() const;

    private:
        mutable std::mutex mutex_;

        std::vector<std::shared_ptr<ClockNode>> nodes_;
        QuorumConfig quorumConfig_{0, 0, 0};
    };

} // namespace cevix

#endif
