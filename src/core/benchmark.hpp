#pragma once

#include "report.hpp"

namespace studio {

struct Candidate {
    Text name;
    EncoderOptions options;
};

struct Trial {
    Candidate candidate;
    std::optional<Conversion> result;
    Text error;
};

struct Benchmark {
    QString input;
    qint64 inputBytes{};
    std::vector<Trial> trials;
    std::optional<std::size_t> best;
    bool timedOut{};
    bool cancelled{};
};

enum class BenchmarkMode { levels, search, profiles };

std::vector<Candidate> benchmarkCandidates(BenchmarkMode mode, const EncoderOptions& base,
    const QStringList& profiles = {}, const QList<unsigned>& levels = {});
Benchmark benchmark(const QString& input, const std::vector<Candidate>& candidates,
    unsigned maxTrials, unsigned seconds, BatchLimits limits, const Control& control = {},
    const std::function<void(std::size_t, std::size_t)>& completed = {});
double encodeMilliseconds(const Conversion& result);
double encodeSpeed(const Conversion& result);
QJsonObject toJson(const Benchmark& report);

} // namespace studio
