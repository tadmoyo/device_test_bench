# Device Test Bench

A device simulation and automated testing platform built with **C++** and **C# / .NET**.

![The test bench app after testing a faulty relay: 12 of 14 tests passed, with a failed test in red](docs/app-broken.png)

---

Author: Tadiwanashe A. Moyo\
Date Created: 12/22/2026\
Last Modified: 12/29/2026

---

## Overview

Device Test Bench is a project designed to do a simple simulation of power grid devices and automatically test their behaviours.

It has two programs:\
A **C# / .NET desktop application** which communicates with the C++ program, executes automated test cases, evaluates the results, and generates the **PASS / FAIL report**.\
A **C++ program** which is the simulated power grid device. It implements the device's internal logic and responds to commands.

The project provides a simple environment for developing, testing, and validating device behavior without requiring physical electrical equipment.

## Project Objectives

- Develop simulated power grid devices using C++.
- Build a desktop testing application using C# and .NET.
- Establish communication between C++ and C# applications.
- Design and execute automated test cases.
- Practice software integration, debugging, and test automation.

## Development Focus

This project is intended to provide practical experience in:

- C++ application development.
- C# and .NET desktop development.
- TCP client-server communication.
- Software integration.
- Automated testing and test case design.
- Debugging and error handling.
- Object-oriented programming.
- Software architecture and modular design.

## Run it

You need g++ 13 or newer and the .NET 10 SDK. From this directory, in PowerShell:

```powershell
g++ -std=c++17 -static -Iheaders source/*.cpp app/main.cpp -lws2_32 -o bin/main.exe
./bin/main.exe
```

Leave the relay running. In a second terminal, start the app and choose **Run tests**:

```powershell
dotnet run --project bench/TestBench.App
```

To see the bench catch a fault, stop the relay with Ctrl+C and start it with `./bin/main.exe --broken`. That relay forgets to restart its timing when the current drops, so two short, harmless spikes cause a false trip. Two tests should fail.

## Run the tests

Build the relay first, as shown above, then:

```powershell
dotnet test bench
```

This runs 12 tests. It starts the real relay by itself and checks that the bench passes a good relay and fails the broken one.

The C++ code has 22 more unit tests. They use GoogleTest and need CMake 3.24 or newer:

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

## System Architecture

The project consists of two primary components:

### 1. Device Simulation (C++)

The C++ application represents the simulated power grid device.

Responsibilities:
- Implement device logic and operating conditions.
- Process incoming commands.
- Maintain internal device state.
- Respond to requests from the testing application.
- Report device status and test-relevant information.

### 2. Test Bench Application (C# / .NET)

The .NET desktop application serves as the testing interface.

Responsibilities:
- Connect to the simulated device.
- Send commands and test inputs.
- Execute predefined test scenarios.
- Collect device responses.
- Compare actual results against expected results.
- Display test outcomes.
- Generate PASS / FAIL reports.

## Communication

The C++ device and C# desktop application communicate through a local TCP connection.

Communication configuration:

| Property | Value |
|---|---|
| Protocol | TCP |
| Host | 127.0.0.1 (localhost) |
| Port | 5000 by default |
| Message format | Text-based commands |
| Message delimiter | Newline (`\n`) |

Example commands:

| Command | Meaning | Reply |
|---|---|---|
| `SET PICKUP 5.0` | Pickup, in amps | `OK` |
| `SET CURVE DEFINITE` or `INVERSE` | How the wait is worked out | `OK` |
| `SET DELAY 500` | Wait for the definite curve, in ms | `OK` |
| `SET DIAL 1.0` | Scales the inverse curve | `OK` |
| `INJECT 10.0 400` | 10 A flows for 400 ms | `OK` |
| `STATUS` | Asks for the state | `NORMAL`, `TIMING` or `TRIPPED` |
| `RESET` | Clears a trip and the timing | `OK` |

A bad command gets `ERROR` and a reason, and changes nothing. Changing a setting restarts the timing. Settings stay until the relay program is stopped. To use another port, start the relay with `--port 5001` and enter the same number in the app.
