#ifndef CEVIX_STATE_STORE_HPP
#define CEVIX_STATE_STORE_HPP

#include <cstddef>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace cevix
{
    class StateStore
    {
    public:
        explicit StateStore(std::size_t shardCount = 4);

        void set(const std::string &key, const std::string &value);

        std::optional<std::string> get(const std::string &key) const;

        bool remove(const std::string &key);

        bool exists(const std::string &key) const;

        std::size_t size() const;

        void clear();

        std::size_t shardCount() const noexcept;

    private:
        struct Shard
        {
            std::unordered_map<std::string, std::string> data;
            mutable std::shared_mutex mutex;
        };

        std::vector<std::unique_ptr<Shard>> shards_;

        Shard &getShard(const std::string &key);

        const Shard &getShard(const std::string &key) const;
    };
}

#endif