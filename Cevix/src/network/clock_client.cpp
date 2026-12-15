
#include <boost/asio.hpp>

#include <exception>
#include <iostream>
#include <string>

using boost::asio::ip::tcp;

int main() {
    try {
        boost::asio::io_context ioContext;

        tcp::socket socket(ioContext);

        const tcp::endpoint endpoint(
            boost::asio::ip::make_address("127.0.0.1"),
            8080
        );

        std::cout << "Connecting to Cevix server...\n";

        socket.connect(endpoint);

        std::cout << "Connected successfully.\n";

        // Send the clock request.
        const std::string request = "GET_TIME\n";

        boost::asio::write(
            socket,
            boost::asio::buffer(request)
        );

        // Receive the server response.
        boost::asio::streambuf response;

        boost::asio::read_until(
            socket,
            response,
            '\n'
        );

        std::istream responseStream(&response);

        std::string message;
        std::getline(responseStream, message);

        std::cout << "\nServer response:\n";
        std::cout << message << '\n';

        // Close the connection.
        boost::system::error_code ignored;

        socket.shutdown(
            tcp::socket::shutdown_both,
            ignored
        );

        socket.close(ignored);
    }
    catch (const std::exception& error) {
        std::cerr << "Client error: "
                  << error.what() << '\n';

        return 1;
    }

    return 0;
}
