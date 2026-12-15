#include "network/clock_server.hpp"

namespace cevix {

ClockServer::ClockServer(ClockEngine& clock)
    : clock_(clock),
      acceptor_(ioContext_) {
}

void ClockServer::start() {
}

void ClockServer::stop() {
}

void ClockServer::acceptNext() {
}

} // namespace cevix