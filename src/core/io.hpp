#pragma once

#include "audio.hpp"
#include <FLAC/metadata.h>
#include <QFile>
#include <array>
#include <bit>
#include <memory>
#include <span>
#include <vector>

namespace studio::detail {

constexpr std::uint64_t maxFrames = (std::uint64_t{1} << 36) - 1;
constexpr unsigned chunkFrames = 8192;
constexpr qint64 maxMetadataBytes = 32 * 1024 * 1024;
constexpr int maxMetadataBlocks = 1024;
constexpr qsizetype maxTagFields = 4096;
constexpr qsizetype maxTextBytes = 128 * 1024;
constexpr qsizetype maxPictures = 64;

std::uint32_t defaultMask(unsigned channels);
void openSource(QFile& file, const QString& path);

class DirectoryPathLock {
public:
    explicit DirectoryPathLock(const QString& path, bool create = false, bool list = false);
    ~DirectoryPathLock();
    void visitEntries(const std::function<void(QString, bool, bool)>& visitor) const;

private:
    friend class AtomicOutput;
    friend void openSource(QFile&, const QString&);
    void* handle() const;
    struct Handles;
    std::unique_ptr<Handles> handles_;
};

class AtomicOutput {
    DirectoryPathLock parents_;
    QString destination_;

public:
    explicit AtomicOutput(const QString& path);
    void commit(const Control& control = {});
    QFile file;

};
QByteArray readExact(QFile& file, qint64 length);
void seek(QFile& file, qint64 offset);
void write(QFile& file, QByteArrayView bytes);
void appendLe(QByteArray& data, std::uint64_t value, unsigned bytes);
void appendBe(QByteArray& data, std::uint64_t value, unsigned bytes);

struct Picture {
    unsigned type{};
    QByteArray mime;
    QString description;
    QByteArray bytes;
    unsigned width{}, height{}, depth{}, colors{};
};

struct Tags {
    QStringList text;
    std::vector<Picture> pictures;
    bool omitted{};
};
QByteArray packPcm(std::span<const std::int32_t> samples, unsigned bytes, bool unsigned8, unsigned shift = 0);

using MetadataBlock = std::unique_ptr<FLAC__StreamMetadata, decltype(&FLAC__metadata_object_delete)>;

class Reader {
public:
    virtual ~Reader() = default;
    // 每次回傳交錯 PCM，空區塊表示已完整讀取。
    virtual std::span<const std::int32_t> next() = 0;
    virtual bool seekFrame(std::uint64_t) { return false; }
    virtual std::uint64_t discoverFrames() { return info.frames; }
    AudioInfo info;
    QByteArray rawSourceMd5;
    std::vector<MetadataBlock> blocks;
    Tags tags;
};

// 來源檔案由核心持有鎖定的控制代碼。中繼資料只讀取已驗證的區塊範圍。
class ContainerTags {
public:
    bool read(QFile& file, QByteArrayView id, quint64 size, Format format, const Control& control);
    void finish(Reader& reader, const Control& control);

private:
    struct NativeText { QString key; QByteArray bytes; };
    std::vector<NativeText> native_;
    Tags tags_;
    qint64 bytes_{};
    unsigned codePage_{};
    bool csetSeen_{};
    bool csetInvalid_{};
};

std::unique_ptr<Reader> openReader(QFile& file, const Control& control, bool retainBlocks = false,
                                   bool allowTak = false, bool sequentialTak = true);
std::unique_ptr<Reader> openWav(QFile& file, const Control& control);
std::unique_ptr<Reader> openAiff(QFile& file, const Control& control);
std::unique_ptr<Reader> openFlac(QFile& file, const Control& control, bool retainBlocks);
std::unique_ptr<Reader> openTak(QFile& file, const Control& control, bool sequential,
                                bool retainTags = false);
void preflightFlac(QFile& file, AudioInfo& info, const Control& control);
PcmReport comparePcmFiles(QFile& source, QFile& output, const Control& control);

class Writer {
public:
    virtual ~Writer() = default;
    virtual void push(std::span<const std::int32_t> samples) = 0;
    virtual void finish() = 0;
};

std::unique_ptr<Writer> makeWav(QFile& file, const AudioInfo& input, QByteArrayView metadata,
                                Format format, qint64 availableBytes);
std::unique_ptr<Writer> makeAiff(QFile& file, const AudioInfo& input, QByteArrayView metadata);
std::unique_ptr<Writer> makeFlac(QFile& file, const Reader& input,
                                 const EncoderOptions& options, Messages& warnings);

void inspectComment(const FLAC__StreamMetadata& data, AudioInfo& info);
QByteArray containerMetadata(const Reader& input, Format target, Messages& warnings, const Control& control);
void validateFlacComment(QByteArrayView bytes);
void validateFlacPicture(QByteArrayView bytes);
std::vector<MetadataBlock> outputMetadata(const Reader& source,
    const EncoderOptions& options, Messages& warnings);

} // namespace studio::detail
