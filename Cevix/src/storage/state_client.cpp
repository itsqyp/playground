#include "storage/state_client.hpp"

#include <iostream>
#include <stdexcept>

namespace cevix
{
    StateClient::StateClient(
        const std::string &host,
        const std::string &port)
        : socket_(ioContext_),
          host_(host),
          port_(port)
    {
    }

    void StateClient::connect()
    {
        if (socket_.is_open())
        {
            return;
        }

        try
        {
            boost::asio::ip::tcp::resolver resolver(ioContext_);
            auto endpoints = resolver.resolve(host_, port_);

            boost::asio::connect(socket_, endpoints);
        }
        catch (const boost::system::system_error &error)
        {
            disconnect();

            throw std::runtime_error(
                "Failed to connect to Cevix State Server: " +
                std::string(error.what()));
        }
    }

    void StateClient::disconnect()
    {
        boost::system::error_code error;

        if (socket_.is_open())
        {
            socket_.shutdown(
                boost::asio::ip::tcp::socket::shutdown_both,
                error);

            socket_.close(error);
        }

        responseBuffer_.consume(responseBuffer_.size());
    }

    bool StateClient::isConnected() const
    {
        return socket_.is_open();
    }

    std::string StateClient::execute(const std::string &command)
    {
        if (!socket_.is_open())
        {
            throw std::runtime_error("StateClient is not connected");
        }

        try
        {
            const std::string request = command + "\n";

            boost::asio::write(
                socket_,
                boost::asio::buffer(request));

            boost::asio::read_until(
                socket_,
                responseBuffer_,
                '\n');

            std::istream responseStream(&responseBuffer_);

            std::string response;
            std::getline(responseStream, response);

            return response;
        }
        catch (const boost::system::system_error &error)
        {
            disconnect();

            throw std::runtime_error(
                "StateClient request failed: " +
                std::string(error.what()));
        }
    }

    void StateClient::set(
        const std::string &key,
        const std::string &value)
    {
        execute("SET " + key + " " + value);
    }

    std::optional<std::string> StateClient::get(
        const std::string &key)
    {
        std::string response = execute("GET " + key);

        if (response == "(nil)")
        {
            return std::nullopt;
        }

        return response;
    }

    bool StateClient::remove(const std::string &key)
    {
        return execute("DEL " + key) == "1";
    }

    bool StateClient::exists(const std::string &key)
    {
        return execute("EXISTS " + key) == "1";
    }
}