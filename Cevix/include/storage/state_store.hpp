#ifndef CEVIX_STATE_STORE_HPP
#define CEVIX_STATE_STORE_HPP

#include <cstddef>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>

namespace cevix
{
    class StateStore
    {
    public:
        void set(const std::string &key, const std::string &value);

        std::optional<std::string> get(const std::string &key) const;

        bool remove(const std::string &key);

        bool exists(const std::string &key) const;

        std::size_t size() const;

        void clear();

    private:
        std::unordered_map<std::string, std::string> data_;

        mutable std::shared_mutex mutex_;
    };
}

#endif