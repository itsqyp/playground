#ifndef CEVIX_REMOTE_CLOCK_NODE_HPP
#define CEVIX_REMOTE_CLOCK_NODE_HPP

#include "replication/replication_peer.hpp"

#include <boost/asio.hpp>

#include <string>

namespace cevix
{

    class RemoteClockNode : public ReplicationPeer
    {
    public:
        RemoteClockNode(
            std::string id,
            std::string host,
            unsigned short port);

        const std::string &id() const override;

        bool write(const ClockRecord &record) override;

        NodeReadResult readWithStatus() const override;

    private:
        std::string id_;
        std::string host_;
        unsigned short port_;
    };

} // namespace cevix

#endif