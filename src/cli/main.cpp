#include "options.hpp"
#include "language.hpp"
#include "benchmark.hpp"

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
    for (const auto& warning : info.warnings) {
        print(warning.display() + u'\n', true);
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
        QString visible;
        visible.reserve(tag.size());
        for (const auto character : tag) {
            const auto value = character.unicode();
            if (character.category() == QChar::Other_Control || value == 0x2028 || value == 0x2029 ||
                (value >= 0x202a && value <= 0x202e) || (value >= 0x2066 && value <= 0x2069)) {
                visible += u"\\u%1"_s.arg(unsigned(value), 4, 16, QChar(u'0'));
            } else {
                visible += character;
            }
        }
        print(visible + u'\n');
    }
    for (const auto& warning : info.warnings) {
        print(warning.display() + u'\n', true);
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


int execute(const QCommandLineParser& parser)
{
    const auto args = parser.positionalArguments();
    if (args.empty()) {
        throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "Specify a command. Use --help for usage."))};
    }
    const auto command = args.first();
    const auto structured = parser.isSet(u"json"_s);
    const Control control{stop.get_token(), {}, {}};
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
    if (command == u"convert" && args.size() == 3) {
        const auto result = convert(args[1], args[2], optionsFrom(parser), control);
        if (structured) {
            json(toJson(result));
        } else {
            print(StudioCli::tr("Verified and saved %1\n").arg(result.output));
            showPcm(result.pcm);
            for (const auto& warning : result.warnings) {
                print(warning.display() + u'\n', true);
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
        const auto format = formatFromSuffix(parser.value(u"format"_s));
        if (!format || *format == Format::aifc) {
            throw Usage{cliText(QT_TRANSLATE_NOOP("StudioCli", "--format requires flac, wav, or aiff."))};
        }
        const auto limits = batchLimitsFrom(parser);
        auto options = optionsFrom(parser);
        if (*format != Format::flac) {
            options = {};
        }
        parallelFileCount(options, limits);
        const auto jobs = planBatch(inputs, parser.value(u"output-dir"_s),
            *format, parser.isSet(u"preserve-folders"_s),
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
                print(StudioCli::tr("Done  %1\n").arg(result.job.output));
                for (const auto& warning : result.conversion->warnings) {
                    print(warning.display() + u'\n', true);
                }
            } else {
                print(u"%1  %2\n"_s.arg(result.job.input, result.error.display()), true);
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
                        .arg(trial.candidate.name.display()).arg(info->outputBytes)
                        .arg(double(info->outputBytes) * 100.0 / double(result.inputBytes), 0, 'f', 2)
                        .arg(result.inputBytes - info->outputBytes)
                        .arg(encodeMilliseconds(*info), 0, 'f', 1).arg(encodeSpeed(*info), 0, 'f', 2));
                } else {
                    print(u"%1  %2\n"_s.arg(trial.candidate.name.display(), trial.error.display()), true);
                }
            }
            if (result.best) {
                print(StudioCli::tr("Smallest output  %1\n").arg(result.trials[*result.best].candidate.name.display()));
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
    parser.setApplicationDescription(StudioCli::tr("FLAC Studio lossless audio tool\n  convert <source> <output.wav|.flac|.aiff>\n  info <audio>\n  verify <audio> [comparison audio]\n  batch <file or folder>... --output-dir <folder>\n  benchmark <audio> [--levels 0,5,8 | --candidate profile.json | --search]\n  profile-save <profile.json>"));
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
        {u"suffix"_s, StudioCli::tr("Add a numeric suffix to resolve name conflicts.")},
        {u"format"_s, StudioCli::tr("Batch output format: flac, wav, or aiff."), StudioCli::tr("format"), u"flac"_s},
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
        print(initial.errorText() + u'\n', true);
        return 2;
    }
    const auto selected = parseLanguage(initial.value(u"lang"_s));
    if (!selected) {
        const auto error = cliText(QT_TRANSLATE_NOOP("StudioCli", "--lang requires auto, zh-TW, ja-JP, or en-US."));
        if (initial.isSet(u"json"_s)) {
            json({{u"error"_s, error.legacy()}, {u"exit_code"_s, 2}});
        } else {
            print(error.display() + u'\n', true);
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
            print(error.display() + u'\n', true);
        }
    }
    return code;
}
