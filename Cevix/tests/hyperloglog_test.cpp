
#include "analytics/hyperloglog.hpp"

#include <cmath>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <cassert>

namespace
{

    void testRegisterCount()
    {
        cevix::HyperLogLog hll(14);

        if (hll.registerCount() != 16384)
        {
            throw std::runtime_error(
                "Incorrect register count.");
        }
    }

    void testEmptyEstimate()
    {
        cevix::HyperLogLog hll(14);

        if (hll.estimate() != 0.0)
        {
            throw std::runtime_error(
                "Empty HyperLogLog should estimate zero.");
        }
    }

    void testUniqueClients()
    {
        cevix::HyperLogLog hll(14);

        std::unordered_set<std::string> exactClients;

        for (int i = 0; i < 10000; ++i)
        {
            const std::string clientId =
                "client-" + std::to_string(i);

            hll.add(clientId);
            exactClients.insert(clientId);
        }

        const double estimated = hll.estimate();
        const double actual =
            static_cast<double>(exactClients.size());

        const double error =
            std::abs(estimated - actual) / actual * 100.0;

        std::cout << "Unique client test:\n";
        std::cout << "Actual: " << actual << '\n';
        std::cout << "Estimated: " << estimated << '\n';
        std::cout << "Error: " << error << "%\n";

        // Allow a 3% error for this test.
        if (error > 3.0)
        {
            throw std::runtime_error(
                "HyperLogLog estimation error exceeded 3%.");
        }
    }

    void testDuplicateClients()
    {
        cevix::HyperLogLog hll(14);

        for (int i = 0; i < 5000; ++i)
        {
            hll.add("client-" + std::to_string(i));
        }

        // Add the same clients again.
        for (int i = 0; i < 5000; ++i)
        {
            hll.add("client-" + std::to_string(i));
        }

        const double estimated = hll.estimate();

        std::cout << "Duplicate client test:\n";
        std::cout << "Actual unique clients: 5000\n";
        std::cout << "Estimated: " << estimated << '\n';

        if (std::abs(estimated - 5000.0) / 5000.0 > 0.03)
        {
            throw std::runtime_error(
                "Duplicate clients were not handled correctly.");
        }
    }

    void testClear()
    {
        cevix::HyperLogLog hll(14);

        for (int i = 0; i < 1000; ++i)
        {
            hll.add("client-" + std::to_string(i));
        }

        hll.clear();

        if (hll.estimate() != 0.0)
        {
            throw std::runtime_error(
                "HyperLogLog clear failed.");
        }
    }

    void testMerge()
    {
        cevix::HyperLogLog first;
        cevix::HyperLogLog second;

        std::unordered_set<std::string> exact;

        for (int i = 0; i < 5000; ++i)
        {
            std::string client = "client-" + std::to_string(i);

            first.add(client);
            exact.insert(client);
        }

        for (int i = 3000; i < 8000; ++i)
        {
            std::string client = "client-" + std::to_string(i);

            second.add(client);
            exact.insert(client);
        }

        first.merge(second);

        double actual = static_cast<double>(exact.size());
        double estimated = first.estimate();

        double error = std::abs(estimated - actual) / actual;

        std::cout << "Merge test:\n";
        std::cout << "Actual unique clients: " << actual << '\n';
        std::cout << "Estimated unique clients: " << estimated << '\n';
        std::cout << "Error: " << error * 100.0 << "%\n";

        assert(error <= 0.03);
    }

    void testMergeDifferentPrecision()
    {
        cevix::HyperLogLog first(10);
        cevix::HyperLogLog second(14);

        bool exceptionThrown = false;

        try
        {
            first.merge(second);
        }
        catch (const std::invalid_argument &)
        {
            exceptionThrown = true;
        }

        assert(exceptionThrown);
    }

}

int main()
{
    try
    {
        testRegisterCount();
        testEmptyEstimate();
        testUniqueClients();
        testDuplicateClients();
        testClear();
        testMerge();
        testMergeDifferentPrecision();

        std::cout << "\nAll HyperLogLog tests passed.\n";

        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << "Test failed: "
                  << error.what() << '\n';

        return 1;
    }
}
