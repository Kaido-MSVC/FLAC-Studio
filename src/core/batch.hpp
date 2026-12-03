#pragma once

#include "audio.hpp"
#include <vector>

namespace studio {

struct Source {
    QString path;
    QString relativeDirectory;
};

std::vector<Source> collectFolder(const QString& folder, bool recursive,
                                  const Control& control = {});

enum class Collision { report, suffix };
enum class JobState { succeeded, failed, cancelled };

struct BatchJob {
    QString input;
    QString output;
    Text planningError;
    std::optional<Format> outputFormat;
};

std::vector<BatchJob> planBatch(const std::vector<Source>& sources, const QString& folder,
    Format target, bool preserveFolders, Collision collision, const Control& control = {});

struct BatchLimits {
    unsigned files = 2;
    unsigned cpu{};
    unsigned memoryMiB = 1024;
};

struct BatchResult {
    BatchJob job;
    JobState state{};
    Text error;
    std::optional<Conversion> conversion;
};

struct BatchCallbacks {
    std::function<void(std::size_t, Progress)> progress;
    std::function<void(std::size_t, const BatchResult&, std::size_t)> completed;
};

unsigned availableCpu();
unsigned estimatedMemoryMiB(const EncoderOptions& options);
unsigned parallelFileCount(const EncoderOptions& options, BatchLimits limits);
std::vector<BatchResult> runBatch(const std::vector<BatchJob>& jobs,
    const EncoderOptions& options, BatchLimits limits, const Control& control = {},
    const BatchCallbacks& callbacks = {});

} // namespace studio
