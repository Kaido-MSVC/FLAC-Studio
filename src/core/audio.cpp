#include "io.hpp"
#include "options.hpp"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QStorageInfo>
#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace studio {

void Control::check() const
{
    if (stop.stop_requested()) {
        throw Cancelled{};
    }
    if (deadline && std::chrono::steady_clock::now() >= *deadline) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The operation reached its time limit."))};
    }
}

void Control::update(Phase phase, std::uint64_t completed, std::uint64_t total) const
{
    check();
    if (progress) {
        progress({phase, completed, total});
    }
    check();
}

namespace detail {

std::uint32_t defaultMask(unsigned channels)
{
    // FLAC 標準聲道順序對應 WAVE_FORMAT_EXTENSIBLE 的揚聲器遮罩。
    constexpr std::array<std::uint32_t, 9> masks{0, 0x4, 0x3, 0x7, 0x33, 0x607, 0x60f, 0x70f, 0x63f};
    return channels < masks.size() ? masks[channels] : 0;
}

QByteArray readExact(QFile& file, qint64 length)
{
    auto data = file.read(length);
    if (data.size() != length) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Read failed or the audio file is truncated."))};
    }
    return data;
}

void seek(QFile& file, qint64 offset)
{
    if (!file.seek(offset)) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot seek in the file: %1")).arg(file.errorString())};
    }
}

void write(QFile& file, QByteArrayView bytes)
{
    if (file.write(bytes.data(), bytes.size()) != bytes.size()) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Write failed: %1")).arg(file.errorString())};
    }
}

void appendLe(QByteArray& data, std::uint64_t value, unsigned bytes)
{
    for (unsigned i = 0; i < bytes; ++i) {
        data.append(char((value >> (8 * i)) & 0xff));
    }
}

void appendBe(QByteArray& data, std::uint64_t value, unsigned bytes)
{
    for (unsigned i = bytes; i > 0; --i) {
        data.append(char((value >> (8 * (i - 1))) & 0xff));
    }
}

QByteArray packPcm(std::span<const std::int32_t> samples, unsigned bytes, bool unsigned8, unsigned shift)
{
    QByteArray data(qsizetype(samples.size() * bytes), Qt::Uninitialized);
    auto* output = reinterpret_cast<unsigned char*>(data.data());
    for (const auto sample : samples) {
        const auto value = (std::uint32_t(sample) << shift) + (unsigned8 ? 128U : 0U);
        for (unsigned i = 0; i < bytes; ++i) {
            *output++ = static_cast<unsigned char>(value >> (8 * i));
        }
    }
    return data;
}

std::unique_ptr<Reader> openReader(QFile& file, const Control& control, bool retainBlocks)
{
    control.check();
    seek(file, 0);
    const auto marker = readExact(file, 4);
    seek(file, 0);
    if (marker == "RIFF" || marker == "RF64" || marker == "BW64") {
        return openWav(file, control);
    }
    if (marker == "fLaC") {
        return openFlac(file, control, retainBlocks);
    }
    if (marker == "FORM") {
        return openAiff(file, control);
    }
    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Supported audio formats are integer PCM WAV, RF64, BW64, AIFF, AIFF-C (NONE or sowt), and native FLAC."))};
}

} // namespace detail

namespace {
using namespace detail;

class PcmHashes {
public:
    explicit PcmHashes(const AudioSpec& spec) : width_((spec.bits + 7) / 8)
    {
        QByteArray prefix("FLACStudio-PCM-v1\0", 18);
        appendLe(prefix, spec.rate, 4);
        appendLe(prefix, spec.bits, 4);
        appendLe(prefix, spec.channels, 4);
        appendLe(prefix, spec.channelMask, 4);
        sha_.addData(prefix);
    }

    void add(std::span<const std::int32_t> samples)
    {
        const auto bytes = packPcm(samples, width_, false);
        md5_.addData(bytes);
        sha_.addData(bytes);
    }

    PcmReport result(const AudioInfo& info)
    {
        const auto md5 = md5_.result();
        if (!info.streamMd5.isEmpty() && md5 != info.streamMd5) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Decoded PCM MD5 differs from the FLAC STREAMINFO value."))};
        }
        return {info, md5, sha_.result()};
    }

private:
    unsigned width_;
    QCryptographicHash md5_{QCryptographicHash::Md5};
    QCryptographicHash sha_{QCryptographicHash::Sha256};
};

PcmReport compareReaders(Reader& source, Reader& output, const Control& control)
{
    if (source.info.spec != output.info.spec) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Sample rate, bit depth, channel count, or channel order differs."))};
    }
    if (source.info.frames && output.info.frames && source.info.frames != output.info.frames) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The files have different total sample counts."))};
    }
    const auto channels = source.info.spec.channels;
    const auto total = source.info.frames ? source.info.frames : output.info.frames;
    PcmHashes firstHash(source.info.spec), secondHash(output.info.spec);
    std::size_t samples = 0;
    std::span<const std::int32_t> first, second;
    for (;;) {
        control.update(Phase::verifying, samples / channels, total);
        if (first.empty()) {
            first = source.next();
        }
        if (second.empty()) {
            second = output.next();
        }
        if (first.empty() || second.empty()) {
            if (first.size() != second.size() || source.info.frames != output.info.frames) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The files have different total sample counts."))};
            }
            break;
        }
        const auto count = std::min(first.size(), second.size());
        const auto left = first.first(count);
        const auto right = second.first(count);
        const auto [mismatch, ignored] = std::ranges::mismatch(left, right);
        if (mismatch != left.end()) {
            const auto index = samples + std::size_t(mismatch - left.begin());
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "PCM differs at frame %1, channel %2 (starting at 1)."))
                .arg(index / channels + 1).arg(index % channels + 1)};
        }
        firstHash.add(left);
        secondHash.add(right);
        first = first.subspan(count);
        second = second.subspan(count);
        samples += count;
    }
    const auto a = firstHash.result(source.info);
    auto b = secondHash.result(output.info);
    if (a.pcmMd5 != b.pcmMd5 || a.pcmSha256 != b.pcmSha256) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "PCM hashes do not match."))};
    }
    return b;
}

} // namespace

PcmReport detail::comparePcmFiles(QFile& source, QFile& output, const Control& control)
{
    auto original = openReader(source, control);
    auto edited = openReader(output, control);
    return compareReaders(*original, *edited, control);
}

QString codecVersion() { return QString::fromLatin1(FLAC__VERSION_STRING); }

QString formatName(Format format)
{
    switch (format) {
    case Format::wav: return u"WAV"_s;
    case Format::rf64: return u"RF64"_s;
    case Format::bw64: return u"BW64"_s;
    case Format::wavAuto: return coreText(QT_TRANSLATE_NOOP("StudioCore", "WAV (automatic)")).display();
    case Format::flac: return u"FLAC"_s;
    case Format::aiff: return u"AIFF"_s;
    case Format::aifc: return u"AIFF-C"_s;
    }
    return {};
}

QString formatExtension(Format format)
{
    switch (format) {
    case Format::wav: return u".wav"_s;
    case Format::wavAuto: return u".wav"_s;
    case Format::rf64: return u".rf64"_s;
    case Format::bw64: return u".bw64"_s;
    case Format::flac: return u".flac"_s;
    case Format::aiff: return u".aiff"_s;
    case Format::aifc: return u".aifc"_s;
    }
    return {};
}

std::optional<Format> formatFromSuffix(QStringView suffix)
{
    if (suffix.compare(u"wav", Qt::CaseInsensitive) == 0) {
        return Format::wav;
    }
    if (suffix.compare(u"rf64", Qt::CaseInsensitive) == 0) {
        return Format::rf64;
    }
    if (suffix.compare(u"bw64", Qt::CaseInsensitive) == 0) {
        return Format::bw64;
    }
    if (suffix.compare(u"flac", Qt::CaseInsensitive) == 0) {
        return Format::flac;
    }
    if (suffix.compare(u"aiff", Qt::CaseInsensitive) == 0 || suffix.compare(u"aif", Qt::CaseInsensitive) == 0) {
        return Format::aiff;
    }
    if (suffix.compare(u"aifc", Qt::CaseInsensitive) == 0) {
        return Format::aifc;
    }
    return {};
}

AudioInfo inspect(const QString& input, const Control& control)
{
    control.check();
    QFile file;
    detail::openSource(file, input);
    return detail::openReader(file, control)->info;
}

PcmReport verify(const QString& input, const Control& control)
{
    control.check();
    QFile file;
    detail::openSource(file, input);
    auto reader = detail::openReader(file, control);
    PcmHashes hash(reader->info.spec);
    std::uint64_t frames = 0;
    for (;;) {
        control.update(Phase::verifying, frames, reader->info.frames);
        const auto samples = reader->next();
        if (samples.empty()) {
            break;
        }
        hash.add(samples);
        frames += samples.size() / reader->info.spec.channels;
    }
    control.check();
    return hash.result(reader->info);
}

PcmReport compare(const QString& input, const QString& output, const Control& control)
{
    control.check();
    QFile first, second;
    detail::openSource(first, input);
    detail::openSource(second, output);
    auto source = detail::openReader(first, control);
    auto dest = detail::openReader(second, control);
    auto result = compareReaders(*source, *dest, control);
    for (const auto& warning : source->info.warnings) {
        result.info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Source: %1")).arg(warning));
    }
    return result;
}

Conversion convert(const QString& input, const QString& output, const EncoderOptions& options,
                   const Control& control, std::optional<Format> outputFormat)
{
    control.check();
    const QFileInfo target(output);
    const auto absolute = target.absoluteFilePath();
    if (output.isEmpty() || target.exists() || target.isSymLink() || target.fileName().contains(u':') ||
        absolute.contains(QChar::Null) || absolute.startsWith(u"//?/") || absolute.startsWith(u"//./")) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The output path is invalid or already exists: %1")).arg(output)};
    }
    const auto suffixFormat = formatFromSuffix(target.suffix());
    if (!suffixFormat || *suffixFormat == Format::aifc) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The output extension must be .flac, .wav, .rf64, .bw64, .aiff, or .aif."))};
    }
    const auto format = outputFormat.value_or(*suffixFormat);
    if (format != *suffixFormat && !(*suffixFormat == Format::wav && isWaveFormat(format))) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The output extension does not match the selected format."))};
    }

    QFile sourceFile;
    detail::openSource(sourceFile, input);
    auto reader = detail::openReader(sourceFile, control, true);
    auto warnings = reader->info.warnings;
    const auto inputBytes = reader->info.fileBytes;
    if (format != Format::flac && format == reader->info.format) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The input and output formats must differ, except for FLAC recompression."))};
    }

    detail::AtomicOutput outputFile(absolute);
    const QStorageInfo storage(target.absolutePath());
    const auto availableBytes = storage.isValid() && storage.isReady() ? storage.bytesAvailable() : -1;
    if (availableBytes == 0) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "There is not enough free disk space for the output."))};
    }
    auto& temp = outputFile.file;
    const auto start = std::chrono::steady_clock::now();
    std::unique_ptr<detail::Writer> writer;
    if (format == Format::flac) {
        writer = detail::makeFlac(temp, *reader, parseOptions(options.values), warnings);
    } else {
        const auto metadata = detail::containerMetadata(*reader, format, warnings, control);
        writer = format == Format::aiff ? detail::makeAiff(temp, reader->info, metadata)
                                        : detail::makeWav(temp, reader->info, metadata, format, availableBytes);
    }
    std::uint64_t frames = 0;
    for (;;) {
        control.update(Phase::converting, frames, reader->info.frames);
        const auto samples = reader->next();
        if (samples.empty()) {
            break;
        }
        writer->push(samples);
        frames += samples.size() / reader->info.spec.channels;
    }
    writer->finish();
    writer.reset();
    if (!temp.flush()) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot finish writing the temporary file: %1")).arg(temp.errorString())};
    }
    const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - start);
    control.check();
    reader.reset();
    reader = detail::openReader(sourceFile, control);
    auto decoded = detail::openReader(temp, control);
    if (format != Format::flac && decoded->info.format == reader->info.format) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The input and output formats must differ, except for FLAC recompression."))};
    }
    auto pcm = compareReaders(*reader, *decoded, control);
    const auto outputBytes = temp.size();
    decoded.reset();
    control.update(Phase::committing, frames, frames);
    outputFile.commit(control);
    return {absolute, std::move(pcm), inputBytes, outputBytes, elapsed, std::move(warnings)};
}

} // namespace studio
