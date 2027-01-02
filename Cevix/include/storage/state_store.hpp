#ifndef CEVIX_STATE_STORE_HPP
#define CEVIX_STATE_STORE_HPP

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <cstdint>

namespace cevix
{
    class StateStore
    {
    public:
        explicit StateStore(std::size_t shardCount = 4);

        void set(
            const std::string &key,
            const std::string &value,
            std::optional<std::chrono::seconds> ttl = std::nullopt);

        std::optional<std::string> get(const std::string &key) const;

        bool remove(const std::string &key);
        bool exists(const std::string &key);

        std::size_t size() const;
        void clear();

        std::size_t shardCount() const noexcept;

        ~StateStore();

        StateStore(const StateStore &) = delete;
        StateStore &operator=(const StateStore &) = delete;

        std::int64_t ttl(const std::string &key) const;

    private:
        struct Entry
        {
            std::string value;
            std::optional<std::chrono::steady_clock::time_point> expiresAt;
        };

        struct Shard
        {
            mutable std::unordered_map<std::string, Entry> data;
            mutable std::shared_mutex mutex;
        };

        std::vector<std::unique_ptr<Shard>> shards_;

        Shard &getShard(const std::string &key);
        const Shard &getShard(const std::string &key) const;

        static bool isExpired(const Entry &entry);

        void cleanupExpired();
        void cleanupLoop();

        std::mutex cleanupMutex_;
        std::condition_variable cleanupCondition_;
        bool stopping_ = false;
        std::thread cleanupThread_;
    };
}

#endif