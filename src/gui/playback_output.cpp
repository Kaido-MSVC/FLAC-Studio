#include "playback_output.hpp"

#include <QAudioSink>
#include <QIODevice>
#include <QMediaDevices>
#include <QTimer>
#include <algorithm>

using namespace studio;

namespace {
Text playerText(const char* text) { return Text("PlaybackOutput", text); }
}

PlaybackOutput::PlaybackOutput(std::stop_token stop) : stopToken_(stop), timer_(new QTimer(this))
{
    timer_->setInterval(15);
    connect(timer_, &QTimer::timeout, this, [this] { check([this] { pump(); }); });
}

PlaybackOutput::~PlaybackOutput() { discardSink(); }

void PlaybackOutput::check(const std::function<void()>& operation)
{
    try {
        operation();
    } catch (const Cancelled&) {
        discardSink();
    } catch (const Error& error) {
        base_ = position();
        discardSink();
        reposition_ = true;
        state_ = failed;
        publish(error.message);
    } catch (const std::exception& error) {
        base_ = position();
        discardSink();
        reposition_ = true;
        state_ = failed;
        publish(playerText(QT_TR_NOOP("Playback failed: %1")).arg(QString::fromUtf8(error.what())));
    }
}

void PlaybackOutput::publish(Text message)
{
    emit updated(state_, position(), duration_, message);
}

void PlaybackOutput::refreshDevices()
{
    check([this] {
        const auto devices = QMediaDevices::audioOutputs();
        const auto contains = [&](const QByteArray& id) { return std::ranges::find(devices, id, &QAudioDevice::id) != devices.end(); };
        if (!selectedId_.isEmpty() && !contains(selectedId_)) {
            selectedId_.clear();
        }
        emit devicesChanged(devices, selectedId_);
        if (sink_ && !contains(activeId_)) {
            throw Error{playerText(QT_TR_NOOP("The audio output device disconnected. Select an available device and play again."))};
        }
    });
}

void PlaybackOutput::open(const QString& path)
{
    check([&] {
        discardSink();
        base_ = 0;
        reposition_ = true;
        auto next = std::make_unique<PlaybackSource>(path, stopToken_);
        const auto track = next->describe();
        duration_ = track.audio.frames;
        source_ = std::move(next);
        reposition_ = false;
        state_ = ready;
        emit opened(path, track);
        publish();
    });
}

void PlaybackOutput::startSink()
{
    auto device = QMediaDevices::defaultAudioOutput();
    if (!selectedId_.isEmpty()) {
        const auto devices = QMediaDevices::audioOutputs();
        const auto selected = std::ranges::find(devices, selectedId_, &QAudioDevice::id);
        device = selected == devices.end() ? QAudioDevice{} : *selected;
    }
    if (device.isNull()) {
        throw Error{playerText(QT_TR_NOOP("No audio output device is available."))};
    }
    const auto& spec = source_->info().spec;
    QAudioFormat format;
    format.setSampleRate(int(spec.rate));
    format.setSampleFormat(source_->outputBits() == 16 ? QAudioFormat::Int16 : QAudioFormat::Int32);
    if (spec.channelMask) {
        // Qt 的第一個有效喇叭位置從位元 1 開始，WAVE 遮罩從位元 0 開始。
        format.setChannelConfig(QAudioFormat::ChannelConfig(spec.channelMask << 1));
    } else {
        format.setChannelCount(int(spec.channels));
    }
    if (!device.isFormatSupported(format)) {
        throw Error{playerText(QT_TR_NOOP("The selected audio device does not support this PCM format."))};
    }
    if (reposition_) {
        if (!source_->seekFrame(base_)) {
            base_ = 0;
            if (!source_->seekFrame(base_)) {
                throw Error{playerText(QT_TR_NOOP("Cannot return to the beginning of the audio file."))};
            }
        }
        reposition_ = false;
    }
    activeId_ = device.id();
    frameBytes_ = format.bytesPerFrame();
    sink_ = std::make_unique<QAudioSink>(device, format);
    sink_->setBufferFrameCount(std::max(1, format.sampleRate() / 10));
    sink_->setVolume(volume_);
    output_ = sink_->start();
    if (!output_ || sink_->error() != QtAudio::NoError) {
        throw Error{playerText(QT_TR_NOOP("Cannot start the selected audio output device."))};
    }
    state_ = playing;
    timer_->start();
    pump();
}

void PlaybackOutput::play()
{
    if (!source_ || state_ == playing) {
        return;
    }
    check([this] {
        if (sink_) {
            sink_->resume();
            state_ = playing;
            timer_->start();
            pump();
        } else {
            if (duration_ && base_ >= duration_) {
                base_ = 0;
            }
            startSink();
        }
    });
}

void PlaybackOutput::pause()
{
    if (state_ != playing || !sink_) {
        return;
    }
    sink_->suspend();
    ending_.invalidate();
    state_ = paused;
    // 暫停時仍檢查音訊裝置錯誤。
    publish();
}

void PlaybackOutput::discardSink()
{
    timer_->stop();
    if (sink_) {
        sink_->reset();
        sink_.reset();
    }
    output_ = nullptr;
    pcm_.clear();
    offset_ = 0;
    sentBytes_ = 0;
    drained_ = false;
    ending_.invalidate();
}

void PlaybackOutput::stop()
{
    discardSink();
    base_ = 0;
    reposition_ = true;
    state_ = ready;
    publish();
}

void PlaybackOutput::seek(std::uint64_t frame)
{
    if (!source_ || !duration_ || frame > duration_) {
        return;
    }
    check([&] {
        discardSink();
        base_ = frame;
        reposition_ = true;
        if (state_ == playing && frame < duration_) {
            startSink();
        } else {
            if (state_ != paused || frame == duration_) {
                state_ = ready;
            }
            publish();
        }
    });
}

void PlaybackOutput::selectDevice(const QByteArray& id)
{
    if (id == selectedId_) {
        return;
    }
    selectedId_ = id;
    check([this] {
        if (sink_) {
            base_ = position();
            discardSink();
            reposition_ = true;
            if (state_ == playing) {
                startSink();
                return;
            }
        }
        publish();
    });
}

void PlaybackOutput::setVolume(qreal volume)
{
    volume_ = std::clamp(volume, qreal(0), qreal(1));
    if (sink_) {
        sink_->setVolume(volume_);
    }
}

std::uint64_t PlaybackOutput::position() const
{
    if (!sink_) {
        return base_;
    }
    const auto us = std::uint64_t(std::max(qint64(0), sink_->processedUSecs()));
    const auto rate = source_->info().spec.rate;
    const auto consumed = (us / 1000000) * rate + (us % 1000000) * rate / 1000000;
    return base_ + std::min(consumed, sentBytes_ / frameBytes_);
}

void PlaybackOutput::pump()
{
    if (sink_->error() != QtAudio::NoError || sink_->state() == QtAudio::StoppedState) {
        throw Error{playerText(QT_TR_NOOP("Audio output was interrupted. Check the selected device and play again."))};
    }
    if (state_ == paused) {
        return;
    }
    for (int i = 0; i < 16 && !drained_; ++i) {
        const auto free = sink_->bytesFree();
        if (free < frameBytes_) {
            break;
        }
        if (offset_ == pcm_.size()) {
            pcm_ = source_->nextPcm();
            offset_ = 0;
            if (pcm_.isEmpty()) {
                drained_ = true;
                duration_ = source_->info().frames;
                break;
            }
        }
        const auto remaining = pcm_.size() - offset_;
        const auto length = std::min(free, remaining);
        const auto written = output_->write(pcm_.constData() + offset_, length - length % frameBytes_);
        if (written < 0 || written % frameBytes_) {
            throw Error{playerText(QT_TR_NOOP("Writing PCM audio to the device failed."))};
        }
        if (!written) {
            break;
        }
        offset_ += written;
        sentBytes_ += std::uint64_t(written);
    }
    if (drained_ && sink_->state() == QtAudio::IdleState) {
        // Qt 的 Idle 表示軟體環形緩衝區已空，端點可能還有最後一個硬體週期。
        if (!ending_.isValid()) {
            ending_.start();
        }
        const auto nativeFrames = std::max(sink_->nativePeriodFrameCount(), sink_->format().sampleRate() / qsizetype(10));
        const auto tailMs = (2 * nativeFrames * 1000) / sink_->format().sampleRate();
        if (ending_.elapsed() >= tailMs) {
            discardSink();
            base_ = duration_;
            reposition_ = true;
            state_ = ready;
            publish(playerText(QT_TR_NOOP("Playback finished.")));
            return;
        }
    }
    publish();
}
