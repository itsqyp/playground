
#pragma once

#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace cevix
{
    class MetricsRegistry
    {
    public:
        using Labels = std::map<std::string, std::string>;

        void incrementCounter(
            const std::string &name,
            const std::string &help,
            const Labels &labels = {},
            double amount = 1.0);

        void setGauge(
            const std::string &name,
            const std::string &help,
            double value,
            const Labels &labels = {});

        void observeHistogram(
            const std::string &name,
            const std::string &help,
            double value,
            const Labels &labels = {});

        std::string render() const;

    private:
        struct Sample
        {
            Labels labels;
            double value = 0.0;
        };

        struct HistogramSample
        {
            Labels labels;
            std::vector<std::uint64_t> bucketCounts;
            std::uint64_t count = 0;
            double sum = 0.0;
        };

        struct MetricFamily
        {
            std::string help;
            std::string type;

            std::vector<Sample> samples;
            std::vector<HistogramSample> histogramSamples;
        };

        static const std::vector<double> &histogramBuckets();

        static std::string escapeLabelValue(const std::string &value);
        static std::string formatLabels(
            const Labels &labels,
            const std::string &extraLabel = "",
            const std::string &extraValue = "");

        void validateMetric(
            const std::string &name,
            const std::string &help,
            const std::string &type);

        mutable std::mutex mutex_;
        std::map<std::string, MetricFamily> metrics_;
    };
}
