#ifndef CEVIX_STATE_SERVER_HPP
#define CEVIX_STATE_SERVER_HPP

#include "storage/command_processor.hpp"
#include "storage/state_store.hpp"

#include <boost/asio.hpp>

#include <cstddef>

namespace cevix
{
    class StateServer
    {
    public:
        explicit StateServer(
            unsigned short port = 9100,
            std::size_t shardCount = 4);

        void start();
        void run();
        void stop();

    private:
        void acceptNext();

        StateStore store_;
        CommandProcessor processor_;

        boost::asio::io_context ioContext_;
        boost::asio::ip::tcp::acceptor acceptor_;
        boost::asio::signal_set signals_;
    };
}

#endif