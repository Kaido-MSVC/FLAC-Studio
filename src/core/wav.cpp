#include "io.hpp"

#include <QtEndian>
#include <algorithm>
#include <deque>
#include <limits>
#include <map>

using namespace Qt::StringLiterals;

namespace studio::detail {
namespace {

constexpr auto pcmGuid = QByteArrayView("\x01\x00\x00\x00\x00\x00\x10\x00\x80\x00\x00\xaa\x00\x38\x9b\x71", 16);
constexpr std::uint64_t riffMax = std::numeric_limits<std::uint32_t>::max();
constexpr std::uint64_t fileMax = std::numeric_limits<qint64>::max();
constexpr unsigned maxChunks = 65536;
constexpr unsigned ds64Size = 28;

[[noreturn]] void invalidDs64()
{
    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The RF64 or BW64 ds64 chunk is missing or invalid."))};
}

struct WaveSizes {
    quint64 riff{};
    quint64 data{};
    quint64 samples{};
    std::map<quint32, std::deque<quint64>> chunks;

    quint64 takeChunkSize(quint32 id)
    {
        const auto entry = chunks.find(id);
        if (entry == chunks.end()) {
            invalidDs64();
        }
        const auto length = entry->second.front();
        entry->second.pop_front();
        if (entry->second.empty()) {
            chunks.erase(entry);
        }
        return length;
    }
};

WaveSizes readDs64(QFile& file, const Control& control)
{
    const auto header = readExact(file, 8);
    const auto size = qFromLittleEndian<quint32>(header.constData() + 4);
    if (header.first(4) != "ds64" || size < ds64Size || size > file.size() - file.pos()) {
        invalidDs64();
    }
    const auto fields = readExact(file, ds64Size);
    const auto* raw = fields.constData();
    const auto entries = qFromLittleEndian<quint32>(raw + 24);
    if (entries > maxChunks || size != ds64Size + quint64(entries) * 12) {
        invalidDs64();
    }
    WaveSizes sizes;
    sizes.riff = qFromLittleEndian<quint64>(raw);
    sizes.data = qFromLittleEndian<quint64>(raw + 8);
    sizes.samples = qFromLittleEndian<quint64>(raw + 16);
    for (quint32 i = 0; i < entries; ++i) {
        control.check();
        const auto entry = readExact(file, 12);
        const auto id = qFromLittleEndian<quint32>(entry.constData());
        sizes.chunks[id].push_back(qFromLittleEndian<quint64>(entry.constData() + 4));
    }
    return sizes;
}

class WavReader final : public Reader {
public:
    WavReader(QFile& file, const Control& control) : file_(file)
    {
        info.fileBytes = file.size();
        const auto head = readExact(file, 12);
        const auto marker = head.first(4);
        info.format = marker == "RF64" ? Format::rf64 : marker == "BW64" ? Format::bw64 : Format::wav;
        const bool longWave = info.format != Format::wav;
        const auto riff32 = qFromLittleEndian<quint32>(head.constData() + 4);
        if (head.last(4) != "WAVE" || (!longWave && marker != "RIFF")) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The RIFF/WAVE header or file length is invalid."))};
        }
        auto sizes = longWave ? readDs64(file, control) : WaveSizes{};
        const auto riffLength = longWave && riff32 == riffMax ? sizes.riff : riff32;
        const auto end = info.fileBytes;
        if (riffLength != quint64(end - 8)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The RIFF/WAVE header or file length is invalid."))};
        }

        bool foundFormat = false;
        qint64 dataOffset = -1;
        quint64 dataBytes{};
        unsigned chunks = 0;
        bool skippedExtra = false;
        bool skippedBroadcast = false;
        ContainerTags metadata;
        while (file.pos() < end) {
            control.check();
            if (end - file.pos() < 8 || ++chunks > maxChunks) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "A WAV chunk header is incomplete or there are too many chunks."))};
            }
            const auto header = readExact(file, 8);
            const auto id = header.first(4);
            quint64 length = qFromLittleEndian<quint32>(header.constData() + 4);
            if (longWave && length == riffMax) {
                length = id == "data" ? sizes.data : sizes.takeChunkSize(qFromLittleEndian<quint32>(header.constData()));
            }
            const auto left = quint64(end - file.pos());
            if (length > left || (length & 1) > left - length) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "A WAV chunk extends past the end of the file."))};
            }
            const auto next = file.pos() + qint64(length + (length & 1));
            if (longWave && id == "ds64") {
                invalidDs64();
            } else if (id == "fmt ") {
                if (foundFormat || length < 16) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The WAV fmt chunk is duplicated or incomplete."))};
                }
                parseFormat(readExact(file, qint64(std::min<quint64>(length, 40))), length);
                foundFormat = true;
            } else if (id == "data") {
                if (dataOffset >= 0) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "WAV files with more than one data chunk are unsupported."))};
                }
                dataOffset = file.pos();
                dataBytes = length;
            } else {
                bool mapped = false;
                if (id == "LIST") {
                    if (length < 4) {
                        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The WAV LIST chunk is incomplete."))};
                    }
                    const auto listType = readExact(file, 4);
                    if (listType == "wavl") {
                        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "WAV audio lists (wavl) are unsupported."))};
                    }
                    if (listType == "INFO") {
                        mapped = metadata.read(file, listType, length - 4, info.format, control);
                    }
                } else {
                    mapped = metadata.read(file, id, length, info.format, control);
                }
                const bool broadcast = id == "bext" || id == "axml" || id == "bxml" ||
                    id == "sxml" || id == "chna" || id == "iXML";
                skippedBroadcast |= broadcast;
                skippedExtra |= !mapped && !broadcast && id != "JUNK";
                const auto name = QString::fromLatin1(id.toHex(' '));
                if (!std::ranges::any_of(info.metadata, [&](const Text& item) { return item.display() == name; }) && info.metadata.size() < 64) {
                    info.metadata.append(name);
                }
            }
            seek(file, next);
        }

        if (!sizes.chunks.empty()) {
            invalidDs64();
        }
        if (!foundFormat || dataOffset < 0 || dataBytes % frameBytes_) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The WAV has no PCM data or the data is not aligned to a sample frame."))};
        }
        if (skippedExtra) {
            info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Extra RIFF chunks from the WAV will not be copied.")));
        }
        if (skippedBroadcast) {
            info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "BWF or ADM metadata will not be copied.")));
        }
        metadata.finish(*this, control);
        info.metadataBytes = end - qint64(dataBytes);
        info.frames = dataBytes / frameBytes_;
        if (info.format == Format::rf64 && sizes.samples && sizes.samples != info.frames) {
            invalidDs64();
        }
        remaining_ = info.frames;
        dataOffset_ = dataOffset;
        seek(file, dataOffset_);
    }

    bool seekFrame(std::uint64_t frame) override
    {
        if (frame > info.frames) {
            return false;
        }
        seek(file_, dataOffset_ + qint64(frame * frameBytes_));
        remaining_ = info.frames - frame;
        return true;
    }

    std::span<const std::int32_t> next() override
    {
        const auto frames = std::min<std::uint64_t>(remaining_, chunkFrames);
        if (!frames) {
            return {};
        }
        const auto raw = readExact(file_, qint64(frames * frameBytes_));
        const auto bytes = containerBits_ / 8;
        const auto padding = containerBits_ - info.spec.bits;
        const auto mask = (std::uint32_t{1} << padding) - 1;
        samples_.resize(frames * info.spec.channels);
        const auto* input = reinterpret_cast<const unsigned char*>(raw.constData());
        for (auto& sample : samples_) {

            std::uint32_t value = 0;
            for (unsigned i = 0; i < bytes; ++i) {
                value |= std::uint32_t(*input++) << (8 * i);
            }
            if (value & mask) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "PCM container padding in the WAV contains nonzero bits."))};
            }
            if (bytes == 1) {
                sample = (int(value) - 128) >> padding;
            } else {
                const auto shift = 32 - containerBits_;
                sample = std::bit_cast<std::int32_t>(value << shift) >> (shift + padding);
            }
        }
        remaining_ -= frames;
        return samples_;
    }

private:
    qint64 dataOffset_{};

    void parseFormat(const QByteArray& data, quint64 length)
    {
        const auto* raw = data.constData();
        const auto tag = qFromLittleEndian<quint16>(raw);
        auto& spec = info.spec;
        spec.channels = qFromLittleEndian<quint16>(raw + 2);
        spec.rate = qFromLittleEndian<quint32>(raw + 4);
        const auto byteRate = qFromLittleEndian<quint32>(raw + 8);
        frameBytes_ = qFromLittleEndian<quint16>(raw + 12);
        containerBits_ = qFromLittleEndian<quint16>(raw + 14);
        spec.bits = containerBits_;
        if (tag == 0xfffe) {
            if (length < 40 || qFromLittleEndian<quint16>(raw + 16) < 22 ||
                qFromLittleEndian<quint16>(raw + 16) + 18U > length ||
                QByteArrayView(raw + 24, 16) != pcmGuid) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Only integer PCM in WAVE_FORMAT_EXTENSIBLE is supported."))};
            }
            spec.bits = qFromLittleEndian<quint16>(raw + 18);

            spec.channelMask = qFromLittleEndian<quint32>(raw + 20);
            if (spec.channelMask > 0x3ffff || (spec.channelMask && unsigned(std::popcount(spec.channelMask)) != spec.channels)) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The speaker count in the WAV channel mask differs from the channel count."))};
            }
        } else if (tag == 1 && (spec.channels == 1 || spec.channels == 2)) {
            spec.channelMask = defaultMask(spec.channels);
        } else if (tag == 1 && info.format == Format::bw64) {
            // BW64 可用 ADM 描述聲道。這裡保留 PCM 順序，不推測揚聲器位置。
            spec.channelMask = 0;
        } else {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Only integer PCM is supported. Multichannel WAV requires a standard channel mask."))};
        }
        if (!spec.rate || spec.rate > 1048575 || spec.channels < 1 || spec.channels > 8 ||
            (containerBits_ != 8 && containerBits_ != 16 && containerBits_ != 24 && containerBits_ != 32) ||
            spec.bits < 4 || spec.bits > containerBits_ ||
            frameBytes_ != (containerBits_ / 8) * spec.channels ||
            byteRate != std::uint64_t(spec.rate) * frameBytes_) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The WAV PCM format, sample rate, bit depth, or alignment is invalid."))};
        }
    }

    QFile& file_;
    unsigned frameBytes_{};
    unsigned containerBits_{};
    std::uint64_t remaining_{};
    std::vector<std::int32_t> samples_;
};

class WavWriter final : public Writer {
public:
    WavWriter(QFile& file, const AudioInfo& input, QByteArrayView metadata, Format format,
              qint64 availableBytes)
        : file_(file), spec_(input.spec), format_(format)
    {

        if (spec_.channelMask && unsigned(std::popcount(spec_.channelMask)) != spec_.channels) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "WAV cannot preserve this FLAC layout with unassigned channels."))};
        }
        containerBytes_ = (spec_.bits + 7) / 8;
        const bool extended = spec_.channels > 2 || spec_.bits > 16 || spec_.bits % 8 ||
            spec_.channelMask != defaultMask(spec_.channels);
        frameBytes_ = containerBytes_ * spec_.channels;
        QByteArray header("RIFF\0\0\0\0WAVEfmt ", 16);
        appendLe(header, extended ? 40 : 16, 4);
        appendLe(header, extended ? 0xfffe : 1, 2);
        appendLe(header, spec_.channels, 2);
        appendLe(header, spec_.rate, 4);
        appendLe(header, spec_.rate * frameBytes_, 4);
        appendLe(header, frameBytes_, 2);
        appendLe(header, containerBytes_ * 8, 2);
        if (extended) {
            appendLe(header, 22, 2);
            appendLe(header, spec_.bits, 2);
            appendLe(header, spec_.channelMask, 4);
            header.append(pcmGuid);
        }
        header.append(metadata);
        header.append("data\0\0\0\0", 8);
        headerBytes_ = quint64(header.size());
        if (input.frames > fileMax / frameBytes_) {
            fileLimit();
        }
        const auto expectedBytes = input.frames * frameBytes_;
        const bool reserveDs64 = format_ == Format::rf64 || format_ == Format::bw64 ||
            (format_ == Format::wavAuto && (!input.frames || !fitsRiff(expectedBytes)));
        if (reserveDs64) {
            header.insert(12, QByteArray("JUNK\x1c\0\0\0", 8) + QByteArray(ds64Size, '\0'));
            headerBytes_ = quint64(header.size());
        }
        if (format_ == Format::wav && !fitsRiff(expectedBytes)) {
            riffLimit();
        }
        checkFileSize(expectedBytes);
        if (availableBytes >= 0 && fileSize(expectedBytes) > quint64(availableBytes)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "There is not enough free disk space for the output."))};
        }
        write(file_, header);
    }

    void push(std::span<const std::int32_t> samples) override
    {
        const auto bytes = packPcm(samples, containerBytes_, containerBytes_ == 1, containerBytes_ * 8 - spec_.bits);
        // dataBytes_ 已在上一輪限制於 qint64，這次只加上固定區塊大小。
        const auto next = dataBytes_ + quint64(bytes.size());
        if (format_ == Format::wav && !fitsRiff(next)) {
            riffLimit();
        }
        checkFileSize(next);
        write(file_, bytes);
        dataBytes_ = next;
    }

    void finish() override
    {
        const auto pad = dataBytes_ & 1;
        if (pad) {
            write(file_, QByteArrayView("\0", 1));
        }
        const bool longWave = format_ == Format::rf64 || format_ == Format::bw64 ||
            (format_ == Format::wavAuto && !fitsRiff(dataBytes_));
        const auto riffSize = fileSize(dataBytes_) - 8;
        QByteArray header = longWave ? QByteArray(format_ == Format::bw64 ? "BW64" : "RF64")
                                    : QByteArray("RIFF");
        appendLe(header, longWave ? riffMax : riffSize, 4);
        if (longWave) {
            header.append("WAVEds64", 8);
            appendLe(header, ds64Size, 4);
            appendLe(header, riffSize, 8);
            appendLe(header, dataBytes_, 8);
            // BW64 將 RF64 的取樣數欄位保留為零。
            appendLe(header, format_ == Format::bw64 ? 0 : dataBytes_ / frameBytes_, 8);
            appendLe(header, 0, 4);
        }
        seek(file_, 0);
        write(file_, header);
        QByteArray size;
        appendLe(size, longWave ? riffMax : dataBytes_, 4);
        seek(file_, qint64(headerBytes_ - 4));
        write(file_, size);
    }

private:
    quint64 fileSize(quint64 bytes) const { return headerBytes_ + bytes + (bytes & 1); }
    bool fitsRiff(quint64 bytes) const { return fileSize(bytes) - 8 <= riffMax; }

    void checkFileSize(quint64 bytes) const
    {
        if (fileSize(bytes) > fileMax) {
            fileLimit();
        }
    }

    [[noreturn]] static void fileLimit()
    {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The WAV output exceeds the supported file offset range."))};
    }

    [[noreturn]] static void riffLimit()
    {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The output exceeds the RIFF WAV size limit. Choose automatic WAV, RF64, or BW64."))};
    }

    QFile& file_;
    AudioSpec spec_;
    Format format_;
    unsigned frameBytes_{};
    unsigned containerBytes_{};
    std::uint64_t headerBytes_{};
    std::uint64_t dataBytes_{};
};

} // namespace

std::unique_ptr<Reader> openWav(QFile& file, const Control& control)
{
    return std::make_unique<WavReader>(file, control);
}

std::unique_ptr<Writer> makeWav(QFile& file, const AudioInfo& input, QByteArrayView metadata,
                                Format format, qint64 availableBytes)
{
    return std::make_unique<WavWriter>(file, input, metadata, format, availableBytes);
}

} // namespace studio::detail
