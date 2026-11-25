#include "io.hpp"

#include <QtEndian>
#include <algorithm>
#include <limits>

using namespace Qt::StringLiterals;

namespace studio::detail {
namespace {

constexpr std::uint64_t chunkLimit = std::numeric_limits<std::uint32_t>::max();
constexpr quint32 aifcVersion = 0xa2805140;
constexpr unsigned maxRate = 1048575;

Error structureError()
{
    return {coreText(QT_TRANSLATE_NOOP("StudioCore", "The AIFF chunk structure or file length is invalid."))};
}

Error layoutError()
{
    return {coreText(QT_TRANSLATE_NOOP("StudioCore", "AIFF requires a known mono, stereo, or left/right/center channel layout."))};
}

Error sizeError()
{
    return {coreText(QT_TRANSLATE_NOOP("StudioCore", "The output exceeds the 32-bit AIFF chunk size limit."))};
}

unsigned sampleRate(const char* extended)
{
    const auto exponent = qFromBigEndian<quint16>(extended);
    const auto mantissa = qFromBigEndian<quint64>(extended + 2);
    // 正值、正規化且能精確轉成核心支援範圍內的整數 Hz。
    if (exponent >= 16383 && exponent <= 16383 + 19 && std::bit_width(mantissa) == 64) {
        const auto shift = 63 - (exponent - 16383);
        const auto integer = mantissa >> shift;
        if (integer <= maxRate && (integer << shift) == mantissa) {
            return unsigned(integer);
        }
    }
    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The AIFF sample rate must be a supported positive integer in Hz."))};
}

bool standardLayout(const AudioSpec& spec)
{
    // AIFF 對四聲道同時列出 LCRS 與環繞配置。無明確對應時不猜測順序。
    return spec.channels >= 1 && spec.channels <= 3 && spec.channelMask == defaultMask(spec.channels);
}

class AiffReader final : public Reader {
public:
    AiffReader(QFile& file, const Control& control) : file_(file)
    {
        info.fileBytes = file.size();
        const auto form = readExact(file, 12);
        const auto end = 8 + qint64(qFromBigEndian<quint32>(form.constData() + 4));
        const auto kind = form.last(4);
        if (form.first(4) != "FORM" || (kind != "AIFF" && kind != "AIFC") || end != info.fileBytes || end < 12) {
            throw structureError();
        }
        const bool compressedContainer = kind == "AIFC";
        info.format = compressedContainer ? Format::aifc : Format::aiff;
        bool foundCommon = false, foundVersion = false;
        bool skippedExtra = false;
        ContainerTags metadata;
        qint64 pcmPosition = -1;
        quint32 pcmBytes = 0, blockSize = 0;
        int chunks = 0;
        while (file.pos() < end) {
            control.check();
            if (end - file.pos() < 8 || ++chunks > 65536) {
                throw structureError();
            }
            const auto header = readExact(file, 8);
            const auto id = QByteArrayView(header).first(4);
            const auto size = qFromBigEndian<quint32>(header.constData() + 4);
            const auto next = file.pos() + size + (size & 1U);
            if (next > end) {
                throw structureError();
            }
            if (id == "COMM") {
                if (foundCommon || (compressedContainer ? size < 24 || size > 278 : size != 18)) {
                    throw structureError();
                }
                parseCommon(readExact(file, size), compressedContainer);
                foundCommon = true;
            } else if (id == "SSND") {
                if (pcmPosition >= 0 || size < 8) {
                    throw structureError();
                }
                const auto prefix = readExact(file, 8);
                const auto offset = qFromBigEndian<quint32>(prefix.constData());
                blockSize = qFromBigEndian<quint32>(prefix.constData() + 4);
                if (offset > size - 8) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The AIFF SSND offset exceeds its chunk."))};
                }
                pcmPosition = file.pos() + offset;
                pcmBytes = size - 8 - offset;
            } else if (id == "FVER" && compressedContainer) {
                if (foundVersion || size != 4 || qFromBigEndian<quint32>(readExact(file, 4).constData()) != aifcVersion) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The AIFF-C format version is not supported."))};
                }
                foundVersion = true;
            } else if (id == "CHAN") {
                // CHAN 可以改變聲道配置的語意，略過時無法保證聲道相符。
                throw layoutError();
            } else {
                if (info.metadata.size() < 64) {
                    info.metadata.append(QString::fromLatin1(id.toByteArray().toHex(' ')));
                }
                skippedExtra |= !metadata.read(file, id, size, info.format, control);
            }
            seek(file, next);
        }

        if (!foundCommon || (compressedContainer && !foundVersion) || (info.frames && pcmPosition < 0)) {
            throw structureError();
        }
        frameBytes_ = width_ * info.spec.channels;
        const auto needed = info.frames * frameBytes_;
        if (needed > pcmBytes || (needed != pcmBytes && (!blockSize || pcmBytes - needed >= blockSize))) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "AIFF sound data length differs from its declared sample count."))};
        }
        info.metadataBytes = end - qint64(needed);
        if (skippedExtra) {
            info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Some AIFF chunks or text tags have no portable mapping and will not be retained.")));
        }
        metadata.finish(*this, control);
        remaining_ = info.frames;
        if (pcmPosition >= 0) {
            seek(file, pcmPosition);
        }
    }

    std::span<const std::int32_t> next() override
    {
        const auto frames = std::min<std::uint64_t>(remaining_, chunkFrames);
        if (!frames) {
            return {};
        }
        const auto raw = readExact(file_, qint64(frames * frameBytes_));
        const auto padding = width_ * 8 - info.spec.bits;
        const auto mask = (std::uint32_t{1} << padding) - 1;
        const auto shift = 32 - 8 * width_;
        samples_.resize(frames * info.spec.channels);
        const auto* input = reinterpret_cast<const unsigned char*>(raw.constData());
        for (auto& sample : samples_) {
            std::uint32_t value = 0;
            for (unsigned i = 0; i < width_; ++i) {
                const auto byte = littleEndian_ ? i : width_ - i - 1;
                value |= std::uint32_t(*input++) << (8 * byte);
            }
            if (value & mask) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "PCM container padding in the AIFF contains nonzero bits."))};
            }
            sample = std::bit_cast<std::int32_t>(value << shift) >> (shift + padding);
        }
        remaining_ -= frames;
        return samples_;
    }

private:
    void parseCommon(const QByteArray& chunk, bool aifc)
    {
        const auto* data = chunk.constData();
        auto& spec = info.spec;
        spec.channels = qFromBigEndian<quint16>(data);
        spec.channelMask = defaultMask(spec.channels);
        if (!standardLayout(spec)) {
            throw layoutError();
        }
        info.frames = qFromBigEndian<quint32>(data + 2);
        spec.bits = qFromBigEndian<quint16>(data + 6);
        if (spec.bits < 4 || spec.bits > 32) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "AIFF supports integer PCM with 4 to 32 valid bits in this application."))};
        }
        width_ = (spec.bits + 7) / 8;
        spec.rate = sampleRate(data + 8);
        if (aifc) {
            const auto nameSize = 1U + static_cast<unsigned char>(data[22]);
            if (22 + nameSize + (nameSize & 1U) != unsigned(chunk.size())) {
                throw structureError();
            }
            const auto compression = QByteArrayView(data + 18, 4);
            littleEndian_ = compression == "sowt";
            if (!littleEndian_ && compression != "NONE") {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "AIFF-C supports only NONE and sowt integer PCM (found %1)."))
                    .arg(QString::fromLatin1(compression.toByteArray().toHex(' ')))};
            }
        }
    }

    QFile& file_;
    unsigned width_{};
    unsigned frameBytes_{};
    bool littleEndian_{};
    std::uint64_t remaining_{};
    std::vector<std::int32_t> samples_;
};

class AiffWriter final : public Writer {
public:
    AiffWriter(QFile& file, const AudioInfo& input, QByteArrayView metadata)
        : file_(file), width_((input.spec.bits + 7) / 8), frameBytes_(width_ * input.spec.channels),
          padding_(width_ * 8 - input.spec.bits)
    {
        const auto& spec = input.spec;
        if (!standardLayout(spec)) {
            throw layoutError();
        }
        QByteArray header("FORM\0\0\0\0AIFFCOMM", 16);
        appendBe(header, 18, 4);
        appendBe(header, spec.channels, 2);
        appendBe(header, 0, 4);
        appendBe(header, spec.bits, 2);
        const auto exponent = std::bit_width(spec.rate) - 1;
        appendBe(header, 16383 + exponent, 2);
        appendBe(header, std::uint64_t(spec.rate) << (63 - exponent), 8);
        header.append(metadata);
        ssndSizePosition_ = header.size() + 4;
        header.append("SSND\0\0\0\0\0\0\0\0\0\0\0\0", 16);
        overhead_ = std::uint64_t(header.size()) - 8;
        if (!fits(input.frames * frameBytes_)) {
            throw sizeError();
        }
        write(file_, header);
    }

    void push(std::span<const std::int32_t> samples) override
    {
        const auto size = samples.size() * width_;
        if (!fits(dataBytes_ + size)) {
            throw sizeError();
        }
        QByteArray bytes;
        bytes.reserve(qsizetype(size));
        for (const auto sample : samples) {
            appendBe(bytes, std::uint64_t(std::uint32_t(sample)) << padding_, width_);
        }
        write(file_, bytes);
        dataBytes_ += size;
    }

    void finish() override
    {
        const auto pad = dataBytes_ & 1;
        if (pad) {
            write(file_, QByteArrayView("\0", 1));
        }
        patchSize(4, overhead_ + dataBytes_ + pad);
        patchSize(22, dataBytes_ / frameBytes_);
        patchSize(ssndSizePosition_, 8 + dataBytes_);
    }

private:
    bool fits(std::uint64_t bytes) const { return overhead_ + bytes + (bytes & 1) <= chunkLimit; }

    void patchSize(qint64 position, std::uint64_t value)
    {
        QByteArray bytes;
        appendBe(bytes, value, 4);
        seek(file_, position);
        write(file_, bytes);
    }

    QFile& file_;
    unsigned width_;
    unsigned frameBytes_;
    unsigned padding_;
    qint64 ssndSizePosition_{};
    std::uint64_t overhead_{};
    std::uint64_t dataBytes_{};
};

} // namespace

std::unique_ptr<Reader> openAiff(QFile& file, const Control& control)
{
    return std::make_unique<AiffReader>(file, control);
}

std::unique_ptr<Writer> makeAiff(QFile& file, const AudioInfo& input, QByteArrayView metadata)
{
    return std::make_unique<AiffWriter>(file, input, metadata);
}

} // namespace studio::detail
