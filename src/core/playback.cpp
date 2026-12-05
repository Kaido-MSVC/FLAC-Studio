#include "playback.hpp"
#include "flac_edit.hpp"
#include "io.hpp"

#include <algorithm>

namespace studio {

struct PlaybackSource::Input {
    Control control;
    QFile file;
    QString path;
    std::unique_ptr<detail::Reader> reader;
};

PlaybackSource::PlaybackSource(const QString& path, std::stop_token stop)
    : input_(std::make_unique<Input>())
{
    input_->control.stop = stop;
    input_->path = path;
    input_->control.check();
    detail::openSource(input_->file, path);
    input_->reader = detail::openReader(input_->file, input_->control, true, true, false);
    if (info().format != Format::flac && info().format != Format::tak && !isWaveFormat(info().format)) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Playback supports FLAC, TAK, and integer PCM WAV, RF64 or BW64."))};
    }
    if (info().format == Format::flac && !info().frames) {
        const auto frames = input_->reader->discoverFrames();
        // 尾端查詢會改變解碼器狀態。從原控制代碼重建後再播放。
        input_->reader = detail::openReader(input_->file, input_->control);
        input_->reader->info.frames = frames;
    }
}

PlaybackSource::~PlaybackSource() = default;

PlaybackInfo PlaybackSource::describe() const
{
    PlaybackInfo report{info(), {}};
    if (info().format == Format::flac) {
        const auto metadata = readFlacMetadata(input_->path, input_->control);
        const auto supported = [](const CoverImage& cover) {
            return cover.mime == "image/jpeg" || cover.mime == "image/png";
        };
        auto cover = std::ranges::find_if(metadata.covers, [supported](const CoverImage& image) {
            return image.type == 3 && supported(image);
        });
        if (cover == metadata.covers.end()) {
            cover = std::ranges::find_if(metadata.covers, supported);
        }
        if (cover != metadata.covers.end()) {
            report.cover = previewFlacCover(*cover);
        }
    } else {
        const auto& pictures = input_->reader->tags.pictures;
        auto cover = std::ranges::find(pictures, 3U, &detail::Picture::type);
        if (cover == pictures.end() && !pictures.empty()) {
            cover = pictures.begin();
        }
        if (cover != pictures.end()) {
            report.cover = previewFlacCover({cover->type, cover->mime, cover->description, cover->bytes,
                cover->width, cover->height, cover->depth, cover->colors});
        }
    }
    input_->control.check();
    return report;
}

const AudioInfo& PlaybackSource::info() const { return input_->reader->info; }

unsigned PlaybackSource::outputBits() const { return info().spec.bits <= 16 ? 16 : 32; }

QByteArray PlaybackSource::nextPcm()
{
    input_->control.check();
    const auto bits = outputBits();
    return detail::packPcm(input_->reader->next(), bits / 8, false, bits - info().spec.bits);
}

bool PlaybackSource::seekFrame(std::uint64_t frame)
{
    input_->control.check();
    if (frame == 0 && info().format == Format::flac) {
        const auto frames = info().frames;
        input_->reader = detail::openReader(input_->file, input_->control);
        input_->reader->info.frames = frames;
        return true;
    }
    return input_->reader->seekFrame(frame);
}

} // namespace studio
