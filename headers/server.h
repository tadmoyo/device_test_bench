// The network side: a small TCP server that lets the C# test bench reach the relay.

#pragma once

#include "relay.h"

// Listens on 127.0.0.1 and runs the commands it receives, one client at a time.
// Runs until the program is stopped. Throws std::runtime_error if it cannot start.
void runServer(Relay& relay, int port);
