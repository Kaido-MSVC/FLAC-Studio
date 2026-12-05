#include "report.hpp"
#include "io.hpp"
#include <QFileInfo>
#include <QJsonArray>

using namespace Qt::StringLiterals;

namespace studio {

double encodeMilliseconds(const Conversion& result)
{
    return std::chrono::duration<double, std::milli>(result.encodeTime).count();
}

QJsonObject toJson(const AudioInfo& info)
{
    const auto comments = QJsonArray::fromStringList(info.comments);
    QJsonObject result{{u"format"_s, formatName(info.format)},
            {u"sample_rate"_s, int(info.spec.rate)}, {u"bits_per_sample"_s, int(info.spec.bits)},
            {u"channels"_s, int(info.spec.channels)}, {u"channel_mask"_s, int(info.spec.channelMask)},
            {u"frames"_s, qint64(info.frames)}, {u"file_bytes"_s, info.fileBytes},
            {u"stream_md5"_s, info.streamMd5.isEmpty() ? QJsonValue() : QString::fromLatin1(info.streamMd5.toHex())},
            {u"metadata_blocks"_s, QJsonArray::fromStringList(legacyStrings(info.metadata))},
            {u"vorbis_comments"_s, info.format == Format::flac ? comments : QJsonArray{}},
            {u"warnings"_s, QJsonArray::fromStringList(legacyStrings(info.warnings))}};
    if (info.format != Format::flac && !comments.isEmpty()) {
        result.insert(u"text_tags"_s, comments);
    }
    return result;
}

QJsonObject toJson(const PcmReport& report)
{
    auto result = toJson(report.info);
    result.insert(u"pcm_md5"_s, QString::fromLatin1(report.pcmMd5.toHex()));
    result.insert(u"pcm_sha256"_s, QString::fromLatin1(report.pcmSha256.toHex()));
    result.insert(u"stream_verified"_s, true);
    const auto addTakMd5 = [&](const QString& key, const std::optional<QByteArray>& md5) {
        if (md5) {
            result.insert(key, md5->isEmpty() ? QJsonValue() : QString::fromLatin1(md5->toHex()));
            result.insert(key + u"_verified", !md5->isEmpty());
        }
    };
    addTakMd5(u"source_tak_md5"_s, report.sourceTakMd5);
    addTakMd5(u"comparison_tak_md5"_s, report.comparisonTakMd5);
    return result;
}

QJsonObject toJson(const Conversion& report)
{
    QJsonObject result{{u"output"_s, report.output}, {u"input_bytes"_s, report.inputBytes},
            {u"output_bytes"_s, report.outputBytes}, {u"encode_ms"_s, encodeMilliseconds(report)},
            {u"pcm_equal"_s, true}, {u"pcm"_s, toJson(report.pcm)},
            {u"warnings"_s, QJsonArray::fromStringList(legacyStrings(report.warnings))}};
    if (report.verifiedTakMd5) {
        const auto& md5 = *report.verifiedTakMd5;
        result.insert(u"source_tak_md5"_s, md5.isEmpty() ? QJsonValue() : QString::fromLatin1(md5.toHex()));
        result.insert(u"source_tak_md5_verified"_s, !md5.isEmpty());
    }
    return result;
}

QJsonObject toJson(const BatchResult& result)
{
    const auto state = result.state == JobState::succeeded ? u"succeeded"_s :
        result.state == JobState::cancelled ? u"cancelled"_s : u"failed"_s;
    return {{u"input"_s, result.job.input}, {u"output"_s, result.job.output}, {u"status"_s, state},
            {u"error"_s, result.error.legacy()},
            {u"conversion"_s, result.conversion ? QJsonValue(toJson(*result.conversion)) : QJsonValue()}};
}

void exportJson(const QString& path, const QJsonDocument& document, const Control& control)
{
    control.check();
    const QFileInfo target(path);
    if (target.suffix().compare(u"json"_s, Qt::CaseInsensitive) != 0 ||
        target.exists() || target.isSymLink() || target.fileName().contains(u':')) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Choose a .json file that does not already exist."))};
    }
    detail::AtomicOutput output(target.absoluteFilePath());
    detail::write(output.file, document.toJson(QJsonDocument::Indented));
    output.commit(control);
}

} // namespace studio
