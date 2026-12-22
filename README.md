# Device Test Bench

A device simulation and automated testing platform built with **C++** and **C# / .NET**.

---

Author: Tadiwanashe A. Moyo\
Date Created: 12/22/2026\
Last Modified: 12/22/2026

---

## Overview

Device Test Bench is a project designed to do a simple simulation of power grid devices and automatically test their behaviours.

It will have two programs:\
A **C# / .NET desktop application** which will communicate with the C++ program, executing automated test cases, evaluating the results, and generating the **PASS / FAIL report**.\
A **C++ program** which will be the simulated power grid device, implementing the device's internal logic and responding to commands. 

The project provides a simple environment for developing, testing, and validating device behavior without requiring physical electrical equipment.

## Project Objectives

- Develop simulated power grid devices using C++.
- Build a desktop testing application using C# and .NET.
- Establish communication between C++ and C# applications.
- Design and execute automated test cases.
- Practice software integration, debugging, and test automation.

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

The C++ device and C# desktop application will communicate through a local TCP connection.

Proposed communication configuration:

| Property | Value |
|---|---|
| Protocol | TCP |
| Host | 127.0.0.1 (localhost) |
| Port | 5000 (provisional) |
| Message format | Text-based commands |
| Message delimiter | Newline (`\n`) |

Example commands:

| Command | Description |
|---|---|
| `SET PICKUP 5.0` | Configure current pickup threshold. |
| `SET DELAY 500` | Configure trip delay in milliseconds. |
| `INJECT 10.0` | Simulate a current measurement. |
| `STATUS` | Retrieve device status. |
| `RESET` | Reset device state. |

*Note: The communication protocol and commands are subject to change during development.*

## Development Roadmap

- [ ] Implement initial C++ device simulation.
- [ ] Develop and validate device operating logic.
- [ ] Implement C++ TCP server.
- [ ] Establish C# TCP client communication.
- [ ] Develop the .NET desktop interface.
- [ ] Implement automated test execution.
- [ ] Implement expected-versus-actual result validation.
- [ ] Develop PASS / FAIL reporting.
- [ ] Add support for multiple device simulations.
- [ ] Improve logging, error handling, and test coverage.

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
