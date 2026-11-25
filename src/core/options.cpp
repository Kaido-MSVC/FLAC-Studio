#include "options.hpp"
#include "io.hpp"

#include <QFile>
#include <QJsonDocument>
#include <QRegularExpression>
#include "report.hpp"
#include <array>
#include <cmath>

using namespace Qt::StringLiterals;

namespace studio {
namespace {

using enum SettingType;
constexpr std::array settings{
    EncoderSetting{"level", QT_TRANSLATE_NOOP("StudioCore", "Compression level"), QT_TRANSLATE_NOOP("StudioCore", "0–8, default 5. Higher levels usually produce smaller files and take longer to encode."), number, 0, 8},
    EncoderSetting{"block-size", QT_TRANSLATE_NOOP("StudioCore", "Block size"), QT_TRANSLATE_NOOP("StudioCore", "Samples per channel in each block. Use 0 for automatic selection or enter 16–65535. The Subset adds further limits."), number, 0, 65535},
    EncoderSetting{"lpc-order", QT_TRANSLATE_NOOP("StudioCore", "Maximum LPC order"), QT_TRANSLATE_NOOP("StudioCore", "0–32, inherited from the compression level by default. 0 uses fixed predictors only. The Subset limit at 48 kHz or lower is 12."), number, 0, 32},
    EncoderSetting{"qlp-precision", QT_TRANSLATE_NOOP("StudioCore", "QLP coefficient precision"), QT_TRANSLATE_NOOP("StudioCore", "0 lets libFLAC choose. Enter 5–15 to set it explicitly. Higher precision can require more bits for coefficients."), number, 0, 15},
    EncoderSetting{"qlp-search", QT_TRANSLATE_NOOP("StudioCore", "Search QLP precision"), QT_TRANSLATE_NOOP("StudioCore", "Off by default. Searching several coefficient precisions takes longer and selects the precision automatically."), boolean},
    EncoderSetting{"rice-min", QT_TRANSLATE_NOOP("StudioCore", "Minimum Rice partition order"), QT_TRANSLATE_NOOP("StudioCore", "0–15, default 0. The effective order depends on the block size, predictor order, and maximum partition order."), number, 0, 15},
    EncoderSetting{"rice-max", QT_TRANSLATE_NOOP("StudioCore", "Maximum Rice partition order"), QT_TRANSLATE_NOOP("StudioCore", "0–15, inherited from the compression level by default. The Subset limit is 8."), number, 0, 15},
    EncoderSetting{"apodization", QT_TRANSLATE_NOOP("StudioCore", "LPC window functions"), QT_TRANSLATE_NOOP("StudioCore", "Separate functions with semicolons as in hann;tukey(0.5). The compression level sets the default. More functions use more memory and processing time."), text},
    EncoderSetting{"exhaustive", QT_TRANSLATE_NOOP("StudioCore", "Exhaustive model search"), QT_TRANSLATE_NOOP("StudioCore", "Off by default. Tries more LPC models to reduce size and typically takes much longer."), boolean},
    EncoderSetting{"mid-side", QT_TRANSLATE_NOOP("StudioCore", "Mid-side stereo"), QT_TRANSLATE_NOOP("StudioCore", "Inherited from the compression level. Tries coding the sum and difference of stereo channels. PCM remains lossless."), boolean},
    EncoderSetting{"loose-mid-side", QT_TRANSLATE_NOOP("StudioCore", "Loose mid-side stereo"), QT_TRANSLATE_NOOP("StudioCore", "Inherited from the compression level. Requires mid-side stereo and may reduce processing time."), boolean},
    EncoderSetting{"subset", "FLAC Streamable Subset", QT_TRANSLATE_NOOP("StudioCore", "On by default. Limits some parameters and channel layouts for streaming compatibility."), boolean},
    EncoderSetting{"threads", QT_TRANSLATE_NOOP("StudioCore", "Encoder threads per file"), QT_TRANSLATE_NOOP("StudioCore", "1–16, default 1. More threads can speed up larger files and use more memory. Batches share the total thread budget."), number, 1, 16},
    EncoderSetting{"verify", "Encoder Verify", QT_TRANSLATE_NOOP("StudioCore", "On by default. libFLAC decodes as it encodes to verify the result, which takes extra time. The completed file is still decoded and compared separately."), boolean},
    EncoderSetting{"min-bitrate", QT_TRANSLATE_NOOP("StudioCore", "Limit minimum bitrate"), QT_TRANSLATE_NOOP("StudioCore", "Off by default. Avoids using only constant subframes for all-silent frames, increasing the size of silent sections."), boolean},
    EncoderSetting{"padding", QT_TRANSLATE_NOOP("StudioCore", "Padding bytes"), QT_TRANSLATE_NOOP("StudioCore", "0–16777215. 0 removes padding. Defaults to retaining source FLAC padding or allocating 8192 bytes for WAV sources."), number, 0, 16777215},
    EncoderSetting{"seek-seconds", QT_TRANSLATE_NOOP("StudioCore", "Seek interval (seconds)"), QT_TRANSLATE_NOOP("StudioCore", "0–3600. 0 removes the seek table. Defaults to rebuilding FLAC seek points or indexing WAV sources every 10 seconds."), number, 0, 3600},
};

QString normalizedNumber(const QString& input, double minimum, double maximum,
                         bool excludeMinimum = false)
{
    static const QRegularExpression decimal(u"^[+-]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[Ee][+-]?[0-9]+)?\\z"_s);
    bool ok = false;
    const auto value = input.toDouble(&ok);
    if (!decimal.match(input).hasMatch() || !ok || !std::isfinite(value) ||
        value < minimum || value > maximum || (excludeMinimum && value == minimum)) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Window function value is out of range: %1")).arg(input)};
    }
    if (value == 0) {
        return u"0"_s;
    }
    // FLAC 使用 C 數字語系解析，轉成無小數點的科學記號。
    const auto parts = QString::number(value, 'e', 16).split(u'e');
    auto mantissa = parts[0];
    mantissa.remove(u'.');
    return mantissa + u'e' + QString::number(parts[1].toInt() - 16);
}

QByteArray normalizeWindows(const QString& input)
{
    if (input.isEmpty() || input.size() > 2048) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Window functions must contain 1–2048 characters."))};
    }
    static const QStringList names{
        u"bartlett"_s, u"bartlett_hann"_s, u"blackman"_s, u"blackman_harris_4term_92db"_s,
        u"connes"_s, u"flattop"_s, u"hamming"_s, u"hann"_s, u"kaiser_bessel"_s,
        u"nuttall"_s, u"rectangle"_s, u"triangle"_s, u"welch"_s};
    static const QRegularExpression call(u"^([a-z_]+)\\(([^()]*)\\)\\z"_s);
    QStringList result;
    int count = 0;
    for (const auto& part : input.split(u';')) {
        const auto item = part.trimmed();
        const auto match = call.match(item);
        if (names.contains(item)) {
            result.append(item);
            ++count;
        } else if (match.hasMatch()) {
            const auto name = match.captured(1);
            const auto args = match.captured(2).split(u'/');
            if (args.size() == 1 && (name == u"tukey" || name == u"gauss")) {
                const bool gaussian = name == u"gauss";
                const auto p = normalizedNumber(args[0], gaussian ? 1e-12 : 0, gaussian ? 0.5 : 1);
                result.append(name + u'(' + p + u')');
                ++count;
            } else if (name == u"partial_tukey" || name == u"punchout_tukey" || name == u"subdivide_tukey") {
                const bool subdivide = name == u"subdivide_tukey";
                bool ok = false;
                const int n = args[0].toInt(&ok);
                if (!ok || n < (subdivide ? 2 : 1) || n > 31 || args.size() > (subdivide ? 2 : 3)) {
                    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Invalid partition count or number of arguments for the window function: %1")).arg(item)};
                }
                auto params = QString::number(n);
                if (subdivide) {
                    params += u'/' + (args.size() == 2 ? normalizedNumber(args[1], 0, 1) : u"5e-1"_s);
                    ++count;
                } else {
                    params += u'/' + (args.size() >= 2 ? normalizedNumber(args[1], -16, 0.99)
                        : (name == u"partial_tukey" ? u"1e-1"_s : u"2e-1"_s));
                    params += u'/' + (args.size() == 3 ? normalizedNumber(args[2], 0, 1) : u"2e-1"_s);
                    count += n;
                    if (n > 1 && count == 32) {
                        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "libFLAC 1.5.0 requires fewer than 32 expanded functions for a multi-window specification."))};
                    }
                }
                result.append(name + u'(' + params + u')');
            } else {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Unsupported FLAC window function: %1")).arg(item)};
            }
        } else {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Unsupported FLAC window function: %1")).arg(item)};
        }
        if (count > 32) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "More than 32 FLAC window functions were specified."))};
        }
    }
    return result.join(u';').toLatin1();
}

} // namespace

std::span<const EncoderSetting> encoderSettings() { return settings; }

EncoderOptions parseOptions(const QJsonObject& input)
{
    EncoderOptions result;
    for (auto it = input.constBegin(); it != input.constEnd(); ++it) {
        const auto& key = it.key();
        const auto value = it.value();
        const auto entry = std::ranges::find_if(settings, [&](const EncoderSetting& setting) {
            return key == QLatin1StringView(setting.key);
        });
        if (entry == settings.end()) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Unknown encoder option: %1")).arg(key)};
        }
        if (entry->type == number) {
            const auto n = value.toDouble(-1);
            if (!value.isDouble() || !std::isfinite(n) || n < entry->min || n > entry->max ||
                n != std::floor(n) || (key == u"block-size" && n > 0 && n < 16) ||
                (key == u"qlp-precision" && n > 0 && n < 5)) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Encoder option value is out of range: %1")).arg(key)};
            }
        } else if (entry->type == boolean && !value.isBool()) {
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Encoder option requires true or false: %1")).arg(key)};
        } else if (entry->type == text) {
            if (!value.isString()) {
                throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Encoder option requires text: %1")).arg(key)};
            }
            result.normalizedApodization = normalizeWindows(value.toString());
        }
    }
    result.values = input;
    return result;
}


EncoderOptions loadProfile(const QString& path)
{
    QFile file;
    detail::openSource(file, path);
    if (file.size() > 64 * 1024) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot read the profile, or it exceeds 64 KiB."))};
    }
    const auto data = file.read(64 * 1024 + 1);
    QJsonParseError error;
    const auto profile = QJsonDocument::fromJson(data, &error);
    if (data.size() > 64 * 1024 || error.error || !profile.isObject() ||
        profile.object().size() != 2 || profile.object().value(u"version"_s).toInt() != 1 ||
        !profile.object().value(u"encoder"_s).isObject()) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The profile must be a version 1 FLAC Studio JSON file."))};
    }
    return parseOptions(profile.object().value(u"encoder"_s).toObject());
}

void saveProfile(const QString& path, const EncoderOptions& options, const Control& control)
{
    exportJson(path, QJsonDocument(QJsonObject{{u"version"_s, 1}, {u"encoder"_s, options.values}}), control);
}

QJsonObject maximumCompression()
{
    return {{u"level"_s, 8}, {u"exhaustive"_s, true}, {u"apodization"_s, u"subdivide_tukey(5)"_s},
            {u"rice-max"_s, 8}, {u"padding"_s, 0}};
}

} // namespace studio
