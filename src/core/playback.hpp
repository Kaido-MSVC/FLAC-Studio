#pragma once

#include "audio.hpp"

#include <QImage>
#include <memory>

namespace studio {

struct PlaybackInfo {
    AudioInfo audio;
    QImage cover;
};

class PlaybackSource final {
public:
    explicit PlaybackSource(const QString& path, std::stop_token stop = {});
    ~PlaybackSource();

    PlaybackInfo describe() const;
    const AudioInfo& info() const;
    unsigned outputBits() const;
    QByteArray nextPcm();
    bool seekFrame(std::uint64_t frame);

private:
    struct Input;
    std::unique_ptr<Input> input_;
};

} // namespace studio
