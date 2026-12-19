
#ifndef CEVIX_QUORUM_CONFIG_HPP
#define CEVIX_QUORUM_CONFIG_HPP

#include <cstddef>

namespace cevix
{

    struct QuorumConfig
    {
        std::size_t totalNodes;
        std::size_t readQuorum;
        std::size_t writeQuorum;

        bool isValid() const
        {
            return totalNodes > 0 &&
                   readQuorum > 0 &&
                   writeQuorum > 0 &&
                   readQuorum <= totalNodes &&
                   writeQuorum <= totalNodes &&
                   readQuorum + writeQuorum > totalNodes &&
                   writeQuorum > totalNodes / 2;
        }
    };

} // namespace cevix

#endif
