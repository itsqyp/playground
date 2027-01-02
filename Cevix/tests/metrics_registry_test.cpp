
#include "metrics/metrics_registry.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

int main()
{
    cevix::MetricsRegistry metrics;

    // Counter
    metrics.incrementCounter(
        "cevix_requests_total",
        "Total number of requests");

    metrics.incrementCounter(
        "cevix_requests_total",
        "Total number of requests");

    metrics.incrementCounter(
        "cevix_requests_total",
        "Total number of requests",
        {{"node", "node-1"}},
        3.0);

    // Gauge
    metrics.setGauge(
        "cevix_connected_clients",
        "Currently connected clients",
        5);

    metrics.setGauge(
        "cevix_connected_clients",
        "Currently connected clients",
        8);

    // Histogram
    metrics.observeHistogram(
        "cevix_request_duration_seconds",
        "Request duration in seconds",
        0.02);

    metrics.observeHistogram(
        "cevix_request_duration_seconds",
        "Request duration in seconds",
        0.15);

    const std::string output = metrics.render();

    assert(output.find("# TYPE cevix_requests_total counter") !=
           std::string::npos);

    assert(output.find("cevix_requests_total 2") !=
           std::string::npos);

    assert(output.find("cevix_requests_total{node=\"node-1\"} 3") !=
           std::string::npos);

    assert(output.find("cevix_connected_clients 8") !=
           std::string::npos);

    assert(output.find("# TYPE cevix_request_duration_seconds histogram") !=
           std::string::npos);

    assert(output.find("cevix_request_duration_seconds_count 2") !=
           std::string::npos);

    // Reject negative counter increments.
    bool rejected = false;

    try
    {
        metrics.incrementCounter(
            "cevix_requests_total",
            "Total number of requests",
            {},
            -1.0);
    }
    catch (const std::invalid_argument &)
    {
        rejected = true;
    }

    assert(rejected);

    std::cout << output << std::endl;
    std::cout << "Metrics registry tests passed." << std::endl;

    return 0;
}
