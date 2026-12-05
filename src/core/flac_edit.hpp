#pragma once

#include "audio.hpp"
#include <QImage>
#include <QList>

namespace studio {

struct CoverImage {
    unsigned type{};
    QByteArray mime;
    QString description;
    QByteArray data;
    unsigned width{}, height{}, depth{}, colors{};
};

struct FlacMetadata {
    QStringList comments;
    QList<CoverImage> covers;
    QByteArray revision;
    bool readOnly{};
};

enum class TagAction { set, append, remove, replaceValue };

struct TagChange {
    TagAction action{};
    QString key;
    QStringList values;
    qsizetype row{-1}; // 僅供單檔替換使用，依該項操作當下的註解順序。
};

// 索引依每項操作當下的圖片順序，從零起算。沒有索引表示新增，沒有圖片表示移除。
struct CoverChange {
    std::optional<qsizetype> index;
    std::optional<CoverImage> image;
};

struct FlacEdit {
    QList<TagChange> tags;
    QList<CoverChange> covers;
    QByteArray expectedRevision;
};

struct FlacEditResult {
    PcmReport pcm;
    QByteArray audioSha256;
    bool audioOffsetPreserved{};
};

struct FlacEditJob {
    QString source;
    QString output;
    Text error;
    std::optional<FlacEditResult> result;
};

FlacMetadata readAudioMetadata(const QString& path, const Control& control = {});
FlacEditResult writeAudioEdit(const QString& source, const QString& output,
                              const FlacEdit& edit, const Control& control = {});
QList<FlacEditJob> editAudioBatch(const QStringList& files, const QString& folder,
                                  const QList<TagChange>& tags, const Control& control = {});
FlacMetadata readFlacMetadata(const QString& path, const Control& control = {});
CoverImage importFlacCover(const QString& path, unsigned type, const QString& description);
QImage previewFlacCover(const CoverImage& image);
void exportFlacCover(const CoverImage& image, const QString& path, const Control& control = {});
void applyFlacTagChange(QStringList& comments, const TagChange& change);
FlacEditResult writeFlacEdit(const QString& source, const QString& output,
                             const FlacEdit& edit, const Control& control = {});
QList<FlacEditJob> editFlacBatch(const QStringList& files, const QString& folder,
                                 const QList<TagChange>& tags, const Control& control = {});

} // namespace studio
