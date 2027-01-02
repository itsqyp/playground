#include "storage/state_store.hpp"

#include <functional>
#include <mutex>
#include <stdexcept>
#include <condition_variable>
#include <thread>
#include <cstdint>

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

    bool StateStore::isExpired(const Entry &entry)
    {
        return entry.expiresAt.has_value() &&
               std::chrono::steady_clock::now() >=
                   entry.expiresAt.value();
    }

    void StateStore::set(
        const std::string &key,
        const std::string &value,
        std::optional<std::chrono::seconds> ttl)
    {
        if (ttl.has_value() && ttl->count() <= 0)
        {
            throw std::invalid_argument(
                "TTL must be greater than zero");
        }

        Entry entry;
        entry.value = value;

        if (ttl.has_value())
        {
            entry.expiresAt =
                std::chrono::steady_clock::now() + ttl.value();
        }

        Shard &shard = getShard(key);
        std::unique_lock lock(shard.mutex);

        shard.data[key] = std::move(entry);
    }

    std::optional<std::string> StateStore::get(
        const std::string &key) const
    {
        const Shard &shard = getShard(key);
        std::unique_lock lock(shard.mutex);

        auto it = shard.data.find(key);

        if (it == shard.data.end())
        {
            return std::nullopt;
        }

        if (isExpired(it->second))
        {
            shard.data.erase(it);
            return std::nullopt;
        }

        return it->second.value;
    }

    bool StateStore::remove(const std::string &key)
    {
        Shard &shard = getShard(key);
        std::unique_lock lock(shard.mutex);

        return shard.data.erase(key) > 0;
    }

    bool StateStore::exists(const std::string &key)
    {
        return get(key).has_value();
    }

    std::size_t StateStore::size() const
    {
        std::size_t total = 0;

        for (const auto &shardPointer : shards_)
        {
            const Shard &shard = *shardPointer;
            std::unique_lock lock(shard.mutex);

            for (auto it = shard.data.begin();
                 it != shard.data.end();)
            {
                if (isExpired(it->second))
                {
                    it = shard.data.erase(it);
                }
                else
                {
                    ++total;
                    ++it;
                }
            }
        }

        return total;
    }

    void StateStore::clear()
    {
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