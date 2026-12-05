#pragma once

#include "text.hpp"
#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <chrono>
#include <cstdint>
#include <exception>
#include <functional>
#include <optional>
#include <stop_token>

namespace studio {

enum class Format { wav, flac, aiff, aifc, rf64, bw64, wavAuto, tak };
constexpr bool isWaveFormat(Format format)
{
    return format == Format::wav || format == Format::rf64 ||
           format == Format::bw64 || format == Format::wavAuto;
}
enum class Phase { converting, verifying, committing };

struct Error {
    Text message;
};
struct Cancelled {};

struct AudioSpec {
    unsigned rate{};
    unsigned bits{};
    unsigned channels{};
    std::uint32_t channelMask{};
    auto operator<=>(const AudioSpec&) const = default;
};

struct AudioInfo {
    Format format{};
    AudioSpec spec{};
    std::uint64_t frames{};
    qint64 fileBytes{};
    qint64 metadataBytes{};
    QByteArray streamMd5;
    Messages metadata;
    QStringList comments;
    Messages warnings;
};

struct PcmReport {
    AudioInfo info;
    QByteArray pcmMd5;
    QByteArray pcmSha256;
    std::optional<QByteArray> sourceTakMd5;
    std::optional<QByteArray> comparisonTakMd5;
};

struct Progress {
    Phase phase{};
    std::uint64_t completed{};
    std::uint64_t total{};
};

struct Control {
    std::stop_token stop;
    std::function<void(Progress)> progress;
    std::optional<std::chrono::steady_clock::time_point> deadline;
    void check() const;
    void update(Phase phase, std::uint64_t completed, std::uint64_t total) const;
};

struct EncoderOptions {
    QJsonObject values;
    QByteArray normalizedApodization;

    unsigned number(QStringView key, unsigned fallback) const
    {
        return unsigned(values.value(key).toInt(int(fallback)));
    }
    bool boolean(QStringView key, bool fallback) const { return values.value(key).toBool(fallback); }
};

struct Conversion {
    QString output;
    PcmReport pcm;
    qint64 inputBytes{};
    qint64 outputBytes{};
    std::chrono::microseconds encodeTime{};
    Messages warnings;
    std::optional<QByteArray> verifiedTakMd5;
};

QString codecVersion();
QString formatName(Format format);
QString formatExtension(Format format);
std::optional<Format> formatFromSuffix(QStringView suffix);
bool isTakSuffix(QStringView suffix);
AudioInfo inspect(const QString& input, const Control& control = {});
PcmReport verify(const QString& input, const Control& control = {});
PcmReport compare(const QString& input, const QString& output, const Control& control = {});
Conversion convert(const QString& input, const QString& output,
                   const EncoderOptions& options = {}, const Control& control = {},
                   std::optional<Format> outputFormat = {});

} // namespace studio
