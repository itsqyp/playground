
#ifndef CEVIX_CLOCK_NODE_HPP
#define CEVIX_CLOCK_NODE_HPP

#include "replication/clock_record.hpp"
#include "replication/replication_peer.hpp"

#include <mutex>
#include <optional>
#include <string>

namespace cevix
{

    class ClockNode : public ReplicationPeer
    {
    public:
        explicit ClockNode(std::string id);

        const std::string &id() const override;

        bool write(const ClockRecord &record) override;

        std::optional<ClockRecord> read() const;

        NodeReadResult readWithStatus() const override;

        void setAvailable(bool available);

        bool isAvailable() const;

    private:
        std::string id_;

        mutable std::mutex mutex_;

        bool available_ = true;

        std::optional<ClockRecord> record_;
    };

} // namespace cevix

#endif
