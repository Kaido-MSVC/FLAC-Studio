#pragma once

#include "playback.hpp"

#include <QAudioDevice>
#include <QElapsedTimer>
#include <QObject>

class QAudioSink;
class QIODevice;
class QTimer;

class PlaybackOutput final : public QObject {
    Q_OBJECT
public:
    enum State { ready, playing, paused, failed };
    explicit PlaybackOutput(std::stop_token stop);
    ~PlaybackOutput() override;

    void refreshDevices();
    void open(const QString& path);
    void play();
    void pause();
    void stop();
    void seek(std::uint64_t frame);
    void selectDevice(const QByteArray& id);
    void setVolume(qreal volume);

signals:
    void opened(const QString& path, const studio::PlaybackInfo& info);
    void updated(int state, quint64 frame, quint64 duration, const studio::Text& message);
    void devicesChanged(const QList<QAudioDevice>& devices, const QByteArray& selected);

private:
    void check(const std::function<void()>& operation);
    void publish(studio::Text message = {});
    void startSink();
    void discardSink();
    void pump();
    std::uint64_t position() const;

    std::stop_token stopToken_;
    QTimer* timer_{};
    std::unique_ptr<studio::PlaybackSource> source_;
    std::unique_ptr<QAudioSink> sink_;
    QIODevice* output_{};
    QByteArray selectedId_;
    QByteArray activeId_;
    QByteArray pcm_;
    qsizetype offset_{};
    std::uint64_t base_{};
    std::uint64_t sentBytes_{};
    std::uint64_t duration_{};
    int frameBytes_{};
    qreal volume_{0.6};
    State state_{ready};
    bool drained_{};
    bool reposition_{};
    QElapsedTimer ending_;
};
