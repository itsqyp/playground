#ifndef CEVIX_CLOCK_NODE_HPP
#define CEVIX_CLOCK_NODE_HPP

#include "replication/clock_record.hpp"

#include <mutex>
#include <optional>
#include <string>

namespace cevix
{

    struct NodeReadResult
    {
        bool responded;

        std::optional<ClockRecord> record;
    };

    class ClockNode
    {
    public:
        explicit ClockNode(std::string id);

        const std::string &id() const;

        bool write(const ClockRecord &record);

        std::optional<ClockRecord> read() const;

        NodeReadResult readWithStatus() const;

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