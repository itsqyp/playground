#include "storage/state_server.hpp"

#include <exception>
#include <iostream>

int main()
{
    try
    {
        cevix::StateServer server(9100, 4);

        server.start();
        server.run();
    }
    catch (const std::exception &error)
    {
        std::cerr << "State server error: "
                  << error.what() << '\n';

        return 1;
    }

    return 0;
}