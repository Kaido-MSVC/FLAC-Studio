#include "io.hpp"

#include <FLAC/stream_decoder.h>
#include <FLAC/stream_encoder.h>
#include <algorithm>
#include <array>
#include <limits>
#include <utility>

using namespace Qt::StringLiterals;

namespace studio::detail {

void preflightFlac(QFile& file, AudioInfo& info, const Control& control)
{
    seek(file, 4);
    int blocks = 0;
    bool last = false;
    std::array<bool, 7> seen{};
    while (!last) {
        control.check();
        const auto header = readExact(file, 4);
        const auto* bytes = reinterpret_cast<const unsigned char*>(header.constData());
        last = (bytes[0] & 0x80) != 0;
        const auto type = bytes[0] & 0x7f;
        const auto length = (unsigned(bytes[1]) << 16) | (unsigned(bytes[2]) << 8) | bytes[3];
        const auto end = file.pos() + length;
        if (++blocks > maxMetadataBlocks || end > maxMetadataBytes || end > info.fileBytes ||
            type == 127 || (blocks == 1 ? (type != 0 || length != 34) : type == 0)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "FLAC metadata is incomplete, exceeds a resource limit, or has invalid STREAMINFO."))};
        }
        if ((type == 2 && length < 4) || (type == 3 && length % 18 != 0) ||
            (type == 4 && length < 8) || (type == 5 && length < 396) ||
            (type == 6 && length < 32) ||
            (type >= 3 && type <= 5 && std::exchange(seen[std::size_t(type)], true))) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "A FLAC metadata block is incomplete or duplicated."))};
        }
        if (type < FLAC__METADATA_TYPE_UNDEFINED) {
            info.metadata.append(QString::fromLatin1(FLAC__MetadataTypeString[type]));
        } else {
            info.metadata.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Unknown block %1")).arg(type));
        }
        if (type == FLAC__METADATA_TYPE_VORBIS_COMMENT) {
            validateFlacComment(readExact(file, length));
        } else if (type == FLAC__METADATA_TYPE_PICTURE) {
            validateFlacPicture(readExact(file, length));
        }
        seek(file, end);
    }
    info.metadataBytes = file.pos();
    seek(file, 0);
}

namespace {

class FlacReader final : public Reader {
public:
    FlacReader(QFile& file, const Control& control, bool retainBlocks)
        : file_(file), control_(control), retainBlocks_(retainBlocks),
        decoder_(FLAC__stream_decoder_new(), FLAC__stream_decoder_delete)
    {
        info.format = Format::flac;
        info.fileBytes = file.size();
        info.streamMd5 = QByteArray(16, '\0');
        preflightFlac(file, info, control_);
        if (!decoder_ || !FLAC__stream_decoder_set_md5_checking(decoder_.get(), true) ||
            !FLAC__stream_decoder_set_metadata_respond_all(decoder_.get())) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot create the FLAC decoder."))};
        }
        samples_.reserve(std::size_t(FLAC__MAX_BLOCK_SIZE) * FLAC__MAX_CHANNELS);
        const auto status = FLAC__stream_decoder_init_stream(decoder_.get(), readData,
            seekData, tellData, lengthData, eofData, frame, metadata, error, this);
        if (status != FLAC__STREAM_DECODER_INIT_STATUS_OK) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot initialize the FLAC decoder: %1")).arg(
                QString::fromLatin1(FLAC__StreamDecoderInitStatusString[status]))};
        }
        require(FLAC__stream_decoder_process_until_end_of_metadata(decoder_.get()));
        recordPosition();
        const auto& spec = info.spec;
        if (!spec.channels || spec.channels > FLAC__MAX_CHANNELS || spec.bits < 4 ||
            spec.bits > 32 || !FLAC__format_sample_rate_is_valid(spec.rate) ||
            !spec.rate || !maxBlock_ || maxBlock_ > FLAC__MAX_BLOCK_SIZE || info.frames > maxFrames) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The FLAC STREAMINFO audio properties are invalid."))};
        }

        if (info.streamMd5 == QByteArray(16, '\0')) {
            info.streamMd5.clear();
            info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "The source FLAC has no STREAMINFO MD5.")));
        }
    }

    bool seekFrame(std::uint64_t target) override
    {
        if (finished_ || target >= maxFrames || (info.frames && target >= info.frames)) {
            return false;
        }
        control_.check();
        samples_.clear();
        decoded_ = target;
        require(FLAC__stream_decoder_seek_absolute(decoder_.get(), target));
        recordPosition();
        buffered_ = !samples_.empty();
        return buffered_;
    }

    std::uint64_t discoverFrames() override
    {
        const auto total = FLAC__stream_decoder_find_total_samples(decoder_.get());
        control_.check();
        return total <= maxFrames ? total : 0;
    }

    std::span<const std::int32_t> next() override
    {
        if (std::exchange(buffered_, false)) {
            return samples_;
        }
        samples_.clear();
        while (!finished_ && samples_.empty()) {
            control_.check();
            require(FLAC__stream_decoder_process_single(decoder_.get()));
            if (!samples_.empty()) {
                recordPosition();
            }
            if (FLAC__stream_decoder_get_state(decoder_.get()) == FLAC__STREAM_DECODER_END_OF_STREAM) {
                if (lastPosition_ != FLAC__uint64(info.fileBytes)) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The FLAC stream ends with bytes that cannot be decoded completely."))};
                }
                if (info.frames && info.frames != decoded_) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The total sample count in FLAC STREAMINFO differs from the decoded count."))};
                }
                if (!FLAC__stream_decoder_finish(decoder_.get())) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "FLAC STREAMINFO MD5 verification failed."))};
                }
                info.frames = decoded_;
                finished_ = true;
            }
        }
        return samples_;
    }

private:
    void recordPosition()
    {
        if (!FLAC__stream_decoder_get_decode_position(decoder_.get(), &lastPosition_)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot verify the FLAC stream boundary."))};
        }
    }

    void require(bool success) const
    {
        if (callbackError_) {
            std::rethrow_exception(callbackError_);
        }
        if (streamError_) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Corrupt FLAC stream: %1")).arg(
                QString::fromLatin1(FLAC__StreamDecoderErrorStatusString[*streamError_]))};
        }
        if (!success || frameError_ ||
            FLAC__stream_decoder_get_state(decoder_.get()) > FLAC__STREAM_DECODER_END_OF_STREAM) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "FLAC decoding failed or frame properties differ: %1")).arg(
                QString::fromLatin1(FLAC__stream_decoder_get_resolved_state_string(decoder_.get())))};
        }
    }

    static FLAC__StreamDecoderReadStatus readData(const FLAC__StreamDecoder*,
        FLAC__byte buffer[], std::size_t* bytes, void* context) noexcept
    {
        auto& self = *static_cast<FlacReader*>(context);
        if (self.callbackError_ || self.streamError_) {
            *bytes = 0;
            return FLAC__STREAM_DECODER_READ_STATUS_ABORT;
        }
        try {
            self.control_.check();
        } catch (...) {
            self.callbackError_ = std::current_exception();
            *bytes = 0;
            return FLAC__STREAM_DECODER_READ_STATUS_ABORT;
        }
        const auto count = self.file_.read(reinterpret_cast<char*>(buffer), qint64(*bytes));
        *bytes = count > 0 ? std::size_t(count) : 0;
        if (count < 0) {
            return FLAC__STREAM_DECODER_READ_STATUS_ABORT;
        }
        return count ? FLAC__STREAM_DECODER_READ_STATUS_CONTINUE
                     : FLAC__STREAM_DECODER_READ_STATUS_END_OF_STREAM;
    }

    static FLAC__StreamDecoderSeekStatus seekData(const FLAC__StreamDecoder*,
        FLAC__uint64 offset, void* context) noexcept
    {
        auto& file = static_cast<FlacReader*>(context)->file_;
        return offset <= std::uint64_t(file.size()) && file.seek(qint64(offset))
            ? FLAC__STREAM_DECODER_SEEK_STATUS_OK : FLAC__STREAM_DECODER_SEEK_STATUS_ERROR;
    }

    static FLAC__StreamDecoderTellStatus tellData(const FLAC__StreamDecoder*,
        FLAC__uint64* offset, void* context) noexcept
    {
        *offset = std::uint64_t(static_cast<FlacReader*>(context)->file_.pos());
        return FLAC__STREAM_DECODER_TELL_STATUS_OK;
    }

    static FLAC__StreamDecoderLengthStatus lengthData(const FLAC__StreamDecoder*,
        FLAC__uint64* length, void* context) noexcept
    {
        *length = std::uint64_t(static_cast<FlacReader*>(context)->info.fileBytes);
        return FLAC__STREAM_DECODER_LENGTH_STATUS_OK;
    }

    static FLAC__bool eofData(const FLAC__StreamDecoder*, void* context) noexcept
    {
        return static_cast<FlacReader*>(context)->file_.atEnd();
    }

    static FLAC__StreamDecoderWriteStatus frame(const FLAC__StreamDecoder*, const FLAC__Frame* frame,
        const FLAC__int32* const buffer[], void* context) noexcept
    {
        auto& self = *static_cast<FlacReader*>(context);
        const auto& header = frame->header;
        const auto& spec = self.info.spec;
        if (self.streamError_ || !self.samples_.empty() ||
            header.channels != spec.channels || header.bits_per_sample != spec.bits ||
            header.sample_rate != spec.rate || !header.blocksize || header.blocksize > self.maxBlock_ ||
            self.decoded_ + header.blocksize > maxFrames ||
            (self.info.frames && self.decoded_ + header.blocksize > self.info.frames) ||
            (header.number_type == FLAC__FRAME_NUMBER_TYPE_SAMPLE_NUMBER &&
             header.number.sample_number != self.decoded_)) {
            self.frameError_ = true;
            return FLAC__STREAM_DECODER_WRITE_STATUS_ABORT;
        }
        self.samples_.resize(std::size_t(header.blocksize) * spec.channels);
        for (unsigned i = 0; i < header.blocksize; ++i) {
            for (unsigned channel = 0; channel < spec.channels; ++channel) {
                self.samples_[std::size_t(i) * spec.channels + channel] = buffer[channel][i];
            }
        }
        self.decoded_ += header.blocksize;
        return FLAC__STREAM_DECODER_WRITE_STATUS_CONTINUE;
    }

    static void metadata(const FLAC__StreamDecoder*, const FLAC__StreamMetadata* data, void* context) noexcept
    {
        auto& self = *static_cast<FlacReader*>(context);
        if (data->type == FLAC__METADATA_TYPE_STREAMINFO) {
            const auto& stream = data->data.stream_info;
            self.info.spec = {stream.sample_rate, stream.bits_per_sample, stream.channels, defaultMask(stream.channels)};
            self.info.frames = stream.total_samples;
            self.maxBlock_ = stream.max_blocksize;
            std::copy_n(reinterpret_cast<const char*>(stream.md5sum), 16, self.info.streamMd5.data());
            return;
        }
        try {
            if (data->type == FLAC__METADATA_TYPE_VORBIS_COMMENT) {
                inspectComment(*data, self.info);
            }
            if (!self.retainBlocks_) {
                return;
            }
            MetadataBlock copy(FLAC__metadata_object_clone(data), FLAC__metadata_object_delete);
            if (!copy) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot read the FLAC metadata block."))};
            }
            self.blocks.push_back(std::move(copy));
        } catch (...) {
            if (!self.callbackError_) {
                self.callbackError_ = std::current_exception();
            }
        }
    }

    static void error(const FLAC__StreamDecoder*, FLAC__StreamDecoderErrorStatus status, void* context) noexcept
    {
        static_cast<FlacReader*>(context)->streamError_ = status;
    }

    QFile& file_;
    const Control& control_;
    bool retainBlocks_;
    std::unique_ptr<FLAC__StreamDecoder, decltype(&FLAC__stream_decoder_delete)> decoder_;
    std::vector<std::int32_t> samples_;
    std::optional<FLAC__StreamDecoderErrorStatus> streamError_;
    std::exception_ptr callbackError_;
    FLAC__uint64 lastPosition_{};
    std::uint64_t decoded_{};
    unsigned maxBlock_{};
    bool frameError_{};
    bool finished_{};
    bool buffered_{};
};

class FlacWriter final : public Writer {
public:
    FlacWriter(QFile& file, const Reader& source, const EncoderOptions& options, Messages& warnings)
        : file_(file), channels_(source.info.spec.channels),
          metadata_(outputMetadata(source, options, warnings)),
          encoder_(FLAC__stream_encoder_new(), FLAC__stream_encoder_delete)
    {
        auto* enc = encoder_.get();
        const auto& input = source.info;
        if (input.frames > maxFrames) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The source exceeds the FLAC STREAMINFO sample count limit."))};
        }
        if (!enc || !FLAC__stream_encoder_set_compression_level(enc, options.number(u"level", 5))) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot create the FLAC encoder."))};
        }
        const auto subset = options.boolean(u"subset", true);
        const auto midSide = options.boolean(u"mid-side", FLAC__stream_encoder_get_do_mid_side_stereo(enc));
        const auto defaultLoose = midSide && FLAC__stream_encoder_get_loose_mid_side_stereo(enc);
        const auto loose = options.boolean(u"loose-mid-side", defaultLoose);
        const auto riceMin = options.number(u"rice-min", FLAC__stream_encoder_get_min_residual_partition_order(enc));
        const auto riceMax = options.number(u"rice-max", FLAC__stream_encoder_get_max_residual_partition_order(enc));
        const auto lpc = options.number(u"lpc-order", FLAC__stream_encoder_get_max_lpc_order(enc));
        if (riceMin > riceMax || (loose && !midSide)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The minimum Rice partition order cannot exceed the maximum. Loose mid-side requires mid-side stereo."))};
        }
        if (subset && input.spec.channelMask != defaultMask(channels_)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The source uses a custom channel layout. Disable Streamable Subset to preserve it."))};
        }
        if (subset && std::ranges::any_of(input.comments, [](const QString& tag) {
                return tag.startsWith(u"WAVEFORMATEXTENSIBLE_CHANNEL_MASK="_s, Qt::CaseInsensitive);
            })) {
            warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "The source channel-mask tag matches the FLAC default.")));
        }
        if (channels_ != 2 && (options.boolean(u"mid-side", false) ||
                               options.boolean(u"loose-mid-side", false))) {
            warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "The source is not stereo. Mid-side settings were skipped.")));
        }
        if (lpc == 0 && (!options.normalizedApodization.isEmpty() || options.boolean(u"qlp-search", false) ||
                         options.boolean(u"exhaustive", false) || options.number(u"qlp-precision", 0))) {
            warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "An LPC order of 0 disables window functions and LPC model search.")));
        }
        const auto threads = options.number(u"threads", 1);
        if (threads > 1 &&
            FLAC__stream_encoder_set_num_threads(enc, threads) != FLAC__STREAM_ENCODER_SET_NUM_THREADS_OK) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "This libFLAC build cannot use the requested encoder thread count."))};
        }
        if (!FLAC__stream_encoder_set_channels(enc, channels_) ||
            !FLAC__stream_encoder_set_sample_rate(enc, input.spec.rate) ||
            !FLAC__stream_encoder_set_bits_per_sample(enc, input.spec.bits) ||
            !FLAC__stream_encoder_set_total_samples_estimate(enc, input.frames) ||
            !FLAC__stream_encoder_set_verify(enc, options.boolean(u"verify", true)) ||
            !FLAC__stream_encoder_set_streamable_subset(enc, subset) ||
            !FLAC__stream_encoder_set_blocksize(enc, options.number(u"block-size", 0)) ||
            !FLAC__stream_encoder_set_max_lpc_order(enc, lpc) ||
            !FLAC__stream_encoder_set_qlp_coeff_precision(enc, options.number(u"qlp-precision", 0)) ||
            !FLAC__stream_encoder_set_do_qlp_coeff_prec_search(enc, options.boolean(u"qlp-search", false)) ||
            !FLAC__stream_encoder_set_do_exhaustive_model_search(enc, options.boolean(u"exhaustive", false)) ||
            !FLAC__stream_encoder_set_min_residual_partition_order(enc, riceMin) ||
            !FLAC__stream_encoder_set_max_residual_partition_order(enc, riceMax) ||
            !FLAC__stream_encoder_set_do_mid_side_stereo(enc, midSide) ||
            !FLAC__stream_encoder_set_loose_mid_side_stereo(enc, loose) ||
            !FLAC__stream_encoder_set_limit_min_bitrate(enc, options.boolean(u"min-bitrate", false)) ||
            (!options.normalizedApodization.isEmpty() &&
                !FLAC__stream_encoder_set_apodization(enc, options.normalizedApodization.constData()))) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot apply the FLAC encoder settings."))};
        }
        for (const auto& block : metadata_) {
            metadataPointers_.push_back(block.get());
        }
        if (!metadataPointers_.empty() && !FLAC__stream_encoder_set_metadata(
            enc, metadataPointers_.data(), unsigned(metadataPointers_.size()))) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot set metadata for the FLAC output."))};
        }
        const auto result = FLAC__stream_encoder_init_stream(enc, writeData, seekData, tellData, nullptr, this);
        if (result != FLAC__STREAM_ENCODER_INIT_STATUS_OK) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The FLAC encoder settings are incompatible with the audio format: %1")).arg(
                QString::fromLatin1(FLAC__StreamEncoderInitStatusString[result]))};
        }
    }

    void push(std::span<const std::int32_t> samples) override
    {
        if (!FLAC__stream_encoder_process_interleaved(encoder_.get(),
            samples.data(), unsigned(samples.size() / channels_))) {
            fail();
        }
    }

    void finish() override
    {
        if (!FLAC__stream_encoder_finish(encoder_.get())) {
            fail();
        }
    }

private:
    [[noreturn]] void fail() const
    {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "FLAC encoding or Encoder Verify failed: %1")).arg(QString::fromLatin1(
            FLAC__stream_encoder_get_resolved_state_string(encoder_.get())))};
    }

    static FLAC__StreamEncoderWriteStatus writeData(const FLAC__StreamEncoder*, const FLAC__byte data[],
        std::size_t bytes, unsigned, unsigned, void* context) noexcept
    {
        auto& file = static_cast<FlacWriter*>(context)->file_;
        return file.write(reinterpret_cast<const char*>(data), qint64(bytes)) == qint64(bytes)
            ? FLAC__STREAM_ENCODER_WRITE_STATUS_OK : FLAC__STREAM_ENCODER_WRITE_STATUS_FATAL_ERROR;
    }

    static FLAC__StreamEncoderSeekStatus seekData(const FLAC__StreamEncoder*,
        FLAC__uint64 offset, void* context) noexcept
    {
        return offset <= std::uint64_t(std::numeric_limits<qint64>::max()) &&
            static_cast<FlacWriter*>(context)->file_.seek(qint64(offset))
            ? FLAC__STREAM_ENCODER_SEEK_STATUS_OK : FLAC__STREAM_ENCODER_SEEK_STATUS_ERROR;
    }

    static FLAC__StreamEncoderTellStatus tellData(const FLAC__StreamEncoder*,
        FLAC__uint64* offset, void* context) noexcept
    {
        *offset = std::uint64_t(static_cast<FlacWriter*>(context)->file_.pos());
        return FLAC__STREAM_ENCODER_TELL_STATUS_OK;
    }

    QFile& file_;
    unsigned channels_;
    std::vector<MetadataBlock> metadata_;
    std::vector<FLAC__StreamMetadata*> metadataPointers_;
    std::unique_ptr<FLAC__StreamEncoder, decltype(&FLAC__stream_encoder_delete)> encoder_;
};

} // namespace

std::unique_ptr<Reader> openFlac(QFile& file, const Control& control, bool retainBlocks)
{
    return std::make_unique<FlacReader>(file, control, retainBlocks);
}

std::unique_ptr<Writer> makeFlac(QFile& file, const Reader& input, const EncoderOptions& options, Messages& warnings)
{
    return std::make_unique<FlacWriter>(file, input, options, warnings);
}

} // namespace studio::detail
