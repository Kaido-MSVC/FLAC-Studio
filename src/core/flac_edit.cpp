#include "flac_edit.hpp"
#include "batch.hpp"
#include "io.hpp"

#include <QBuffer>
#include <QCryptographicHash>
#include <QFileInfo>
#include <QImageReader>
#include <QtEndian>
#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace studio {
namespace {

using namespace detail;
constexpr qsizetype blockLimit = 0xffffff;
constexpr qint64 transferBytes = 1024 * 1024;
constexpr unsigned pictureType = 6;
constexpr unsigned commentType = 4;
constexpr unsigned paddingType = 1;

[[noreturn]] void editError()
{
    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The FLAC metadata edit is invalid or exceeds a size limit."))};
}

[[noreturn]] void coverError()
{
    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Choose a valid JPEG or PNG within the cover size limit."))};
}

struct Block {
    unsigned type;
    QByteArray data;
};

struct NativeMetadata {
    QList<Block> blocks;
    qint64 audioOffset{};
    QByteArray revision;
};

NativeMetadata readNative(QFile& file, const Control& control)
{
    seek(file, 0);
    if (readExact(file, 4) != "fLaC") {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Metadata editing requires native FLAC."))};
    }
    AudioInfo info;
    info.fileBytes = file.size();
    preflightFlac(file, info, control);
    seek(file, 4);
    NativeMetadata native;
    QCryptographicHash revision(QCryptographicHash::Sha256);
    while (file.pos() < info.metadataBytes) {
        control.check();
        const auto header = readExact(file, 4);
        const auto word = qFromBigEndian<quint32>(header.constData());
        const auto type = (word >> 24) & 0x7f;
        auto body = readExact(file, word & blockLimit);
        // 後續解析使用本次讀到的位元組，因此依 preflightFlac 的規則重新驗證，不依賴前一次讀取。
        if (native.blocks.size() >= maxMetadataBlocks || file.pos() > info.metadataBytes || type == 127 ||
            (native.blocks.isEmpty() ? (type != 0 || body.size() != 34) : type == 0) ||
            (type == pictureType && body.size() < 32)) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "FLAC metadata is incomplete, exceeds a resource limit, or has invalid STREAMINFO."))};
        }
        if (type == commentType) {
            validateFlacComment(body);
        } else if (type == pictureType) {
            validateFlacPicture(body);
        }
        revision.addData(header);
        revision.addData(body);
        native.blocks.append(Block{type, std::move(body)});
    }
    native.audioOffset = info.metadataBytes;
    native.revision = revision.result();
    return native;
}

struct Comments {
    QByteArray vendor = "FLAC Studio";
    QStringList values;
};

Comments readComments(QByteArrayView body)
{
    // readNative 已逐一驗證 Vorbis Comment 的所有長度和 UTF-8。
    const auto takeInt = [&] {
        const auto number = qFromLittleEndian<quint32>(body.data());
        body = body.sliced(4);
        return number;
    };
    const auto takeString = [&] {
        const auto size = takeInt();
        const auto value = body.first(size);
        body = body.sliced(size);
        return value;
    };
    Comments comments;
    comments.vendor = takeString().toByteArray();
    const auto count = takeInt();
    for (quint32 i = 0; i < count; ++i) {
        comments.values.append(QString::fromUtf8(takeString()));
    }
    return comments;
}

QByteArray writeComments(const Comments& comments)
{
    QByteArray body;
    appendLe(body, comments.vendor.size(), 4);
    body.append(comments.vendor);
    appendLe(body, comments.values.size(), 4);
    for (const auto& value : comments.values) {
        const auto bytes = value.toUtf8();
        if (bytes.size() > blockLimit - body.size() - 4) {
            editError();
        }
        appendLe(body, bytes.size(), 4);
        body.append(bytes);
    }
    validateFlacComment(body);
    return body;
}

CoverImage readPicture(QByteArrayView body)
{
    // readNative 已驗證長度和文字編碼。讀取既有封面時保留原始欄位。
    const auto takeInt = [&] {
        const auto number = qFromBigEndian<quint32>(body.data());
        body = body.sliced(4);
        return number;
    };
    const auto takeBytes = [&] {
        const auto size = takeInt();
        const auto data = body.first(size);
        body = body.sliced(size);
        return data;
    };
    CoverImage image;
    image.type = takeInt();
    image.mime = takeBytes().toByteArray();
    image.description = QString::fromUtf8(takeBytes());
    image.width = takeInt();
    image.height = takeInt();
    image.depth = takeInt();
    image.colors = takeInt();
    image.data = takeBytes().toByteArray();
    return image;
}

QImage decodeCover(const CoverImage& image, bool preview)
{
    const auto format = image.mime == "image/jpeg" ? QByteArray("jpeg")
                      : image.mime == "image/png" ? QByteArray("png") : QByteArray{};
    if (format.isEmpty() || image.data.isEmpty() || image.data.size() > blockLimit ||
        (format == "jpeg" && !image.data.startsWith("\xff\xd8")) ||
        (format == "png" && !image.data.startsWith("\x89PNG\r\n\x1a\n"))) {
        return {};
    }
    QBuffer buffer;
    buffer.setData(image.data);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer, format);
    reader.setAutoDetectImageFormat(false);
    const auto size = reader.size();
    if (!size.isValid() || size.isEmpty() || quint64(size.width()) * size.height() > 16 * 1024 * 1024) {
        return {};
    }
    if (preview && (size.width() > 240 || size.height() > 240)) {
        reader.setScaledSize(size.scaled(240, 240, Qt::KeepAspectRatio));
    }
    return reader.read();
}

QByteArray writePicture(const CoverImage& image)
{
    const auto description = image.description.toUtf8();
    if (image.type > 20 || !image.description.isValidUtf16() || description.contains('\0') ||
        description.size() > maxTextBytes ||
        image.data.size() > blockLimit - 32 - image.mime.size() - description.size() ||
        !image.width || !image.height || image.data.isEmpty() ||
        (image.mime != "image/jpeg" && image.mime != "image/png") ||
        (image.type == 1 && (image.mime != "image/png" || image.width != 32 || image.height != 32))) {
        coverError();
    }
    QByteArray body;
    appendBe(body, image.type, 4);
    appendBe(body, image.mime.size(), 4);
    body.append(image.mime);
    appendBe(body, description.size(), 4);
    body.append(description);
    appendBe(body, image.width, 4);
    appendBe(body, image.height, 4);
    appendBe(body, image.depth, 4);
    appendBe(body, image.colors, 4);
    appendBe(body, image.data.size(), 4);
    body.append(image.data);
    return body;
}

void editComments(QList<Block>& blocks, const QList<TagChange>& edits)
{
    if (edits.isEmpty()) {
        return;
    }
    auto block = std::ranges::find(blocks, commentType, &Block::type);
    auto comments = block != blocks.end() ? readComments(block->data) : Comments{};
    const auto original = comments.values;
    for (const auto& change : edits) {
        applyFlacTagChange(comments.values, change);
    }
    if (comments.values == original) {
        return;
    }
    auto body = writeComments(comments);
    if (block == blocks.end()) {
        blocks.append(Block{commentType, std::move(body)});
    } else {
        block->data = std::move(body);
    }
}

void editCovers(QList<Block>& blocks, const QList<CoverChange>& edits)
{
    if (edits.isEmpty()) {
        return;
    }
    for (const auto& edit : edits) {
        if (!edit.index && !edit.image) {
            editError();
        }
        auto index = edit.index.value_or(-1);
        auto target = blocks.end();
        for (auto block = blocks.begin(); block != blocks.end(); ++block) {
            if (block->type == pictureType && index-- == 0) {
                target = block;
                break;
            }
        }
        if (edit.index && target == blocks.end()) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The selected FLAC picture no longer exists."))};
        }
        if (!edit.image) {
            blocks.erase(target);
            continue;
        }
        const auto type = edit.image->type;
        if (type == 1 || type == 2) {
            for (auto block = blocks.begin(); block != blocks.end(); ++block) {
                if (block != target && block->type == pictureType &&
                    qFromBigEndian<quint32>(block->data.constData()) == type) {
                    editError();
                }
            }
        }
        auto data = writePicture(*edit.image);
        if (target == blocks.end()) {
            if (std::ranges::count(blocks, pictureType, &Block::type) >= maxPictures) {
                editError();
            }
            blocks.append(Block{pictureType, std::move(data)});
        } else {
            target->data = std::move(data);
        }
    }
}

qint64 metadataEnd(const QList<Block>& blocks)
{
    qint64 size = 4;
    for (const auto& block : blocks) {
        size += 4 + block.data.size();
    }
    return size;
}

void reusePadding(NativeMetadata& native)
{
    const auto growth = metadataEnd(native.blocks) - native.audioOffset;
    if (!growth) {
        return;
    }
    for (auto& block : native.blocks) {
        const auto length = block.data.size() - growth;
        if (block.type == paddingType && length >= 0 && length <= blockLimit) {
            block.data.resize(length, '\0');
            return;
        }
    }
}

} // namespace

FlacMetadata readFlacMetadata(const QString& path, const Control& control)
{
    QFile source;
    openSource(source, path);
    const auto native = readNative(source, control);
    FlacMetadata tags;
    tags.revision = native.revision;
    for (const auto& block : native.blocks) {
        control.check();
        if (block.type == commentType) {
            tags.comments = readComments(block.data).values;
        } else if (block.type == pictureType) {
            tags.covers.append(readPicture(block.data));
        }
    }
    return tags;
}

CoverImage importFlacCover(const QString& path, unsigned type, const QString& description)
{
    QFile file;
    openSource(file, path);
    if (file.size() <= 0 || file.size() > blockLimit) {
        coverError();
    }
    CoverImage image;
    image.type = type;
    image.description = description;
    image.data = readExact(file, file.size());
    image.mime = image.data.startsWith("\xff\xd8") ? "image/jpeg" : "image/png";
    const auto decoded = decodeCover(image, false);
    if (decoded.isNull()) {
        coverError();
    }
    image.width = unsigned(decoded.width());
    image.height = unsigned(decoded.height());
    image.colors = unsigned(decoded.colorCount());
    image.depth = image.colors || decoded.depth() > 32 ? unsigned(decoded.depth())
        : decoded.isGrayscale() && decoded.depth() <= 16 ? unsigned(decoded.depth())
        : decoded.hasAlphaChannel() ? 32U : 24U;
    static_cast<void>(writePicture(image));
    return image;
}

QImage previewFlacCover(const CoverImage& image) { return decodeCover(image, true); }

void exportFlacCover(const CoverImage& image, const QString& path, const Control& control)
{
    control.check();
    if (image.mime == "-->" || image.data.isEmpty()) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The FLAC picture does not contain embedded image bytes."))};
    }
    if (QFileInfo::exists(path) || QFileInfo(path).isSymLink()) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The output path is invalid or already exists: %1")).arg(path)};
    }
    AtomicOutput output(path);
    write(output.file, image.data);
    output.commit(control);
}

void applyFlacTagChange(QStringList& comments, const TagChange& change)
{
    if (change.key.isEmpty() || change.key.size() > maxTextBytes ||
        !std::ranges::all_of(change.key, [](QChar ch) {
            return ch.unicode() >= 0x20 && ch.unicode() <= 0x7d && ch != u'=';
        }) || (change.action == TagAction::remove) != change.values.isEmpty()) {
        editError();
    }
    for (const auto& value : change.values) {
        if (!value.isValidUtf16() || value.contains(QChar::Null) || value.toUtf8().size() > maxTextBytes) {
            editError();
        }
    }
    const auto hasKey = [&](const QString& entry) {
        const auto separator = entry.indexOf(u'=');
        if (separator < 0) {
            return false;
        }
        const auto key = QStringView(entry).first(separator);
        return std::ranges::all_of(key, [](QChar ch) { return ch.unicode() < 128; }) &&
            key.compare(change.key, Qt::CaseInsensitive) == 0;
    };
    QStringList next;
    const auto prefix = change.key + u'=';
    if (change.action == TagAction::replaceValue) {
        if (change.values.size() != 1 || change.row < 0 || change.row >= comments.size() ||
            !hasKey(comments[change.row])) {
            editError();
        }
        next = comments;
        const auto& previous = comments[change.row];
        next[change.row] = previous.first(previous.indexOf(u'=') + 1) + change.values.first();
    } else {
        qsizetype valueIndex = 0;
        if (change.action == TagAction::append) {
            next = comments;
        } else {
            next.reserve(comments.size());
            for (const auto& entry : comments) {
                if (!hasKey(entry)) {
                    next.append(entry);
                } else if (valueIndex < change.values.size()) {
                    next.append(prefix + change.values[valueIndex++]);
                }
            }
        }
        if (change.values.size() - valueIndex > maxTagFields - next.size()) {
            editError();
        }
        for (; valueIndex < change.values.size(); ++valueIndex) {
            next.append(prefix + change.values[valueIndex]);
        }
    }
    if (!change.values.isEmpty()) {
        qint64 length = 8;
        for (const auto& entry : next) {
            length += 4 + entry.toUtf8().size();
            if (length > blockLimit) {
                editError();
            }
        }
    }
    comments = std::move(next);
}

FlacEditResult writeFlacEdit(const QString& source, const QString& output,
                             const FlacEdit& edit, const Control& control)
{
    control.check();
    const QFileInfo destination(output);
    if (destination.suffix().compare(u"flac", Qt::CaseInsensitive) != 0 ||
        destination.exists() || destination.isSymLink()) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Choose a new .flac file for the edited copy."))};
    }
    QFile input;
    openSource(input, source);
    auto native = readNative(input, control);
    if (!edit.expectedRevision.isEmpty() && edit.expectedRevision != native.revision) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The source FLAC metadata changed. Open it again before saving."))};
    }
    editComments(native.blocks, edit.tags);
    editCovers(native.blocks, edit.covers);
    reusePadding(native);
    const auto offset = metadataEnd(native.blocks);
    if (native.blocks.size() > maxMetadataBlocks || offset > maxMetadataBytes) {
        editError();
    }
    AtomicOutput staged(output);
    write(staged.file, "fLaC");
    for (const auto& block : native.blocks) {
        control.check();
        QByteArray header;
        const auto flags = &block == &native.blocks.constLast() ? block.type | 0x80 : block.type;
        appendBe(header, (quint64(flags) << 24) | quint64(block.data.size()), 4);
        write(staged.file, header);
        write(staged.file, block.data);
    }
    native.blocks.clear();
    seek(input, native.audioOffset);
    const auto audioLength = input.size() - native.audioOffset;
    QCryptographicHash sourceHash(QCryptographicHash::Sha256);
    for (qint64 pos = 0; pos < audioLength;) {
        control.update(Phase::converting, quint64(pos), quint64(audioLength));
        const auto bytes = readExact(input, std::min(transferBytes, audioLength - pos));
        write(staged.file, bytes);
        sourceHash.addData(bytes);
        pos += bytes.size();
    }
    seek(staged.file, offset);
    QCryptographicHash outputHash(QCryptographicHash::Sha256);
    for (qint64 pos = 0; pos < audioLength;) {
        control.check();
        const auto bytes = readExact(staged.file, std::min(transferBytes, audioLength - pos));
        outputHash.addData(bytes);
        pos += bytes.size();
    }
    const auto hash = sourceHash.result();
    if (hash != outputHash.result() || staged.file.size() - offset != audioLength) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The edited FLAC audio bytes differ from the source."))};
    }
    auto pcm = comparePcmFiles(input, staged.file, control);
    control.update(Phase::committing, pcm.info.frames, pcm.info.frames);
    staged.commit(control);
    return {std::move(pcm), hash, offset == native.audioOffset};
}

QList<FlacEditJob> editFlacBatch(const QStringList& files, const QString& folder,
                                 const QList<TagChange>& tags, const Control& control)
{
    if (tags.isEmpty()) {
        editError();
    }
    QStringList check;
    for (const auto& change : tags) {
        applyFlacTagChange(check, change);
    }
    std::vector<Source> sources;
    sources.reserve(files.size());
    for (const auto& file : files) {
        sources.push_back({file, {}});
    }
    const auto jobs = planBatch(sources, folder, Format::flac, false, Collision::report, control);
    QList<FlacEditJob> results;
    for (const auto& job : jobs) {
        control.check();
        auto& current = results.emplaceBack(FlacEditJob{job.input, job.output, job.planningError, {}});
        if (!current.error.isEmpty()) {
            continue;
        }
        try {
            current.result = writeFlacEdit(job.input, job.output, FlacEdit{tags, {}, {}}, control);
            current.result->pcm.info.comments.clear();
        } catch (const Error& error) {
            current.error = error.message;
        }
    }
    return results;
}

#ifdef STUDIO_TAK
namespace detail {
FlacMetadata readTakMetadata(QFile& input, const Control& control);
FlacEditResult writeTakEdit(QFile& input, const QString& output, const FlacEdit& edit, const Control& control);
}
#endif

FlacMetadata readAudioMetadata(const QString& path, const Control& control)
{
    QFile input;
    openSource(input, path);
    const auto marker = readExact(input, 4);
    if (marker != "tBaK") {
        return readFlacMetadata(path, control);
    }
#ifdef STUDIO_TAK
    return detail::readTakMetadata(input, control);
#else
    openTak(input, control, false);
    return {};
#endif
}

FlacEditResult writeAudioEdit(const QString& source, const QString& output,
                              const FlacEdit& edit, const Control& control)
{
    QFile input;
    openSource(input, source);
    const auto marker = readExact(input, 4);
    if (marker != "tBaK") {
        return writeFlacEdit(source, output, edit, control);
    }
#ifdef STUDIO_TAK
    return detail::writeTakEdit(input, output, edit, control);
#else
    openTak(input, control, false);
    return {};
#endif
}

QList<FlacEditJob> editAudioBatch(const QStringList& files, const QString& folder,
                                  const QList<TagChange>& tags, const Control& control)
{
    if (tags.isEmpty() || files.size() > 20000) {
        editError();
    }
    QStringList flac;
    std::vector<Source> tak;
    for (const auto& file : files) {
        control.check();
        if (isTakSuffix(QFileInfo(file).suffix())) {
            tak.push_back({file, {}});
        } else {
            flac.append(file);
        }
    }
    QList<FlacEditJob> result;
    if (!flac.isEmpty() || tak.empty()) {
        result = editFlacBatch(flac, folder, tags, control);
    }
    if (tak.empty()) {
        return result;
    }
    QStringList check;
    for (const auto& change : tags) {
        applyFlacTagChange(check, change);
    }
    for (const auto& job : planBatch(tak, folder, Format::tak, false, Collision::report, control)) {
        control.check();
        auto& entry = result.emplaceBack(FlacEditJob{job.input, job.output, job.planningError, {}});
        if (entry.error.isEmpty()) {
            try {
                entry.result = writeAudioEdit(job.input, job.output, {tags, {}, {}}, control);
            } catch (const Error& error) {
                entry.error = error.message;
            }
        }
    }
    return result;
}

} // namespace studio
