// Starts the relay program: main [--port N] [--broken]
// Kept out of source/ so the unit tests, which have their own main(), can build
// everything in that folder.

#include <exception>
#include <iostream>
#include <memory>
#include <string>

#include "broken_relay.h"
#include "relay.h"
#include "server.h"

int main(int argc, char* argv[])
{
    int port = 5000;
    bool broken = false;

    try
    {
        for (int i = 1; i < argc; ++i)
        {
            const std::string option = argv[i];
            if (option == "--broken")
                broken = true;
            else if (option == "--port" && i + 1 < argc)
                port = std::stoi(argv[++i]);
            else
                throw std::invalid_argument("unknown option");
        }
        if (port < 1 || port > 65535)
            throw std::invalid_argument("bad port");
    }
    catch (const std::exception&)
    {
        std::cerr << "Usage: main [--port 1-65535] [--broken]\n";
        return 2;
    }

    std::unique_ptr<Relay> relay;
    if (broken)
    {
        relay = std::make_unique<BrokenRelay>(5.0, 500);
        std::cout << "WARNING: running the deliberately broken relay\n";
    }
    else
    {
        relay = std::make_unique<Relay>(5.0, 500);
    }

    try
    {
        runServer(*relay, port);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
}
