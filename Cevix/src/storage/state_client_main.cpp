#include "storage/state_client.hpp"

#include <iostream>
#include <exception>

int main()
{
    try
    {
        cevix::StateClient client("127.0.0.1", "9100");

        client.connect();

        std::cout << "Connected to Cevix State Server.\n";

        client.set("language", "cpp");
        std::cout << "SET language cpp\n";

        auto value = client.get("language");

        if (value.has_value())
        {
            std::cout << "GET language: " << *value << '\n';
        }
        else
        {
            std::cout << "GET language: (nil)\n";
        }

        std::cout << "EXISTS language: "
                  << (client.exists("language") ? "true" : "false")
                  << '\n';

        std::cout << "DEL language: "
                  << (client.remove("language") ? "true" : "false")
                  << '\n';

        std::cout << "EXISTS language after deletion: "
                  << (client.exists("language") ? "true" : "false")
                  << '\n';

        client.disconnect();

        std::cout << "Disconnected from Cevix State Server.\n";
    }
    catch (const std::exception &exception)
    {
        std::cerr << "Client error: " << exception.what() << '\n';
        return 1;
    }

    return 0;
}