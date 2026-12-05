#include "studio_window.hpp"
#include "widgets.hpp"
#include "fluent.hpp"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QKeySequence>
#include <QDialog>
#include <QMenu>
#include <QMenuBar>
#include <QStackedLayout>
#include <QTabBar>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QEvent>
#include <QFormLayout>
#include <QScopedValueRollback>
#include <QGuiApplication>
#include <QHeaderView>
#include <QJsonArray>
#include <QLineEdit>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QScrollBar>
#include <QSet>
#include <QStatusBar>
#include <QStyle>
#include <QStyleHints>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <algorithm>
#include <limits>
#include <utility>

using namespace Qt::StringLiterals;
using namespace studio;

namespace {
class NumericCell final : public QTableWidgetItem {
    bool operator<(const QTableWidgetItem& other) const override
    {
        return data(Qt::UserRole).toDouble() < other.data(Qt::UserRole).toDouble();
    }
};

QString clockText(qint64 seconds)
{
    return u"%1:%2:%3"_s.arg(seconds / 3600)
        .arg(seconds / 60 % 60, 2, 10, QChar(u'0')).arg(seconds % 60, 2, 10, QChar(u'0'));
}

Text stateLabel(std::optional<JobState> state)
{
    if (!state) {
        return Text("StudioWindow", QT_TRANSLATE_NOOP("StudioWindow", "Pending"));
    }
    switch (*state) {
    case JobState::succeeded: return Text("StudioWindow", QT_TRANSLATE_NOOP("StudioWindow", "Verified"));
    case JobState::failed: return Text("StudioWindow", QT_TRANSLATE_NOOP("StudioWindow", "Failed"));
    case JobState::cancelled: return Text("StudioWindow", QT_TRANSLATE_NOOP("StudioWindow", "Canceled"));
    }
    return {};
}
} // namespace

StudioWindow::StudioWindow(Translators& translators, QSettings& prefs)
    : translators_(translators), prefs_(prefs)
{
    setWindowTitle(u"FLAC Studio"_s);
    setWindowIcon(QGuiApplication::windowIcon());
    setMinimumSize(740, 480);
    resize(1090, 720);
    setAcceptDrops(true);

    auto* central = new QWidget;
    auto* layout = widgets::layout(central);
    layout->setContentsMargins(12, 6, 12, 4);
    // 視窗標題列已有程式名稱與圖示，不再放大標題；取消鈕放在分頁列右側，所有分頁共用。
    stop_ = new QPushButton;
    stop_->setIcon(fluent::icon(fluent::glyph::stop, fluent::Tone::danger, style()->standardIcon(QStyle::SP_MediaStop)));
    bind([this] { stop_->setText(tr("Cancel current operation")); });
    connect(stop_, &QPushButton::clicked, this, [this] {
        if (worker_.request_stop()) {
            notify(uiText(QT_TR_NOOP("Cancellation requested.")));
        }
    });
    stop_->hide();

    tabs_ = new QTabWidget;
    tabs_->setDocumentMode(true);
    tabs_->setCornerWidget(stop_, Qt::TopRightCorner);
    addTab(batchTab_ = batchPage(), uiText(QT_TR_NOOP("Batch conversion")));
    addTab(encodePage(), uiText(QT_TR_NOOP("Encoder settings")));
    addTab(verifyTab_ = verifyPage(), uiText(QT_TR_NOOP("Audio verification")));
    addTab(benchmarkTab_ = benchmarkPage(), uiText(QT_TR_NOOP("Benchmark")));
    addTab(historyPage(), uiText(QT_TR_NOOP("Conversion history")));
    addTab(metadataTab_ = metadataPage(), uiText(QT_TR_NOOP("Audio tags")));
    addTab(playbackTab_ = playbackPage(), uiText(QT_TR_NOOP("Audio playback")));
    for (auto* widget : tabs_->findChildren<QWidget*>()) {
        if (widget->acceptDrops()) {
            widget->installEventFilter(this);
        }
    }
    batchTimer_ = new QTimer(this);
    batchTimer_->setInterval(200);
    connect(batchTimer_, &QTimer::timeout, this, [this] {
        refreshProgress();
        refreshStats();
    });
    connect(outputFormat_, &QComboBox::currentIndexChanged, this, &StudioWindow::refreshSummary);
    connect(level_, &QSpinBox::valueChanged, this, &StudioWindow::refreshSummary);
    for (const auto& [setting, widget] : settings_) {
        switch (setting.type) {
        case SettingType::number:
            connect(static_cast<QSpinBox*>(widget), &QSpinBox::valueChanged, this, &StudioWindow::refreshSummary);
            break;
        case SettingType::boolean:
            connect(static_cast<QComboBox*>(widget), &QComboBox::currentIndexChanged, this, &StudioWindow::refreshSummary);
            break;
        case SettingType::text:
            connect(static_cast<QLineEdit*>(widget), &QLineEdit::textChanged, this, &StudioWindow::refreshSummary);
            break;
        }
    }
    layout->addWidget(tabs_, 1);
    setCentralWidget(central);
    // Qt 內建 windows11 樣式的分頁是框線式，只替分頁列換成扁平底線樣式。
    auto* tabStyle = new fluent::FlatTabStyle(QApplication::style()->name());
    tabStyle->setParent(tabs_->tabBar());
    tabs_->tabBar()->setStyle(tabStyle);
    fileMenu();
    auto* dialog = new QDialog(this);
    dialog->setObjectName(u"preferencesDialog"_s);
    dialog->setMinimumWidth(530);
    auto* preferences = preferencesPage();
    auto* preferencesLayout = new QVBoxLayout(dialog);
    preferencesLayout->setContentsMargins(0, 0, 0, 0);
    preferencesLayout->addWidget(preferences);
    auto* settings = menuBar()->addMenu(QString{});
    auto* openPreferences = settings->addAction(QString{}, dialog, &QDialog::open);
    bind([this, dialog, settings, openPreferences] {
        settings->setTitle(tr("&Settings"));
        dialog->setWindowTitle(tr("Preferences"));
        openPreferences->setText(tr("Preferences…"));
    });
    helpMenu();
    restoreGeometry(prefs_.value(u"window-geometry"_s).toByteArray());
    if (const auto* display = screen(); display && !isMaximized() && !isFullScreen()) {
        const auto available = display->availableGeometry().size() - QSize(20, 44);
        resize(size().boundedTo(available.expandedTo(minimumSize())));
    }
    const auto stored = QJsonDocument::fromJson(prefs_.value(u"encoder"_s).toByteArray());
    if (stored.isObject()) {
        try {
            setEncoderOptions(parseOptions(stored.object()).values);
        } catch (const Error&) {
            setEncoderOptions({});
        }
    }
    refreshQueue();
    retranslate();
}

StudioWindow::~StudioWindow()
{
    worker_.request_stop();
    if (worker_.joinable()) {
        worker_.join();
    }
}

QPushButton* StudioWindow::action(Text title, std::function<void()> handler, QPushButton* button)
{
    if (!button) {
        button = new QPushButton;
    }
    bind([button, title] { button->setText(title.display()); });
    button->setMinimumHeight(30);
    connect(button, &QPushButton::clicked, this, [this, handler = std::move(handler)] {
        runAction(handler);
    });
    locks_.push_back(button);
    return button;
}

void StudioWindow::runAction(const std::function<void()>& handler)
{
    try {
        handler();
    } catch (const Error& error) {
        notify(error.message);
    } catch (const std::exception& error) {
        notify(uiText(QT_TR_NOOP("Operation failed: %1")).arg(QString::fromUtf8(error.what())));
    }
}

void StudioWindow::post(std::function<void()> update)
{
    QMetaObject::invokeMethod(this, std::move(update), Qt::QueuedConnection);
}

void StudioWindow::startWork(std::function<void(std::stop_token)> operation)
{
    if (working_) {
        return;
    }
    setWorking(true);
    try {
        worker_ = std::jthread([this, operation = std::move(operation)](std::stop_token stop) {
            try {
                operation(stop);
            } catch (const Cancelled&) {
                post([this] { notify(uiText(QT_TR_NOOP("Operation canceled."))); });
            } catch (const Error& error) {
               post([this, text = error.message] { notify(text); });
            } catch (const std::exception& error) {
                post([this, text = QString::fromUtf8(error.what())] { notify(uiText(QT_TR_NOOP("Task failed: %1")).arg(text)); });
            }
            post([this] {
                worker_.join();
                setWorking(false);
                if (closing_) {
                    close();
                }
            });
        });
    } catch (...) {
        setWorking(false);
        throw;
    }
}

void StudioWindow::setWorking(bool working)
{
    working_ = working;
    for (auto* widget : locks_) {
        widget->setEnabled(!working);
    }
    stop_->setVisible(working);
    if (!working && runningFormat_) {
        batchTimer_->stop();
        elapsedMs_ = batchClock_.elapsed();
        runningFormat_.reset();
        runningOptions_.reset();
        activeFiles_.clear();
        for (auto& entry : entries_) {
            setRowStatus(entry, !entry.state && entry.input.format == Format::tak && !entry.input.probeError.isEmpty()
                ? entry.input.probeError : stateLabel(entry.state));
        }
        refreshSummary();
        refreshProgress();
    }
    refreshQueue();
}

void StudioWindow::notify(Text message)
{
    const auto now = QDateTime::currentDateTime();
    const auto display = message.display();
    statusBar()->showMessage(display);
    history_->appendPlainText(now.toString(u"HH:mm:ss  "_s) + display);
    historyMessages_.emplace_back(now, std::move(message));
    if (historyMessages_.size() > 4000) {
        historyMessages_.pop_front();
    }
}

void StudioWindow::refreshQueue()
{
    if (!export_) {
        return;
    }
    const auto pending = std::ranges::count_if(entries_, [](const Entry& entry) {
        return entry.state != JobState::succeeded;
    });
    const auto failed = std::ranges::any_of(entries_, [](const Entry& entry) {
        return entry.state && entry.state != JobState::succeeded;
    });
    queueStack_->setCurrentWidget(entries_.empty() ? emptyQueue_ : static_cast<QWidget*>(queue_));
    dropZone_->setEmpty(entries_.empty());
    queueStats_->setVisible(!entries_.empty());
    refreshStats();
    start_->setEnabled(!working_ && pending > 0);
    retry_->setVisible(failed);
    retry_->setEnabled(!working_ && failed);
    addFilesAction_->setEnabled(!working_);
    addFolderAction_->setEnabled(!working_);
    clear_->setEnabled(!working_ && !entries_.empty());
    remove_->setEnabled(!working_ && !queue_->selectionModel()->selectedRows().isEmpty());
    export_->setEnabled(!working_ && !lastBatch_.empty());
    refreshBenchmark();
}

void StudioWindow::renderEntry(const Entry& entry)
{
    const auto unknown = tr("Unknown");
    const auto bytesText = [this](qint64 bytes) { return locale().formattedDataSize(bytes, 1); };
    const auto number = [&](Column column, double value, QString display) {
        auto* cell = entry.cells[column];
        cell->setData(Qt::UserRole, value);
        cell->setText(value < 0 ? unknown : display);
        cell->setToolTip(value < 0 && !entry.input.probeError.isEmpty() && column <= duration ?
            entry.input.probeError.display() : cell->text());
        cell->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    };
    const auto& input = entry.input;
    auto* kind = entry.cells[format];
    kind->setText(input.format ? formatName(*input.format) : unknown);
    kind->setToolTip(input.probeError.isEmpty() ? kind->text() : input.probeError.display());
    number(rate, input.spec.rate ? double(input.spec.rate) : -1, tr("%1 Hz").arg(locale().toString(input.spec.rate)));
    number(bits, input.spec.bits ? double(input.spec.bits) : -1, locale().toString(input.spec.bits));
    number(channels, input.spec.channels ? double(input.spec.channels) : -1, locale().toString(input.spec.channels));
    const auto seconds = input.spec.rate && input.frames ? double(input.frames) / input.spec.rate : -1;
    number(duration, seconds, seconds < 60 ? tr("%1 s").arg(locale().toString(seconds, 'f', 2))
                                           : clockText(qint64(seconds)));
    number(inputSize, double(input.bytes), bytesText(std::max(qint64(0), input.bytes)));
    const auto sizeRatio = input.bytes > 0 && entry.outputBytes >= 0 ? 100.0 * entry.outputBytes / input.bytes : -1;
    number(outputSize, double(entry.outputBytes), bytesText(std::max(qint64(0), entry.outputBytes)));
    number(ratio, sizeRatio, tr("%1%").arg(locale().toString(sizeRatio, 'f', 1)));
    for (const auto column : {outputSize, ratio}) {
        if (entry.outputBytes < 0) {
            entry.cells[column]->setText(u"—"_s);
            entry.cells[column]->setToolTip({});
        }
    }
}

void StudioWindow::refreshStats()
{
    std::size_t pending = 0, done = 0, failed = 0, canceled = 0, unknown = 0;
    qint64 source = 0, compared = 0, output = 0;
    const auto addBytes = [](qint64& total, qint64 bytes) {
        total += std::min(bytes, std::numeric_limits<qint64>::max() - total);
    };
    for (const auto& entry : entries_) {
        if (entry.input.bytes < 0) {
            ++unknown;
        } else {
            addBytes(source, entry.input.bytes);
        }
        if (!entry.state) {
            ++pending;
        } else {
            switch (*entry.state) {
            case JobState::succeeded:
                ++done;
                addBytes(compared, entry.input.bytes);
                addBytes(output, entry.outputBytes);
                break;
            case JobState::failed: ++failed; break;
            case JobState::cancelled: ++canceled; break;
            }
        }
    }
    const auto active = activeFiles_.size();
    queueInfo_->setText(tr("%n file(s) · %1 waiting · %2 active · %3 verified · %4 failed · %5 canceled", nullptr,
        int(entries_.size())).arg(pending - std::min(pending, active)).arg(active).arg(done).arg(failed).arg(canceled));
    const auto bytes = [this](qint64 size) { return locale().formattedDataSize(size, 1); };
    auto sizes = tr("Source total %1 · Verified output %2").arg(bytes(source), bytes(output));
    if (unknown) {
        sizes += tr(" · %n source size(s) unknown", nullptr, int(unknown));
    }
    if (compared > 0) {
        sizes += output <= compared ? tr(" · Saved %1").arg(bytes(compared - output))
                                    : tr(" · Added %1").arg(bytes(output - compared));
        sizes += tr(" · Size ratio %1%").arg(locale().toString(100.0 * output / compared, 'f', 1));
    }
    capacity_->setText(sizes);
}

void StudioWindow::refreshSummary()
{
    const auto target = runningFormat_.value_or(Format(outputFormat_->currentData().toInt()));
    const auto prefix = runningFormat_ ? tr("Running · ") : tr("Next batch · ");
    // 主畫面只放一行摘要，完整設定放在工具提示。
    editEncoder_->setVisible(target == Format::flac);
    if (target != Format::flac) {
        summary_->setText(formatName(target) + tr(" · PCM verification on"));
        summary_->setToolTip(prefix + summary_->text());
        return;
    }
    try {
        const auto options = runningOptions_ ? *runningOptions_ : encoderOptions();
        const auto onOff = [this](bool enabled) { return enabled ? tr("On") : tr("Off"); };
        const auto level = options.number(u"level", 5);
        const bool custom = options.values.size() > 1;
        const auto verify = onOff(options.boolean(u"verify", true));
        summary_->setText(tr("FLAC · Level %1 · Verify %2").arg(level).arg(verify) +
            (custom ? tr(" · Custom settings") : QString{}));
        summary_->setToolTip(prefix + tr("FLAC · Level %1 · %2 · %n encoder thread(s)", nullptr, int(options.number(u"threads", 1)))
            .arg(level).arg(custom ? tr("Custom") : tr("Basic")) + u'\n' +
            tr("Encoder Verify %1 · PCM verification on · Streamable Subset %2")
            .arg(verify, onOff(options.boolean(u"subset", true))));
    } catch (const Error& error) {
        summary_->setText(tr("FLAC · Invalid encoder settings"));
        summary_->setToolTip(prefix + summary_->text() + u'\n' + error.message.display());
        return;
    }
}

void StudioWindow::refreshProgress()
{
    if (activeFiles_.empty()) {
        currentFile_->setText(runningFormat_ ? tr("Waiting for file processing…") : tr("No file processing"));
        currentFile_->setToolTip({});
        fileProgress_->setRange(0, 100);
        fileProgress_->setValue(0);
    } else {
        const auto& [index, progress] = *activeFiles_.begin();
        const auto& entry = entries_[std::size_t(index)];
        const auto detail = tr("%1 · %2 · %3 active").arg(entry.status.display(),
            QFileInfo(entry.input.source.path).fileName(), QString::number(activeFiles_.size()));
        currentFile_->setToolTip(detail + u'\n' + entry.cells[sourceFile]->toolTip());
        currentFile_->setText(currentFile_->fontMetrics().elidedText(detail, Qt::ElideMiddle,
            std::max(150, currentFile_->width())));
        fileProgress_->setRange(0, progress.total ? 100 : 0);
        if (progress.total) {
            fileProgress_->setValue(int(100.0 * std::min(progress.completed, progress.total) / progress.total));
        }
    }
    double work = double(batchFinished_);
    for (const auto& active : activeFiles_) {
        const auto& progress = active.second;
        const auto fraction = progress.total ? double(std::min(progress.completed, progress.total)) / progress.total : 0.0;
        switch (progress.phase) {
        case Phase::converting: work += 0.49 * fraction; break;
        case Phase::verifying: work += 0.49 + 0.49 * fraction; break;
        case Phase::committing: work += 0.98; break;
        }
    }
    queueProgress_->setValue(batchTotal_ ? int(100 * work / batchTotal_) : 0);
    const auto elapsed = runningFormat_ ? batchClock_.elapsed() : elapsedMs_;
    QString estimate;
    if (runningFormat_ && elapsed >= 2000 && batchFinished_ >= 2 && batchFinished_ < batchTotal_) {
        estimate = clockText(qint64(double(elapsed) / 1000 * (batchTotal_ - batchFinished_) / batchFinished_));
    }
    const auto remaining = estimate.isEmpty() ? tr("Unknown") : estimate;
    const auto speed = elapsed > 0 && processedAudioSeconds_ > 0 ?
        locale().toString(1000 * processedAudioSeconds_ / elapsed, 'f', 1) + u'×' : tr("Unknown");
    timing_->setText(tr("Elapsed %1 · Speed %2").arg(clockText(elapsed / 1000), speed) +
        (runningFormat_ ? tr(" · Remaining %1").arg(remaining) : QString{}));
    // 尚未開始轉檔時收起進度區，把空間留給清單；批次結束後保留結果直到清單變動。
    progressPanel_->setVisible(runningFormat_ || batchTotal_ > 0);
}

void StudioWindow::resetProgress()
{
    batchTotal_ = 0;
    batchFinished_ = 0;
    elapsedMs_ = 0;
    processedAudioSeconds_ = 0;
    refreshProgress();
}

void StudioWindow::addPaths(const QStringList& paths)
{
    if (paths.isEmpty()) {
        return;
    }
    const auto recurse = recursive_->isChecked();
    QSet<QString> known;
    for (const auto& entry : entries_) {
        known.insert(entry.input.source.path.toCaseFolded());
    }
    const auto available = 20000 - entries_.size();
    startWork([this, paths, recurse, known = std::move(known), available](std::stop_token stop) mutable {
        std::vector<QueueSource> sources;
        std::size_t duplicates = 0;
        const Control control{stop, {}, {}};
        for (const auto& path : paths) {
            control.check();
            const QFileInfo info(path);
            auto found = info.isDir() ? collectFolder(path, recurse, control)
                                      : std::vector<Source>{{info.absoluteFilePath(), {}}};
            for (auto& source : found) {
                control.check();
                const auto key = source.path.toCaseFolded();
                if (known.contains(key)) {
                    ++duplicates;
                    continue;
                }
                if (sources.size() == available) {
                    throw Error{uiText(QT_TR_NOOP("A batch supports up to 20,000 files."))};
                }
                known.insert(key);
                QueueSource item;
                item.source = std::move(source);
                const QFileInfo file(item.source.path);
                if (isTakSuffix(file.suffix())) {
                    item.format = Format::tak;
                }
                if (file.isFile()) {
                    item.bytes = file.size();
                }
                try {
                    const auto audio = inspect(item.source.path, control);
                    item.format = audio.format;
                    item.spec = audio.spec;
                    item.frames = audio.frames;
                    item.bytes = audio.fileBytes;
                } catch (const Error& error) {
                    item.probeError = error.message;
                }
                sources.push_back(std::move(item));
            }
        }
        post([this, sources = std::move(sources), duplicates]() mutable { appendSources(std::move(sources), duplicates); });
    });
}

void StudioWindow::appendSources(std::vector<QueueSource> sources, std::size_t duplicates)
{
    queue_->setUpdatesEnabled(false);
    queue_->setSortingEnabled(false);
    for (auto& source : sources) {
        const auto row = queue_->rowCount();
        queue_->insertRow(row);
        auto& entry = entries_.emplace_back();
        entry.input = std::move(source);
        for (int column = 0; column < columnCount; ++column) {
            auto* cell = column >= rate ? new NumericCell : new QTableWidgetItem;
            entry.cells[column] = cell;
            queue_->setItem(row, column, cell);
        }
        auto* name = entry.cells[sourceFile];
        name->setText(QFileInfo(entry.input.source.path).fileName());
        name->setToolTip(QDir::toNativeSeparators(entry.input.source.path));
        setRowStatus(entry, entry.input.format == Format::tak && !entry.input.probeError.isEmpty()
            ? entry.input.probeError : stateLabel({}));
        renderEntry(entry);
    }
    queue_->setSortingEnabled(true);
    queue_->setUpdatesEnabled(true);
    const auto added = sources.size();
    if (added) {
        resetProgress();
    }
    if (duplicates) {
        notify(uiText(QT_TR_N_NOOP("Added %n audio file(s) · Duplicates skipped: %1"), added).arg(duplicates));
    } else {
        notify(added ? uiText(QT_TR_N_NOOP("Added %n audio file(s)."), added) : uiText(QT_TR_NOOP("No audio files to add.")));
    }
    if (entries_.size() == 20000) {
        notify(uiText(QT_TR_NOOP("The queue is limited to 20,000 files.")));
    }
    refreshQueue();
}

void StudioWindow::removeRows()
{
    std::vector<int> rows;
    QSet<QTableWidgetItem*> removed;
    for (const auto& index : queue_->selectionModel()->selectedRows()) {
        rows.push_back(index.row());
        removed.insert(queue_->item(index.row(), sourceFile));
    }
    std::erase_if(entries_, [&removed](const Entry& entry) { return removed.contains(entry.cells[sourceFile]); });
    std::ranges::sort(rows, std::greater{});
    for (const int row : rows) {
        queue_->removeRow(row);
    }
    if (!rows.empty()) {
        resetProgress();
        notify(uiText(QT_TR_N_NOOP("Removed %n file(s) from the queue."), rows.size()));
    }
    refreshQueue();
}

EncoderOptions StudioWindow::encoderOptions() const
{
    QJsonObject result{{u"level"_s, level_->value()}};
    for (const auto& [setting, widget] : settings_) {
        const auto key = QString::fromLatin1(setting.key);
        switch (setting.type) {
        case SettingType::number: {
            const auto n = static_cast<QSpinBox*>(widget)->value();
            if (n >= setting.min) {
                result.insert(key, n);
            }
            break;
        }
        case SettingType::boolean: {
            const auto choice = static_cast<QComboBox*>(widget)->currentIndex();
            if (choice) {
                result.insert(key, choice == 1);
            }
            break;
        }
        case SettingType::text: {
            const auto text = static_cast<QLineEdit*>(widget)->text().trimmed();
            if (!text.isEmpty()) {
                result.insert(key, text);
            }
            break;
        }
        }
    }
    return parseOptions(result);
}

void StudioWindow::setEncoderOptions(const QJsonObject& values)
{
    level_->setValue(values.value(u"level"_s).toInt(5));
    for (const auto& [setting, widget] : settings_) {
        const auto value = values.value(QLatin1StringView(setting.key));
        switch (setting.type) {
        case SettingType::number:
            static_cast<QSpinBox*>(widget)->setValue(value.toInt(setting.min - 1));
            break;
        case SettingType::boolean:
            static_cast<QComboBox*>(widget)->setCurrentIndex(value.isBool() ? (value.toBool() ? 1 : 2) : 0);
            break;
        case SettingType::text:
            static_cast<QLineEdit*>(widget)->setText(value.toString());
            break;
        }
    }
}

BatchLimits StudioWindow::batchLimits() const
{
    return {unsigned(files_->value()), unsigned(cpu_->value()), unsigned(memory_->value())};
}

void StudioWindow::startBatch(bool retry)
{
    const auto path = outputDir_->text().trimmed();
    if (path.isEmpty()) {
        throw Error{uiText(QT_TR_NOOP("Choose an output folder first."))};
    }

    const auto type = Format(outputFormat_->currentData().toInt());
    const auto opts = type == Format::flac ? encoderOptions() : EncoderOptions{};
    const auto limits = batchLimits();
    const auto clash = collision_->currentIndex() == 0 ? Collision::report : Collision::suffix;
    const auto preserve = preserveFolders_->isChecked();
    const auto workerCount = parallelFileCount(opts, limits);
    std::vector<Source> sources;
    std::vector<int> rows;
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const auto& entry = entries_[i];
        if (entry.state != JobState::succeeded && (!retry || entry.state.has_value())) {
            rows.push_back(int(i));
            sources.push_back(entry.input.source);
        }
    }
    if (sources.empty()) {
        return;
    }
    startWork([this, opts, limits, path, type, clash, preserve, workerCount, sources = std::move(sources),
               rows = std::move(rows)](std::stop_token stop) {
        const Control control{stop, {}, {}};
        const auto jobs = planBatch(sources, path, type, preserve, clash, control);
        control.check();
        post([this, opts, type, rows, workerCount] {
            for (const auto row : rows) {
                auto& entry = entries_[std::size_t(row)];
                entry.state.reset();
                entry.error = {};
                setRowStatus(entry, uiText(QT_TR_NOOP("Queued")));
                entry.cells[outputPath]->setText({});
                entry.cells[outputPath]->setToolTip({});
            }
            runningFormat_ = type;
            runningOptions_ = opts;
            batchTotal_ = rows.size();
            batchFinished_ = 0;
            processedAudioSeconds_ = 0;
            batchClock_.start();
            batchTimer_->start();
            refreshSummary();
            refreshProgress();
            notify(uiText(QT_TR_N_NOOP("Starting %n file(s) with up to %1 in parallel."), rows.size()).arg(workerCount));
        });
        struct Update {
            std::chrono::steady_clock::time_point time{};
            std::optional<Progress> progress;
            std::uint64_t frames{};
        };
        std::vector<Update> updates(jobs.size());
        auto results = runBatch(jobs, opts, limits, control, {
            [&](std::size_t index, Progress progress) {
                auto& update = updates[index];
                if (progress.phase != Phase::committing) {
                    const auto previous = update.progress && update.progress->phase == progress.phase ?
                        update.progress->completed : 0;
                    update.frames += progress.completed - std::min(progress.completed, previous);
                }
                const auto now = std::chrono::steady_clock::now();
                const bool phaseChanged = !update.progress || update.progress->phase != progress.phase;
                update.progress = progress;
                if (!phaseChanged && now - update.time < std::chrono::milliseconds(200)) {
                    return;
                }
                update.time = now;
                post([this, row = rows[index], progress, frames = std::exchange(update.frames, 0), phaseChanged] {
                    auto& entry = entries_[std::size_t(row)];
                    if (entry.input.spec.rate) {
                        processedAudioSeconds_ += double(frames) / entry.input.spec.rate;
                    }
                    activeFiles_[row] = progress;
                    if (phaseChanged) {
                        switch (progress.phase) {
                        case Phase::converting: setRowStatus(entry, uiText(QT_TR_NOOP("Decoding and writing")), true); break;
                        case Phase::verifying: setRowStatus(entry, uiText(QT_TR_NOOP("Verifying")), true); break;
                        case Phase::committing: setRowStatus(entry, uiText(QT_TR_NOOP("Committing output")), true); break;
                        }
                        refreshProgress();
                    }
                });
            },
            [&](std::size_t index, const BatchResult& result, std::size_t complete) {
                const auto details = result.conversion ? result.conversion->warnings : Messages{};
                post([this, row = rows[index], state = result.state, error = result.error,
                      out = result.job.output, details, input = result.job.input, complete,
                      bytes = result.conversion ? result.conversion->outputBytes : -1,
                      sourceBytes = result.conversion ? result.conversion->inputBytes : -1,
                      frames = updates[index].frames] {
                    auto& entry = entries_[std::size_t(row)];
                    if (entry.input.spec.rate) {
                        processedAudioSeconds_ += double(frames) / entry.input.spec.rate;
                    }
                    entry.state = state;
                    entry.error = error;
                    entry.outputBytes = bytes;
                    if (sourceBytes >= 0) {
                        entry.input.bytes = sourceBytes;
                    }
                    setRowStatus(entry, stateLabel(state));
                    renderEntry(entry);
                    auto* target = entry.cells[outputPath];
                    target->setText(QDir::toNativeSeparators(out));
                    target->setToolTip(target->text());
                    activeFiles_.erase(row);
                    batchFinished_ = complete;
                    if (state == JobState::succeeded) {
                        notify(uiText(QT_TR_NOOP("Verified  %1")).arg(target->text()));
                        for (const auto& warning : details) {
                            notify(warning);
                        }
                    } else {
                        notify(uiText(QT_TR_NOOP("%1  %2")).arg(input).arg(error));
                    }
                });
            }});
        post([this, results = std::move(results)]() mutable {
            const auto count = std::ranges::count_if(results, [](const BatchResult& result) {
                return result.state == JobState::succeeded;
            });
            notify(uiText(QT_TR_N_NOOP("Batch finished. %1 of %n file(s) verified."), results.size()).arg(count));
            lastBatch_ = std::move(results);
        });
    });
}

void StudioWindow::startVerify(bool inspectOnly)
{
    const auto input = verifyInput_->text().trimmed();
    const auto other = verifyOther_->text().trimmed();
    if (input.isEmpty()) {
        throw Error{uiText(QT_TR_NOOP("Choose an audio file to read."))};
    }
    setVerificationStatus(uiText(QT_TR_NOOP("Working…")));
    startWork([this, input, other, inspectOnly](std::stop_token stop) {
        try {
            const Control control{stop, {}, {}};
            control.check();
            if (inspectOnly) {
                auto info = inspect(input, control);
                control.check();
                post([this, info = std::move(info)] {
                    inspected_ = info;
                    renderInfo(*inspected_, nullptr, false);
                    notify(uiText(QT_TR_NOOP("Audio information loaded.")));
                });
            } else {
                auto report = other.isEmpty() ? verify(input, control) : compare(input, other, control);
                post([this, report = std::move(report), comparison = !other.isEmpty()] {
                    verified_ = report;
                    compared_ = comparison;
                    renderInfo(verified_->info, &*verified_, compared_);
                    notify(uiText(QT_TR_NOOP("Audio verified.")));
                });
            }
        } catch (const Error& error) {
             post([this, text = error.message] { setVerificationStatus(text); });
            throw;
        } catch (const Cancelled&) {
            post([this] { setVerificationStatus(uiText(QT_TR_NOOP("Verification canceled."))); });
            throw;
        }
    });
}

void StudioWindow::renderInfo(const AudioInfo& info, const PcmReport* pcm, bool comparison)
{
    auto text = tr("%1 · %2 Hz · %3-bit · %n channel(s)\n%4 sample frames · %5 bytes · Channel mask 0x%6\n",
                   nullptr, int(info.spec.channels))
        .arg(formatName(info.format))
        .arg(info.spec.rate).arg(info.spec.bits)
        .arg(info.frames).arg(info.fileBytes).arg(info.spec.channelMask, 0, 16);
    if (pcm) {
        text += comparison ? tr("\nSample-by-sample comparison passed\n") : tr("\nAudio decoding and available source hash checks passed\n");
        text += u"PCM MD5      %1\nPCM SHA-256  %2\n"_s.arg(
            QString::fromLatin1(pcm->pcmMd5.toHex()), QString::fromLatin1(pcm->pcmSha256.toHex()));
    }
    if (pcm && pcm->sourceTakMd5) {
        const auto& md5 = *pcm->sourceTakMd5;
        text += (md5.isEmpty() ? tr("TAK source MD5 is absent.")
            : tr("TAK source MD5 verified: %1").arg(QString::fromLatin1(md5.toHex()))) + u'\n';
    }
    if (pcm && pcm->comparisonTakMd5) {
        const auto& md5 = *pcm->comparisonTakMd5;
        text += (md5.isEmpty() ? tr("Comparison TAK MD5 is absent.")
            : tr("Comparison TAK MD5 verified: %1").arg(QString::fromLatin1(md5.toHex()))) + u'\n';
    }
    if (!info.streamMd5.isEmpty()) {
        text += u"FLAC STREAMINFO MD5  %1\n"_s.arg(QString::fromLatin1(info.streamMd5.toHex()));
    }
    if (!info.metadata.empty()) {
        text += tr("\nMetadata blocks\n") + displayStrings(info.metadata).join(u" · "_s) + u'\n';
    }
    if (!info.comments.empty()) {
        text += u'\n' + info.comments.join(u'\n') + u'\n';
    }
    if (!info.warnings.empty()) {
        text += u'\n' + displayStrings(info.warnings).join(u'\n');
    }
    verification_->setPlainText(text);
}

void StudioWindow::exportBatch()
{
    const auto path = QFileDialog::getSaveFileName(this, tr("Export conversion results"),
        QDir(pickerDirectory(u"batch-export-folder")).filePath(tr("FLAC-Studio-batch.json")),
        u"JSON (*.json)"_s, nullptr, QFileDialog::DontConfirmOverwrite | QFileDialog::DontUseNativeDialog);
    if (!path.isEmpty()) {
        startWork([this, path](std::stop_token stop) {
            const Control control{stop, {}, {}};
            QJsonArray values;
            for (const auto& result : lastBatch_) {
                control.check();
                values.append(toJson(result));
            }
            control.check();
            exportJson(path, QJsonDocument(values), control);
            post([this, path] {
                rememberFileDirectory(u"batch-export-folder", path);
                notify(uiText(QT_TR_NOOP("Conversion results exported.")));
            });
        });
    }
}

void StudioWindow::setTheme(int index)
{
    QGuiApplication::styleHints()->setColorScheme(
        index == 1 ? Qt::ColorScheme::Light : index == 2 ? Qt::ColorScheme::Dark : Qt::ColorScheme::Unknown);
    prefs_.setValue(u"theme"_s, index);
}

void StudioWindow::bind(std::function<void()> translate)
{
    translate();
    translations_.push_back(std::move(translate));
}

QLabel* StudioWindow::label(Text title, int headingSize)
{
    auto* widget = widgets::label({}, headingSize);
    bind([widget, title] { widget->setText(title.display()); });
    return widget;
}

void StudioWindow::formRow(QFormLayout* form, Text title, QWidget* field)
{
    auto* caption = label(std::move(title));
    caption->setBuddy(field);
    form->addRow(caption, field);
}

void StudioWindow::addTab(QWidget* page, Text title)
{
    const auto index = tabs_->addTab(page, {});
    bind([this, index, title] { tabs_->setTabText(index, title.display()); });
}

void StudioWindow::choices(QComboBox* combo, std::initializer_list<const char*> labels)
{
    combo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    std::vector<const char*> sources(labels);
    for (const auto* source : sources) {
        combo->addItem(tr(source));
    }
    bind([this, combo, sources = std::move(sources)] {
        for (std::size_t i = 0; i < sources.size(); ++i) {
            combo->setItemText(int(i), tr(sources[i]));
        }
    });
}

void StudioWindow::setRowStatus(Entry& entry, Text value, bool active)
{
    using fluent::Tone;
    namespace glyph = fluent::glyph;
    // 圖示在繪製時才取色，主題切換後不需重新設定。
    static const std::array icons{
        fluent::icon(glyph::pending, Tone::muted),
        fluent::icon(glyph::running, Tone::accent),
        fluent::icon(glyph::done, Tone::success, QApplication::style()->standardIcon(QStyle::SP_DialogApplyButton)),
        fluent::icon(glyph::failed, Tone::danger, QApplication::style()->standardIcon(QStyle::SP_MessageBoxCritical)),
        fluent::icon(glyph::cancelled, Tone::muted, QApplication::style()->standardIcon(QStyle::SP_DialogCancelButton)),
    };
    entry.status = std::move(value);
    entry.cells[status]->setText(entry.status.display());
    entry.cells[status]->setToolTip(entry.error.isEmpty() ? entry.status.display() : entry.error.display());
    std::size_t icon = active ? 1 : 0;
    if (entry.state) {
        switch (*entry.state) {
        case JobState::succeeded: icon = 2; break;
        case JobState::failed: icon = 3; break;
        case JobState::cancelled: icon = 4; break;
        }
    }
    entry.cells[status]->setIcon(icons[icon]);
}

void StudioWindow::fileMenu()
{
    auto* file = menuBar()->addMenu(QString{});
    const auto open = [this](QPushButton* button) {
        return [this, button] {
            if (button->isEnabled()) {
                tabs_->setCurrentIndex(0);
                button->click();
            }
        };
    };
    addFilesAction_ = file->addAction(QString{}, this, open(addFiles_));
    addFilesAction_->setIcon(addFiles_->icon());
    addFilesAction_->setShortcut(QKeySequence::Open);
    addFolderAction_ = file->addAction(QString{}, this, open(addFolder_));
    addFolderAction_->setIcon(addFolder_->icon());
    addFolderAction_->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O));
    file->addSeparator();
    auto* quit = file->addAction(QString{}, this, &QWidget::close);
    bind([this, file, quit] {
        file->setTitle(tr("&File"));
        addFilesAction_->setText(tr("Add &files…"));
        addFolderAction_->setText(tr("Add f&older…"));
        quit->setText(tr("E&xit"));
    });
}

void StudioWindow::setVerificationStatus(Text status)
{
    inspected_.reset();
    verified_.reset();
    verificationText_ = std::move(status);
    verification_->setPlainText(verificationText_.display());
}

void StudioWindow::setLanguage(int index)
{
    const auto requested = static_cast<Language>(index);
    QScopedValueRollback switching(applyingLanguage_, true);
    if (!translators_.select(requested)) {
        return;
    }
    prefs_.setValue(u"language"_s, languageTag(requested));
    prefs_.sync();
    retranslate();
}

void StudioWindow::changeEvent(QEvent* event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange && history_ && !applyingLanguage_) {
        retranslate();
    }
}

void StudioWindow::retranslate()
{
    setLocale(uiLocale(translators_.current()));
    for (const auto& translate : translations_) {
        translate();
    }
    queue_->setSortingEnabled(false);
    for (const auto& entry : entries_) {
        entry.cells[status]->setText(entry.status.display());
        entry.cells[status]->setToolTip(entry.error.isEmpty() ? entry.status.display() : entry.error.display());
        renderEntry(entry);
    }
    queue_->setSortingEnabled(true);
    refreshQueue();
    refreshSummary();
    refreshProgress();
    if (verified_) {
        renderInfo(verified_->info, &*verified_, compared_);
    } else if (inspected_) {
        renderInfo(*inspected_, nullptr, false);
    } else if (!verificationText_.isEmpty()) {
        verification_->setPlainText(verificationText_.display());
    }
    if (benchmarkReport_) {
        renderBenchmark(false);
    } else if (!benchmarkText_.isEmpty()) {
        benchmarkStatus_->setText(benchmarkText_.display());
    }
    const auto scroll = history_->verticalScrollBar()->value();
    const bool atBottom = scroll == history_->verticalScrollBar()->maximum();
    QStringList lines;
    for (const auto& [timestamp, message] : historyMessages_) {
        lines.append(timestamp.toString(u"HH:mm:ss  "_s) + message.display());
    }
    history_->setPlainText(lines.join(u'\n'));
    history_->verticalScrollBar()->setValue(atBottom ? history_->verticalScrollBar()->maximum() : scroll);
    statusBar()->showMessage(historyMessages_.empty() ? tr("Ready") : historyMessages_.back().second.display());
}

void StudioWindow::closeEvent(QCloseEvent* event)
{
    if (working_) {
        closing_ = true;
        worker_.request_stop();
        notify(uiText(QT_TR_NOOP("Finishing cleanup before closing the window.")));
        event->ignore();
        return;
    }
    prefs_.setValue(u"window-geometry"_s, saveGeometry());
    prefs_.setValue(u"queue-header-v1"_s, queue_->horizontalHeader()->saveState());
    prefs_.setValue(u"output-dir"_s, outputDir_->text());
    prefs_.setValue(u"recursive"_s, recursive_->isChecked());
    prefs_.setValue(u"preserve-folders"_s, preserveFolders_->isChecked());
    prefs_.setValue(u"jobs"_s, files_->value());
    prefs_.setValue(u"cpu"_s, cpu_->value());
    prefs_.setValue(u"memory"_s, memory_->value());
    try {
        prefs_.setValue(u"encoder"_s, QJsonDocument(encoderOptions().values).toJson(QJsonDocument::Compact));
    } catch (const Error&) {
        // 保留上次有效的編碼偏好。
    }
    event->accept();
}

bool StudioWindow::acceptsFileDrag(const QDropEvent& event) const
{
    const auto* page = tabs_->currentWidget();
    return event.possibleActions().testFlag(Qt::CopyAction) && event.mimeData()->hasUrls() &&
        (page == playbackTab_ || (!working_ &&
            (page == batchTab_ || page == verifyTab_ || page == benchmarkTab_ || page == metadataTab_)));
}

void StudioWindow::dragEnterEvent(QDragEnterEvent* event)
{
    if (acceptsFileDrag(*event)) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
        dropZone_->setActive(tabs_->currentWidget() == batchTab_);
    } else {
        event->ignore();
    }
}

void StudioWindow::dragMoveEvent(QDragMoveEvent* event)
{
    if (acceptsFileDrag(*event)) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->ignore();
    }
}

void StudioWindow::dragLeaveEvent(QDragLeaveEvent* event)
{
    dropZone_->setActive(false);
    QMainWindow::dragLeaveEvent(event);
}

void StudioWindow::dropEvent(QDropEvent* event)
{
    handleFileDrop(*event, event->position().toPoint());
}

bool StudioWindow::eventFilter(QObject* watched, QEvent* event)
{
    // 文字欄位也能接受拖放。檔案交由所在分頁處理，保留一般文字拖放。
    switch (event->type()) {
    case QEvent::DragEnter:
    case QEvent::DragMove:
    case QEvent::Drop: {
        auto* drop = static_cast<QDropEvent*>(event);
        if (!drop->mimeData()->hasUrls()) {
            break;
        }
        if (event->type() == QEvent::DragEnter) {
            dragEnterEvent(static_cast<QDragEnterEvent*>(event));
        } else if (event->type() == QEvent::DragMove) {
            dragMoveEvent(static_cast<QDragMoveEvent*>(event));
        } else {
            const auto* widget = static_cast<QWidget*>(watched);
            handleFileDrop(*drop, widget->mapTo(this, drop->position().toPoint()));
        }
        return true;
    }
    case QEvent::DragLeave:
        dropZone_->setActive(false);
        break;
    default:
        break;
    }
    return QMainWindow::eventFilter(watched, event);
}

void StudioWindow::handleFileDrop(QDropEvent& event, const QPoint& position)
{
    dropZone_->setActive(false);
    event.ignore();
    if (!acceptsFileDrag(event)) {
        return;
    }
    QStringList paths;
    for (const auto& url : event.mimeData()->urls()) {
        if (!url.isLocalFile() || url.toLocalFile().isEmpty()) {
            notify(uiText(QT_TR_NOOP("Drop local files from File Explorer.")));
            return;
        }
        paths.append(url.toLocalFile());
    }
    if (paths.isEmpty()) {
        return;
    }
    runAction([&] {
        if (routeDroppedFiles(paths, position)) {
            event.setDropAction(Qt::CopyAction);
            event.accept();
        }
    });
}

bool StudioWindow::routeDroppedFiles(const QStringList& paths, const QPoint& position)
{
    const auto* page = tabs_->currentWidget();
    if (page == batchTab_) {
        addPaths(paths);
        return true;
    }
    if (page == metadataTab_) {
        return dropMetadataFiles_(paths);
    }
    if (page == playbackTab_) {
        const QFileInfo file(paths.first());
        const auto format = formatFromSuffix(file.suffix());
        if (paths.size() == 1 && ((format && (*format == Format::flac || isWaveFormat(*format))) || isTakSuffix(file.suffix()))) {
            return openPlayback_(paths.first());
        }
        notify(uiText(QT_TR_NOOP("Drop one FLAC, WAV, RF64, BW64 or TAK file to play.")));
        return false;
    }
    if (page == benchmarkTab_ && std::ranges::all_of(paths, [](const QString& path) {
            const QFileInfo file(path);
            return file.isFile() && file.suffix().compare(u"json", Qt::CaseInsensitive) == 0;
        })) {
        benchmarkMode_->setCurrentIndex(1);
        selectBenchmarkProfiles(paths);
        return true;
    }
    const auto audio = std::ranges::all_of(paths, [](const QString& path) {
        const QFileInfo file(path);
        return file.isFile() && (formatFromSuffix(file.suffix()) || isTakSuffix(file.suffix()));
    });
    if (page == verifyTab_ && audio && paths.size() <= 2) {
        auto* comparisonRow = verifyOther_->parentWidget();
        const bool overComparison = comparisonRow->rect().contains(comparisonRow->mapFrom(this, position));
        auto* field = paths.size() == 1 && overComparison ? verifyOther_ : verifyInput_;
        field->setText(QDir::toNativeSeparators(paths.first()));
        if (paths.size() == 2) {
            verifyOther_->setText(QDir::toNativeSeparators(paths.last()));
        }
        return true;
    }
    if (page == benchmarkTab_ && audio && paths.size() == 1) {
        benchmarkInput_->setText(QDir::toNativeSeparators(paths.first()));
        return true;
    }
    notify(page == verifyTab_
        ? uiText(QT_TR_NOOP("Drop one or two supported audio files to verify or compare."))
        : uiText(QT_TR_NOOP("Drop one supported audio file or a group of JSON encoder profiles.")));
    return false;
}
