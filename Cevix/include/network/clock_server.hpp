#ifndef CEVIX_CLOCK_SERVER_HPP
#define CEVIX_CLOCK_SERVER_HPP

#include "clock/clock_engine.hpp"

#include <boost/asio.hpp>

namespace cevix {

class ClockServer {
public:
    explicit ClockServer(ClockEngine& clock);
    

    void start();
    void stop();

private:
    void acceptNext();

    ClockEngine& clock_;

    boost::asio::io_context ioContext_;
    boost::asio::ip::tcp::acceptor acceptor_;
};

} // namespace cevix

#endif