// Unit tests for the text commands in commands.cpp. No network needed.

#include <gtest/gtest.h>

#include "commands.h"

class CommandsTest : public ::testing::Test
{
    protected:
        Relay relay{5.0, 500};

        std::string run(const std::string& line) { return runCommand(relay, line); }
};

TEST_F(CommandsTest, ReportsEachStatus)
{
    EXPECT_EQ(run("STATUS"), "NORMAL");
    EXPECT_EQ(run("INJECT 10.0 400"), "OK");
    EXPECT_EQ(run("STATUS"), "TIMING");
    EXPECT_EQ(run("INJECT 10.0 100"), "OK");
    EXPECT_EQ(run("STATUS"), "TRIPPED");
    EXPECT_EQ(run("RESET"), "OK");
    EXPECT_EQ(run("STATUS"), "NORMAL");
}

TEST_F(CommandsTest, SettingsChangeTheRelay)
{
    EXPECT_EQ(run("SET PICKUP 20"), "OK");
    EXPECT_EQ(run("SET DELAY 100"), "OK");
    run("INJECT 15 5000");
    EXPECT_EQ(run("STATUS"), "NORMAL");
    run("INJECT 25 100");
    EXPECT_EQ(run("STATUS"), "TRIPPED");
}

TEST_F(CommandsTest, InverseCurveCanBeSelected)
{
    EXPECT_EQ(run("SET CURVE INVERSE"), "OK");
    EXPECT_EQ(run("SET DIAL 0.5"), "OK");
    run("INJECT 10 3513");
    EXPECT_EQ(run("STATUS"), "TIMING");
    run("INJECT 10 1");
    EXPECT_EQ(run("STATUS"), "TRIPPED");
}

TEST_F(CommandsTest, AcceptsWindowsLineEndings)
{
    EXPECT_EQ(run("STATUS\r"), "NORMAL");
}

TEST_F(CommandsTest, BadCommandsReturnErrorsAndChangeNothing)
{
    const char* badCommands[] = {
        "", "HELLO", "status", "STATUS NOW", "INJECT", "INJECT 10", "INJECT 10 1.5",
        "INJECT ten 100", "INJECT 10x 100", "INJECT -5 100", "INJECT nan 100", "INJECT inf 100",
        "INJECT 10 99999999999", "SET PICKUP", "SET PICKUP 0", "SET DELAY -1",
        "SET CURVE ROUND", "SET VOLTS 5", "SET DIAL 0"};

    run("INJECT 10 400");
    for (const char* command : badCommands)
        EXPECT_EQ(run(command).rfind("ERROR ", 0), 0u) << "command: " << command;

    // Still 400 ms into the same fault, with the same settings.
    run("INJECT 10 99");
    EXPECT_EQ(run("STATUS"), "TIMING");
    run("INJECT 10 1");
    EXPECT_EQ(run("STATUS"), "TRIPPED");
}
