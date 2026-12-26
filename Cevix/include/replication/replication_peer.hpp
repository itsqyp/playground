
#ifndef CEVIX_REPLICATION_PEER_HPP
#define CEVIX_REPLICATION_PEER_HPP

#include "replication/clock_record.hpp"

#include <string>
#include <optional>
namespace cevix
{

    struct NodeReadResult
    {
        bool responded;

        std::optional<ClockRecord> record;
    };

    class ReplicationPeer
    {
    public:
        virtual ~ReplicationPeer() = default;

        virtual const std::string &id() const = 0;

        virtual bool write(const ClockRecord &record) = 0;

        virtual NodeReadResult readWithStatus() const = 0;
    };

} // namespace cevix

#endif
