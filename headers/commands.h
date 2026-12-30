// The text protocol: turns a line such as "INJECT 10.0 400" into a relay call.

#pragma once

#include <string>

#include "relay.h"

// Runs one text command on the relay and returns the one-line reply.
// Bad commands never throw: they return "ERROR <reason>" and change nothing.
std::string runCommand(Relay& relay, const std::string& line);
