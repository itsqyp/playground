
#include "metrics/metrics_registry.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace cevix
{
    const std::vector<double> &MetricsRegistry::histogramBuckets()
    {
        static const std::vector<double> buckets = {
            0.005,
            0.01,
            0.025,
            0.05,
            0.1,
            0.25,
            0.5,
            1.0,
            2.5,
            5.0,
            10.0};

        return buckets;
    }

    void MetricsRegistry::validateMetric(
        const std::string &name,
        const std::string &help,
        const std::string &type)
    {
        if (name.empty())
            throw std::invalid_argument("Metric name cannot be empty");

        if (help.empty())
            throw std::invalid_argument("Metric help cannot be empty");

        auto it = metrics_.find(name);

        if (it != metrics_.end())
        {
            if (it->second.type != type)
                throw std::invalid_argument("Metric type mismatch");

            if (it->second.help != help)
                throw std::invalid_argument("Metric help mismatch");
        }
        else
        {
            MetricFamily family;
            family.help = help;
            family.type = type;

            metrics_.emplace(name, std::move(family));
        }
    }

    void MetricsRegistry::incrementCounter(
        const std::string &name,
        const std::string &help,
        const Labels &labels,
        double amount)
    {
        if (!std::isfinite(amount) || amount < 0.0)
            throw std::invalid_argument("Counter increment must be non-negative");

        std::lock_guard<std::mutex> lock(mutex_);

        validateMetric(name, help, "counter");

        auto &samples = metrics_.at(name).samples;

        for (auto &sample : samples)
        {
            if (sample.labels == labels)
            {
                sample.value += amount;
                return;
            }
        }

        samples.push_back({labels, amount});
    }

    void MetricsRegistry::setGauge(
        const std::string &name,
        const std::string &help,
        double value,
        const Labels &labels)
    {
        if (!std::isfinite(value))
            throw std::invalid_argument("Gauge value must be finite");

        std::lock_guard<std::mutex> lock(mutex_);

        validateMetric(name, help, "gauge");

        auto &samples = metrics_.at(name).samples;

        for (auto &sample : samples)
        {
            if (sample.labels == labels)
            {
                sample.value = value;
                return;
            }
        }

        samples.push_back({labels, value});
    }

    void MetricsRegistry::observeHistogram(
        const std::string &name,
        const std::string &help,
        double value,
        const Labels &labels)
    {
        if (!std::isfinite(value))
            throw std::invalid_argument("Histogram observation must be finite");

        std::lock_guard<std::mutex> lock(mutex_);

        validateMetric(name, help, "histogram");

        auto &samples = metrics_.at(name).histogramSamples;

        for (auto &sample : samples)
        {
            if (sample.labels == labels)
            {
                const auto &buckets = histogramBuckets();

                for (std::size_t i = 0; i < buckets.size(); ++i)
                {
                    if (value <= buckets[i])
                        ++sample.bucketCounts[i];
                }

                ++sample.count;
                sample.sum += value;
                return;
            }
        }

        HistogramSample sample;
        sample.labels = labels;
        sample.bucketCounts.resize(histogramBuckets().size(), 0);
        sample.count = 1;
        sample.sum = value;

        for (std::size_t i = 0; i < histogramBuckets().size(); ++i)
        {
            if (value <= histogramBuckets()[i])
                ++sample.bucketCounts[i];
        }

        samples.push_back(std::move(sample));
    }

    std::string MetricsRegistry::escapeLabelValue(const std::string &value)
    {
        std::string result;

        for (char character : value)
        {
            if (character == '\\')
                result += "\\\\";
            else if (character == '"')
                result += "\\\"";
            else if (character == '\n')
                result += "\\n";
            else
                result += character;
        }

        return result;
    }

    std::string MetricsRegistry::formatLabels(
        const Labels &labels,
        const std::string &extraLabel,
        const std::string &extraValue)
    {
        Labels combined = labels;

        if (!extraLabel.empty())
            combined[extraLabel] = extraValue;

        if (combined.empty())
            return "";

        std::ostringstream output;
        output << "{";

        bool first = true;

        for (const auto &[key, value] : combined)
        {
            if (!first)
                output << ",";

            output << key << "=\""
                   << escapeLabelValue(value) << "\"";

            first = false;
        }

        output << "}";

        return output.str();
    }

    std::string MetricsRegistry::render() const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        std::ostringstream output;
        output << std::setprecision(15);

        for (const auto &[name, family] : metrics_)
        {
            output << "# HELP " << name << " "
                   << family.help << "\n";

            output << "# TYPE " << name << " "
                   << family.type << "\n";

            if (family.type == "histogram")
            {
                const auto &buckets = histogramBuckets();

                for (const auto &sample : family.histogramSamples)
                {
                    for (std::size_t i = 0; i < buckets.size(); ++i)
                    {
                        output << name << "_bucket"
                               << formatLabels(
                                      sample.labels,
                                      "le",
                                      std::to_string(buckets[i]))
                               << " " << sample.bucketCounts[i]
                               << "\n";
                    }

                    output << name << "_bucket"
                           << formatLabels(sample.labels, "le", "+Inf")
                           << " " << sample.count << "\n";

                    output << name << "_sum"
                           << formatLabels(sample.labels)
                           << " " << sample.sum << "\n";

                    output << name << "_count"
                           << formatLabels(sample.labels)
                           << " " << sample.count << "\n";
                }
            }
            else
            {
                for (const auto &sample : family.samples)
                {
                    output << name
                           << formatLabels(sample.labels)
                           << " " << sample.value << "\n";
                }
            }
        }

        return output.str();
    }
}
