// The TCP server declared in server.h. Splits the incoming bytes into lines and
// passes each line to runCommand().

#include "server.h"

#include <iostream>
#include <stdexcept>
#include <string>

#include "commands.h"

// Windows and Linux have almost the same socket functions under different
// headers. This block hides the differences from the rest of the file.
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    using Socket = SOCKET;
    const Socket NO_SOCKET = INVALID_SOCKET;
    static void closeSocket(Socket s) { closesocket(s); }
    static const int PORT_OPTION = SO_EXCLUSIVEADDRUSE; // one relay per port
    static const int SEND_FLAGS = 0;
#else
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <sys/socket.h>
    #include <unistd.h>
    using Socket = int;
    const Socket NO_SOCKET = -1;
    static void closeSocket(Socket s) { close(s); }
    // allows a quick restart
    static const int PORT_OPTION = SO_REUSEADDR;
    // a lost client is not fatal
    static const int SEND_FLAGS = MSG_NOSIGNAL; 
#endif

namespace
{
    // Stops a client that never sends a newline from using up all the memory.
    const size_t MAX_LINE = 256;

    bool sendLine(Socket client, const std::string& text)
    {
        const std::string message = text + "\n";
        size_t sent = 0;
        while (sent < message.size()) // send() may take only part of the text
        {
            int count = static_cast<int>(send(client, message.data() + sent,
                static_cast<int>(message.size() - sent), SEND_FLAGS));
            if (count <= 0)
                return false;
            sent += count;
        }
        return true;
    }

    void serveClient(Socket client, Relay& relay)
    {
        // TCP is a stream of bytes, not of messages: one recv() can hold half a
        // command or several. So bytes are collected until a newline arrives.
        std::string pending;
        char buffer[512];

        while (true)
        {
            int count = static_cast<int>(recv(client, buffer, sizeof buffer, 0));
            // the client left
            if (count <= 0) return; 

            pending.append(buffer, count);

            size_t newline;
            while ((newline = pending.find('\n')) != std::string::npos)
            {
                const std::string line = pending.substr(0, newline);
                pending.erase(0, newline + 1);
                if (!sendLine(client, runCommand(relay, line)))
                    return;
            }

            if (pending.size() > MAX_LINE)
            {
                sendLine(client, "ERROR line too long");
                return;
            }
        }
    }
}

void runServer(Relay& relay, int port)
{
#ifdef _WIN32
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
        throw std::runtime_error("could not start Windows sockets");
#endif

    Socket listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == NO_SOCKET)
        throw std::runtime_error("could not create a socket");

    int on = 1;
    setsockopt(listener, SOL_SOCKET, PORT_OPTION, reinterpret_cast<const char*>(&on), sizeof on);

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<unsigned short>(port));
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // this computer only

    if (bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof address) != 0
        || listen(listener, 1) != 0)
    {
        closeSocket(listener);
        throw std::runtime_error("could not listen on port " + std::to_string(port)
            + " (is another relay already running?)");
    }

    std::cout << "Relay listening on 127.0.0.1:" << port << std::endl;

    while (true)
    {
        Socket client = accept(listener, nullptr, nullptr);
        if (client == NO_SOCKET)
            throw std::runtime_error("could not accept a connection");
        serveClient(client, relay);
        closeSocket(client);
    }
}
