#include "options.hpp"
#include "batch.hpp"
#include "io.hpp"
#include "flac_edit.hpp"
#include "playback.hpp"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QThread>
#include <QTemporaryDir>
#include <array>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>

using namespace Qt::StringLiterals;
using namespace studio;

namespace {

void require(bool condition, const char* reason)
{
    if (!condition) {
        std::fprintf(stderr, "%s\n", reason);
        std::exit(1);
    }
}

void append(QByteArray& bytes, std::uint32_t value, unsigned width)
{
    for (unsigned i = 0; i < width; ++i) {
        bytes.append(char((value >> (i * 8)) & 255));
    }
}

void writeFile(const QString& path, QByteArrayView bytes)
{
    QFile file(path);
    require(file.open(QIODevice::WriteOnly | QIODevice::NewOnly), "create test fixture");
    require(file.write(bytes.data(), bytes.size()) == bytes.size(), "write test fixture");
}

QByteArray readFile(const QString& path)
{
    QFile file(path);
    require(file.open(QIODevice::ReadOnly), "read fixture");
    return file.readAll();
}

QByteArray fixture(const QString& path, unsigned bits, unsigned channels, unsigned rate,
                   unsigned frames, std::uint32_t seed, unsigned tag = 1)
{
    const auto width = (bits + 7) / 8;
    const auto align = width * channels;
    const auto size = align * frames;
    const bool extended = channels > 2;
    QByteArray wav("RIFF", 4);
    append(wav, (extended ? 60U : 36U) + size + (size & 1), 4);
    wav.append("WAVEfmt ", 8);
    append(wav, extended ? 40 : 16, 4);
    append(wav, extended ? 0xfffe : tag, 2);
    append(wav, channels, 2);
    append(wav, rate, 4);
    append(wav, rate * align, 4);
    append(wav, align, 2);
    append(wav, bits, 2);
    if (extended) {
        append(wav, 22, 2);
        append(wav, bits, 2);
        append(wav, 0x60f, 4);
        wav.append("\x01\x00\x00\x00\x00\x00\x10\x00\x80\x00\x00\xaa\x00\x38\x9b\x71", 16);
    }
    wav.append("data", 4);
    append(wav, size, 4);
    QByteArray pcm;
    std::mt19937 random(seed);
    for (unsigned i = 0; i < frames * channels; ++i) {
        const auto sample = i < 2 ? std::uint32_t(i ? 0x7fffffffU : 0x80000000U) >> (32 - bits)
                                 : std::uint32_t(random());
        append(pcm, sample, width);
        append(wav, sample + (width == 1 ? 128U : 0U), width);
    }
    if (size & 1) {
        wav.append('\0');
    }
    writeFile(path, wav);
    return QCryptographicHash::hash(pcm, QCryptographicHash::Md5);
}

template<class F>
void reject(F&& action, const char* context)
{
    try {
        action();
    } catch (const Error&) {
        return;
    }
    require(false, context);
}

void testReadFailure(const QString& path)
{
    class ReadFailure final : public QFile {
    public:
        using QFile::QFile;
        bool failed{};
    protected:
        qint64 readData(char* data, qint64 size) override
        {
            return failed ? -1 : QFile::readData(data, size);
        }
    } file(path);
    require(file.open(QIODevice::ReadOnly | QIODevice::Unbuffered), "open read failure fixture");
    const Control control{};
    auto reader = detail::openReader(file, control);
    require(!reader->next().empty(), "decode first FLAC block");
    file.failed = true;
    reject([&] {
        while (!reader->next().empty()) {}
    }, "FLAC reader did not report an I/O failure");
}

void appendBe(QByteArray& bytes, std::uint32_t n, unsigned width)
{
    for (unsigned i = width; i > 0; --i) {
        bytes.append(char((n >> ((i - 1) * 8)) & 255));
    }
}

QByteArray metadataBlock(unsigned type, const QByteArray& bytes)
{
    QByteArray result(1, char(type));
    appendBe(result, unsigned(bytes.size()), 3);
    return result + bytes;
}

std::map<unsigned, QByteArray> readBlocks(const QByteArray& flac, qsizetype* audioStart = nullptr)
{
    qsizetype pos = 4;
    std::map<unsigned, QByteArray> result;
    bool last = false;
    while (!last) {
        const auto* p = reinterpret_cast<const unsigned char*>(flac.constData() + pos);
        last = (p[0] & 0x80) != 0;
        const auto bytes = (unsigned(p[1]) << 16) | (unsigned(p[2]) << 8) | unsigned(p[3]);
        result[p[0] & 0x7f] = flac.mid(pos + 4, bytes);
        pos += 4 + bytes;
    }
    if (audioStart) {
        *audioStart = pos;
    }
    return result;
}

void testMetadata(const QString& root, const QString& source)
{
    const auto original = readFile(source);
    qsizetype audioStart{};
    const auto blocks = readBlocks(original, &audioStart);
    QByteArray comments;
    const QByteArray vendor("FLAC fixture");
    append(comments, unsigned(vendor.size()), 4);
    comments.append(vendor);
    append(comments, 3, 4);
    for (const QByteArray& line : {QByteArray("TITLE=\xe6\xb8\xac\xe8\xa9\xa6"),
                                   QByteArray("REPLAYGAIN_TRACK_GAIN=-3.25 dB"),
                                   QByteArray("WAVEFORMATEXTENSIBLE_CHANNEL_MASK=0x5")}) {
        append(comments, unsigned(line.size()), 4);
        comments.append(line);
    }

    QByteArray picture;
    const QByteArray png = QByteArray::fromBase64("iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+a0ioAAAAASUVORK5CYII=");
    appendBe(picture, 3, 4);
    appendBe(picture, 9, 4);
    picture.append("image/png");
    appendBe(picture, 0, 4);
    for (const unsigned n : {1, 1, 8, 0}) {
        appendBe(picture, n, 4);
    }
    appendBe(picture, unsigned(png.size()), 4);
    picture.append(png);
    QByteArray cue(395, '\0');
    cue.append(char(2));
    cue.append(QByteArray(8, '\0'));
    cue.append(char(1));
    cue.append(QByteArray(26, '\0'));
    cue.append(char(1));
    cue.append(QByteArray(8, '\0'));
    cue.append(char(1));
    cue.append(QByteArray(3, '\0'));
    cue.append(QByteArray(4, '\0'));
    appendBe(cue, 24999, 4);
    cue.append('\xff');
    cue.append(QByteArray(27, '\0'));

    const QByteArray application("testopaque-app-data");
    auto seek = blocks.at(3);
    seek[15] = char(0x73); // 輸入索引刻意使用失效的串流位移。
    QByteArray tagged("fLaC");
    tagged += metadataBlock(0, blocks.at(0)) + metadataBlock(3, seek) + metadataBlock(4, comments) +
        metadataBlock(5, cue) + metadataBlock(6, picture) + metadataBlock(2, application) +
        metadataBlock(1, QByteArray(765, '\0')) + metadataBlock(0x80 + 7, "unknown") + original.sliced(audioStart);
    const auto input = root + u"/標籤.flac"_s;
    writeFile(input, tagged);
    const auto output = root + u"/標籤重壓.flac"_s;
    const auto wav = root + u"/標籤解碼.wav"_s;
    const auto options = parseOptions({{u"level"_s, 8}, {u"subset"_s, false},
        {u"block-size"_s, 2048}, {u"lpc-order"_s, 16}, {u"qlp-precision"_s, 12},
        {u"rice-min"_s, 1}, {u"rice-max"_s, 6}, {u"exhaustive"_s, true},
        {u"apodization"_s, u"hann;partial_tukey(3);subdivide_tukey(3/0.4)"_s}, {u"padding"_s, 123}});
    reject([&] { convert(input, output); }, "custom mask flagged as streamable");
    const auto result = convert(input, output, options);
    require(result.pcm.info.spec.channelMask == 5, "channel mask not retained");
    require(result.pcm.info.comments.size() == 3 &&
        result.pcm.info.comments[1] == u"REPLAYGAIN_TRACK_GAIN=-3.25 dB", "Vorbis or ReplayGain tags missing");
    const auto written = readBlocks(readFile(output));
    require(written.at(6) == picture && written.at(5) == cue &&
        written.at(2) == application && written.at(1).size() == 123 && !written.contains(7),
        "metadata not preserved as expected");
    require(written.at(3) != seek, "stale seek offset retained");
    require(!result.warnings.empty(), "expected warnings");
    require(convert(output, wav).pcm.info.spec.channelMask == 5, "WAV header custom mask");
    const auto profile = root + u"/進階.json"_s;
    saveProfile(profile, options);
    require(loadProfile(profile).values == options.values, "profile did not round-trip");
    reject([] { parseOptions({{u"apodization"_s, u"bogus;hann"_s}}); }, "unknown window accepted");
    reject([] { parseOptions({{u"block-size"_s, 15}}); }, "invalid block size accepted");
    reject([] { parseOptions({{u"exhaustive"_s, 1}}); }, "invalid boolean accepted");
}


void testBatch(const QString& root, const QString& wav)
{
    const auto inputRoot = root + u"/批次來源"_s;
    const auto outputRoot = root + u"/批次輸出"_s;
    require(QDir().mkpath(inputRoot + u"/甲"_s) && QDir().mkpath(inputRoot + u"/乙"_s), "batch folders");
    const auto a = inputRoot + u"/甲/同名.wav"_s;
    const auto b = inputRoot + u"/乙/同名.wav"_s;
    fixture(a, 24, 2, 48000, 500019, 42);
    require(QFile::copy(wav, b), "batch fixture");
    require(collectFolder(inputRoot, false).empty(), "unexpected recursion");
    const auto files = collectFolder(inputRoot, true);
    require(files.size() == 2, "missing recursive inputs");
    const auto jobs = planBatch(files, outputRoot, Format::flac, true, Collision::report);
    require(jobs[0].output.contains(u"/" + files[0].relativeDirectory + u"/") && jobs[1].output.contains(u"/" + files[1].relativeDirectory + u"/"), "directory layout");
    const auto options = parseOptions({{u"threads"_s, 2}, {u"level"_s, 8}, {u"block-size"_s, 576}});
    const auto results = runBatch(jobs, options, {.files = 2, .cpu = 4, .memoryMiB = 512});
    require(results[0].state == JobState::succeeded && results[1].state == JobState::succeeded, "threaded batch");
    require(compare(jobs[0].input, jobs[0].output).pcmMd5 == results[0].conversion->pcm.pcmMd5, "threaded PCM consistency");
    const auto flat = planBatch(files, outputRoot, Format::flac, false, Collision::suffix);
    require(flat[0].output != flat[1].output && flat[1].output.endsWith(u"-2.flac"), "collision suffix");
    const auto conflict = planBatch(files, outputRoot, Format::flac, true, Collision::report);
    require(!conflict[0].planningError.isEmpty() && !conflict[1].planningError.isEmpty(), "collision policy");
    require(parallelFileCount(options, {.files = 8, .cpu = 2, .memoryMiB = 256}) == 1, "resource budget");
    reject([&] { parallelFileCount(options, {.cpu = 1}); }, "CPU limit ignored");
    reject([&] { parallelFileCount(options, {.memoryMiB = 16}); }, "memory limit ignored");

    std::stop_source stop;
    const auto cancelled = runBatch(flat, options, {.files = 1, .cpu = 4}, {stop.get_token(), {}, {}},
        {[&](std::size_t, Progress progress) {
            if (progress.phase == Phase::converting && progress.completed > 8192) {
                stop.request_stop();
            }
        }, {}});
    require(cancelled[0].state == JobState::cancelled && cancelled[1].state == JobState::cancelled,
        "active or queued cancellation");
    require(!QFile::exists(flat[0].output) && !QFile::exists(flat[1].output), "cancelled batch output");
    require(QDir(outputRoot).entryList({u"*.part"_s}, QDir::Files | QDir::Hidden).isEmpty(), "batch temporary file leaked");
}


void testLongPath(const QString& root, const QString& wav)
{
    auto folder = root;
    for (unsigned i = 0; i < 5; ++i) {
        folder += u"/深層日本語-"_s + QString(40, u'x') + QString::number(i);
    }
    const auto path = folder + u"/無損.flac"_s;
    require(path.size() > 260 && QDir().mkpath(folder), "create long path fixture");
    const auto encoded = convert(wav, path);
    require(encoded.pcm.pcmMd5 == compare(wav, path).pcmMd5, "long path conversion");
}


void testForcedExit(const QString& root, const QString& input)
{
    const auto output = root + u"/強制終止.flac"_s;
    QProcess child;
    child.start(QCoreApplication::applicationFilePath(), {u"--hold-temp"_s, input, output});
    require(child.waitForStarted(5000) && child.waitForReadyRead(5000), "child did not reach conversion");
    require(child.readAllStandardOutput().contains("ready"), "child did not hold a live temporary file");
    require(!QDir(root).entryList({u"*.part"_s}, QDir::Files | QDir::Hidden).isEmpty(), "temporary file absent");
    child.kill();
    require(child.waitForFinished(5000), "child did not terminate");
    require(!QFile::exists(output), "forced exit committed output");
    require(QDir(root).entryList({u"*.part"_s}, QDir::Files | QDir::Hidden).isEmpty(), "forced exit leaked temporary file");
}


void checkPlayback(const QString& path, const QByteArray& expected, unsigned frameBytes)
{
    const auto before = readFile(path);
    PlaybackSource player(path);
    const auto total = player.info().frames;
    QByteArray decoded;
    for (auto pcm = player.nextPcm(); !pcm.isEmpty(); pcm = player.nextPcm()) {
        decoded += pcm;
    }
    require(decoded == expected, "playback PCM differs from independently expanded source");
    require(player.seekFrame(0), "rewind after playback");
    for (const auto frame : {total - 1, total / 2, std::uint64_t(1), total / 3, std::uint64_t(0)}) {
        require(player.seekFrame(frame), "playback frame seek failed");
        const auto pcm = player.nextPcm();
        require(!pcm.isEmpty() && pcm == expected.sliced(qsizetype(frame * frameBytes), pcm.size()),
            "playback seek did not start on the requested frame");
    }
    require(readFile(path) == before, "playback modified the source");
}

void checkLargePlayback(const QString& wavePath, const QString& flacPath)
{
    PlaybackSource wave(wavePath);
    PlaybackSource flac(flacPath);
    const auto total = wave.info().frames;
    require(isWaveFormat(wave.info().format) && wave.info().fileBytes > (qint64(1) << 32) &&
        wave.info().spec == flac.info().spec && (!flac.info().frames || total == flac.info().frames),
        "large playback fixture pair does not describe the same audio");
    require(flac.info().frames, "large playback seek requires the FLAC total in STREAMINFO");
    for (const auto frame : {total / 2 + 32768, total - 3, total / 4, total / 2 + 17, total - 1, std::uint64_t(0)}) {
        require(wave.seekFrame(frame) && flac.seekFrame(frame), "large playback seek failed");
        const auto a = wave.nextPcm();
        const auto b = flac.nextPcm();
        const auto length = std::min(a.size(), b.size());
        require(length > 0 && a.first(length) == b.first(length), "large playback seek is not sample-exact");
        std::printf("frame=%llu compared_pcm_bytes=%lld\n", static_cast<unsigned long long>(frame),
            static_cast<long long>(length));
    }
}

void run(const QString& root)
{
    constexpr std::array configs{
        std::array{8U, 1U, 44100U}, std::array{16U, 2U, 48000U},
        std::array{24U, 2U, 96000U}, std::array{32U, 2U, 192000U},
        std::array{24U, 6U, 48000U}};
    unsigned index = 0;
    for (const auto [bits, channels, rate] : configs) {
        const auto stem = root + u"/音訊 日本語 ♪ %1"_s.arg(index);
        const auto wav = stem + u".wav"_s;
        const auto flac = stem + u".flac"_s;
        const auto roundtrip = stem + u"-解碼.wav"_s;
        const auto recompressed = stem + u"-重壓.flac"_s;
        const auto expected = fixture(wav, bits, channels, rate, 24999, index);
        const auto original = readFile(wav);
        const auto first = convert(wav, flac, parseOptions({{u"level"_s, int(index * 2)}}));
        require(first.pcm.pcmMd5 == expected && first.pcm.info.streamMd5 == expected, "independent PCM MD5");
        require(first.pcm.info.spec.bits == bits && first.pcm.info.spec.rate == rate &&
            first.pcm.info.spec.channels == channels && first.pcm.info.frames == 24999, "PCM properties");
        require(convert(flac, roundtrip).pcm.pcmSha256 == first.pcm.pcmSha256, "FLAC to WAV");
        require(convert(flac, recompressed).pcm.pcmSha256 == first.pcm.pcmSha256, "FLAC recompress");
        require(compare(wav, roundtrip).pcmMd5 == expected, "sample comparison");
        const auto width = bits / 8;
        const auto outputWidth = bits <= 16 ? 2U : 4U;
        const auto dataOffset = channels > 2 ? 68 : 44;
        QByteArray playback;
        for (unsigned sample = 0; sample < 24999 * channels; ++sample) {
            const auto source = original.sliced(dataOffset + sample * width, width);
            playback.append(outputWidth - width, '\0');
            if (bits == 8) {
                playback.append(char(static_cast<unsigned char>(source[0]) ^ 0x80));
            } else {
                playback.append(source);
            }
        }
        checkPlayback(wav, playback, outputWidth * channels);
        checkPlayback(flac, playback, outputWidth * channels);
        if (index == 1) {
            const auto rf64 = stem + u".rf64"_s;
            const auto bw64 = stem + u".bw64"_s;
            static_cast<void>(convert(flac, rf64));
            static_cast<void>(convert(flac, bw64));
            checkPlayback(rf64, playback, outputWidth * channels);
            checkPlayback(bw64, playback, outputWidth * channels);
        }
        require(readFile(wav) == original, "source changed");
        ++index;
    }
    const auto wav = root + u"/音訊 日本語 ♪ 1.wav"_s;
    const auto flac = root + u"/音訊 日本語 ♪ 1.flac"_s;
    const auto bad = root + u"/壞檔.flac"_s;
    const auto other = root + u"/不同.wav"_s;
    fixture(other, 16, 2, 48000, 24999, 12345);
    reject([&] { compare(wav, other); }, "different PCM accepted");
    reject([&] { convert(wav, wav); }, "overwrite input accepted");
    testMetadata(root, flac);
    testBatch(root, wav);
    testForcedExit(root, wav);
    testLongPath(root, wav);
    const auto originalFlac = readFile(flac);
    testReadFailure(flac);
    reject([&] { convert(wav, root + u"/NUL.flac"_s); }, "reserved Windows stem accepted");
    reject([&] { convert(wav, flac); }, "existing output overwritten");
    require(readFile(flac) == originalFlac, "existing output changed");
    writeFile(bad, originalFlac.first(originalFlac.size() - 1));
    reject([&] { verify(bad); }, "truncated FLAC accepted");
    const auto md5Bad = root + u"/雜湊.flac"_s;
    auto modified = originalFlac;
    modified[26] = char(modified[26] ^ 1);
    writeFile(md5Bad, modified);
    reject([&] { verify(md5Bad); }, "incorrect STREAMINFO MD5 accepted");
    const auto floatWav = root + u"/浮點.wav"_s;
    fixture(floatWav, 32, 2, 48000, 128, 10, 3);
    reject([&] { inspect(floatWav); }, "float WAV accepted");
    reject([&] { PlaybackSource player(floatWav); }, "playback accepted float WAV");
    reject([&] {
        PlaybackSource player(bad);
        while (!player.nextPcm().isEmpty()) {}
    }, "playback accepted a truncated FLAC stream");
    const auto truncatedWav = root + u"/截斷.wav"_s;
    writeFile(truncatedWav, readFile(wav).first(43));
    reject([&] { verify(truncatedWav); }, "truncated WAV accepted");

    std::stop_source stop;
    const auto cancelled = root + u"/取消.flac"_s;
    try {
        convert(wav, cancelled, {}, {stop.get_token(), [&](Progress p) {
            if (p.phase == Phase::verifying) {
                stop.request_stop();
            }
        }, {}});
        require(false, "cancellation ignored");
    } catch (const Cancelled&) {
        require(!QFile::exists(cancelled), "cancelled output committed");
    }
    std::stop_source stopAiff;
    const auto cancelledAiff = root + u"/取消.aiff"_s;
    const auto originalWav = readFile(wav);
    try {
        convert(wav, cancelledAiff, {}, {stopAiff.get_token(), [&](Progress p) {
            if (p.phase == Phase::committing) {
                stopAiff.request_stop();
            }
        }, {}});
        require(false, "AIFF cancellation before commit ignored");
    } catch (const Cancelled&) {
        require(!QFile::exists(cancelledAiff) && readFile(wav) == originalWav,
            "cancelled AIFF committed or changed the input");
    }
    std::stop_source stopRf64;
    const auto cancelledRf64 = root + u"/取消.rf64"_s;
    try {
        convert(flac, cancelledRf64, {}, {stopRf64.get_token(), [&](Progress p) {
            if (p.phase == Phase::committing) {
                stopRf64.request_stop();
            }
        }, {}});
        require(false, "RF64 cancellation before commit ignored");
    } catch (const Cancelled&) {
        require(!QFile::exists(cancelledRf64) && readFile(flac) == originalFlac,
            "cancelled RF64 committed or changed the input");
    }
    const auto raced = root + u"/衝突.flac"_s;
    reject([&] {
        convert(wav, raced, {}, {{}, [&](Progress p) {
            if (p.phase == Phase::verifying && !QFile::exists(raced)) {
                writeFile(raced, "existing");
            }
        }, {}});
    }, "output collision during commit accepted");
    require(readFile(raced) == "existing", "late collision clobbered target");
    const auto edited = root + u"/中繼資料取消.flac"_s;
    FlacEdit changes;
    changes.tags.append(TagChange{TagAction::set, u"TITLE"_s, {u"臺灣 · 日本語"_s}});
    std::stop_source stopEdit;
    try {
        writeFlacEdit(flac, edited, changes, {stopEdit.get_token(), [&](Progress progress) {
            if (progress.phase == Phase::committing) {
                stopEdit.request_stop();
            }
        }, {}});
        require(false, "metadata cancellation before commit ignored");
    } catch (const Cancelled&) {
        require(!QFile::exists(edited) && readFile(flac) == originalFlac,
            "cancelled metadata edit committed or changed the input");
    }
    changes.expectedRevision = QByteArray(32, '\xff');
    reject([&] { writeFlacEdit(flac, edited, changes); }, "stale FLAC metadata revision accepted");
    require(!QFile::exists(edited), "stale metadata edit created output");
    require(QDir(root).entryList({u"*.part"_s}, QDir::Files | QDir::Hidden).isEmpty(), "temporary file leaked");
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    if (app.arguments().size() == 4 && app.arguments()[1] == u"--playback-large") {
        try {
            checkLargePlayback(app.arguments()[2], app.arguments()[3]);
            return EXIT_SUCCESS;
        } catch (const Error& error) {
            std::fprintf(stderr, "%s\n", error.message.display().toUtf8().constData());
            return EXIT_FAILURE;
        }
    }
    if (app.arguments().size() == 4 && app.arguments()[1] == u"--hold-temp") {
        try {
            convert(app.arguments()[2], app.arguments()[3], {}, {{}, [](Progress) {
                std::puts("ready");
                std::fflush(stdout);
                for (;;) {
                    QThread::sleep(std::chrono::seconds(1));
                }
            }, {}});
        } catch (const Error& error) {
            std::fprintf(stderr, "%s\n", error.message.display().toUtf8().constData());
        }
        return 1;
    }
    QTemporaryDir dir;
    require(dir.isValid(), "create test directory");
    try {
        run(dir.path());
    } catch (const Error& error) {
        std::fprintf(stderr, "%s\n", error.message.display().toUtf8().constData());
        return 1;
    }
}
