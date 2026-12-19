
#include "replication/network/replication_protocol.hpp"

#include <boost/asio.hpp>

#include <iostream>
#include <istream>
#include <stdexcept>
#include <string>

int main(int argc, char *argv[])
{
    if (argc < 4)
    {
        std::cerr
            << "Usage:\n"
            << "  replication_client <host> <port> READ\n"
            << "  replication_client <host> <port> WRITE "
            << "<version> <utc> <unix_ms> <elapsed_ms>\n";

        return 1;
    }

    const std::string host = argv[1];

    unsigned short port;

    try
    {
        const unsigned long parsedPort = std::stoul(argv[2]);

        if (parsedPort == 0 || parsedPort > 65535)
        {
            throw std::out_of_range("Invalid port");
        }

        port = static_cast<unsigned short>(parsedPort);
    }
    catch (const std::exception &error)
    {
        std::cerr << "Invalid port: " << error.what() << '\n';
        return 1;
    }

    cevix::ReplicationRequest request;

    const std::string operation = argv[3];

    if (operation == "READ")
    {
        if (argc != 4)
        {
            std::cerr << "READ does not accept additional arguments.\n";
            return 1;
        }

        request.type = cevix::ReplicationRequestType::Read;
    }
    else if (operation == "WRITE")
    {
        if (argc != 8)
        {
            std::cerr
                << "WRITE requires version, UTC, Unix milliseconds "
                << "and elapsed milliseconds.\n";

            return 1;
        }

        try
        {
            cevix::ClockRecord record;

            record.version = std::stoull(argv[4]);
            record.utcTime = argv[5];
            record.unixMilliseconds = std::stoll(argv[6]);
            record.elapsedMilliseconds = std::stoll(argv[7]);

            request.type = cevix::ReplicationRequestType::Write;
            request.record = record;
        }
        catch (const std::exception &error)
        {
            std::cerr << "Invalid record: " << error.what() << '\n';
            return 1;
        }
    }
    else
    {
        std::cerr << "Unknown operation: " << operation << '\n';
        return 1;
    }

    const std::string message = cevix::serializeRequest(request);

    if (message.empty())
    {
        std::cerr << "Could not serialize request.\n";
        return 1;
    }

    try
    {
        boost::asio::io_context ioContext;

        using Tcp = boost::asio::ip::tcp;

        Tcp::resolver resolver(ioContext);

        Tcp::socket socket(ioContext);

        const auto endpoints = resolver.resolve(host, std::to_string(port));

        boost::asio::connect(socket, endpoints);

        boost::asio::write(
            socket,
            boost::asio::buffer(message));

        boost::asio::streambuf responseBuffer;

        boost::asio::read_until(
            socket,
            responseBuffer,
            '\n');

        std::istream responseStream(&responseBuffer);

        std::string response;

        std::getline(responseStream, response);

        if (!response.empty() && response.back() == '\r')
        {
            response.pop_back();
        }

        std::cout << "Server response: " << response << '\n';

        boost::system::error_code ignored;

        socket.shutdown(Tcp::socket::shutdown_both, ignored);
        socket.close(ignored);
    }
    catch (const boost::system::system_error &error)
    {
        std::cerr << "Network error: " << error.what() << '\n';
        return 1;
    }
    catch (const std::exception &error)
    {
        std::cerr << "Client error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
