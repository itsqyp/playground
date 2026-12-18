
#ifndef CEVIX_CLOCK_SERVER_HPP
#define CEVIX_CLOCK_SERVER_HPP

#include "clock/clock_engine.hpp"

#include <boost/asio.hpp>

namespace cevix {

class ClockServer {
public:
    explicit ClockServer(
        ClockEngine& clock,
        unsigned short port = 8080
    );

    void start();
    void stop();

private:
    void acceptNext();

    ClockEngine& clock_;
    unsigned short port_;

    boost::asio::io_context ioContext_;
    boost::asio::ip::tcp::acceptor acceptor_;
    boost::asio::steady_timer retryTimer_;
    boost::asio::signal_set signals_;
};

} // namespace cevix

#endif
