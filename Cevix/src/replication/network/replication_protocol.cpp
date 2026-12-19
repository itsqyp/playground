#include "replication/network/replication_protocol.hpp"

#include <sstream>
#include <vector>

namespace cevix
{

    namespace
    {
        std::vector<std::string> split(
            const std::string &message,
            char delimiter)
        {
            std::vector<std::string> parts;
            std::stringstream stream(message);
            std::string part;

            while (std::getline(stream, part, delimiter))
            {
                parts.push_back(part);
            }

            return parts;
        }

        bool parseUnsigned(
            const std::string &value,
            std::uint64_t &result)
        {
            try
            {
                std::size_t position = 0;
                result = std::stoull(value, &position);

                return position == value.size() &&
                       !value.empty() &&
                       value.front() != '-';
            }
            catch (...)
            {
                return false;
            }
        }

        bool parseSigned(
            const std::string &value,
            std::int64_t &result)
        {
            try
            {
                std::size_t position = 0;
                result = std::stoll(value, &position);

                return position == value.size() &&
                       !value.empty();
            }
            catch (...)
            {
                return false;
            }
        }
    }

    std::string serializeRequest(
        const ReplicationRequest &request)
    {
        if (request.type == ReplicationRequestType::Read)
        {
            return "READ\n";
        }

        if (!request.record)
        {
            return {};
        }

        const auto &record = *request.record;

        return "WRITE|" +
               std::to_string(record.version) + "|" +
               record.utcTime + "|" +
               std::to_string(record.unixMilliseconds) + "|" +
               std::to_string(record.elapsedMilliseconds) + "\n";
    }

    bool parseRequest(
        const std::string &message,
        ReplicationRequest &request,
        std::string &error)
    {
        error.clear();

        if (message == "READ")
        {
            request.type = ReplicationRequestType::Read;
            request.record.reset();

            return true;
        }

        const auto parts = split(message, '|');

        if (parts.size() != 5 || parts[0] != "WRITE")
        {
            error = "Invalid request format";
            return false;
        }

        ClockRecord record;

        if (!parseUnsigned(parts[1], record.version))
        {
            error = "Invalid record version";
            return false;
        }

        if (parts[2].empty() ||
            parts[2].find_first_of("|\r\n") != std::string::npos)
        {
            error = "Invalid UTC timestamp";
            return false;
        }

        record.utcTime = parts[2];

        if (!parseSigned(parts[3], record.unixMilliseconds))
        {
            error = "Invalid Unix timestamp";
            return false;
        }

        if (!parseSigned(parts[4], record.elapsedMilliseconds))
        {
            error = "Invalid elapsed time";
            return false;
        }

        request.type = ReplicationRequestType::Write;
        request.record = record;

        return true;
    }

    std::string serializeResponse(
        const ReplicationResponse &response)
    {
        switch (response.type)
        {
        case ReplicationResponseType::Empty:
            return "OK|EMPTY\n";

        case ReplicationResponseType::Written:
            return "OK|WRITTEN\n";

        case ReplicationResponseType::Error:
            return "ERROR|" + response.error + "\n";

        case ReplicationResponseType::Record:
        {
            if (!response.record)
            {
                return "ERROR|Missing record\n";
            }

            const auto &record = *response.record;

            return "OK|RECORD|" +
                   std::to_string(record.version) + "|" +
                   record.utcTime + "|" +
                   std::to_string(record.unixMilliseconds) + "|" +
                   std::to_string(record.elapsedMilliseconds) + "\n";
        }
        }

        return "ERROR|Unknown response\n";
    }

} // namespace cevix