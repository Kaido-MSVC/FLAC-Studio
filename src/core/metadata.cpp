#include "io.hpp"

#include <QRegularExpression>
#include <algorithm>

using namespace Qt::StringLiterals;

namespace studio::detail {
namespace {

const FLAC__uint64 placeholder = FLAC__STREAM_METADATA_SEEKPOINT_PLACEHOLDER;
constexpr std::size_t maxSeekPoints = 65536;
constexpr QByteArrayView channelTag("WAVEFORMATEXTENSIBLE_CHANNEL_MASK=");

MetadataBlock newBlock(FLAC__MetadataType type)
{
    MetadataBlock block(FLAC__metadata_object_new(type), FLAC__metadata_object_delete);
    if (!block) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot allocate FLAC metadata."))};
    }
    return block;
}

void checked(bool ok)
{
    if (!ok) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot create FLAC metadata."))};
    }
}

} // namespace

void inspectComment(const FLAC__StreamMetadata& data, AudioInfo& info)
{
    const auto& tags = data.data.vorbis_comment;
    bool foundMask = false;
    static const QRegularExpression hex(u"^0x[0-9a-f]{1,8}\\z"_s, QRegularExpression::CaseInsensitiveOption);
    for (std::uint32_t i = 0; i < tags.num_comments; ++i) {
        const auto& entry = tags.comments[i];
        const auto text = QByteArrayView(reinterpret_cast<const char*>(entry.entry), entry.length);
        if (text.first(std::min(text.size(), channelTag.size())).compare(channelTag, Qt::CaseInsensitive) == 0) {
            const auto value = QString::fromLatin1(text.sliced(channelTag.size()));
            bool ok = false;
            const auto mask = value.mid(2).toUInt(&ok, 16);
            if (foundMask || !ok || !hex.match(value).hasMatch() || mask > 0x3ffff ||
                unsigned(std::popcount(mask)) > info.spec.channels) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The FLAC channel-mask tag is invalid or duplicated."))};
            }
            info.spec.channelMask = mask;
            foundMask = true;
        }
        if (i < 128) {
            auto length = std::min<qsizetype>(1024, text.size());
            while (length > 0 && length < text.size() && (quint8(text[length]) & 0xc0) == 0x80) {
                --length;
            }
            auto preview = QString::fromUtf8(text.first(length));
            if (text.size() > 1024) {
                preview += u'…';
            }
            info.comments.append(preview);
        }
    }
    if (tags.num_comments > 128) {
        info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "The metadata preview shows at most 128 Vorbis tags.")));
    }
}

std::vector<MetadataBlock> outputMetadata(const Reader& source,
    const EncoderOptions& options, Messages& warnings)
{
    const auto& info = source.info;
    const auto overrideSeek = options.values.contains(u"seek-seconds"_s);
    const auto overridePadding = options.values.contains(u"padding"_s);
    std::vector<MetadataBlock> blocks;
    std::vector<FLAC__uint64> points;
    bool hasComment = false;
    bool hasPlaceholder = false;
    for (const auto& block : source.blocks) {
        switch (block->type) {
        case FLAC__METADATA_TYPE_SEEKTABLE: {
            const auto& table = block->data.seek_table;
            if (overrideSeek) {
                break;
            }
            if (table.num_points > maxSeekPoints || !FLAC__metadata_object_seektable_is_legal(block.get())) {
                warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "The source seek table is invalid or exceeds 65,536 points. Rebuilding it at 10-second intervals.")));
                break;
            }
            points.reserve(table.num_points);
            for (unsigned i = 0; i < table.num_points; ++i) {
                const auto n = table.points[i].sample_number;
                if (n == placeholder) {
                    hasPlaceholder = true;
                } else if (!info.frames || n < info.frames) {
                    points.push_back(n);
                } else {
                    warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "A source seek point beyond the end of the audio was skipped.")));
                    break;
                }
            }
            break;
        }
        case FLAC__METADATA_TYPE_PADDING:
            if (overridePadding) {
                break;
            }
            [[fallthrough]];
        case FLAC__METADATA_TYPE_APPLICATION:
        case FLAC__METADATA_TYPE_CUESHEET:
        case FLAC__METADATA_TYPE_PICTURE:
        case FLAC__METADATA_TYPE_VORBIS_COMMENT: {
            if (block->type == FLAC__METADATA_TYPE_APPLICATION) {
                const auto id = QByteArray(reinterpret_cast<const char*>(block->data.application.id), 4).toHex();
                warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "APPLICATION (ID %1) was preserved as-is. Timing or offset data in this block is defined by the original application."))
                    .arg(QString::fromLatin1(id)));
            } else if (block->type == FLAC__METADATA_TYPE_VORBIS_COMMENT) {
                hasComment = true;
                const auto& vendor = block->data.vorbis_comment.vendor_string;
                if (QByteArrayView(reinterpret_cast<const char*>(vendor.entry), vendor.length) !=
                    QByteArrayView(FLAC__VENDOR_STRING)) {
                    warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Vorbis tags were retained. The encoder identification string was updated to the current libFLAC.")));
                }
            }
            MetadataBlock copy(FLAC__metadata_object_clone(block.get()), FLAC__metadata_object_delete);
            checked(bool(copy));
            blocks.push_back(std::move(copy));
            break;
        }
        default:
            warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Unknown FLAC metadata block %1 was not retained.")).arg(int(block->type)));
            break;
        }
    }

    if (!hasComment && (!source.tags.text.empty() || info.spec.channelMask != defaultMask(info.spec.channels))) {
        auto comment = newBlock(FLAC__METADATA_TYPE_VORBIS_COMMENT);
        bool oversized = false;
        const auto append = [&](QByteArray text) {
            if (comment->length + 4 + text.size() > 0xffffff ||
                comment->data.vorbis_comment.num_comments >= maxTagFields) {
                oversized = true;
                return;
            }
            FLAC__StreamMetadata_VorbisComment_Entry tag{
                unsigned(text.size()), reinterpret_cast<FLAC__byte*>(text.data())};
            checked(FLAC__metadata_object_vorbiscomment_append_comment(comment.get(), tag, true));
        };
        if (info.spec.channelMask != defaultMask(info.spec.channels)) {
            append(QByteArray(channelTag.data(), channelTag.size()) + "0x" + QByteArray::number(info.spec.channelMask, 16));
        }
        if (info.format != Format::flac) {
            for (const auto& tag : source.tags.text) {
                append(tag.toUtf8());
            }
        }
        if (oversized) {
            warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Some text tags exceed the FLAC comment block limit and were omitted.")));
        }
        blocks.push_back(std::move(comment));
    }

    bool oversizedPicture = false;
    for (const auto& image : source.tags.pictures) {
        auto description = image.description.toUtf8();
        if (32 + image.mime.size() + description.size() + image.bytes.size() > 0xffffff) {
            oversizedPicture = true;
            continue;
        }
        auto block = newBlock(FLAC__METADATA_TYPE_PICTURE);
        auto& picture = block->data.picture;
        picture.type = static_cast<FLAC__StreamMetadata_Picture_Type>(image.type);
        picture.width = image.width;
        picture.height = image.height;
        picture.depth = image.depth;
        picture.colors = image.colors;
        auto mime = image.mime;
        checked(FLAC__metadata_object_picture_set_mime_type(block.get(), mime.data(), true));
        checked(FLAC__metadata_object_picture_set_description(block.get(),
            reinterpret_cast<FLAC__byte*>(description.data()), true));
        checked(FLAC__metadata_object_picture_set_data(block.get(),
            reinterpret_cast<FLAC__byte*>(const_cast<char*>(image.bytes.constData())), unsigned(image.bytes.size()), true));
        blocks.push_back(std::move(block));
    }
    if (oversizedPicture) {
        warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Some pictures exceed the FLAC picture block limit and were omitted.")));
    }

    const auto seconds = options.number(u"seek-seconds", 10);
    if (info.frames && ((overrideSeek && seconds) || (!overrideSeek && points.empty() && !hasPlaceholder))) {
        const auto step = std::uint64_t(info.spec.rate) * seconds;
        const auto count = (info.frames - 1) / step + 1;
        if (count > maxSeekPoints) {
            warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "The seek table is limited to 65,536 points. The actual interval will be longer than requested.")));
        }
        auto table = newBlock(FLAC__METADATA_TYPE_SEEKTABLE);
        if (count > maxSeekPoints) {
            checked(FLAC__metadata_object_seektable_template_append_spaced_points(
                table.get(), unsigned(maxSeekPoints), info.frames));
        } else {
            checked(FLAC__metadata_object_seektable_template_append_spaced_points_by_samples(
                table.get(), unsigned(step), info.frames));
        }
        blocks.push_back(std::move(table));
    } else if (!overrideSeek && !points.empty()) {
        auto table = newBlock(FLAC__METADATA_TYPE_SEEKTABLE);
        checked(FLAC__metadata_object_seektable_template_append_points(
            table.get(), points.data(), unsigned(points.size())));
        checked(FLAC__metadata_object_seektable_template_sort(table.get(), true));
        blocks.push_back(std::move(table));
    } else if (overrideSeek && seconds && !info.frames) {
        warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "The source has no total sample count. A fixed-interval seek table was not created.")));
    }
    if (hasPlaceholder && !overrideSeek) {
        warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "Placeholders in the source seek table were skipped.")));
    }

    const auto padding = options.number(u"padding", isWaveFormat(info.format) ? 8192 : 0);
    if (padding) {
        auto block = newBlock(FLAC__METADATA_TYPE_PADDING);
        block->length = padding;
        blocks.push_back(std::move(block));
    }
    std::uint64_t bytes = 4096; // 包含自動產生的 STREAMINFO 與編碼器識別字串。
    for (const auto& block : blocks) {
        bytes += 4 + block->length;
    }
    if (bytes > maxMetadataBytes || blocks.size() + 2 > maxMetadataBlocks) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Output metadata exceeds 32 MiB or the block-count limit. Reduce padding or seek points."))};
    }
    return blocks;
}

} // namespace studio::detail
