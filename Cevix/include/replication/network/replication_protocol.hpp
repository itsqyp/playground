#ifndef CEVIX_REPLICATION_PROTOCOL_HPP
#define CEVIX_REPLICATION_PROTOCOL_HPP

#include "replication/clock_record.hpp"

#include <optional>
#include <string>

namespace cevix
{

    enum class ReplicationRequestType
    {
        Read,
        Write
    };

    struct ReplicationRequest
    {
        ReplicationRequestType type;

        std::optional<ClockRecord> record;
    };

    enum class ReplicationResponseType
    {
        Empty,
        Record,
        Written,
        Error
    };

    struct ReplicationResponse
    {
        ReplicationResponseType type;

        std::optional<ClockRecord> record;

        std::string error;
    };

    std::string serializeRequest(const ReplicationRequest &request);

    bool parseRequest(
        const std::string &message,
        ReplicationRequest &request,
        std::string &error);

    bool parseResponse(
        const std::string &message,
        ReplicationResponse &response,
        std::string &error);

    std::string serializeResponse(const ReplicationResponse &response);

} // namespace cevix

#endif