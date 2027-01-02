#include "storage/command_processor.hpp"

#include <chrono>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace cevix
{
    CommandProcessor::CommandProcessor(StateStore &store)
        : store_(store)
    {
    }

    std::string CommandProcessor::execute(const std::string &command)
    {
        std::istringstream stream(command);
        std::vector<std::string> tokens;

        std::string token;

        while (stream >> token)
        {
            tokens.push_back(token);
        }

        if (tokens.empty())
        {
            return "ERR empty command";
        }

        const std::string &operation = tokens[0];

        if (operation == "SET")
        {
            if (tokens.size() != 3 && tokens.size() != 5)
            {
                return "ERR invalid SET syntax";
            }

            if (tokens.size() == 5 && tokens[3] != "EX")
            {
                return "ERR expected EX";
            }

            try
            {
                if (tokens.size() == 3)
                {
                    store_.set(tokens[1], tokens[2]);
                }
                else
                {
                    std::size_t position = 0;
                    long long seconds = std::stoll(tokens[4], &position);

                    if (position != tokens[4].size() || seconds <= 0)
                    {
                        return "ERR TTL must be a positive integer";
                    }

                    store_.set(
                        tokens[1],
                        tokens[2],
                        std::chrono::seconds(seconds));
                }

                return "OK";
            }
            catch (const std::exception &)
            {
                return "ERR invalid TTL";
            }
        }

        if (operation == "GET")
        {
            if (tokens.size() != 2)
            {
                return "ERR invalid GET syntax";
            }

            auto value = store_.get(tokens[1]);

            return value.has_value() ? value.value() : "(nil)";
        }

        if (operation == "DEL")
        {
            if (tokens.size() != 2)
            {
                return "ERR invalid DEL syntax";
            }

            return store_.remove(tokens[1]) ? "1" : "0";
        }

        if (operation == "EXISTS")
        {
            if (tokens.size() != 2)
            {
                return "ERR invalid EXISTS syntax";
            }

            return store_.exists(tokens[1]) ? "1" : "0";
        }

        return "ERR unknown command";
    }
}