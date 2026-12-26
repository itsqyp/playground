#include "replication/network/replication_protocol.hpp"

#include <sstream>
#include <stdexcept>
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

    bool parseResponse(
        const std::string &message,
        ReplicationResponse &response,
        std::string &error)
    {
        std::vector<std::string> fields;

        std::size_t start = 0;

        while (true)
        {
            std::size_t delimiter = message.find('|', start);

            if (delimiter == std::string::npos)
            {
                fields.push_back(message.substr(start));
                break;
            }

            fields.push_back(message.substr(start, delimiter - start));
            start = delimiter + 1;
        }

        // Remove the newline or carriage return from the final field.
        if (!fields.empty() && !fields.back().empty())
        {
            while (
                !fields.back().empty() &&
                (fields.back().back() == '\n' || fields.back().back() == '\r'))
            {
                fields.back().pop_back();
            }
        }

        if (fields.empty())
        {
            error = "Empty response";
            return false;
        }

        if (fields[0] == "ERROR")
        {
            if (fields.size() != 2 || fields[1].empty())
            {
                error = "Invalid error response";
                return false;
            }

            response.type = ReplicationResponseType::Error;
            response.record = std::nullopt;
            response.error = fields[1];

            return true;
        }

        if (fields[0] != "OK" || fields.size() < 2)
        {
            error = "Invalid response format";
            return false;
        }

        if (fields[1] == "EMPTY")
        {
            if (fields.size() != 2)
            {
                error = "Invalid EMPTY response";
                return false;
            }

            response.type = ReplicationResponseType::Empty;
            response.record = std::nullopt;
            response.error.clear();

            return true;
        }

        if (fields[1] == "WRITTEN")
        {
            if (fields.size() != 2)
            {
                error = "Invalid WRITTEN response";
                return false;
            }

            response.type = ReplicationResponseType::Written;
            response.record = std::nullopt;
            response.error.clear();

            return true;
        }

        if (fields[1] == "RECORD")
        {
            if (fields.size() != 6)
            {
                error = "Invalid RECORD response";
                return false;
            }

            try
            {
                std::size_t parsed = 0;

                if (fields[2].empty() || fields[2][0] == '-')
                {
                    error = "Invalid record version";
                    return false;
                }

                ClockRecord record;

                record.version = std::stoull(fields[2], &parsed);

                if (parsed != fields[2].size())
                {
                    error = "Invalid record version";
                    return false;
                }

                if (fields[3].empty())
                {
                    error = "Empty UTC timestamp";
                    return false;
                }

                record.utcTime = fields[3];

                record.unixMilliseconds =
                    std::stoll(fields[4], &parsed);

                if (parsed != fields[4].size())
                {
                    error = "Invalid Unix timestamp";
                    return false;
                }

                record.elapsedMilliseconds =
                    std::stoll(fields[5], &parsed);

                if (parsed != fields[5].size())
                {
                    error = "Invalid elapsed time";
                    return false;
                }

                response.type = ReplicationResponseType::Record;
                response.record = record;
                response.error.clear();

                return true;
            }
            catch (const std::exception &)
            {
                error = "Invalid numeric field in RECORD response";
                return false;
            }
        }

        error = "Unknown response type";
        return false;
    }

} // namespace cevix