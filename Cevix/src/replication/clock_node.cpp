#include "replication/clock_node.hpp"

#include <utility>

namespace cevix
{

    ClockNode::ClockNode(std::string id)
        : id_(std::move(id))
    {
    }

    const std::string &ClockNode::id() const
    {
        return id_;
    }

    bool ClockNode::write(const ClockRecord &record)
    {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!available_)
        {
            return false;
        }

        // Reject records older than the current record.
        if (record_ && record.version <= record_->version)
        {
            return false;
        }

        record_ = record;

        return true;
    }

    std::optional<ClockRecord> ClockNode::read() const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!available_)
        {
            return std::nullopt;
        }

        return record_;
    }

    void ClockNode::setAvailable(bool available)
    {
        std::lock_guard<std::mutex> lock(mutex_);

        available_ = available;
    }

    bool ClockNode::isAvailable() const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        return available_;
    }

    NodeReadResult ClockNode::readWithStatus() const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!available_)
        {
            return {false, std::nullopt};
        }

        return {true, record_};
    }

} // namespace cevix