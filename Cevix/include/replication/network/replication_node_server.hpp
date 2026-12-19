
#ifndef CEVIX_REPLICATION_NODE_SERVER_HPP
#define CEVIX_REPLICATION_NODE_SERVER_HPP

#include "replication/clock_node.hpp"

#include <boost/asio.hpp>

#include <memory>

namespace cevix
{

    class ReplicationNodeServer
    {
    public:
        ReplicationNodeServer(
            ClockNode &node,
            unsigned short port);

        void start();

        void stop();

        void run();

    private:
        using Tcp = boost::asio::ip::tcp;

        void acceptNext();

        ClockNode &node_;

        unsigned short port_;

        boost::asio::io_context ioContext_;

        Tcp::acceptor acceptor_;
        bool started_ = false;
    };

} // namespace cevix

#endif
