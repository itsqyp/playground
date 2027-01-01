
#include "network/clock_server.hpp"

#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <chrono>
#include <csignal>
#include <functional>
#include <mutex>

namespace cevix
{

    namespace
    {

        using boost::asio::ip::tcp;

        class ClientSession
            : public std::enable_shared_from_this<ClientSession>
        {

        public:
            ClientSession(
                tcp::socket socket,
                ClockEngine &clock,
                std::function<void(const std::string &)> recordClient)
                : socket_(std::move(socket)),
                  clock_(clock),
                  recordClient_(std::move(recordClient))
            {
            }

            void start()
            {
                readRequest();
            }

        private:
            void readRequest()
            {
                auto self = shared_from_this();

                boost::asio::async_read_until(
                    socket_,
                    buffer_,
                    '\n',
                    [self](
                        const boost::system::error_code &error,
                        std::size_t /* bytesTransferred */
                    )
                    {
                        if (error)
                        {
                            self->handleError("reading request", error);
                            self->closeSocket();
                            return;
                        }

                        std::istream input(&self->buffer_);

                        std::string request;
                        std::getline(input, request);

                        constexpr const char *prefix = "GET_TIME|";

                        if (request.rfind(prefix, 0) != 0)
                        {
                            self->writeResponse(
                                "ERROR: Expected GET_TIME|client-id\n");
                            return;
                        }

                        const std::string clientId =
                            request.substr(
                                std::char_traits<char>::length(prefix));

                        if (clientId.empty() || clientId.size() > 128)
                        {
                            self->writeResponse(
                                "ERROR: Invalid client ID\n");
                            return;
                        }

                        // Record this client in HyperLogLog.
                        self->recordClient_(clientId);

                        const auto snapshot = self->clock_.read();

                        std::ostringstream response;

                        response << "UTC="
                                 << snapshot.utcTime
                                 << ";ELAPSED_MS="
                                 << self->clock_.elapsed()
                                 << '\n';

                        self->writeResponse(response.str());
                    });
            }

            void writeResponse(const std::string &message)
            {
                auto self = shared_from_this();

                response_ = std::make_shared<std::string>(message);

                boost::asio::async_write(
                    socket_,
                    boost::asio::buffer(*response_),
                    [self](
                        const boost::system::error_code &error,
                        std::size_t /* bytesTransferred */
                    )
                    {
                        if (error)
                        {
                            self->handleError("writing response", error);
                            self->closeSocket();
                            return;
                        }

                        self->closeSocket();
                    });
            }

            void handleError(
                const char *operation,
                const boost::system::error_code &error)
            {
                if (error == boost::asio::error::eof)
                {
                    std::cout << "Client disconnected during "
                              << operation << ".\n";
                }
                else if (error == boost::asio::error::connection_reset)
                {
                    std::cout << "Client connection was reset during "
                              << operation << ".\n";
                }
                else if (error == boost::asio::error::broken_pipe)
                {
                    std::cout << "Client closed the connection during "
                              << operation << ".\n";
                }
                else if (error == boost::asio::error::operation_aborted)
                {
                    // Expected when an asynchronous operation is cancelled.
                }
                else
                {
                    std::cerr << "Client error during "
                              << operation << ": "
                              << error.message() << '\n';
                }
            }

            void closeSocket()
            {
                boost::system::error_code ignored;

                socket_.shutdown(
                    tcp::socket::shutdown_both,
                    ignored);

                socket_.close(ignored);
            }

            tcp::socket socket_;
            ClockEngine &clock_;

            std::function<void(const std::string &)> recordClient_;

            boost::asio::streambuf buffer_;
            std::shared_ptr<std::string> response_;
        };

    } // anonymous namespace

    ClockServer::ClockServer(
        ClockEngine &clock,
        unsigned short port)
        : clock_(clock),
          port_(port),
          acceptor_(ioContext_),
          retryTimer_(ioContext_),
          signals_(ioContext_)
    {
    }

    void ClockServer::recordClient(const std::string &clientId)
    {
        std::lock_guard<std::mutex> lock(clientMutex_);

        clients_.add(clientId);

        std::cout << "Client ID: " << clientId << '\n';
        std::cout << "Estimated unique clients: "
                  << clients_.estimate() << '\n';
    }

    double ClockServer::estimatedUniqueClients() const
    {
        std::lock_guard<std::mutex> lock(clientMutex_);
        return clients_.estimate();
    }

    void ClockServer::start()
    {
        const tcp::endpoint endpoint(
            tcp::v4(),
            port_);

        acceptor_.open(endpoint.protocol());

        acceptor_.set_option(
            tcp::acceptor::reuse_address(true));

        acceptor_.bind(endpoint);
        acceptor_.listen();

        std::cout << "Cevix TCP server listening on port "
                  << port_ << '\n';

        signals_.add(SIGINT);
        signals_.add(SIGTERM);

        signals_.async_wait(
            [this](
                const boost::system::error_code &error,
                int signal)
            {
                if (error)
                {
                    return;
                }

                std::cout << "\nReceived shutdown signal "
                          << signal << ".\n";

                stop();
            });

        acceptNext();

        ioContext_.run();

        std::cout << "Cevix server has shut down gracefully.\n";
    }

    void ClockServer::stop()
    {
        boost::asio::post(
            ioContext_,
            [this]()
            {
                std::cout << "Stopping server...\n";

                boost::system::error_code ignored;

                acceptor_.close(ignored);

                retryTimer_.cancel();

                signals_.cancel();
            });
    }

    void ClockServer::acceptNext()
    {
        auto socket = std::make_shared<tcp::socket>(ioContext_);

        acceptor_.async_accept(
            *socket,
            [this, socket](
                const boost::system::error_code &error)
            {
                if (!error)
                {
                    boost::system::error_code endpointError;

                    const auto endpoint =
                        socket->remote_endpoint(endpointError);

                    if (!endpointError)
                    {
                        std::cout << "Client connected: "
                                  << endpoint << '\n';
                    }

                    std::make_shared<ClientSession>(
                        std::move(*socket),
                        clock_,
                        [this](const std::string &clientId)
                        {
                            recordClient(clientId);
                        })
                        ->start();

                    acceptNext();
                    return;
                }

                if (error == boost::asio::error::operation_aborted ||
                    !acceptor_.is_open())
                {
                    return;
                }

                std::cerr << "Accept error: "
                          << error.message()
                          << ". Retrying in 1 second...\n";

                retryTimer_.expires_after(
                    std::chrono::seconds(1));

                retryTimer_.async_wait(
                    [this](
                        const boost::system::error_code &timerError)
                    {
                        if (!timerError && acceptor_.is_open())
                        {
                            acceptNext();
                        }
                    });
            });
    }

} // namespace cevix
