#include "options.hpp"
#include "language.hpp"
#include "benchmark.hpp"
#include "flac_edit.hpp"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonArray>
#include <algorithm>
#include <cstdio>
#include <windows.h>

using namespace Qt::StringLiterals;
using namespace studio;

namespace {

class StudioCli {
    Q_DECLARE_TR_FUNCTIONS(StudioCli)
};

Text cliText(const char* source) { return Text("StudioCli", source); }

std::stop_source stop;

BOOL WINAPI controlHandler(DWORD event)
{
    if (event != CTRL_C_EVENT && event != CTRL_BREAK_EVENT) {
        return FALSE;
    }
    stop.request_stop();
    return TRUE;
}

void print(const QString& text, bool error = false)
{
    const auto output = GetStdHandle(error ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
    DWORD mode{};
    if (GetConsoleMode(output, &mode)) {
        for (qsizetype offset = 0; offset < text.size();) {
            auto length = std::min<qsizetype>(8192, text.size() - offset);
            if (offset + length < text.size() && text.at(offset + length - 1).isHighSurrogate()) {
                --length;
            }
            DWORD written{};
            if (!WriteConsoleW(output, text.utf16() + offset, DWORD(length), &written, nullptr) || !written) {
                break;
            }
            offset += written;
        }
        return;
    }
    const auto bytes = text.toUtf8();
    std::fwrite(bytes.constData(), 1, std::size_t(bytes.size()), error ? stderr : stdout);
}

// 終端文字中的來源資料（標籤、路徑、設定檔內容）以可見形式呈現控制字元、行分隔及方向覆寫。
QString visible(const QString& text)
{
    QString result;
    result.reserve(text.size());
    for (const auto character : text) {
        const auto value = character.unicode();
        if (character.category() == QChar::Other_Control || value == 0x2028 || value == 0x2029 ||
            (value >= 0x202a && value <= 0x202e) || (value >= 0x2066 && value <= 0x2069)) {
            result += u"\\u%1"_s.arg(unsigned(value), 4, 16, QChar(u'0'));
        } else {
            result += character;
        }
    }
    return result;
}

QString visible(const Text& text) { return visible(text.display()); }

void json(const QJsonObject& result)
{
    print(QString::fromUtf8(QJsonDocument(result).toJson(QJsonDocument::Indented)));
}

class Usage {
public:
    Text message;
};

unsigned unsignedArg(const QString& text, unsigned min, unsigned max)
{
    bool ok = false;
    const auto value = text.toUInt(&ok);
    if (!ok || value < min || value > max) {
        throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "Expected a value from %1 to %2: %3")).arg(min).arg(max).arg(text)};
    }
    return value;
}

void showPcm(const PcmReport& report)
{
    const auto& info = report.info;
    print(StudioCli::tr("%1 Hz · %2-bit · %n channel(s) · %3 sample frames\nPCM MD5  %4\nPCM SHA-256  %5\n",
                        nullptr, int(info.spec.channels))
        .arg(info.spec.rate).arg(info.spec.bits).arg(info.frames)
        .arg(QString::fromLatin1(report.pcmMd5.toHex()), QString::fromLatin1(report.pcmSha256.toHex())));
    if (report.sourceTakMd5) {
        print((*report.sourceTakMd5).isEmpty() ? StudioCli::tr("TAK source MD5 is absent.") + u'\n'
            : StudioCli::tr("TAK source MD5 verified: %1").arg(QString::fromLatin1(report.sourceTakMd5->toHex())) + u'\n');
    }
    if (report.comparisonTakMd5) {
        print((*report.comparisonTakMd5).isEmpty() ? StudioCli::tr("Comparison TAK MD5 is absent.") + u'\n'
            : StudioCli::tr("Comparison TAK MD5 verified: %1").arg(QString::fromLatin1(report.comparisonTakMd5->toHex())) + u'\n');
    }
    for (const auto& warning : info.warnings) {
        print(visible(warning) + u'\n', true);
    }
}

void showInfo(const AudioInfo& info)
{
    print(StudioCli::tr("%1 · %2 Hz · %3-bit · %n channel(s) · %4 sample frames\nFile size %5 bytes, channel mask 0x%6\n",
                        nullptr, int(info.spec.channels))
        .arg(formatName(info.format))
        .arg(info.spec.rate).arg(info.spec.bits).arg(info.frames)
        .arg(info.fileBytes).arg(info.spec.channelMask, 0, 16));
    if (!info.metadata.empty()) {
        print(displayStrings(info.metadata).join(u" · "_s) + u'\n');
    }
    for (const auto& tag : info.comments) {
        print(visible(tag) + u'\n');
    }
    for (const auto& warning : info.warnings) {
        print(visible(warning) + u'\n', true);
    }
}

EncoderOptions optionsFrom(const QCommandLineParser& parser)
{
    auto values = parser.isSet(u"profile"_s) ? loadProfile(parser.value(u"profile"_s)).values : QJsonObject{};
    if (parser.isSet(u"maximum"_s)) {
        const auto preset = maximumCompression();
        for (auto it = preset.constBegin(); it != preset.constEnd(); ++it) {
            values.insert(it.key(), it.value());
        }
    }
    for (const auto& setting : encoderSettings()) {
        const auto key = QString::fromLatin1(setting.key);
        if (!parser.isSet(key)) {
            continue;
        }
        const auto value = parser.value(key);
        switch (setting.type) {
        case SettingType::number:
            values.insert(key, int(unsignedArg(value, unsigned(setting.min), unsigned(setting.max))));
            break;
        case SettingType::boolean:
            if (value != u"true" && value != u"false") {
                throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "--%1 requires true or false.")).arg(key)};
            }
            values.insert(key, value == u"true");
            break;
        case SettingType::text:
            values.insert(key, value);
            break;
        }
    }
    return parseOptions(values);
}

BatchLimits batchLimitsFrom(const QCommandLineParser& parser)
{
    return {unsignedArg(parser.value(u"jobs"_s), 1, 64), unsignedArg(parser.value(u"cpu"_s), 0, 256),
            unsignedArg(parser.value(u"memory"_s), 16, 65536)};
}

QList<TagChange> tagOptions(const QCommandLineParser& parser)
{
    QList<TagChange> edits;
    for (const auto& [option, mode] : {std::pair{u"set-tag"_s, TagAction::set},
                                     std::pair{u"append-tag"_s, TagAction::append}}) {
        for (const auto& tag : parser.values(option)) {
            const auto split = tag.indexOf(u'=');
            if (split <= 0) {
                throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "Tag values must use KEY=VALUE."))};
            }
            const auto key = tag.first(split);
            const auto value = tag.sliced(split + 1);
            const auto existing = std::ranges::find_if(edits, [&](const TagChange& edit) {
                return edit.action == mode && edit.key.compare(key, Qt::CaseInsensitive) == 0;
            });
            if (existing == edits.end()) {
                edits.append(TagChange{mode, key, {value}});
            } else {
                existing->values.append(value);
            }
        }
    }
    for (const auto& key : parser.values(u"remove-tag"_s)) {
        edits.append(TagChange{TagAction::remove, key, {}});
    }
    if (edits.isEmpty()) {
        throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "Specify at least one tag change."))};
    }
    return edits;
}

QJsonObject metadataResult(const QString& output, const FlacEditResult& result)
{
    return {{u"output"_s, output}, {u"pcm"_s, toJson(result.pcm)},
            {u"audio_sha256"_s, QString::fromLatin1(result.audioSha256.toHex())},
            {u"audio_offset_preserved"_s, result.audioOffsetPreserved}, {u"pcm_equal"_s, true}};
}

std::optional<int> metadataCommand(const QStringList& args, const QCommandLineParser& parser,
                                   const Control& control)
{
    const auto& command = args.first();
    const bool structured = parser.isSet(u"json"_s);
    if ((command == u"tags" || command == u"cover-list") && args.size() == 2) {
        const auto metadata = readAudioMetadata(args[1], control);
        if (command == u"tags") {
            QJsonObject result{{u"tags"_s, QJsonArray::fromStringList(metadata.comments)}};
            if (metadata.readOnly) {
                result.insert(u"read_only"_s, true);
            }
            json(result);
        } else {
            QJsonArray pictures;
            for (const auto& cover : metadata.covers) {
                pictures.append(QJsonObject{{u"index"_s, pictures.size() + 1}, {u"type"_s, qint64(cover.type)},
                    {u"mime"_s, QString::fromLatin1(cover.mime)}, {u"description"_s, cover.description},
                    {u"width"_s, qint64(cover.width)}, {u"height"_s, qint64(cover.height)},
                    {u"bytes"_s, cover.data.size()}});
            }
            json({{u"pictures"_s, pictures}});
        }
        return 0;
    }
    if (command == u"tag-batch" && args.size() >= 2 && parser.isSet(u"output-dir"_s)) {
        const auto jobs = editAudioBatch(args.sliced(1), parser.value(u"output-dir"_s), tagOptions(parser), control);
        QJsonArray items;
        int failed = 0;
        for (const auto& job : jobs) {
            if (job.result) {
                if (structured) {
                    items.append(metadataResult(job.output, *job.result));
                } else {
                    print(StudioCli::tr("Verified and saved %1\n").arg(visible(job.output)));
                }
            } else {
                ++failed;
                if (structured) {
                    items.append(QJsonObject{{u"input"_s, job.source}, {u"error"_s, job.error.legacy()}});
                } else {
                    print(visible(job.source) + u'\n' + visible(job.error) + u'\n', true);
                }
            }
        }
        if (structured) {
            json({{u"items"_s, items}, {u"failed"_s, failed}});
        }
        return failed ? 3 : 0;
    }
    if (command == u"cover-export" && args.size() == 4) {
        const auto metadata = readAudioMetadata(args[1], control);
        const auto index = unsignedArg(args[2], 1, 1024) - 1;
        if (index >= metadata.covers.size()) {
            throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "The picture index is out of range."))};
        }
        exportFlacCover(metadata.covers[index], args[3], control);
        structured ? json({{u"output"_s, args[3]}}) : print(StudioCli::tr("Verified and saved %1\n").arg(visible(args[3])));
        return 0;
    }
    FlacEdit edit;
    if (command == u"tag-edit" && args.size() == 3) {
        edit.tags = tagOptions(parser);
    } else if ((command == u"cover-add" && args.size() == 4) ||
               (command == u"cover-replace" && args.size() == 5) ||
               (command == u"cover-remove" && args.size() == 4)) {
        CoverChange change;
        if (command != u"cover-add") {
            change.index = unsignedArg(args[3], 1, 1024) - 1;
        }
        if (command != u"cover-remove") {
            const auto type = unsignedArg(parser.value(u"picture-type"_s), 0, 20);
            change.image = importFlacCover(args.last(), type, parser.value(u"description"_s));
        }
        edit.covers.append(std::move(change));
    } else {
        return {};
    }
    const auto result = writeAudioEdit(args[1], args[2], edit, control);
    if (structured) {
        json(metadataResult(args[2], result));
    } else {
        print(StudioCli::tr("Verified and saved %1\n").arg(visible(args[2])));
        showPcm(result.pcm);
    }
    return 0;
}

int execute(const QCommandLineParser& parser)
{
    const auto args = parser.positionalArguments();
    if (args.empty()) {
        throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "Specify a command. Use --help for usage."))};
    }
    const auto command = args.first();
    const auto structured = parser.isSet(u"json"_s);
    const Control control{stop.get_token(), {}, {}};
    if (const auto result = metadataCommand(args, parser, control)) {
        return *result;
    }
    if (command == u"info" && args.size() == 2) {
        const auto result = inspect(args[1], control);
        structured ? json(toJson(result)) : showInfo(result);
        return 0;
    }
    if (command == u"verify" && (args.size() == 2 || args.size() == 3)) {
        const auto result = args.size() == 2 ? verify(args[1], control) : compare(args[1], args[2], control);
        if (structured) {
            auto object = toJson(result);
            if (args.size() == 3) {
                object.insert(u"pcm_equal"_s, true);
            }
            json(object);
        } else {
            showPcm(result);
            print(args.size() == 3 ? StudioCli::tr("Sample-by-sample verification passed.\n") : StudioCli::tr("Decoding and available source hash checks passed.\n"));
        }
        return 0;
    }
    const auto outputFormat = [&] {
        const auto name = parser.value(u"format"_s);
        const auto format = name.compare(u"auto", Qt::CaseInsensitive) == 0
            ? std::optional{Format::wavAuto} : formatFromSuffix(name);
        if (!format || *format == Format::aifc) {
            throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "--format requires flac, wav, auto, rf64, bw64, or aiff."))};
        }
        return *format;
    };
    if (command == u"convert" && args.size() == 3) {
        const auto format = parser.isSet(u"format"_s) ? std::optional{outputFormat()} : std::nullopt;
        auto conversionControl = control;
        DWORD consoleMode{};
        if (!structured && GetConsoleMode(GetStdHandle(STD_ERROR_HANDLE), &consoleMode)) {
            conversionControl.progress = [lastPhase = Phase::committing, lastStep = -1](Progress progress) mutable {
                if (!progress.total || progress.phase == Phase::committing) {
                    return;
                }
                const auto step = int(10.0 * (double(std::min(progress.completed, progress.total)) /
                                              double(progress.total)));
                if (progress.phase != lastPhase || step != lastStep) {
                    const auto message = progress.phase == Phase::converting
                        ? StudioCli::tr("Converting %1%") : StudioCli::tr("Verifying %1%");
                    print(message.arg(step * 10) + u'\n', true);
                    lastPhase = progress.phase;
                    lastStep = step;
                }
            };
        }
        const auto result = convert(args[1], args[2], optionsFrom(parser), conversionControl, format);
        if (structured) {
            json(toJson(result));
        } else {
            print(StudioCli::tr("Verified and saved %1\n").arg(visible(result.output)));
            showPcm(result.pcm);
            if (result.verifiedTakMd5) {
                const auto& md5 = *result.verifiedTakMd5;
                print((md5.isEmpty() ? StudioCli::tr("TAK source MD5 is absent.")
                    : StudioCli::tr("TAK source MD5 verified: %1").arg(QString::fromLatin1(md5.toHex()))) + u'\n');
            }
            for (const auto& warning : result.warnings) {
                print(visible(warning) + u'\n', true);
            }
        }
        return 0;
    }
    if (command == u"batch" && args.size() >= 2 && parser.isSet(u"output-dir"_s)) {
        std::vector<Source> inputs;
        for (const auto& arg : args.sliced(1)) {
            if (QFileInfo(arg).isDir()) {
                auto folder = collectFolder(arg, parser.isSet(u"recursive"_s), control);
                inputs.insert(inputs.end(), std::make_move_iterator(folder.begin()), std::make_move_iterator(folder.end()));
            } else {
                inputs.push_back({arg, {}});
            }
            if (inputs.size() > 20000) {
                throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "A batch supports up to 20,000 files."))};
            }
        }
        const auto format = outputFormat();
        const auto limits = batchLimitsFrom(parser);
        auto options = optionsFrom(parser);
        if (format != Format::flac) {
            options = {};
        }
        parallelFileCount(options, limits);
        const auto jobs = planBatch(inputs, parser.value(u"output-dir"_s),
            format, parser.isSet(u"preserve-folders"_s),
            parser.isSet(u"suffix"_s) ? Collision::suffix : Collision::report, control);
        const auto results = runBatch(jobs, options, limits, control);
        int failed = 0;
        int cancelled = 0;
        QJsonArray entries;
        for (const auto& result : results) {
            failed += result.state == JobState::failed;
            cancelled += result.state == JobState::cancelled;
            if (structured) {
                entries.append(toJson(result));
            } else if (result.conversion) {
                print(StudioCli::tr("Done  %1\n").arg(visible(result.job.output)));
                for (const auto& warning : result.conversion->warnings) {
                    print(visible(warning) + u'\n', true);
                }
            } else {
                print(u"%1  %2\n"_s.arg(visible(result.job.input), visible(result.error)), true);
            }
        }
        if (structured) {
            json({{u"items"_s, entries}, {u"failed"_s, failed}, {u"cancelled"_s, cancelled}});
        }
        return cancelled ? 130 : failed ? 3 : 0;
    }
    if (command == u"benchmark" && args.size() == 2) {
        const bool search = parser.isSet(u"search"_s);
        const auto profiles = parser.values(u"candidate"_s);
        if ((search && !profiles.isEmpty()) ||
            (parser.isSet(u"levels"_s) && (search || !profiles.isEmpty()))) {
            throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "Choose one of a level list, automatic search, or profile comparison."))};
        }
        QList<unsigned> levels;
        if (parser.isSet(u"levels"_s)) {
            for (const auto& level : parser.value(u"levels"_s).split(u',')) {
                levels.append(unsignedArg(level, 0, 8));
            }
        }
        const auto mode = search ? BenchmarkMode::search : profiles.empty() ? BenchmarkMode::levels : BenchmarkMode::profiles;
        const auto candidates = benchmarkCandidates(mode, optionsFrom(parser), profiles, levels);
        const auto result = benchmark(args[1], candidates,
            unsignedArg(parser.value(u"trials"_s), 1, 64),
            unsignedArg(parser.value(u"seconds"_s), 1, 3600), batchLimitsFrom(parser), control);
        const auto data = toJson(result);
        if (parser.isSet(u"report"_s)) {
            exportJson(parser.value(u"report"_s), QJsonDocument(data));
        }
        if (structured) {
            json(data);
        } else {
            print(StudioCli::tr("Source: %1 bytes\n").arg(result.inputBytes));
            for (const auto& trial : result.trials) {
                if (const auto& info = trial.result) {
                    print(StudioCli::tr("%1  %2 bytes (%3%)  saved %4 bytes  %5 ms  %6×  PCM verified\n")
                        .arg(visible(trial.candidate.name)).arg(info->outputBytes)
                        .arg(double(info->outputBytes) * 100.0 / double(result.inputBytes), 0, 'f', 2)
                        .arg(result.inputBytes - info->outputBytes)
                        .arg(encodeMilliseconds(*info), 0, 'f', 1).arg(encodeSpeed(*info), 0, 'f', 2));
                } else {
                    print(u"%1  %2\n"_s.arg(visible(trial.candidate.name), visible(trial.error)), true);
                }
            }
            if (result.best) {
                print(StudioCli::tr("Smallest output  %1\n").arg(visible(result.trials[*result.best].candidate.name)));
            }
            if (result.cancelled || result.timedOut) {
                print(result.cancelled ? StudioCli::tr("Benchmark canceled.\n") : StudioCli::tr("Benchmark time limit reached.\n"), true);
            }
        }
        return result.cancelled ? 130 : result.timedOut ? 124 : result.best ? 0 : 3;
    }

    if (command == u"profile-save" && args.size() == 2) {
        saveProfile(args[1], optionsFrom(parser));
        if (structured) {
            json({{u"profile"_s, args[1]}});
        }
        return 0;
    }
    throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "Invalid command, argument count, or required options. Use --help for usage."))};
}

void configure(QCommandLineParser& parser)
{
    parser.setApplicationDescription(StudioCli::tr("FLAC Studio lossless audio tool\n  convert <source> <output.wav|.rf64|.bw64|.flac|.aiff>\n  info <audio>\n  verify <audio> [comparison audio]\n  batch <file or folder>... --output-dir <folder>\n  benchmark <audio> [--levels 0,5,8 | --candidate profile.json | --search]\n  profile-save <profile.json>") +
        u'\n' + StudioCli::tr("TAK input supports FLAC, WAV, RF64, and BW64 output."));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOptions({
        {u"lang"_s, StudioCli::tr("Message language."), u"auto|zh-TW|ja-JP|en-US"_s, u"auto"_s},
        {u"json"_s, StudioCli::tr("Output JSON.")},
        {u"profile"_s, StudioCli::tr("Load an encoder profile."), u"JSON"_s},
        {u"maximum"_s, StudioCli::tr("Use maximum compression settings. Individual options can override them.")},
        {u"output-dir"_s, StudioCli::tr("Batch output folder."), StudioCli::tr("path")},
        {u"recursive"_s, StudioCli::tr("Search source subfolders recursively.")},
        {u"preserve-folders"_s, StudioCli::tr("Preserve the source folder structure.")},
        {u"set-tag"_s, StudioCli::tr("Set an audio tag. Repeat the key for multiple values."), u"KEY=VALUE"_s},
        {u"append-tag"_s, StudioCli::tr("Append a value to an audio tag."), u"KEY=VALUE"_s},
        {u"remove-tag"_s, StudioCli::tr("Remove all values of an audio tag."), u"KEY"_s},
        {u"picture-type"_s, StudioCli::tr("Picture type (FLAC 0–20, TAK 3 or 4)."), u"0–20"_s, u"3"_s},
        {u"description"_s, StudioCli::tr("Description for an imported picture."), u"text"_s},
        {u"suffix"_s, StudioCli::tr("Add a numeric suffix to resolve name conflicts.")},
        {u"format"_s, StudioCli::tr("Output format: flac, wav, auto (WAV or RF64), rf64, bw64, or aiff."), StudioCli::tr("format"), u"flac"_s},
        {u"jobs"_s, StudioCli::tr("Maximum number of concurrent files."), StudioCli::tr("count"), u"2"_s},
        {u"cpu"_s, StudioCli::tr("Batch CPU thread limit. 0 selects automatically."), StudioCli::tr("count"), u"0"_s},
        {u"levels"_s, StudioCli::tr("Comma-separated compression levels to benchmark."), u"0,5,8"_s},
        {u"search"_s, StudioCli::tr("Search for smaller output within the trial and time limits.")},
        {u"candidate"_s, StudioCli::tr("Compare custom profiles. Repeat the option to add more profiles."), u"JSON"_s},
        {u"trials"_s, StudioCli::tr("Maximum benchmark trials."), StudioCli::tr("trials"), u"18"_s},
        {u"seconds"_s, StudioCli::tr("Benchmark time limit."), StudioCli::tr("seconds"), u"120"_s},
        {u"report"_s, StudioCli::tr("Export the benchmark report to a new JSON file."), u"JSON"_s},

        {u"memory"_s, StudioCli::tr("Estimated batch memory budget (MiB)."), u"MiB"_s, u"1024"_s}});
    for (const auto& setting : encoderSettings()) {
        const auto value = setting.type == SettingType::boolean ? u"true|false"_s : StudioCli::tr("value");
        parser.addOption({QString::fromLatin1(setting.key), QCoreApplication::translate("StudioCore", setting.help), value});
    }
    parser.setApplicationDescription(parser.applicationDescription() +
        u"\n  tags <source.flac|.tak>\n  tag-edit <source.flac|.tak> <copy.flac|.tak> --set-tag KEY=VALUE\n"
        "  tag-batch <source.flac|.tak>... --output-dir <folder> --set-tag KEY=VALUE\n"
        "  cover-list <source.flac|.tak>\n  cover-add <source.flac|.tak> <copy.flac|.tak> <image>\n"
        "  cover-replace <source.flac|.tak> <copy.flac|.tak> <index> <image>\n"
        "  cover-remove <source.flac|.tak> <copy.flac|.tak> <index>\n"
        "  cover-export <source.flac|.tak> <index> <image>"_s);
    parser.addPositionalArgument(StudioCli::tr("command"), StudioCli::tr("Operation and file paths."), StudioCli::tr("<command> [files…]"));
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(u"flac-studio-cli"_s);
    QCoreApplication::setApplicationVersion(QStringLiteral(STUDIO_VERSION));
    Translators translators;
    translators.select(Language::system);
    QCommandLineParser initial;
    configure(initial);
    if (!initial.parse(app.arguments())) {
        print(visible(initial.errorText()) + u'\n', true);
        return 2;
    }
    const auto selected = parseLanguage(initial.value(u"lang"_s));
    if (!selected) {
        const auto error = cliText(QT_TRANSLATE_NOOP("StudioCli", "--lang requires auto, zh-TW, ja-JP, or en-US."));
        if (initial.isSet(u"json"_s)) {
            json({{u"error"_s, error.legacy()}, {u"exit_code"_s, 2}});
        } else {
            print(visible(error) + u'\n', true);
        }
        return 2;
    }
    translators.select(*selected);
    QCommandLineParser parser;
    configure(parser);
    if (!parser.parse(app.arguments())) {
        return 2;
    }
    if (parser.isSet(u"help"_s)) {
        print(parser.helpText());
        return 0;
    }
    if (parser.isSet(u"version"_s)) {
        print(u"FLAC Studio %1 · libFLAC %2 · Qt %3\n"_s
            .arg(QCoreApplication::applicationVersion(), codecVersion(), QString::fromLatin1(qVersion())));
        return 0;
    }
    SetConsoleCtrlHandler(controlHandler, TRUE);
    int code = 0;
    Text error;
    try {
        code = execute(parser);
    } catch (const Usage& e) {
        error = e.message;
        code = 2;
    } catch (const Error& e) {
        error = e.message;
        code = 3;
    } catch (const Cancelled&) {
        error = cliText(QT_TRANSLATE_NOOP("StudioCli", "Canceled."));
        code = 130;
    } catch (const std::exception& e) {
        error = cliText(QT_TRANSLATE_NOOP("StudioCli", "Task failed: %1")).arg(QString::fromUtf8(e.what()));
        code = 4;
    }
    SetConsoleCtrlHandler(controlHandler, FALSE);
    if (!error.isEmpty()) {
        if (parser.isSet(u"json"_s)) {
            json({{u"error"_s, error.legacy()}, {u"exit_code"_s, code}});
        } else {
            print(visible(error) + u'\n', true);
        }
    }
    return code;
}
