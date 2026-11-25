#include "benchmark.hpp"
#include "io.hpp"
#include "options.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QTemporaryDir>
#include <algorithm>
#include <array>
#include <tuple>

using namespace Qt::StringLiterals;

namespace studio {
namespace {

void push(std::vector<Candidate>& result, const Text& name, QJsonObject values)
{
    if (!std::ranges::any_of(result, [&](const Candidate& candidate) { return candidate.options.values == values; })) {
        result.push_back({name, parseOptions(values)});
    }
}

} // namespace

std::vector<Candidate> benchmarkCandidates(BenchmarkMode mode, const EncoderOptions& base,
    const QStringList& profiles, const QList<unsigned>& levels)
{
    std::vector<Candidate> result;
    if (mode == BenchmarkMode::profiles) {
        if (profiles.empty() || profiles.size() > 64) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Specify 1–64 advanced profiles."))};
        }
        for (const auto& path : profiles) {
            push(result, QFileInfo(path).completeBaseName(), loadProfile(path).values);
        }
        return result;
    }
    if (mode == BenchmarkMode::levels) {
        const auto selected = levels.empty() ? QList<unsigned>{0, 1, 2, 3, 4, 5, 6, 7, 8} : levels;
        for (const auto level : selected) {
            QJsonObject settings{{u"level"_s, int(level)}};
            for (const auto& key : {u"threads"_s, u"subset"_s, u"verify"_s, u"padding"_s, u"seek-seconds"_s}) {
                if (base.values.contains(key)) {
                    settings.insert(key, base.values.value(key));
                }
            }
            push(result, coreText(QT_TRANSLATE_NOOP("StudioCore", "Level %1")).arg(level), std::move(settings));
        }
        return result;
    }

    push(result, coreText(QT_TRANSLATE_NOOP("StudioCore", "Current settings")), base.values);
    QJsonObject higher{{u"level"_s, 8}};
    for (const auto& key : {u"threads"_s, u"subset"_s, u"verify"_s, u"padding"_s, u"seek-seconds"_s}) {
        if (base.values.contains(key)) {
            higher.insert(key, base.values.value(key));
        }
    }
    push(result, coreText(QT_TRANSLATE_NOOP("StudioCore", "Level 8")), higher);
    for (const auto block : {2048, 4096, 4608, 1152, 1024, 3072, 2304, 1536}) {
        auto variant = higher;
        variant.insert(u"block-size"_s, block);
        variant.insert(u"exhaustive"_s, true);
        variant.insert(u"rice-max"_s, 8);
        variant.insert(u"apodization"_s, u"subdivide_tukey(5)"_s);
        push(result, coreText(QT_TRANSLATE_NOOP("StudioCore", "Block %1 · exhaustive LPC")).arg(block), variant);
        variant.insert(u"apodization"_s, u"tukey(0.5);hann;blackman"_s);
        variant.insert(u"qlp-search"_s, true);
        push(result, coreText(QT_TRANSLATE_NOOP("StudioCore", "Block %1 · QLP search")).arg(block), variant);
    }
    return result;
}

Benchmark benchmark(const QString& input, const std::vector<Candidate>& candidates,
    unsigned maxTrials, unsigned seconds, BatchLimits limits, const Control& control,
    const std::function<void(std::size_t, std::size_t)>& completed)
{
    if (maxTrials < 1 || maxTrials > 64 || seconds < 1 || seconds > 3600 || candidates.empty()) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "A benchmark needs at least one candidate, with limits of 1–64 trials and 1–3600 seconds."))};
    }
    auto budget = control;
    const auto requested = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    budget.deadline = control.deadline ? std::min(*control.deadline, requested) : requested;
    QFile snapshot;
    budget.check();
    detail::openSource(snapshot, input); // 在整輪比較期間維持原始檔案的唯讀共享鎖。
    QTemporaryDir temp(QDir::tempPath() + u"/FLAC-Studio-benchmark-XXXXXX"_s);
    if (!temp.isValid()) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot create a temporary benchmark folder."))};
    }

    Benchmark report;
    report.input = input;
    report.inputBytes = snapshot.size();
    const auto count = std::min(candidates.size(), std::size_t(maxTrials));
    report.trials.reserve(count);
    QByteArray expectedPcm;
    for (std::size_t i = 0; i < count; ++i) {
        Trial trial{candidates[i], {}, {}};
        try {
            budget.check();
            (void)parallelFileCount(trial.candidate.options, limits);
            const auto destination = temp.filePath(u"trial-%1.flac"_s.arg(i + 1));
            auto encoded = convert(input, destination, trial.candidate.options, budget);
            if (!QFile::remove(destination)) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot remove the temporary benchmark file."))};
            }
            if (expectedPcm.isEmpty()) {
                expectedPcm = encoded.pcm.pcmSha256;
            }
            if (expectedPcm != encoded.pcm.pcmSha256) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "This candidate differs in PCM SHA-256 from earlier trials."))};
            }
            encoded.output.clear();
            trial.result = std::move(encoded);
            if (!report.best || std::tie(trial.result->outputBytes, trial.result->encodeTime) <
                std::tie(report.trials[*report.best].result->outputBytes, report.trials[*report.best].result->encodeTime)) {
                report.best = i;
            }
        } catch (const Cancelled&) {
            report.cancelled = true;
            break;
        } catch (const Error& error) {
            if (std::chrono::steady_clock::now() >= *budget.deadline) {
                report.timedOut = true;
                break;
            }
            trial.error = error.message;
        }
        report.trials.push_back(std::move(trial));
        if (completed) {
            completed(report.trials.size(), count);
        }
    }
    return report;
}

double encodeSpeed(const Conversion& result)
{
    const auto elapsed = encodeMilliseconds(result) / 1000.0;
    return elapsed > 0 ? double(result.pcm.info.frames) / result.pcm.info.spec.rate / elapsed : 0.0;
}

QJsonObject toJson(const Benchmark& report)
{
    QJsonArray rows;
    for (const auto& trial : report.trials) {
        QJsonObject row{{u"name"_s, trial.candidate.name.legacy()},
                        {u"encoder"_s, trial.candidate.options.values}, {u"error"_s, trial.error.legacy()}};
        if (const auto& item = trial.result) {
            row.insert(u"output_bytes"_s, item->outputBytes);
            row.insert(u"output_metadata_bytes"_s, item->pcm.info.metadataBytes);
            row.insert(u"saved_bytes"_s, report.inputBytes - item->outputBytes);
            row.insert(u"output_percent"_s, double(item->outputBytes) * 100.0 / double(report.inputBytes));
            row.insert(u"encode_ms"_s, encodeMilliseconds(*item));
            row.insert(u"speed_x"_s, encodeSpeed(*item));
            row.insert(u"pcm_sha256"_s, QString::fromLatin1(item->pcm.pcmSha256.toHex()));
            row.insert(u"pcm_equal"_s, true);
        } else {
            row.insert(u"pcm_equal"_s, false);
        }
        rows.append(row);
    }
    return {{u"input"_s, report.input}, {u"input_bytes"_s, report.inputBytes},
        {u"best_index"_s, report.best ? QJsonValue(qint64(*report.best)) : QJsonValue()},
        {u"timed_out"_s, report.timedOut}, {u"cancelled"_s, report.cancelled}, {u"trials"_s, rows}};
}

} // namespace studio
