#include "storage/state_store.hpp"

#include <mutex>
#include <stdexcept>
#include <functional>

namespace cevix
{
    StateStore::StateStore(std::size_t shardCount)
    {
        if (shardCount == 0)
        {
            throw std::invalid_argument(
                "StateStore must have at least one shard");
        }

        shards_.reserve(shardCount);

        for (std::size_t i = 0; i < shardCount; ++i)
        {
            shards_.push_back(std::make_unique<Shard>());
        }
    }

    StateStore::Shard &StateStore::getShard(const std::string &key)
    {
        const std::size_t index =
            std::hash<std::string>{}(key) % shards_.size();

        return *shards_[index];
    }

    const StateStore::Shard &StateStore::getShard(
        const std::string &key) const
    {
        const std::size_t index =
            std::hash<std::string>{}(key) % shards_.size();

        return *shards_[index];
    }

    void StateStore::set(
        const std::string &key,
        const std::string &value)
    {
        Shard &shard = getShard(key);

        std::unique_lock<std::shared_mutex> lock(shard.mutex);

        shard.data[key] = value;
    }

    std::optional<std::string> StateStore::get(
        const std::string &key) const
    {
        const Shard &shard = getShard(key);

        std::shared_lock<std::shared_mutex> lock(shard.mutex);

        auto it = shard.data.find(key);

        if (it == shard.data.end())
        {
            return std::nullopt;
        }

        return it->second;
    }

    bool StateStore::remove(const std::string &key)
    {
        Shard &shard = getShard(key);

        std::unique_lock<std::shared_mutex> lock(shard.mutex);

        return shard.data.erase(key) > 0;
    }

    bool StateStore::exists(const std::string &key) const
    {
        const Shard &shard = getShard(key);

        std::shared_lock<std::shared_mutex> lock(shard.mutex);

        return shard.data.find(key) != shard.data.end();
    }

    std::size_t StateStore::size() const
    {
        std::size_t total = 0;

        for (const auto &shard : shards_)
        {
            std::shared_lock<std::shared_mutex> lock(shard->mutex);

            total += shard->data.size();
        }

        return total;
    }

    void StateStore::clear()
    {
        // Lock every shard before clearing any of them.
        std::vector<std::unique_lock<std::shared_mutex>> locks;

        locks.reserve(shards_.size());

        for (const auto &shard : shards_)
        {
            locks.emplace_back(shard->mutex);
        }

        for (const auto &shard : shards_)
        {
            shard->data.clear();
        }
    }

    std::size_t StateStore::shardCount() const noexcept
    {
        return shards_.size();
    }
}