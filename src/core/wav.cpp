#include "io.hpp"

#include <QtEndian>
#include <algorithm>
#include <array>
#include <limits>

using namespace Qt::StringLiterals;

namespace studio::detail {
namespace {

constexpr auto pcmGuid = QByteArrayView("\x01\x00\x00\x00\x00\x00\x10\x00\x80\x00\x00\xaa\x00\x38\x9b\x71", 16);
constexpr std::uint64_t riffMax = std::numeric_limits<std::uint32_t>::max();

class WavReader final : public Reader {
public:
    WavReader(QFile& file, const Control& control) : file_(file)
    {
        info.format = Format::wav;
        info.fileBytes = file.size();
        const auto head = readExact(file, 12);
        const auto end = 8 + qint64(qFromLittleEndian<quint32>(head.constData() + 4));
        if (head.first(4) != "RIFF" || head.last(4) != "WAVE" ||
            end != info.fileBytes || end < 12) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The RIFF/WAVE header or file length is invalid."))};
        }

        bool foundFormat = false;
        qint64 dataOffset = -1;
        std::uint32_t dataBytes{};
        int chunks = 0;
        bool skippedExtra = false;
        ContainerTags metadata;
        while (file.pos() < end) {
            control.check();
            if (end - file.pos() < 8 || ++chunks > 65536) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "A WAV chunk header is incomplete or there are too many chunks."))};
            }
            const auto header = readExact(file, 8);
            const auto id = header.first(4);
            const auto length = qFromLittleEndian<quint32>(header.constData() + 4);
            const auto next = file.pos() + length + (length & 1U);
            if (next > end) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "A WAV chunk extends past the end of the file."))};
            }
            if (id == "fmt ") {
                if (foundFormat || length < 16) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The WAV fmt chunk is duplicated or incomplete."))};
                }
                parseFormat(readExact(file, std::min(length, 40U)), length);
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
                skippedExtra |= !mapped;
                const auto name = QString::fromLatin1(id.toHex(' '));
                if (!std::ranges::any_of(info.metadata, [&](const Text& item) { return item.display() == name; }) && info.metadata.size() < 64) {
                    info.metadata.append(name);
                }
            }
            seek(file, next);
        }

        if (!foundFormat || dataOffset < 0 || dataBytes % frameBytes_) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The WAV has no PCM data or the data is not aligned to a sample frame."))};
        }
        if (skippedExtra) {
            info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Extra RIFF chunks from the WAV will not be copied.")));
        }
        metadata.finish(*this, control);
        info.metadataBytes = end - dataBytes;
        info.frames = dataBytes / frameBytes_;
        remaining_ = info.frames;
        seek(file, dataOffset);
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
    void parseFormat(const QByteArray& data, std::uint32_t length)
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
    WavWriter(QFile& file, const AudioInfo& input, QByteArrayView metadata)
        : file_(file), spec_(input.spec)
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
        overhead_ = std::uint64_t(header.size() - 8);
        if (!fits(input.frames * frameBytes_)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The output exceeds the RIFF WAV size limit. RF64 is unsupported."))};
        }
        write(file_, header);
    }

    void push(std::span<const std::int32_t> samples) override
    {
        const auto bytes = packPcm(samples, containerBytes_, containerBytes_ == 1, containerBytes_ * 8 - spec_.bits);
        dataBytes_ += std::uint64_t(bytes.size());
        if (!fits(dataBytes_)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The output exceeds the RIFF WAV size limit."))};
        }
        write(file_, bytes);
    }

    void finish() override
    {
        const auto pad = dataBytes_ & 1;
        if (pad) {
            write(file_, QByteArrayView("\0", 1));
        }
        QByteArray size;
        appendLe(size, std::uint32_t(overhead_ + dataBytes_ + pad), 4);
        seek(file_, 4);
        write(file_, size);
        size.clear();
        appendLe(size, std::uint32_t(dataBytes_), 4);
        seek(file_, qint64(overhead_ + 4));
        write(file_, size);
    }

private:
    bool fits(std::uint64_t bytes) const { return overhead_ + bytes + (bytes & 1) <= riffMax; }

    QFile& file_;
    AudioSpec spec_;
    unsigned frameBytes_{};
    unsigned containerBytes_{};
    std::uint64_t overhead_{};
    std::uint64_t dataBytes_{};
};

} // namespace

std::unique_ptr<Reader> openWav(QFile& file, const Control& control)
{
    return std::make_unique<WavReader>(file, control);
}

std::unique_ptr<Writer> makeWav(QFile& file, const AudioInfo& input, QByteArrayView metadata)
{
    return std::make_unique<WavWriter>(file, input, metadata);
}

} // namespace studio::detail
