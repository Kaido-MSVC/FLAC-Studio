#include "batch.hpp"
#include "io.hpp"
#include "options.hpp"

#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>

using namespace Qt::StringLiterals;

namespace studio {
namespace {

constexpr std::size_t itemLimit = 20000;

QString directoryPath(const QString& path)
{
    if (path.isEmpty() || path.contains(QChar::Null)) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Choose a valid folder."))};
    }
    return QDir::fromNativeSeparators(QFileInfo(path).absoluteFilePath());
}

QString containedFolder(const QString& root, const QString& relative)
{
    if (relative.isEmpty() || relative == u".") {
        return root;
    }
    for (const auto& part : QDir::fromNativeSeparators(relative).split(u'/')) {
        if (part.isEmpty() || part == u"." || part == u".." || part.contains(u':') ||
            part.endsWith(u'.') || part.endsWith(u' ') || part.contains(QChar::Null)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The relative source folder name is invalid."))};
        }
    }
    const auto path = QDir(root).filePath(relative);
    const detail::DirectoryPathLock lock(path, true);
    return path;
}

bool taken(const QString& path)
{
    const QFileInfo info(path);
    return info.exists() || info.isSymLink() || info.isJunction();
}

} // namespace

std::vector<Source> collectFolder(const QString& folder, bool recursive, const Control& control)
{
    const auto rootPath = directoryPath(folder);
    const QDir root(rootPath);
    QStringList pending{rootPath};
    std::vector<Source> result;
    std::size_t visited = 0;
    while (!pending.isEmpty()) {
        control.check();
        const auto path = pending.takeLast();
        const detail::DirectoryPathLock lock(path, false, true);
        const QDir dir(path);
        const auto relative = root.relativeFilePath(path);
        lock.visitEntries([&](QString name, bool isDirectory, bool isReparsePoint) {
            control.check();
            if (++visited > itemLimit) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The source folder contains more than 20,000 entries. Narrow the search."))};
            }
            if (isReparsePoint) {
                return;
            }
            if (isDirectory) {
                if (recursive) {
                    pending.append(dir.filePath(name));
                }
                return;
            }
            const auto suffix = QFileInfo(name).suffix();
            if (formatFromSuffix(suffix) || isTakSuffix(suffix)) {
                result.push_back({dir.filePath(name), relative == u"." ? QString{} : relative});
            }
        });
    }
    std::ranges::sort(result, [](const Source& a, const Source& b) {
        return QString::compare(a.path, b.path, Qt::CaseInsensitive) < 0;
    });
    return result;
}

std::vector<BatchJob> planBatch(const std::vector<Source>& sources, const QString& folder,
    Format target, bool preserveFolders, Collision collision, const Control& control)
{
    control.check();
    if (sources.empty() || sources.size() > itemLimit) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "A batch must contain 1–20,000 audio files."))};
    }
    if (target == Format::aifc) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "AIFF-C is supported for input only."))};
    }
    const auto requested = directoryPath(folder);
    const detail::DirectoryPathLock rootLock(requested, true);

    std::vector<BatchJob> jobs;
    jobs.reserve(sources.size());
    QSet<QString> claimed;
    const auto ext = formatExtension(target);
    for (const auto& source : sources) {
        control.check();
        const QFileInfo info(source.path);
        BatchJob job{info.absoluteFilePath(), {}, {}, target};
        try {
            if (!info.isFile() || source.path.isEmpty()) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The source file was not found."))};
            }
            const auto directory = preserveFolders ? containedFolder(requested, source.relativeDirectory) : requested;
            const QDir destination(directory);
            const auto stem = info.completeBaseName();
            const auto nominal = destination.filePath(stem + ext);
            job.output = nominal;
            const auto inUse = [&](const QString& path) {
                return claimed.contains(path.toCaseFolded()) || taken(path);
            };
            if (inUse(job.output)) {
                if (collision == Collision::report) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The output name already exists or conflicts with another queued file."))};
                }
                unsigned suffix = 2;
                do {
                    if (suffix > 10000) {
                        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot find an available output name."))};
                    }
                    job.output = destination.filePath(stem + u"-%1"_s.arg(suffix++) + ext);
                } while (inUse(job.output));
            }
            claimed.insert(job.output.toCaseFolded());
        } catch (const Error& error) {
            job.planningError = error.message;
        }
        jobs.push_back(std::move(job));
    }
    return jobs;
}

unsigned availableCpu() { return std::max(1U, std::thread::hardware_concurrency()); }

unsigned estimatedMemoryMiB(const EncoderOptions& options)
{
    constexpr std::uint64_t mib = 1024 * 1024;
    const auto threads = options.number(u"threads", 1);
    const auto block = std::max(4096U, options.number(u"block-size", 0));
    const auto tasks = threads == 1 ? 1 : 2 * threads + 2;
    // 配額預估涵蓋解碼器、ID3 序列化與核對中的中繼資料，以及多執行緒編碼工作緩衝區。
    const auto encoder = std::uint64_t(block) * (256 + 320 * tasks);
    return 224U + unsigned((encoder + mib - 1) / mib);
}

unsigned parallelFileCount(const EncoderOptions& options, BatchLimits limits)
{
    const auto threads = options.number(u"threads", 1);
    const auto cpu = limits.cpu ? std::min(limits.cpu, availableCpu()) : availableCpu();
    const auto byMemory = limits.memoryMiB / estimatedMemoryMiB(options);
    if (threads > cpu || !byMemory || limits.files < 1 || limits.files > 64) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The CPU or memory budget cannot accommodate one conversion. Adjust the batch limits or encoder settings."))};
    }
    return std::min({limits.files, cpu / threads, byMemory});
}

std::vector<BatchResult> runBatch(const std::vector<BatchJob>& jobs, const EncoderOptions& options,
    BatchLimits limits, const Control& control, const BatchCallbacks& callbacks)
{
    if (jobs.empty()) {
        return {};
    }
    const auto validated = parseOptions(options.values);
    const auto workers = std::min<std::size_t>(jobs.size(), parallelFileCount(validated, limits));
    std::vector<BatchResult> results(jobs.size());
    std::atomic_size_t next{0};
    std::size_t finished = 0;
    std::mutex notifications;
    auto run = [&] {
        for (;;) {
            const auto index = next.fetch_add(1, std::memory_order_relaxed);
            if (index >= jobs.size()) {
                break;
            }
            auto& result = results[index];
            result.job = jobs[index];
            try {
                Control current{control.stop, {}, control.deadline};
                current.check();
                if (!result.job.planningError.isEmpty()) {
                    throw Error{result.job.planningError};
                }
                if (callbacks.progress) {
                    current.progress = [&](Progress state) {
                        std::scoped_lock lock(notifications);
                        callbacks.progress(index, state);
                    };
                }
                result.conversion = convert(result.job.input, result.job.output, validated, current,
                    result.job.outputFormat);
                // 批次報告保留規格與雜湊，避免大量標籤預覽常駐記憶體。
                auto& conversion = *result.conversion;
                conversion.pcm.info.comments.clear();
                const auto bound = [](Messages& messages, qsizetype max) {
                    if (messages.size() > max) {
                        messages.resize(max);
                        return true;
                    }
                    return false;
                };
                const bool omittedMetadata = bound(conversion.pcm.info.metadata, 64);
                const bool omittedWarnings = bound(conversion.warnings, 32);
                if (omittedMetadata || omittedWarnings) {
                    conversion.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Some diagnostics were omitted from this batch result.")));
                }
                conversion.pcm.info.metadata.squeeze();
                conversion.warnings.squeeze();
                result.state = JobState::succeeded;
            } catch (const Cancelled&) {
                result.state = JobState::cancelled;
                result.error = coreText(QT_TRANSLATE_NOOP("StudioCore", "Canceled."));
            } catch (const Error& error) {
                result.state = JobState::failed;
                result.error = error.message;
            } catch (const std::exception& error) {
                if (result.conversion) {
                    // 提交已成功，後續報告配置失敗不能反過來改寫作業結果。
                    result.state = JobState::succeeded;
                } else {
                    result.state = JobState::failed;
                    result.error = coreText(QT_TRANSLATE_NOOP("StudioCore", "Processing failed: %1")).arg(QString::fromUtf8(error.what()));
                }
            }
            if (callbacks.completed) {
                std::scoped_lock lock(notifications);
                callbacks.completed(index, result, ++finished);
            }
        }
    };
    {
        std::vector<std::jthread> pool;
        pool.reserve(workers - 1);
        for (std::size_t i = 1; i < workers; ++i) {
            try {
                pool.emplace_back(run);
            } catch (const std::system_error&) {
                // 仍可由已啟動的工作者在原配額內完成。
                break;
            }
        }
        run();
    }
    return results;
}

} // namespace studio
