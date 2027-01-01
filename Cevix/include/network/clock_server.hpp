#ifndef CEVIX_CLOCK_SERVER_HPP
#define CEVIX_CLOCK_SERVER_HPP

#include "clock/clock_engine.hpp"
#include "analytics/hyperloglog.hpp"

#include <boost/asio.hpp>

#include <cstddef>
#include <mutex>
#include <string>

namespace cevix
{

    class ClockServer
    {
    public:
        explicit ClockServer(
            ClockEngine &clock,
            unsigned short port = 8080);

        void start();
        void stop();

        double estimatedUniqueClients() const;

    private:
        void acceptNext();
        void recordClient(const std::string &clientId);

        ClockEngine &clock_;
        unsigned short port_;

        HyperLogLog clients_;
        mutable std::mutex clientMutex_;

        boost::asio::io_context ioContext_;
        boost::asio::ip::tcp::acceptor acceptor_;
        boost::asio::steady_timer retryTimer_;
        boost::asio::signal_set signals_;
    };

} // namespace cevix

#endif