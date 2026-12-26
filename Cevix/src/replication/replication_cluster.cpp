
#include "replication/replication_cluster.hpp"

#include <algorithm>
#include <utility>

namespace cevix
{

    bool ReplicationCluster::addNode(
        std::shared_ptr<ReplicationPeer> node)
    {
        if (!node)
        {
            return false;
        }

        std::lock_guard<std::mutex> lock(mutex_);

        const auto existing = std::find_if(
            nodes_.begin(),
            nodes_.end(),
            [&node](const std::shared_ptr<ReplicationPeer> &current)
            {
                return current->id() == node->id();
            });

        if (existing != nodes_.end())
        {
            return false;
        }

        nodes_.push_back(std::move(node));

        return true;
    }

    std::shared_ptr<ReplicationPeer> ReplicationCluster::getNode(
        const std::string &id) const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        const auto it = std::find_if(
            nodes_.begin(),
            nodes_.end(),
            [&id](const std::shared_ptr<ReplicationPeer> &node)
            {
                return node->id() == id;
            });

        if (it == nodes_.end())
        {
            return nullptr;
        }

        return *it;
    }

    std::vector<std::shared_ptr<ReplicationPeer>>
    ReplicationCluster::getNodes() const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        return nodes_;
    }

    std::size_t ReplicationCluster::size() const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        return nodes_.size();
    }

    bool ReplicationCluster::configureQuorum(
        const QuorumConfig &config)
    {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!config.isValid())
        {
            return false;
        }

        if (config.totalNodes != nodes_.size())
        {
            return false;
        }

        quorumConfig_ = config;

        return true;
    }

    QuorumConfig ReplicationCluster::quorumConfig() const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        return quorumConfig_;
    }

    std::size_t ReplicationCluster::quorumWrite(
        const ClockRecord &record)
    {
        std::vector<std::shared_ptr<ReplicationPeer>> nodes;
        QuorumConfig config;

        {
            std::lock_guard<std::mutex> lock(mutex_);

            nodes = nodes_;
            config = quorumConfig_;
        }

        if (!config.isValid() || config.totalNodes != nodes.size())
        {
            return 0;
        }

        std::size_t successfulWrites = 0;

        for (const auto &node : nodes)
        {
            if (node->write(record))
            {
                ++successfulWrites;
            }
        }

        return successfulWrites;
    }

    QuorumReadResult ReplicationCluster::quorumRead() const
    {
        std::vector<std::shared_ptr<ReplicationPeer>> nodes;
        QuorumConfig config;

        {
            std::lock_guard<std::mutex> lock(mutex_);

            nodes = nodes_;
            config = quorumConfig_;
        }

        if (!config.isValid() || config.totalNodes != nodes.size())
        {
            return {false, std::nullopt, 0};
        }

        std::size_t successfulResponses = 0;

        std::optional<ClockRecord> latestRecord;

        // Phase 1: Collect responses and find the newest record.
        for (const auto &node : nodes)
        {
            const NodeReadResult result = node->readWithStatus();

            if (!result.responded)
            {
                continue;
            }

            ++successfulResponses;

            if (!result.record)
            {
                continue;
            }

            if (!latestRecord ||
                result.record->version > latestRecord->version)
            {
                latestRecord = result.record;
            }
        }

        // Phase 2: Check whether the read quorum was reached.
        if (successfulResponses < config.readQuorum)
        {
            return {false, std::nullopt, successfulResponses};
        }

        // Phase 3: Repair stale replicas.
        if (latestRecord)
        {
            for (const auto &node : nodes)
            {
                const NodeReadResult result = node->readWithStatus();

                // Skip unavailable nodes.
                if (!result.responded)
                {
                    continue;
                }

                // Skip nodes that already have the latest version.
                if (result.record &&
                    result.record->version >= latestRecord->version)
                {
                    continue;
                }

                // Update empty or stale replicas.
                node->write(*latestRecord);
            }
        }

        return {true, latestRecord, successfulResponses};
    }

} // namespace cevix
