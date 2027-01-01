#include "storage/state_server.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <csignal>
namespace cevix
{
    using boost::asio::ip::tcp;

    class StateClientSession
        : public std::enable_shared_from_this<StateClientSession>
    {
    public:
        StateClientSession(
            tcp::socket socket,
            CommandProcessor &processor)
            : socket_(std::move(socket)),
              processor_(processor)
        {
        }

        void start()
        {
            readCommand();
        }

    private:
        tcp::socket socket_;
        CommandProcessor &processor_;
        boost::asio::streambuf buffer_;

        void readCommand()
        {
            auto self = shared_from_this();

            boost::asio::async_read_until(
                socket_,
                buffer_,
                '\n',
                [this, self](const boost::system::error_code &error,
                             std::size_t)
                {
                    if (error)
                    {
                        if (error != boost::asio::error::eof &&
                            error != boost::asio::error::operation_aborted)
                        {
                            std::cerr
                                << "Client read error: "
                                << error.message() << '\n';
                        }

                        return;
                    }

                    std::istream input(&buffer_);
                    std::string command;

                    std::getline(input, command);

                    // Handle Windows CRLF line endings.
                    if (!command.empty() && command.back() == '\r')
                    {
                        command.pop_back();
                    }

                    std::string response = processor_.execute(command);
                    response += '\n';

                    writeResponse(std::move(response));
                });
        }

        void writeResponse(std::string response)
        {
            auto self = shared_from_this();

            auto message =
                std::make_shared<std::string>(std::move(response));

            boost::asio::async_write(
                socket_,
                boost::asio::buffer(*message),
                [this, self, message](
                    const boost::system::error_code &error,
                    std::size_t)
                {
                    if (error)
                    {
                        if (error != boost::asio::error::operation_aborted)
                        {
                            std::cerr
                                << "Client write error: "
                                << error.message() << '\n';
                        }

                        return;
                    }

                    readCommand();
                });
        }
    };

    StateServer::StateServer(
        unsigned short port,
        std::size_t shardCount)
        : store_(shardCount),
          processor_(store_),
          acceptor_(
              ioContext_,
              tcp::endpoint(tcp::v4(), port)),
          signals_(ioContext_)
    {
    }

    void StateServer::start()
    {
        signals_.add(SIGINT);
        signals_.add(SIGTERM);

        signals_.async_wait(
            [this](const boost::system::error_code &error, int)
            {
                if (!error)
                {
                    stop();
                }
            });

        acceptNext();

        std::cout << "Cevix State Server listening on port "
                  << acceptor_.local_endpoint().port()
                  << '\n';
    }

    void StateServer::run()
    {
        ioContext_.run();
    }

    void StateServer::stop()
    {
        boost::system::error_code error;

        acceptor_.close(error);

        ioContext_.stop();

        std::cout << "Cevix State Server stopped.\n";
    }

    void StateServer::acceptNext()
    {
        acceptor_.async_accept(
            [this](const boost::system::error_code &error,
                   tcp::socket socket)
            {
                if (!error)
                {
                    std::cout << "State client connected: "
                              << socket.remote_endpoint()
                              << '\n';

                    std::make_shared<StateClientSession>(
                        std::move(socket),
                        processor_)
                        ->start();
                }
                else if (error != boost::asio::error::operation_aborted)
                {
                    std::cerr << "Accept error: "
                              << error.message() << '\n';
                }

                if (acceptor_.is_open())
                {
                    acceptNext();
                }
            });
    }
}