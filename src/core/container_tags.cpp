#include "tags.hpp"

#include <QHash>
#include <QSet>
#include <QtEndian>
#include <qt_windows.h>
#include <algorithm>

using namespace Qt::StringLiterals;

namespace studio::detail {
namespace {

struct NativeMapping {
    QByteArrayView id;
    QStringView key;
};

constexpr NativeMapping riffText[] = {
    {"INAM", u"TITLE"}, {"IART", u"ARTIST"}, {"IPRD", u"ALBUM"}, {"ICRD", u"DATE"},
    {"IGNR", u"GENRE"}, {"ICMT", u"COMMENT"}, {"ICOP", u"COPYRIGHT"}, {"IMUS", u"COMPOSER"},
    {"ITRK", u"TRACKNUMBER"}, {"IPRT", u"TRACKNUMBER"}, {"ISRC", u"SOURCE"}, {"ILNG", u"LANGUAGE"},
    {"IENG", u"ENGINEER"}, {"ITCH", u"TECHNICIAN"}, {"ISFT", u"ENCODING"}, {"IENC", u"ENCODEDBY"},
    {"IKEY", u"KEYWORDS"}, {"ISBJ", u"SUBJECT"}, {"IMED", u"MEDIA"}, {"IPUB", u"PUBLISHER"}
};

constexpr NativeMapping aiffText[] = {
    {"NAME", u"TITLE"}, {"AUTH", u"ARTIST"}, {"(c) ", u"COPYRIGHT"}, {"ANNO", u"COMMENT"}
};

std::span<const NativeMapping> mappings(bool wav)
{
    if (wav) {
        return riffText;
    }
    return aiffText;
}

bool isPlainAscii(QByteArrayView bytes)
{
    return std::ranges::all_of(bytes, [](unsigned char c) {
        return (c >= 32 && c <= 126) || c == '\r' || c == '\n' || c == '\t';
    });
}

std::optional<QString> nativeString(QByteArrayView bytes, bool wav, unsigned codePage, bool invalid)
{
    if (invalid) {
        return std::nullopt;
    }
    if (bytes.empty() || (isPlainAscii(bytes) && (!wav || !codePage))) {
        return QString::fromLatin1(bytes);
    }
    if (!wav || bytes.contains('\0')) {
        return std::nullopt;
    }
    // RIFF CSET 的預設是 ISO-8859-1。低控制碼及 0x80–0x9f 沒有文字對應。
    if (codePage == 0 || codePage == 28591) {
        if (!std::ranges::all_of(bytes, [](unsigned char c) {
            return (c >= 32 && c <= 126) || c >= 160 || c == '\r' || c == '\n' || c == '\t';
        })) {
            return std::nullopt;
        }
        return QString::fromLatin1(bytes);
    }
    if (codePage < 37 || codePage == 42 || codePage == 65000 || bytes.empty()) {
        return std::nullopt;
    }
    const auto size = int(bytes.size());
    const auto count = MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS, bytes.data(), size, nullptr, 0);
    if (count <= 0) {
        return std::nullopt;
    }
    std::wstring buffer(count, L'\0');
    if (MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS, bytes.data(), size, buffer.data(), count) != count) {
        return std::nullopt;
    }
    auto result = QString::fromWCharArray(buffer.data(), count);
    if (!result.isValidUtf16() || result.contains(QChar::Null)) {
        return std::nullopt;
    }
    return result;
}

// 模擬 ANSI 標籤工具把 Unicode 寫進 RIFF INFO／AIFF 文字時的降級：拆出重音後只留 ASCII，
// 其他字元（含補充平面字元）各換成一個 ?。只用於比對，不會寫入輸出。
QString asciiDowngrade(QStringView value)
{
    const auto decomposed = value.toString().normalized(QString::NormalizationForm_D);
    QString result;
    result.reserve(decomposed.size());
    for (qsizetype i = 0; i < decomposed.size(); ++i) {
        const auto ch = decomposed.at(i);
        if (ch.unicode() < 128) {
            result += ch;
        } else if (!ch.isMark()) {
            result += u'?';
            if (ch.isHighSurrogate() && i + 1 < decomposed.size() && decomposed.at(i + 1).isLowSurrogate()) {
                ++i;
            }
        }
    }
    return result;
}

void appendChunk(QByteArray& output, QByteArrayView id, QByteArrayView data, bool wav)
{
    output.append(id);
    if (wav) {
        appendLe(output, quint32(data.size()), 4);
    } else {
        appendBe(output, quint32(data.size()), 4);
    }
    output.append(data);
    if (data.size() & 1) {
        output.append('\0');
    }
}

QByteArray nativeChunks(const QStringList& tags, bool wav)
{
    QByteArray chunks;
    QSet<QStringView> written;
    for (const auto& tag : tags) {
        const auto split = tag.indexOf(u'=');
        const auto key = QStringView(tag).first(split);
        const auto value = QStringView(tag).sliced(split + 1);
        const auto table = mappings(wav);
        const auto match = std::ranges::find(table, key, &NativeMapping::key);
        if (match == table.end() || written.contains(key) || value.size() > 1024) {
            continue;
        }
        auto bytes = value.toLatin1();
        if (QString::fromLatin1(bytes) != value || !isPlainAscii(bytes)) {
            continue;
        }
        written.insert(key);
        if (wav) {
            bytes.append('\0');
        }
        appendChunk(chunks, match->id, bytes, wav);
    }
    if (wav && !chunks.isEmpty()) {
        QByteArray list;
        appendChunk(list, "LIST", "INFO" + chunks, true);
        return list;
    }
    return chunks;
}

[[noreturn]] void malformedFlacTags()
{
    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "FLAC comments or pictures are malformed or exceed the metadata limits."))};
}

} // namespace

bool validTagKey(QStringView key)
{
    return !key.empty() && key.size() <= 1024 && std::ranges::all_of(key, [](QChar ch) {
        return ch.unicode() >= 32 && ch.unicode() <= 125 && ch != u'=';
    });
}

void addTag(Tags& tags, QStringView key, QStringView value)
{
    if (tags.text.size() >= maxTagFields || !validTagKey(key) ||
        key.compare(u"WAVEFORMATEXTENSIBLE_CHANNEL_MASK", Qt::CaseInsensitive) == 0 || !value.isValidUtf16() ||
        value.size() > maxTextBytes || value.contains(QChar::Null)) {
        tags.omitted = true;
        return;
    }
    tags.text.append(key.toString() + u'=' + value);
}

void addNumberTag(Tags& tags, QStringView key, QStringView value)
{
    const auto slash = value.indexOf(u'/');
    const auto digits = [](QStringView s) {
        return !s.empty() && std::ranges::all_of(s, [](QChar c) { return c >= u'0' && c <= u'9'; });
    };
    if (slash > 0 && digits(value.first(slash)) && digits(value.sliced(slash + 1))) {
        addTag(tags, key, value.first(slash));
        addTag(tags, key == u"TRACKNUMBER" ? u"TOTALTRACKS" : u"TOTALDISCS", value.sliced(slash + 1));
    } else {
        addTag(tags, key, value);
    }
}

bool ContainerTags::read(QFile& file, QByteArrayView id, quint64 chunkBytes, Format format, const Control& control)
{
    const bool wav = isWaveFormat(format);
    const auto table = mappings(wav);
    const auto native = std::ranges::find(table, id, &NativeMapping::id);
    const bool id3 = id == "ID3 " || id == "id3 ";
    const bool info = wav && id == "INFO";
    const bool cset = wav && id == "CSET";
    const bool comt = !wav && id == "COMT";
    if (!id3 && !info && !cset && !comt && native == table.end()) {
        return false;
    }
    if (chunkBytes > quint64(maxMetadataBytes - bytes_)) {
        tags_.omitted = true;
        return true;
    }
    const auto size = qint64(chunkBytes);
    bytes_ += size;
    if (id3) {
        readId3(readExact(file, size), tags_, control);
    } else if (cset) {
        if (csetSeen_ || size != 8) {
            csetInvalid_ = true;
            tags_.omitted = true;
        } else {
            const auto csetData = readExact(file, size);
            codePage_ = qFromLittleEndian<quint16>(csetData.constData());
            tags_.omitted |= std::ranges::any_of(QByteArrayView(csetData).sliced(2), [](char c) { return c != 0; });
        }
        csetSeen_ = true;
    } else if (info) {
        const auto end = file.pos() + size;
        qsizetype fields = 0;
        while (file.pos() < end) {
            control.check();
            if (end - file.pos() < 8 || ++fields > maxTagFields || native_.size() >= maxTagFields) {
                tags_.omitted = true;
                break;
            }
            const auto header = readExact(file, 8);
            const auto fieldId = QByteArrayView(header).first(4);
            const auto length = qFromLittleEndian<quint32>(header.constData() + 4);
            const auto alignedLength = qint64(length) + (length & 1U);
            if (alignedLength > end - file.pos()) {
                tags_.omitted = true;
                break;
            }
            const auto next = file.pos() + alignedLength;
            const auto match = std::ranges::find(table, fieldId, &NativeMapping::id);
            if (length && length <= maxTextBytes + 1 && match != table.end()) {
                auto raw = readExact(file, length);
                const auto nul = raw.indexOf('\0');
                if (nul >= 0 && std::ranges::all_of(QByteArrayView(raw).sliced(nul), [](char c) { return !c; })) {
                    raw.truncate(nul);
                    native_.push_back({match->key.toString(), std::move(raw)});
                } else {
                    tags_.omitted = true;
                }
            } else {
                tags_.omitted = true;
            }
            seek(file, next);
        }
    } else if (comt) {
        if (size < 2) {
            tags_.omitted = true;
            return true;
        }
        const auto end = file.pos() + size;
        const auto count = qFromBigEndian<quint16>(readExact(file, 2).constData());
        tags_.omitted |= count != 0; // COMT 的時間與標記關聯沒有文字標籤對應。
        qsizetype read = 0;
        while (read < count && native_.size() < maxTagFields && end - file.pos() >= 8) {
            control.check();
            const auto header = readExact(file, 8);
            const auto length = qFromBigEndian<quint16>(header.constData() + 6);
            if (length + (length & 1U) > end - file.pos()) {
                break;
            }
            native_.push_back({u"COMMENT"_s, readExact(file, length)});
            seek(file, file.pos() + (length & 1U));
            ++read;
        }
        tags_.omitted |= read != count || file.pos() != end;
    } else if (size <= maxTextBytes && native_.size() < maxTagFields) {
        native_.push_back({native->key.toString(), readExact(file, size)});
    } else {
        tags_.omitted = true;
    }
    return true;
}

void ContainerTags::finish(Reader& reader, const Control& control)
{
    QHash<QString, qsizetype> id3Values;
    QSet<QString> id3Keys;
    QSet<QString> id3Downgraded;
    for (const auto& entry : tags_.text) {
        const auto split = entry.indexOf(u'=');
        const auto key = entry.first(split).toUpper();
        ++id3Values[key + QStringView(entry).sliced(split)];
        id3Keys.insert(key);
        id3Downgraded.insert(key + u'=' + asciiDowngrade(QStringView(entry).sliced(split + 1)));
    }
    const bool wav = isWaveFormat(reader.info.format);
    bool conflict = false;
    bool downgraded = false;
    for (const auto& entry : native_) {
        control.check();
        const auto value = nativeString(entry.bytes, wav, codePage_, csetInvalid_);
        if (!value) {
            tags_.omitted = true;
            continue;
        }
        Tags fields;
        if (entry.key == u"TRACKNUMBER") {
            addNumberTag(fields, entry.key, *value);
        } else {
            addTag(fields, entry.key, *value);
        }
        tags_.omitted |= fields.omitted;
        for (auto& field : fields.text) {
            const auto mirror = id3Values.find(field);
            if (mirror != id3Values.end() && mirror.value()) {
                --mirror.value();
            } else if (mirror == id3Values.end() && id3Downgraded.contains(field)) {
                // 原生值只是同欄位 ID3 值的 ASCII 降級版本，沒有額外資訊。
                downgraded = true;
            } else {
                if (tags_.text.size() == maxTagFields) {
                    tags_.omitted = true;
                    break;
                }
                if (mirror == id3Values.end() && id3Keys.contains(field.first(field.indexOf(u'=')))) {
                    // ID3 保留在標準欄位。不同的原生值仍可在獨立欄位讀回。
                    field.prepend(wav ? u"RIFF INFO:" : u"AIFF TEXT:");
                    conflict = true;
                }
                tags_.text.append(std::move(field));
            }
        }
    }
    if (tags_.omitted) {
        reader.info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore",
            "Some source metadata is unsupported, invalid, or exceeds a limit and was omitted.")));
    }
    if (conflict) {
        reader.info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore",
            "ID3 and native text disagree. The differing native values were retained in separate tags.")));
    }
    if (downgraded) {
        reader.info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore",
            "Native text that is an ASCII-downgraded copy of ID3 was skipped.")));
    }
    if (tags_.text.size() > 128) {
        reader.info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "The metadata preview shows at most 128 text tags.")));
    }
    for (const auto& entry : tags_.text.first(std::min<qsizetype>(128, tags_.text.size()))) {
        auto length = std::min<qsizetype>(1024, entry.size());
        if (length < entry.size() && entry[length - 1].isHighSurrogate()) {
            --length;
        }
        reader.info.comments.append(length == entry.size() ? entry : entry.first(length) + u'…');
    }
    reader.tags = std::move(tags_);
}

QByteArray containerMetadata(const Reader& input, Format target, Messages& warnings, const Control& control)
{
    Tags flacTags;
    bool unsupported = false;
    for (const auto& block : input.blocks) {
        control.check();
        if (block->type == FLAC__METADATA_TYPE_VORBIS_COMMENT) {
            const auto& comment = block->data.vorbis_comment;
            for (unsigned i = 0; i < comment.num_comments; ++i) {
                const auto& entry = comment.comments[i];
                const QByteArrayView text(reinterpret_cast<const char*>(entry.entry), entry.length);
                const auto split = text.indexOf('=');
                if (split < 1 || !text.isValidUtf8()) {
                    flacTags.omitted = true;
                    continue;
                }
                if (text.first(split).compare(channelTag, Qt::CaseInsensitive) != 0) {
                    auto key = QString::fromLatin1(text.first(split));
                    if (!validTagKey(key)) {
                        flacTags.omitted = true;
                        continue;
                    }
                    key = key.toUpper();
                    addTag(flacTags, key == u"ALBUM ARTIST" ? u"ALBUMARTIST" : QStringView(key),
                        QString::fromUtf8(text.sliced(split + 1)));
                }
            }
        } else if (block->type == FLAC__METADATA_TYPE_PICTURE) {
            const auto& image = block->data.picture;
            const QByteArrayView mime(image.mime_type);
            const QByteArrayView description(reinterpret_cast<const char*>(image.description));
            if (flacTags.pictures.size() >= maxPictures || image.type > 20 || !image.data_length ||
                mime.empty() || mime.size() > 255 || description.size() > maxTextBytes) {
                flacTags.omitted = true;
                continue;
            }
            flacTags.pictures.push_back({unsigned(image.type), mime.toByteArray(), QString::fromUtf8(description),
                QByteArray(reinterpret_cast<const char*>(image.data), image.data_length),
                image.width, image.height, image.depth, image.colors});
        } else if (block->type != FLAC__METADATA_TYPE_PADDING && block->type != FLAC__METADATA_TYPE_SEEKTABLE) {
            unsupported = true;
        }
    }
    if (flacTags.omitted || unsupported) {
        warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore",
            "Some FLAC tags or blocks have no destination mapping or exceed a limit and were omitted.")));
    }
    const auto& tags = input.info.format == Format::flac ? flacTags : input.tags;
    const bool wav = isWaveFormat(target);
    auto chunks = nativeChunks(tags.text, wav);
    const auto id3 = writeId3(tags, warnings, control);
    if (!id3.isEmpty()) {
        if (id3.size() + chunks.size() + 8 > maxMetadataBytes) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The destination metadata exceeds the conversion limit."))};
        }
        appendChunk(chunks, wav ? "id3 " : "ID3 ", id3, wav);
    }
    return chunks;
}

void validateFlacComment(QByteArrayView bytes)
{
    const auto take = [&bytes]() -> quint32 {
        if (bytes.size() < 4) {
            malformedFlacTags();
        }
        const auto n = qFromLittleEndian<quint32>(bytes.data());
        bytes = bytes.sliced(4);
        return n;
    };
    const auto skipText = [&bytes](quint32 length) {
        if (length > bytes.size()) {
            malformedFlacTags();
        }
        if (!bytes.first(length).isValidUtf8()) {
            malformedFlacTags();
        }
        bytes = bytes.sliced(length);
    };
    skipText(take());
    const auto count = take();
    if (count > maxTagFields) {
        malformedFlacTags();
    }
    for (unsigned i = 0; i < count; ++i) {
        skipText(take());
    }
    if (!bytes.empty()) {
        malformedFlacTags();
    }
}

void validateFlacPicture(QByteArrayView bytes)
{
    const auto take = [&bytes](qsizetype offset, bool ascii) {
        const auto length = qFromBigEndian<quint32>(bytes.data() + offset);
        bytes = bytes.sliced(offset + 4);
        if (length > bytes.size()) {
            malformedFlacTags();
        }
        const auto text = bytes.first(length);
        if (text.contains('\0') || (ascii
                ? !std::ranges::all_of(text, [](unsigned char c) { return c >= 32 && c <= 126; })
                : !text.isValidUtf8())) {
            malformedFlacTags();
        }
        bytes = bytes.sliced(length);
    };
    take(4, true);
    if (bytes.size() < 24) {
        malformedFlacTags();
    }
    take(0, false);
    if (bytes.size() < 20 || qFromBigEndian<quint32>(bytes.data() + 16) != bytes.size() - 20) {
        malformedFlacTags();
    }
}

} // namespace studio::detail
