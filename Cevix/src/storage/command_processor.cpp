#include "storage/command_processor.hpp"

#include <sstream>
#include <utility>

namespace cevix
{
    CommandProcessor::CommandProcessor(StateStore &store)
        : store_(store)
    {
    }

    std::vector<std::string> CommandProcessor::tokenize(
        const std::string &command) const
    {
        std::vector<std::string> tokens;
        std::istringstream stream(command);

        std::string token;

        while (stream >> token)
        {
            tokens.push_back(token);
        }

        return tokens;
    }

    std::string CommandProcessor::execute(const std::string &command)
    {
        const auto tokens = tokenize(command);

        if (tokens.empty())
        {
            return "ERROR: Empty command";
        }

        const std::string &operation = tokens[0];

        // SET key value
        if (operation == "SET")
        {
            if (tokens.size() != 3)
            {
                return "ERROR: Usage: SET key value";
            }

            store_.set(tokens[1], tokens[2]);

            return "OK";
        }

        // GET key
        if (operation == "GET")
        {
            if (tokens.size() != 2)
            {
                return "ERROR: Usage: GET key";
            }

            auto value = store_.get(tokens[1]);

            if (!value.has_value())
            {
                return "(nil)";
            }

            return value.value();
        }

        // DEL key
        if (operation == "DEL")
        {
            if (tokens.size() != 2)
            {
                return "ERROR: Usage: DEL key";
            }

            return store_.remove(tokens[1]) ? "1" : "0";
        }

        // EXISTS key
        if (operation == "EXISTS")
        {
            if (tokens.size() != 2)
            {
                return "ERROR: Usage: EXISTS key";
            }

            return store_.exists(tokens[1]) ? "1" : "0";
        }

        return "ERROR: Unknown command";
    }
}