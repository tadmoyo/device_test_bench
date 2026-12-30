// Parses and runs the text commands. The full list is in README.md.

#include "commands.h"

#include <charconv>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    std::vector<std::string> splitWords(const std::string& line)
    {
        std::istringstream stream(line);
        std::vector<std::string> words;
        std::string word;
        while (stream >> word)
            words.push_back(word);
        return words;
    }

    // Reads a whole word as a number. "5x" is an error, not 5.
    template <typename Number>
    Number parseNumber(const std::string& word)
    {
        Number value{};
        const char* end = word.data() + word.size();
        auto result = std::from_chars(word.data(), end, value);
        if (result.ec != std::errc() || result.ptr != end)
            throw std::invalid_argument("bad number: " + word);
        return value;
    }

    std::string statusOf(const Relay& relay)
    {
        if (relay.isTripped()) return "TRIPPED";
        if (relay.isTiming()) return "TIMING";
        return "NORMAL";
    }

    void applySetting(Relay& relay, const std::string& name, const std::string& value)
    {
        if (name == "PICKUP")
            relay.setPickup(parseNumber<double>(value));
        else if (name == "DELAY")
            relay.setDelay(parseNumber<int>(value));
        else if (name == "DIAL")
            relay.setTimeDial(parseNumber<double>(value));
        else if (name == "CURVE" && value == "DEFINITE")
            relay.setCurve(Curve::Definite);
        else if (name == "CURVE" && value == "INVERSE")
            relay.setCurve(Curve::Inverse);
        else
            throw std::invalid_argument("unknown setting");
    }
}

std::string runCommand(Relay& relay, const std::string& line)
{
    try
    {
        const std::vector<std::string> words = splitWords(line);

        if (words.size() == 1 && words[0] == "STATUS")
            return statusOf(relay);

        if (words.size() == 1 && words[0] == "RESET")
            relay.reset();
        else if (words.size() == 3 && words[0] == "SET")
            applySetting(relay, words[1], words[2]);
        else if (words.size() == 3 && words[0] == "INJECT")
            relay.update(parseNumber<double>(words[1]), parseNumber<int>(words[2]));
        else
            return "ERROR unknown command";

        return "OK";
    }
    catch (const std::invalid_argument& error)
    {
        return std::string("ERROR ") + error.what();
    }
}
