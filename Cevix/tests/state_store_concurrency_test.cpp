#include "storage/state_store.hpp"
#include "storage/command_processor.hpp"

#include <atomic>
#include <cassert>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <stdexcept>

int main()
{
    cevix::StateStore store;

    constexpr int threadCount = 8;
    constexpr int operationsPerThread = 10000;

    // ------------------------------------------------
    // Test 1: Concurrent writes to separate keys
    // ------------------------------------------------

    {
        std::vector<std::thread> threads;

        for (int t = 0; t < threadCount; ++t)
        {
            threads.emplace_back([&store, t, operationsPerThread]()
                                 {
                for (int i = 0; i < operationsPerThread; ++i)
                {
                    std::string key =
                        "thread:" + std::to_string(t) +
                        ":key:" + std::to_string(i);

                    store.set(key, std::to_string(i));
                } });
        }

        for (auto &thread : threads)
        {
            thread.join();
        }

        assert(store.size() ==
               static_cast<std::size_t>(
                   threadCount * operationsPerThread));

        std::cout << "Concurrent writes test passed.\n";
    }

    // ------------------------------------------------
    // Test 2: Concurrent reads
    // ------------------------------------------------

    {
        std::atomic<int> successfulReads{0};

        std::vector<std::thread> threads;

        for (int t = 0; t < threadCount; ++t)
        {
            threads.emplace_back([&store, &successfulReads, operationsPerThread]()
                                 {
                for (int i = 0; i < operationsPerThread; ++i)
                {
                    auto value = store.get("thread:0:key:100");

                    if (value.has_value() && value.value() == "100")
                    {
                        successfulReads.fetch_add(1);
                    }
                } });
        }

        for (auto &thread : threads)
        {
            thread.join();
        }

        assert(successfulReads == threadCount * operationsPerThread);

        std::cout << "Concurrent reads test passed.\n";
    }

    // ------------------------------------------------
    // Test 3: Mixed concurrent reads and writes
    // ------------------------------------------------

    {
        constexpr int mixedThreadCount = 8;
        constexpr int mixedOperations = 10000;

        std::atomic<int> completedOperations{0};

        std::vector<std::thread> threads;

        for (int t = 0; t < mixedThreadCount; ++t)
        {
            threads.emplace_back([&store, &completedOperations, t, mixedOperations]()
                                 {
                for (int i = 0; i < mixedOperations; ++i)
                {
                    if (t % 2 == 0)
                    {
                        store.set(
                            "shared:" + std::to_string(i % 100),
                            std::to_string(i));
                    }
                    else
                    {
                        store.get(
                            "shared:" + std::to_string(i % 100));
                    }

                    completedOperations.fetch_add(1);
                } });
        }

        for (auto &thread : threads)
        {
            thread.join();
        }

        assert(completedOperations ==
               mixedThreadCount * mixedOperations);

        std::cout << "Mixed workload test passed.\n";
    }

    // ------------------------------------------------
    // Test 4: Concurrent command processing
    // ------------------------------------------------

    {
        cevix::CommandProcessor processor(store);

        std::vector<std::thread> threads;

        for (int t = 0; t < threadCount; ++t)
        {
            threads.emplace_back([&processor, t]()
                                 {
                for (int i = 0; i < 1000; ++i)
                {
                    const std::string key =
                        "command:" + std::to_string(t) +
                        ":" + std::to_string(i);

                    assert(processor.execute(
                        "SET " + key + " value") == "OK");

                    assert(processor.execute(
                        "GET " + key) == "value");
                } });
        }

        for (auto &thread : threads)
        {
            thread.join();
        }

        std::cout << "Concurrent command processing test passed.\n";
    }

    // ------------------------------------------------
    // Test 5: Shard configuration
    // ------------------------------------------------

    {
        cevix::StateStore defaultStore;
        assert(defaultStore.shardCount() == 4);

        cevix::StateStore customStore(8);
        assert(customStore.shardCount() == 8);

        std::cout << "Shard configuration test passed.\n";
    }

    // ------------------------------------------------
    // Test 6: Invalid shard configuration
    // ------------------------------------------------

    {
        bool exceptionThrown = false;

        try
        {
            cevix::StateStore invalidStore(0);
        }
        catch (const std::invalid_argument &)
        {
            exceptionThrown = true;
        }

        assert(exceptionThrown);

        std::cout << "Invalid shard configuration test passed.\n";
    }

    // ------------------------------------------------
    // Test 7: Sharded storage operations
    // ------------------------------------------------

    {
        cevix::StateStore shardedStore(4);

        for (int i = 0; i < 1000; ++i)
        {
            shardedStore.set(
                "key:" + std::to_string(i),
                "value:" + std::to_string(i));
        }

        assert(shardedStore.size() == 1000);

        for (int i = 0; i < 1000; ++i)
        {
            const std::string key = "key:" + std::to_string(i);

            auto value = shardedStore.get(key);

            assert(value.has_value());
            assert(value.value() == "value:" + std::to_string(i));
        }

        std::cout << "Sharded storage operations test passed.\n";
    }

    // ------------------------------------------------
    // Test 8: Sharded concurrent writes
    // ------------------------------------------------

    {
        cevix::StateStore shardedStore(8);

        std::vector<std::thread> threads;

        for (int t = 0; t < threadCount; ++t)
        {
            threads.emplace_back([&shardedStore, t, operationsPerThread]()
                                 {
                for (int i = 0; i < operationsPerThread; ++i)
                {
                    const std::string key =
                        "sharded:" + std::to_string(t) +
                        ":" + std::to_string(i);

                    shardedStore.set(key, std::to_string(i));
                } });
        }

        for (auto &thread : threads)
        {
            thread.join();
        }

        assert(shardedStore.size() ==
               static_cast<std::size_t>(
                   threadCount * operationsPerThread));

        std::cout << "Sharded concurrent writes test passed.\n";
    }

    std::cout << "\nAll concurrency tests passed.\n";

    return 0;
}