
#include "replication/network/replication_node_server.hpp"

#include "replication/network/replication_protocol.hpp"

#include <iostream>
#include <istream>
#include <string>
#include <utility>

namespace cevix
{

    namespace
    {
        class ReplicationSession
            : public std::enable_shared_from_this<ReplicationSession>
        {
        public:
            ReplicationSession(
                boost::asio::ip::tcp::socket socket,
                ClockNode &node)
                : socket_(std::move(socket)),
                  node_(node)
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
                    requestBuffer_,
                    '\n',
                    [this, self](const boost::system::error_code &error,
                                 std::size_t)
                    {
                        if (error)
                        {
                            closeSocket();
                            return;
                        }

                        std::istream input(&requestBuffer_);

                        std::string message;
                        std::getline(input, message);

                        // Remove a possible carriage return.
                        if (!message.empty() && message.back() == '\r')
                        {
                            message.pop_back();
                        }

                        handleRequest(message);
                    });
            }

            void handleRequest(const std::string &message)
            {
                ReplicationRequest request;
                std::string error;

                if (!parseRequest(message, request, error))
                {
                    sendResponse({ReplicationResponseType::Error,
                                  std::nullopt,
                                  error});

                    return;
                }

                if (request.type == ReplicationRequestType::Read)
                {
                    handleRead();
                    return;
                }

                handleWrite(request);
            }

            void handleRead()
            {
                const NodeReadResult result = node_.readWithStatus();

                if (!result.responded)
                {
                    sendResponse({ReplicationResponseType::Error,
                                  std::nullopt,
                                  "UNAVAILABLE"});

                    return;
                }

                if (!result.record)
                {
                    sendResponse({ReplicationResponseType::Empty,
                                  std::nullopt,
                                  ""});

                    return;
                }

                sendResponse({ReplicationResponseType::Record,
                              result.record,
                              ""});
            }

            void handleWrite(const ReplicationRequest &request)
            {
                if (!request.record)
                {
                    sendResponse({ReplicationResponseType::Error,
                                  std::nullopt,
                                  "Missing record"});

                    return;
                }

                if (!node_.isAvailable())
                {
                    sendResponse({ReplicationResponseType::Error,
                                  std::nullopt,
                                  "UNAVAILABLE"});

                    return;
                }

                if (!node_.write(*request.record))
                {
                    sendResponse({ReplicationResponseType::Error,
                                  std::nullopt,
                                  "REJECTED"});

                    return;
                }

                sendResponse({ReplicationResponseType::Written,
                              std::nullopt,
                              ""});
            }

            void sendResponse(const ReplicationResponse &response)
            {
                response_ = serializeResponse(response);

                auto self = shared_from_this();

                boost::asio::async_write(
                    socket_,
                    boost::asio::buffer(response_),
                    [this, self](const boost::system::error_code &error,
                                 std::size_t)
                    {
                        if (error)
                        {
                            std::cerr
                                << "Replication response failed: "
                                << error.message()
                                << '\n';
                        }

                        closeSocket();
                    });
            }

            void closeSocket()
            {
                boost::system::error_code ignored;

                socket_.shutdown(
                    boost::asio::ip::tcp::socket::shutdown_both,
                    ignored);

                socket_.close(ignored);
            }

            boost::asio::ip::tcp::socket socket_;

            ClockNode &node_;

            boost::asio::streambuf requestBuffer_;

            std::string response_;
        };
    }

    ReplicationNodeServer::ReplicationNodeServer(
        ClockNode &node,
        unsigned short port)
        : node_(node),
          port_(port),
          acceptor_(ioContext_)
    {
        const Tcp::endpoint endpoint(Tcp::v4(), port_);

        acceptor_.open(endpoint.protocol());

        acceptor_.set_option(
            Tcp::acceptor::reuse_address(true));

        acceptor_.bind(endpoint);

        acceptor_.listen();
    }

    void ReplicationNodeServer::start()
    {
        if (started_)
        {
            return;
        }

        started_ = true;

        std::cout
            << "Replication node listening on port "
            << port_
            << '\n';

        acceptNext();
    }

    void ReplicationNodeServer::acceptNext()
    {
        acceptor_.async_accept(
            [this](const boost::system::error_code &error,
                   Tcp::socket socket)
            {
                if (!error)
                {
                    std::cout << "Replication client connected.\n";

                    std::make_shared<ReplicationSession>(
                        std::move(socket),
                        node_)
                        ->start();
                }
                else if (error != boost::asio::error::operation_aborted)
                {
                    std::cerr
                        << "Replication accept failed: "
                        << error.message()
                        << '\n';
                }

                if (acceptor_.is_open())
                {
                    acceptNext();
                }
            });
    }

    void ReplicationNodeServer::stop()
    {
        boost::asio::post(
            ioContext_,
            [this]()
            {
                boost::system::error_code ignored;

                acceptor_.close(ignored);
                ioContext_.stop();

                std::cout << "Replication node stopped.\n";
            });
    }

    void ReplicationNodeServer::run()
    {
        ioContext_.run();
    }

} // namespace cevix
