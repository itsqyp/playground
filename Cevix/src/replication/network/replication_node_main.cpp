#include "replication/network/replication_node_server.hpp"
#include "replication/clock_node.hpp"
#include <boost/asio.hpp>

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <stdexcept>
#include <thread>

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cerr
            << "Usage: replication_node <node-id> <port>\n";

        return 1;
    }

    const std::string nodeId = argv[1];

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

    try
    {
        cevix::ClockNode node(nodeId);

        cevix::ReplicationNodeServer server(node, port);

        server.start();

        // Handle Ctrl+C and termination signals.
        boost::asio::io_context signalContext;

        boost::asio::signal_set signals(
            signalContext,
            SIGINT,
            SIGTERM);

        signals.async_wait(
            [&server](const boost::system::error_code &error, int)
            {
                if (!error)
                {
                    server.stop();
                }
            });

        // Run the signal handler alongside the server.
        // Both contexts need to run, so use a separate thread.
        std::thread signalThread([&signalContext]()
                                 { signalContext.run(); });

        server.run();

        signalContext.stop();

        if (signalThread.joinable())
        {
            signalThread.join();
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << "Replication node error: "
                  << error.what() << '\n';

        return 1;
    }

    return 0;
}