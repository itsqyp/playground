#ifndef CEVIX_STATE_CLIENT_HPP
#define CEVIX_STATE_CLIENT_HPP

#include <boost/asio.hpp>

#include <optional>
#include <string>

namespace cevix
{
    class StateClient
    {
    public:
        explicit StateClient(
            const std::string &host = "127.0.0.1",
            const std::string &port = "9100");

        void connect();
        void disconnect();

        bool isConnected() const;

        void set(const std::string &key, const std::string &value);
        std::optional<std::string> get(const std::string &key);
        bool remove(const std::string &key);
        bool exists(const std::string &key);

    private:
        std::string execute(const std::string &command);

        boost::asio::io_context ioContext_;
        boost::asio::ip::tcp::socket socket_;
        boost::asio::streambuf responseBuffer_;

        std::string host_;
        std::string port_;
    };
}

#endif