#include "replication/network/remote_clock_node.hpp"

#include "replication/network/replication_protocol.hpp"

#include <boost/asio.hpp>

#include <utility>

namespace cevix
{

    RemoteClockNode::RemoteClockNode(
        std::string id,
        std::string host,
        unsigned short port)
        : id_(std::move(id)),
          host_(std::move(host)),
          port_(port) {}

    const std::string &RemoteClockNode::id() const
    {
        return id_;
    }

    bool RemoteClockNode::write(const ClockRecord &record)
    {
        try
        {
            boost::asio::io_context ioContext;

            boost::asio::ip::tcp::resolver resolver(ioContext);
            boost::asio::ip::tcp::socket socket(ioContext);

            auto endpoints = resolver.resolve(host_, std::to_string(port_));

            boost::asio::connect(socket, endpoints);

            ReplicationRequest request{
                ReplicationRequestType::Write,
                record};

            std::string message = serializeRequest(request);

            if (message.empty())
            {
                return false;
            }

            boost::asio::write(
                socket,
                boost::asio::buffer(message));

            boost::asio::streambuf buffer;

            boost::asio::read_until(
                socket,
                buffer,
                '\n');

            std::istream input(&buffer);

            std::string responseMessage;
            std::getline(input, responseMessage);

            ReplicationResponse response;
            std::string error;

            if (!parseResponse(responseMessage, response, error))
            {
                return false;
            }

            return response.type == ReplicationResponseType::Written;
        }
        catch (const boost::system::system_error &)
        {
            return false;
        }
    }

    NodeReadResult RemoteClockNode::readWithStatus() const
    {
        try
        {
            boost::asio::io_context ioContext;

            boost::asio::ip::tcp::resolver resolver(ioContext);
            boost::asio::ip::tcp::socket socket(ioContext);

            auto endpoints = resolver.resolve(host_, std::to_string(port_));

            boost::asio::connect(socket, endpoints);

            ReplicationRequest request{
                ReplicationRequestType::Read,
                std::nullopt};

            std::string message = serializeRequest(request);

            boost::asio::write(
                socket,
                boost::asio::buffer(message));

            boost::asio::streambuf buffer;

            boost::asio::read_until(
                socket,
                buffer,
                '\n');

            std::istream input(&buffer);

            std::string responseMessage;
            std::getline(input, responseMessage);

            ReplicationResponse response;
            std::string error;

            if (!parseResponse(responseMessage, response, error))
            {
                return {false, std::nullopt};
            }

            if (response.type == ReplicationResponseType::Empty)
            {
                return {true, std::nullopt};
            }

            if (response.type == ReplicationResponseType::Record)
            {
                return {true, response.record};
            }

            return {false, std::nullopt};
        }
        catch (const boost::system::system_error &)
        {
            return {false, std::nullopt};
        }
    }

} // namespace cevix