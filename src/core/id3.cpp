#include "tags.hpp"

#include <attachedpictureframe.h>
#include <commentsframe.h>
#include <id3v2framefactory.h>
#include <id3v2header.h>
#include <id3v2synchdata.h>
#include <id3v2tag.h>
#include <textidentificationframe.h>
#include <uniquefileidentifierframe.h>
#include <QDate>
#include <QHash>
#include <QSet>
#include <QtEndian>
#include <algorithm>

using namespace Qt::StringLiterals;

namespace studio::detail {
namespace {

namespace id3 = TagLib::ID3v2;
constexpr QByteArrayView musicBrainzOwner("http://musicbrainz.org");

struct FrameMapping { QByteArrayView id; QStringView key; };
constexpr FrameMapping standard[] = {
    {"TIT2", u"TITLE"}, {"TPE1", u"ARTIST"}, {"TALB", u"ALBUM"}, {"TPE2", u"ALBUMARTIST"},
    {"TDRC", u"DATE"}, {"TCON", u"GENRE"}, {"TCOM", u"COMPOSER"}, {"TRCK", u"TRACKNUMBER"},
    {"TPOS", u"DISCNUMBER"}, {"TSRC", u"ISRC"}, {"TPUB", u"PUBLISHER"}, {"TCOP", u"COPYRIGHT"},
    {"TEXT", u"LYRICIST"}, {"TPE3", u"CONDUCTOR"}, {"TPE4", u"REMIXER"}, {"TBPM", u"BPM"},
    {"TSOA", u"ALBUMSORT"}, {"TSO2", u"ALBUMARTISTSORT"}, {"TSOP", u"ARTISTSORT"},
    {"TSOT", u"TITLESORT"}, {"TSOC", u"COMPOSERSORT"}, {"TIT1", u"GROUPING"},
    {"TIT3", u"SUBTITLE"}, {"TSST", u"DISCSUBTITLE"}, {"TENC", u"ENCODEDBY"},
    {"TSSE", u"ENCODING"}, {"TLAN", u"LANGUAGE"}, {"TMED", u"MEDIA"}, {"TKEY", u"INITIALKEY"},
    {"TDOR", u"ORIGINALDATE"}, {"TOAL", u"ORIGINALALBUM"}, {"TOPE", u"ORIGINALARTIST"},
    {"TORY", u"ORIGINALDATE"}, {"TYER", u"DATE"}
};

struct UserMapping { QStringView description; QStringView key; };
constexpr UserMapping userNames[] = {
    {u"MusicBrainz Album Id", u"MUSICBRAINZ_ALBUMID"},
    {u"MusicBrainz Artist Id", u"MUSICBRAINZ_ARTISTID"},
    {u"MusicBrainz Album Artist Id", u"MUSICBRAINZ_ALBUMARTISTID"},
    {u"MusicBrainz Release Group Id", u"MUSICBRAINZ_RELEASEGROUPID"},
    {u"MusicBrainz Release Track Id", u"MUSICBRAINZ_RELEASETRACKID"},
    {u"MusicBrainz Disc Id", u"MUSICBRAINZ_DISCID"},
    {u"MusicBrainz Work Id", u"MUSICBRAINZ_WORKID"},
    {u"MusicBrainz Album Type", u"RELEASETYPE"}, {u"MusicBrainz Album Status", u"RELEASESTATUS"},
    {u"MusicBrainz Album Release Country", u"RELEASECOUNTRY"},
    {u"ALBUM ARTIST", u"ALBUMARTIST"}
};

struct LegacyDate {
    qsizetype yearIndex{-1};
    QStringList days;
    QStringList times;
    bool ambiguousYear{};
};

bool digits(QStringView value)
{
    return !value.empty() && std::ranges::all_of(value, [](QChar c) { return c >= u'0' && c <= u'9'; });
}

void mergeDate(const LegacyDate& date, Tags& tags)
{
    if (date.days.empty() && date.times.empty()) {
        return;
    }
    const auto year = date.yearIndex >= 0 ? tags.text[date.yearIndex].sliced(5) : QString();
    const auto dayMonth = date.days.size() == 1 ? date.days.front() : QString();
    const auto hourMinute = date.times.size() == 1 ? date.times.front() : QString();
    const bool hasDate = year.size() == 4 && digits(year) && dayMonth.size() == 4 && digits(dayMonth) &&
        QDate::isValid(year.toInt(), dayMonth.last(2).toInt(), dayMonth.first(2).toInt());
    const bool hasTime = hourMinute.size() == 4 && digits(hourMinute) &&
        QTime::isValid(hourMinute.first(2).toInt(), hourMinute.last(2).toInt(), 0, 0);
    if (!date.ambiguousYear && hasDate) {
        auto combined = u"DATE="_s + year + u'-' + dayMonth.last(2) + u'-' + dayMonth.first(2);
        if (hasTime) {
            combined += u'T' + hourMinute.first(2) + u':' + hourMinute.last(2);
        }
        tags.text[date.yearIndex] = std::move(combined);
        if (date.times.empty() || hasTime) {
            return;
        }
    } else {
        for (const auto& value : date.days) {
            addTag(tags, u"ID3V2:TDAT", value);
        }
    }
    for (const auto& value : date.times) {
        addTag(tags, u"ID3V2:TIME", value);
    }
}

TagLib::ByteVector tagBytes(QByteArrayView bytes)
{
    return {bytes.data(), unsigned(bytes.size())};
}

QByteArrayView byteView(const TagLib::ByteVector& bytes)
{
    return {bytes.data(), bytes.size()};
}

TagLib::String tagString(QStringView text)
{
    return {text.toUtf8().toStdString(), TagLib::String::UTF8};
}

std::optional<quint32> syncSize(QByteArrayView bytes)
{
    quint32 length = 0;
    for (const unsigned char c : bytes) {
        if (c > 127) {
            return std::nullopt;
        }
        length = (length << 7) | c;
    }
    return length;
}

// 驗證 ID3 的明確編碼。保留原始欄位，包括 TagLib 的文字清單會略過的空字串。
class TextFields {
public:
    TextFields(unsigned encoding, unsigned version)
        : encoding_(encoding), valid_(encoding <= (version < 4 ? 1U : 3U)) {}

    std::optional<QString> take(QByteArrayView& bytes, bool delimiterRequired)
    {
        if (!valid_) {
            return std::nullopt;
        }
        const auto width = encoding_ == 1 || encoding_ == 2 ? 2 : 1;
        qsizetype count = 0;
        while (count + width <= bytes.size() && count <= maxTextBytes) {
            if (!bytes[count] && (width == 1 || !bytes[count + 1])) {
                auto result = decode(bytes.first(count));
                bytes = bytes.sliced(count + width);
                return result;
            }
            count += width;
        }
        if (delimiterRequired || count != bytes.size() || count > maxTextBytes) {
            return std::nullopt;
        }
        const auto result = decode(bytes);
        bytes = {};
        return result;
    }

private:
    std::optional<QString> decode(QByteArrayView bytes)
    {
        if (encoding_ == 0) {
            return QString::fromLatin1(bytes);
        }
        if (encoding_ == 3) {
            return bytes.isValidUtf8() ? std::optional(QString::fromUtf8(bytes)) : std::nullopt;
        }
        if (encoding_ == 1 && !bytes.empty()) {
            const auto bom = qFromBigEndian<quint16>(bytes.data());
            if (bom == 0xfeff || bom == 0xfffe) {
                if (byteOrder_ && byteOrder_ != bom) {
                    return std::nullopt;
                }
                byteOrder_ = bom;
                bytes = bytes.sliced(2);
            } else if (!byteOrder_) {
                return std::nullopt;
            }
        }
        QString result(bytes.size() / 2, Qt::Uninitialized);
        for (qsizetype i = 0; i < result.size(); ++i) {
            const auto* word = bytes.data() + 2 * i;
            result[i] = QChar(byteOrder_ == 0xfffe ? qFromLittleEndian<quint16>(word) : qFromBigEndian<quint16>(word));
        }
        return result.isValidUtf16() ? std::optional(std::move(result)) : std::nullopt;
    }

    unsigned encoding_;
    bool valid_;
    quint16 byteOrder_{};
};

} // namespace

void imageDimensions(Picture& image)
{
    const QByteArrayView bytes(image.bytes);
    if (image.mime == "image/png" && bytes.size() >= 33 &&
        bytes.first(16) == QByteArrayView("\x89PNG\r\n\x1a\n\0\0\0\rIHDR", 16)) {
        image.width = qFromBigEndian<quint32>(bytes.data() + 16);
        image.height = qFromBigEndian<quint32>(bytes.data() + 20);
        return;
    }
    if (image.mime != "image/jpeg" || !bytes.startsWith("\xff\xd8")) {
        return;
    }
    // 只看 JPEG frame header。限制掃描範圍，不讀取任何影像像素。
    qsizetype pos = 2;
    const auto limit = std::min<qsizetype>(bytes.size(), 1024 * 1024);
    while (limit - pos >= 4 && quint8(bytes[pos++]) == 0xff) {
        const auto type = quint8(bytes[pos++]);
        if (type == 0xff) {
            --pos;
            continue;
        }
        if (type == 0xda || type == 0xd9 || type < 0xc0) {
            return;
        }
        const auto length = qFromBigEndian<quint16>(bytes.data() + pos);
        if (length < 2 || length > limit - pos) {
            return;
        }
        if (type <= 0xcf && type != 0xc4 && type != 0xc8 && type != 0xcc && length >= 8) {
            image.height = qFromBigEndian<quint16>(bytes.data() + pos + 3);
            image.width = qFromBigEndian<quint16>(bytes.data() + pos + 5);
            image.depth = unsigned(quint8(bytes[pos + 2])) * quint8(bytes[pos + 7]);
            return;
        }
        pos += length;
    }
}

namespace {

bool readPicture(QByteArrayView payload, unsigned version, QByteArrayView frame,
                 const id3::Header& header, Tags& tags)
{
    if (tags.pictures.size() >= maxPictures || payload.size() < 5) {
        return false;
    }
    TextFields strings(quint8(payload.front()), version);
    payload = payload.sliced(1);
    const auto mimeEnd = version == 2 ? 3 : payload.indexOf('\0');
    if (mimeEnd <= 0 || mimeEnd > 255 || payload.size() < mimeEnd + (version == 2 ? 1 : 2)) {
        return false;
    }
    auto mime = payload.first(mimeEnd).toByteArray();
    if (version == 2 && mime != "-->") {
        if (mime == "JPG") {
            mime = "image/jpeg";
        } else if (mime == "PNG") {
            mime = "image/png";
        } else {
            return false;
        }
    }
    if (!std::ranges::all_of(mime, [](unsigned char c) { return c >= 32 && c <= 126; })) {
        return false;
    }
    payload = payload.sliced(mimeEnd + (version == 2 ? 0 : 1));
    const auto type = quint8(payload.front());
    payload = payload.sliced(1);
    auto description = strings.take(payload, true);
    if (type > 20 || !description || payload.empty()) {
        return false;
    }
    // 交給 TagLib 解析 APIC/PIC，並核對它取得的圖片範圍。
    const std::unique_ptr<id3::Frame> parsed(id3::FrameFactory::instance()->createFrame(tagBytes(frame), &header));
    const auto* apic = dynamic_cast<const id3::AttachedPictureFrame*>(parsed.get());
    if (!apic || byteView(apic->picture()) != payload) {
        return false;
    }
    Picture picture{type, std::move(mime), std::move(*description), payload.toByteArray()};
    imageDimensions(picture);
    tags.pictures.push_back(std::move(picture));
    return true;
}

bool readFrame(QByteArrayView frame, qsizetype idSize, qsizetype headerSize,
               const id3::Header& header, Tags& tags, LegacyDate& date)
{
    const auto id = frame.first(idSize);
    auto payload = frame.sliced(headerSize);
    const auto version = header.majorVersion();
    if (id == "APIC" || id == "PIC") {
        return readPicture(payload, version, frame, header, tags);
    }
    const bool comment = id == "COMM" || id == "COM";
    if (!id.startsWith('T') && !comment && id != "UFID" && id != "UFI") {
        return false;
    }
    if (payload.size() > maxTextBytes) {
        return false;
    }
    if (id == "UFID" || id == "UFI") {
        const std::unique_ptr<id3::Frame> parsed(id3::FrameFactory::instance()->createFrame(tagBytes(frame), &header));
        const auto* ufid = dynamic_cast<const id3::UniqueFileIdentifierFrame*>(parsed.get());
        if (!ufid) {
            return false;
        }
        const auto identifier = ufid->identifier();
        const auto data = byteView(identifier);
        if (ufid->owner() != musicBrainzOwner.data() || data.empty() || data.size() > 64 ||
            !std::ranges::all_of(data, [](unsigned char c) { return c >= 33 && c <= 126; })) {
            return false;
        }
        addTag(tags, u"MUSICBRAINZ_TRACKID", QString::fromLatin1(data));
        return true;
    }
    TextFields strings(quint8(payload.front()), version);
    payload = payload.sliced(1);
    if (comment) {
        if (payload.size() < 4) {
            return false;
        }
        const auto language = payload.first(3);
        payload = payload.sliced(3);
        const auto desc = strings.take(payload, true);
        const auto value = strings.take(payload, false);
        if (!desc || !value || !payload.empty()) {
            return false;
        }
        addTag(tags, u"COMMENT", *value);
        return desc->isEmpty() && (language == "eng" || language == "XXX");
    }
    const bool custom = id == "TXXX" || id == "TXX";
    QString key;
    if (custom) {
        const auto desc = strings.take(payload, true);
        if (!desc) {
            return false;
        }
        const auto alias = std::ranges::find_if(userNames, [&desc](const UserMapping& entry) {
            return desc->compare(entry.description, Qt::CaseInsensitive) == 0;
        });
        key = alias == std::end(userNames) ? *desc : alias->key.toString();
    }
    QStringList values;
    const auto capacity = maxTagFields - tags.text.size();
    do {
        const auto value = strings.take(payload, false);
        if (!value || values.size() >= capacity) {
            return false;
        }
        values.append(*value);
    } while (!payload.empty());
    if (version < 4 && (id == "TDAT" || id == "TDA" || id == "TIME" || id == "TIM")) {
        auto& fields = id == "TDAT" || id == "TDA" ? date.days : date.times;
        if (values.size() > 16 - date.days.size() - date.times.size()) {
            return false;
        }
        fields.append(values);
        return true;
    }
    // 在確認欄位數及字元編碼後，沿用 TagLib 的舊版 frame ID 對應。
    const std::unique_ptr<id3::Frame> parsed(id3::FrameFactory::instance()->createFrame(tagBytes(frame), &header));
    if (!dynamic_cast<const id3::TextIdentificationFrame*>(parsed.get())) {
        return false;
    }
    const auto frameId = parsed->frameID();
    if (!custom) {
        const auto match = std::ranges::find(standard, byteView(frameId), &FrameMapping::id);
        if (match == std::end(standard)) {
            return false;
        }
        key = match->key.toString();
    }
    if (version < 4 && key == u"DATE") {
        date.ambiguousYear |= date.yearIndex >= 0 || values.size() != 1;
        if (date.yearIndex < 0) {
            date.yearIndex = tags.text.size();
        }
    }
    for (const auto& value : values) {
        if ((frameId == "TRCK" || frameId == "TPOS") && !value.isEmpty()) {
            addNumberTag(tags, key, value);
        } else {
            addTag(tags, key, value);
        }
    }
    return true;
}

struct TagGroup {
    QStringView key;
    QList<QStringView> values;
    bool emitted{};
};

} // namespace

void readId3(QByteArrayView bytes, Tags& tags, const Control& control)
{
    if (bytes.size() < 10 || !bytes.startsWith("ID3")) {
        tags.omitted = true;
        return;
    }
    const auto version = quint8(bytes[3]);
    const auto flags = quint8(bytes[5]);
    const auto length = syncSize(bytes.sliced(6, 4));
    const bool footer = version == 4 && (flags & 0x10);
    if (!length || version < 2 || version > 4 || quint8(bytes[4]) != 0 ||
        (flags & (version == 2 ? 0x7f : version == 3 ? 0x1f : 0x0f)) ||
        *length > bytes.size() - 10 - (footer ? 10 : 0)) {
        tags.omitted = true;
        return;
    }
    if (footer && (bytes.sliced(10 + *length, 3) != "3DI" ||
                   bytes.sliced(13 + *length, 7) != bytes.sliced(3, 7))) {
        tags.omitted = true;
        return;
    }
    const auto remainder = bytes.sliced(10 + *length + (footer ? 10 : 0));
    tags.omitted |= !std::ranges::all_of(remainder, [](char c) { return !c; });
    auto body = bytes.sliced(10, *length);
    TagLib::ByteVector unsynchronized;
    if (version < 4 && (flags & 0x80)) {
        unsynchronized = id3::SynchData::decode(tagBytes(body));
        body = byteView(unsynchronized);
    }
    if (flags & 0x40) {
        if (body.size() < 4) {
            tags.omitted = true;
            return;
        }
        const auto extension = version == 4 ? syncSize(body.first(4))
                                            : std::optional(qFromBigEndian<quint32>(body.data()));
        if (!extension || *extension < 6 || *extension > body.size() - (version == 3 ? 4 : 0)) {
            tags.omitted = true;
            return;
        }
        body = body.sliced(*extension + (version == 3 ? 4 : 0));
    }
    id3::Header header;
    header.setMajorVersion(version);
    LegacyDate date;
    const auto idSize = version == 2 ? 3 : 4;
    const auto headerSize = version == 2 ? 6 : 10;
    for (qsizetype count = 0; !body.empty(); ++count) {
        control.check();
        if (!body.front()) {
            tags.omitted |= !std::ranges::all_of(body, [](char c) { return !c; });
            break;
        }
        if (body.size() < headerSize || count >= maxTagFields) {
            tags.omitted = true;
            break;
        }
        const auto id = body.first(idSize);
        const auto size = version == 4 ? syncSize(body.sliced(4, 4)) :
            std::optional<quint32>(version == 3 ? qFromBigEndian<quint32>(body.data() + 4) :
                (qFromBigEndian<quint32>(body.data() + 2) & 0xffffff));
        if (!size || !*size || *size > body.size() - headerSize ||
            !std::ranges::all_of(id, [](char c) { return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); })) {
            tags.omitted = true;
            break;
        }
        auto frame = body.first(headerSize + *size);
        body = body.sliced(frame.size());
        if (*size > 0xffffff) {
            tags.omitted = true;
            continue;
        }
        if ((version == 3 && ((quint8(frame[8]) & 0x1f) || frame[9])) ||
            (version == 4 && ((quint8(frame[8]) & 0x8f) || (quint8(frame[9]) & 0xfc)))) {
            tags.omitted = true;
            continue;
        }
        QByteArray normalized;
        if (version == 4 && ((flags & 0x80) || (quint8(frame[9]) & 3))) {
            auto payload = frame.sliced(headerSize);
            std::optional<quint32> originalLength;
            if (quint8(frame[9]) & 1) {
                if (payload.size() < 4 || !(originalLength = syncSize(payload.first(4)))) {
                    tags.omitted = true;
                    continue;
                }
                payload = payload.sliced(4);
            }
            auto decoded = tagBytes(payload);
            if ((flags & 0x80) || (quint8(frame[9]) & 2)) {
                decoded = id3::SynchData::decode(decoded);
            }
            if (originalLength && *originalLength != decoded.size()) {
                tags.omitted = true;
                continue;
            }
            normalized = id.toByteArray();
            normalized.append(byteView(id3::SynchData::fromUInt(decoded.size())));
            normalized.append('\0').append('\0').append(byteView(decoded));
            frame = normalized;
        }
        if (frame.size() <= headerSize || !readFrame(frame, idSize, headerSize, header, tags, date)) {
            tags.omitted = true;
        }
    }
    if (date.yearIndex >= tags.text.size()) {
        date.yearIndex = -1;
    }
    mergeDate(date, tags);
}

QByteArray writeId3(const Tags& tags, Messages& warnings, const Control& control)
{
    if (tags.text.empty() && tags.pictures.empty()) {
        return {};
    }
    id3::Tag tag;
    QHash<QStringView, qsizetype> index;
    std::vector<TagGroup> groups;
    for (const auto& line : tags.text) {
        const auto split = line.indexOf(u'=');
        const auto key = QStringView(line).first(split);
        const auto [found, inserted] = index.try_emplace(key, qsizetype(groups.size()));
        if (inserted) {
            groups.push_back({key, {}});
        }
        groups[(*found).second].values.append(QStringView(line).sliced(split + 1));
    }
    for (auto& group : groups) {
        control.check();
        const auto key = group.key;
        if (key == u"TRACKNUMBER" || key == u"DISCNUMBER") {
            const auto totalKey = key == u"TRACKNUMBER" ? u"TOTALTRACKS" : u"TOTALDISCS";
            auto found = index.constFind(totalKey);
            if (found == index.cend()) {
                found = index.constFind(key == u"TRACKNUMBER" ? u"TRACKTOTAL" : u"DISCTOTAL");
            }
            if (found != index.cend() && group.values.size() == 1 && groups[*found].values.size() == 1) {
                const auto number = group.values.front();
                const auto total = groups[*found].values.front();
                if (number.size() + total.size() + 2 <= maxTextBytes && digits(number) && digits(total)) {
                    auto frame = std::make_unique<id3::TextIdentificationFrame>(
                        key == u"TRACKNUMBER" ? "TRCK" : "TPOS", TagLib::String::UTF8);
                    frame->setText(tagString(number.toString() + u'/' + total));
                    tag.addFrame(frame.get());
                    frame.release();
                    group.emitted = groups[*found].emitted = true;
                }
            }
        }
    }
    for (const auto& group : groups) {
        control.check();
        if (group.emitted) {
            continue;
        }
        const auto key = group.key;
        const auto& values = group.values;
        if (key == u"COMMENT" && values.size() == 1) {
            if (values.front().toUtf8().size() + 5 > maxTextBytes) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The destination metadata exceeds the conversion limit."))};
            }
            auto frame = std::make_unique<id3::CommentsFrame>(TagLib::String::UTF8);
            frame->setLanguage("eng");
            frame->setText(tagString(values.front()));
            tag.addFrame(frame.get());
            frame.release();
            continue;
        }
        if (key == u"MUSICBRAINZ_TRACKID" && values.size() == 1 && !values.front().empty() &&
            values.front().size() <= 64 && std::ranges::all_of(values.front(), [](QChar c) { return c >= u'!' && c <= u'~'; })) {
            auto frame = std::make_unique<id3::UniqueFileIdentifierFrame>(
                musicBrainzOwner.data(), tagBytes(values.front().toLatin1()));
            tag.addFrame(frame.get());
            frame.release();
            continue;
        }
        const auto match = std::ranges::find(standard, key, &FrameMapping::key);
        const auto alias = std::ranges::find(userNames, key, &UserMapping::key);
        TagLib::StringList text;
        qsizetype length = 0;
        for (const auto value : values) {
            length += value.toUtf8().size() + 1;
            text.append(tagString(value));
        }
        if (values.size() > 1 && values.back().empty()) {
            // 明確終止最後一個空欄位，避免與上一個欄位的結尾混淆。
            text.append(TagLib::String());
            ++length;
        }
        // 重複的數字保留成 TXXX，避免把不相干的編號與總數配對。
        const bool numeric = key == u"TRACKNUMBER" || key == u"DISCNUMBER";
        if (length + key.size() + 64 > maxTextBytes) {
            // 輸出必須符合自己的讀取上限，避免寫入後被忽略。
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The destination metadata exceeds the conversion limit."))};
        }
        if (match != std::end(standard) && (!numeric || values.size() == 1)) {
            auto frame = std::make_unique<id3::TextIdentificationFrame>(tagBytes(match->id), TagLib::String::UTF8);
            frame->setText(text);
            tag.addFrame(frame.get());
            frame.release();
        } else {
            auto frame = std::make_unique<id3::UserTextIdentificationFrame>(
                tagString(alias == std::end(userNames) ? key : alias->description), text, TagLib::String::UTF8);
            tag.addFrame(frame.get());
            frame.release();
        }
    }
    bool lostAttributes = false;
    QSet<QString> descriptions;
    bool repeatedDescriptions = false;
    for (const auto& picture : tags.pictures) {
        control.check();
        auto frame = std::make_unique<id3::AttachedPictureFrame>();
        frame->setTextEncoding(TagLib::String::UTF8);
        frame->setType(static_cast<id3::AttachedPictureFrame::Type>(picture.type));
        frame->setMimeType(TagLib::String(picture.mime.constData(), TagLib::String::Latin1));
        frame->setDescription(tagString(picture.description));
        frame->setPicture(tagBytes(picture.bytes));
        tag.addFrame(frame.get());
        frame.release();
        lostAttributes |= picture.width || picture.height || picture.depth || picture.colors;
        repeatedDescriptions |= descriptions.contains(picture.description);
        descriptions.insert(picture.description);
    }
    if (lostAttributes) {
        warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore",
            "ID3 stores the original picture bytes, but has no fields for FLAC picture dimensions, depth, or palette size.")));
    }
    if (repeatedDescriptions) {
        warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore",
            "Pictures with identical descriptions were retained. Some ID3 readers may show only one.")));
    }
    const auto data = tag.render(id3::v4);
    return byteView(data).toByteArray();
}

} // namespace studio::detail
