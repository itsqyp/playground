#include "storage/state_store.hpp"

#include <mutex>
#include <shared_mutex>
#include <utility>

namespace cevix
{
    void StateStore::set(const std::string &key, const std::string &value)
    {
        std::unique_lock<std::shared_mutex> lock(mutex_);

        data_[key] = value;
    }

    std::optional<std::string> StateStore::get(const std::string &key) const
    {
        std::shared_lock<std::shared_mutex> lock(mutex_);

        auto it = data_.find(key);

        if (it == data_.end())
        {
            return std::nullopt;
        }

        return it->second;
    }

    bool StateStore::remove(const std::string &key)
    {
        std::unique_lock<std::shared_mutex> lock(mutex_);

        return data_.erase(key) > 0;
    }

    bool StateStore::exists(const std::string &key) const
    {
        std::shared_lock<std::shared_mutex> lock(mutex_);

        return data_.find(key) != data_.end();
    }

    std::size_t StateStore::size() const
    {
        std::shared_lock<std::shared_mutex> lock(mutex_);

        return data_.size();
    }

    void StateStore::clear()
    {
        std::unique_lock<std::shared_mutex> lock(mutex_);

        data_.clear();
    }
}