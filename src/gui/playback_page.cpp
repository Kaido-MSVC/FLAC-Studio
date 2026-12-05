#include "studio_window.hpp"
#include "playback_output.hpp"
#include "widgets.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QLocale>
#include <QMediaDevices>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QStandardPaths>
#include <QThread>

using namespace Qt::StringLiterals;
using namespace studio;

namespace {
constexpr QStringView openFolder(u"playback-open-folder");
constexpr int sliderLimit = 1000000;

QString timeText(std::uint64_t frames, unsigned rate)
{
    const auto seconds = rate ? frames / rate : 0;
    return u"%1:%2:%3"_s.arg(seconds / 3600).arg(seconds / 60 % 60, 2, 10, u'0')
        .arg(seconds % 60, 2, 10, u'0');
}

QString comment(const QStringList& comments, QStringView key)
{
    QStringList values;
    for (const auto& entry : comments) {
        const auto split = entry.indexOf(u'=');
        if (split >= 0 && QStringView(entry).first(split).compare(key, Qt::CaseInsensitive) == 0) {
            values.append(entry.sliced(split + 1).simplified().left(240));
        }
        if (values.size() == 3) {
            break;
        }
    }
    return values.join(u" / "_s);
}

class PlayerPage final : public QWidget {
public:
    PlayerPage() : worker(new PlaybackOutput(cancel_.get_token()))
    {
        worker->moveToThread(&thread_);
        connect(&thread_, &QThread::finished, worker, &QObject::deleteLater);
    }

    ~PlayerPage() override
    {
        cancel_.request_stop();
        thread_.quit();
        thread_.wait();
    }

    void start()
    {
        thread_.start();
        send([](PlaybackOutput& output) { output.refreshDevices(); });
    }

    template<typename Command>
    void send(Command command)
    {
        QMetaObject::invokeMethod(worker, [output = worker, command = std::move(command)] {
            command(*output);
        }, Qt::QueuedConnection);
    }

private:
    std::stop_source cancel_;
    QThread thread_;

public:
    PlaybackOutput* const worker;
    PlaybackInfo track;
    QString path;
    Text status;
    quint64 position{};
    quint64 duration{};
    int state{PlaybackOutput::ready};
    bool opening{};
};
} // namespace

QWidget* StudioWindow::playbackPage()
{
    auto* page = new PlayerPage;
    auto* layout = widgets::layout(page);
    auto* fileRow = new QHBoxLayout;
    auto* open = new QPushButton;
    open->setMinimumHeight(30);
    auto* file = label({});
    file->setWordWrap(false);
    file->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    fileRow->addWidget(open);
    fileRow->addWidget(file, 1);
    layout->addLayout(fileRow);

    auto* details = new QHBoxLayout;
    auto* cover = label({});
    cover->setFixedSize(120, 120);
    cover->setAlignment(Qt::AlignCenter);
    details->addWidget(cover);
    auto* fields = new QFormLayout;
    fields->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    auto* title = label({});
    auto* artist = label({});
    auto* album = label({});
    auto* format = label({});
    for (auto* field : {title, artist, album, format}) {
        field->setWordWrap(false);
        field->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    }
    formRow(fields, uiText(QT_TR_NOOP("Title")), title);
    formRow(fields, uiText(QT_TR_NOOP("Artist")), artist);
    formRow(fields, uiText(QT_TR_NOOP("Album")), album);
    formRow(fields, uiText(QT_TR_NOOP("Audio format")), format);
    details->addLayout(fields, 1);
    layout->addLayout(details);

    auto* position = new QSlider(Qt::Horizontal);
    position->setRange(0, sliderLimit);
    position->setSingleStep(sliderLimit / 1000);
    position->setPageStep(sliderLimit / 100);
    auto* clock = label({});
    auto* transport = new QHBoxLayout;
    auto* play = new QPushButton;
    auto* pause = new QPushButton;
    auto* stop = new QPushButton;
    for (auto* button : {play, pause, stop}) {
        button->setMinimumHeight(30);
        transport->addWidget(button);
    }
    transport->addStretch();
    transport->addWidget(clock);
    layout->addWidget(position);
    layout->addLayout(transport);

    auto* outputForm = new QFormLayout;
    auto* devices = new QComboBox;
    devices->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    devices->setMinimumContentsLength(18);
    formRow(outputForm, uiText(QT_TR_NOOP("Audio output device")), devices);
    formRow(outputForm, uiText(QT_TR_NOOP("Output mode")), label(uiText(QT_TR_NOOP("Qt Multimedia · WASAPI shared"))));
    auto* volumeRow = new QWidget;
    auto* volumeLayout = new QHBoxLayout(volumeRow);
    volumeLayout->setContentsMargins(0, 0, 0, 0);
    auto* volume = new QSlider(Qt::Horizontal);
    volume->setRange(0, 100);
    volume->setValue(std::clamp(prefs_.value(u"playback-volume"_s, 60).toInt(), 0, 100));
    auto* volumeText = label({});
    auto* mute = new QCheckBox;
    mute->setChecked(prefs_.value(u"playback-muted"_s, false).toBool());
    volumeLayout->addWidget(volume, 1);
    volumeLayout->addWidget(volumeText);
    volumeLayout->addWidget(mute);
    formRow(outputForm, uiText(QT_TR_NOOP("Volume")), volumeRow);
    layout->addLayout(outputForm);
    auto* status = label({});
    layout->addWidget(status);
    layout->addStretch();

    const auto seekFrame = [=] {
        const quint64 tick = position->value();
        return (page->duration / sliderLimit) * tick + (page->duration % sliderLimit) * tick / sliderLimit;
    };
    const auto showClock = [=, this](quint64 frame) {
        const auto rate = page->track.audio.spec.rate;
        clock->setText(u"%1 / %2"_s.arg(timeText(frame, rate),
            page->duration ? timeText(page->duration, rate) : tr("Unknown duration")));
    };
    const auto refresh = [=, this] {
        const bool loaded = !page->path.isEmpty() && !page->opening;
        const bool playing = page->state == PlaybackOutput::playing;
        open->setEnabled(!page->opening);
        play->setEnabled(loaded && !playing);
        play->setText(page->state == PlaybackOutput::paused ? tr("Resume playback") : tr("Play"));
        pause->setEnabled(loaded && playing);
        stop->setEnabled(loaded && (playing || page->state == PlaybackOutput::paused || page->position));
        position->setEnabled(loaded && page->duration);
        if (!position->isSliderDown()) {
            const QSignalBlocker blocked(position);
            position->setValue(page->duration ? int(double(page->position) * sliderLimit / double(page->duration)) : 0);
            showClock(page->position);
        }
        status->setText(page->opening ? tr("Opening audio…") : page->status.display());
    };
    const auto refreshTrack = [=, this] {
        file->setText(page->path.isEmpty() ? tr("Open or drop an audio file.") : QFileInfo(page->path).fileName());
        file->setToolTip(page->path);
        const auto& audio = page->track.audio;
        const auto showTag = [&](QLabel* field, QStringView name) {
            const auto value = comment(audio.comments, name);
            field->setText(value.isEmpty() ? u"—"_s : value);
            field->setToolTip(u"<qt>%1</qt>"_s.arg(value.toHtmlEscaped()));
        };
        showTag(title, u"TITLE");
        showTag(artist, u"ARTIST");
        showTag(album, u"ALBUM");
        format->setText(audio.spec.rate ? tr("%1 · %2 Hz · %3-bit · %4 ch")
            .arg(formatName(audio.format), locale().toString(audio.spec.rate), locale().toString(audio.spec.bits),
                 locale().toString(audio.spec.channels)) : u"—"_s);
        if (page->track.cover.isNull()) {
            cover->setText(tr("No cover"));
        } else {
            const auto scale = cover->devicePixelRatioF();
            auto image = QPixmap::fromImage(page->track.cover)
                .scaled(cover->size() * scale, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            image.setDevicePixelRatio(scale);
            cover->setPixmap(image);
        }
    };

    openPlayback_ = [=](const QString& path) {
        if (page->opening) {
            return false;
        }
        page->opening = true;
        refresh();
        page->send([path](PlaybackOutput& output) { output.open(path); });
        return true;
    };
    connect(open, &QPushButton::clicked, page, [this] {
        const auto path = QFileDialog::getOpenFileName(this, tr("Open audio for playback"),
            pickerDirectory(openFolder, QStandardPaths::writableLocation(QStandardPaths::MusicLocation)),
            tr("Playable audio (*.flac *.wav *.rf64 *.bw64 *.tak)"));
        if (!path.isEmpty()) {
            openPlayback_(path);
        }
    });
    connect(play, &QPushButton::clicked, page, [page] { page->send([](PlaybackOutput& out) { out.play(); }); });
    connect(pause, &QPushButton::clicked, page, [page] { page->send([](PlaybackOutput& out) { out.pause(); }); });
    connect(stop, &QPushButton::clicked, page, [page] { page->send([](PlaybackOutput& out) { out.stop(); }); });
    const auto seek = [=] {
        const auto target = seekFrame();
        page->send([target](PlaybackOutput& output) { output.seek(target); });
    };
    connect(position, &QSlider::sliderReleased, page, seek);
    connect(position, &QSlider::sliderMoved, page, [=] { showClock(seekFrame()); });
    connect(position, &QSlider::valueChanged, page, [=] {
        if (!position->isSliderDown()) {
            seek();
        }
    });
    connect(devices, &QComboBox::currentIndexChanged, page, [=] {
        const auto id = devices->currentData().toByteArray();
        page->send([id](PlaybackOutput& output) { output.selectDevice(id); });
    });
    connect(page->worker, &PlaybackOutput::devicesChanged, page, [=, this](const QList<QAudioDevice>& outputs, const QByteArray& id) {
        const QSignalBlocker blocked(devices);
        devices->clear();
        devices->addItem(tr("System default"), QByteArray{});
        for (const auto& device : outputs) {
            devices->addItem(device.description(), device.id());
        }
        devices->setCurrentIndex(std::max(0, devices->findData(id)));
    });
    // Qt/COM 裝置通知由 GUI 執行緒持有，音訊資料與裝置列舉交給播放執行緒。
    auto* monitor = new QMediaDevices(page);
    connect(monitor, &QMediaDevices::audioOutputsChanged, page, [page] {
        page->send([](PlaybackOutput& out) { out.refreshDevices(); });
    });
    const auto applyVolume = [=, this] {
        prefs_.setValue(u"playback-volume"_s, volume->value());
        prefs_.setValue(u"playback-muted"_s, mute->isChecked());
        const auto gain = mute->isChecked() ? 0.0 : volume->value() / 100.0;
        volumeText->setText(locale().toString(volume->value()) + u'%');
        page->send([gain](PlaybackOutput& output) { output.setVolume(gain); });
    };
    connect(volume, &QSlider::valueChanged, page, applyVolume);
    connect(mute, &QCheckBox::toggled, page, applyVolume);
    connect(page->worker, &PlaybackOutput::opened, page, [=, this](const QString& path, const PlaybackInfo& info) {
        rememberFileDirectory(openFolder, path);
        page->track = info;
        page->path = path;
        page->opening = false;
        refreshTrack();
    });
    connect(page->worker, &PlaybackOutput::updated, page, [=](int state, quint64 frame, quint64 total, const Text& message) {
        if (page->opening && state != PlaybackOutput::failed) {
            return;
        }
        page->opening = false;
        page->position = frame;
        page->duration = total;
        page->state = state;
        page->status = message;
        refresh();
    });
    bind([=, this] {
        open->setText(tr("Open audio…"));
        pause->setText(tr("Pause"));
        stop->setText(tr("Stop playback"));
        mute->setText(tr("Mute"));
        devices->setAccessibleName(tr("Audio output device"));
        if (devices->count()) {
            devices->setItemText(0, tr("System default"));
        }
        position->setAccessibleName(tr("Playback position"));
        volume->setAccessibleName(tr("Volume"));
        status->setAccessibleName(tr("Playback status"));
        refreshTrack();
        refresh();
    });
    page->start();
    applyVolume();
    return page;
}
