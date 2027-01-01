#ifndef CEVIX_COMMAND_PROCESSOR_HPP
#define CEVIX_COMMAND_PROCESSOR_HPP

#include "storage/state_store.hpp"

#include <string>
#include <vector>

namespace cevix
{
    class CommandProcessor
    {
    public:
        explicit CommandProcessor(StateStore &store);

        std::string execute(const std::string &command);

    private:
        StateStore &store_;

        std::vector<std::string> tokenize(const std::string &command) const;
    };
}

#endif