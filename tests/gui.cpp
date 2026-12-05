#include "studio_window.hpp"
#include "studio_build.hpp"
#include "flac_edit.hpp"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDataStream>
#include <QDialog>
#include <QDir>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMenu>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScreen>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QStyleHints>
#include <QStyleOptionComboBox>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QUrl>

#include <cstdlib>
#include <iostream>

using namespace Qt::StringLiterals;
using studio::Language;

namespace {
void require(bool passed, const QString& why)
{
    if (!passed) {
        std::cerr << why.toStdString() << '\n';
        std::exit(EXIT_FAILURE);
    }
}

QString translated(const char* source)
{
    return QCoreApplication::translate("StudioWindow", source);
}

template<class Widget>
Widget* named(QWidget& window, const QString& name, QString (QWidget::*property)() const)
{
    for (auto* widget : window.findChildren<Widget*>()) {
        if ((widget->*property)() == name) {
            return widget;
        }
    }
    require(false, u"Cannot find widget: %1"_s.arg(name));
    return nullptr;
}

void until(const std::function<bool()>& condition, const QString& failure)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < 15000) {
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
    require(condition(), failure);
}

QComboBox* languages(QWidget& window)
{
    return named<QComboBox>(window, translated("Language"), &QWidget::accessibleName);
}

QPushButton* button(QWidget& window, const char* caption)
{
    for (auto* result : window.findChildren<QPushButton*>()) {
        if (result->text() == translated(caption)) {
            return result;
        }
    }
    require(false, u"Cannot find button: "_s + translated(caption));
    return nullptr;
}

QString notice(const QString& file)
{
    QFile input(u":/licenses/"_s + file);
    require(input.open(QIODevice::ReadOnly), u"License resource missing: "_s + file);
    const auto legal = QString::fromUtf8(input.readAll()).replace(u"\r\n"_s, u"\n"_s).trimmed();
    require(!legal.isEmpty(), u"Empty license resource: "_s + file);
    return legal;
}

void checkLayout(QWidget& page)
{
    for (const auto* child : page.findChildren<QPushButton*>()) {
        if (child->isVisibleTo(&page)) {
            require(child->width() >= child->minimumSizeHint().width(),
                u"Button %1 too narrow (%2 vs %3)"_s.arg(child->text()).arg(child->width())
                                                   .arg(child->minimumSizeHint().width()));
        }
    }
    for (const auto* label : page.findChildren<QLabel*>()) {
        if (label->isVisibleTo(&page) && label->wordWrap() && !label->text().isEmpty()) {
            require(label->height() >= label->heightForWidth(label->width()),
                u"Wrapped label clipped: %1"_s.arg(label->text()));
        }
    }
    for (const auto* combo : page.findChildren<QComboBox*>()) {
        if (!combo->isVisibleTo(&page) || combo->isEditable()) {
            continue;
        }
        QStyleOptionComboBox option;
        option.initFrom(combo);
        option.currentText = combo->currentText();
        const auto textRect = combo->style()->subControlRect(QStyle::CC_ComboBox, &option,
                                                           QStyle::SC_ComboBoxEditField, combo);
        require(textRect.width() >= combo->fontMetrics().horizontalAdvance(option.currentText),
            u"Combo box text clipped: "_s + option.currentText);
    }
}

void checkDialogs(StudioWindow& window, Language lang)
{
    const auto menus = window.menuBar()->actions();
    require(menus.size() == 3 && menus.front()->menu()->title() == translated("&File"), u"File menu was not retranslated"_s);
    auto* settings = menus[1]->menu();
    require(settings && settings->title() == translated("&Settings"), u"Settings menu title"_s);
    settings->actions().front()->trigger();
    auto* preferences = qobject_cast<QDialog*>(QApplication::activeModalWidget());
    require(preferences && preferences->windowTitle() == translated("Preferences"), u"Open preferences dialog"_s);
    checkLayout(*preferences);
    preferences->reject();
    auto* menu = menus.last()->menu();
    require(menu->title() == translated("&Help"), u"Help menu was not retranslated"_s);
    QTimer::singleShot(0, &window, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        require(dialog && dialog->windowTitle() == translated("About FLAC Studio"), u"About title"_s);
        QString visible;
        for (const auto* label : dialog->findChildren<QLabel*>()) {
            visible += label->text();
        }
        require(!visible.contains(QStringLiteral(STUDIO_GIT_COMMIT)) &&
                visible.count(u"FLAC Studio") == 1 &&
                !dialog->findChild<QPlainTextEdit*>(), u"About visible build details"_s);
        require(visible.contains(u"Qt "_s + QString::fromLatin1(qVersion())) &&
                visible.contains(u"libFLAC "_s + studio::codecVersion()) &&
                visible.contains(u"Windows x64"_s) &&
                button(*dialog, "Copy version information")->isEnabled(), u"About build details"_s);
        require(!dialog->findChild<QLabel*>()->pixmap().isNull(), u"About icon"_s);
        checkLayout(*dialog);
        dialog->reject();
    });
    menu->actions().front()->trigger();

    QTimer::singleShot(0, &window, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        require(dialog && dialog->windowTitle() == translated("License information"), u"Licenses title"_s);
        auto* list = dialog->findChild<QListWidget*>();
        auto* details = dialog->findChild<QPlainTextEdit*>();
        const auto catalog = QJsonDocument::fromJson(notice(u"catalog.json"_s).toUtf8()).array();
        require(list && details && list->count() == catalog.size() && list->count() >= 40,
            u"Offline license inventory"_s);
        require(details->isReadOnly() && button(*dialog, "Copy full license text")->isEnabled(),
            u"Offline license actions"_s);
        for (int row = 0; row < list->count(); ++row) {
            list->setCurrentRow(row);
            const auto component = catalog.at(row).toObject();
            const auto current = details->toPlainText();
            require(current.startsWith(component.value(u"name").toString()) &&
                    current.contains(component.value(u"copyright").toString()),
                u"License metadata differs from the catalog"_s);
            for (const auto& file : component.value(u"files").toArray()) {
                require(current.contains(notice(file.toString())), u"Incomplete license: "_s + file.toString());
            }
        }
        checkLayout(*dialog);
        dialog->reject();
    });
    menu->actions().last()->trigger();

    QTimer::singleShot(0, &window, [&] {
        auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
        require(dialog && dialog->windowTitle() == translated("Select audio files"),
            u"Localized Qt file dialog title"_s);
        const auto cancel = QCoreApplication::translate("QPlatformTheme", "Cancel");
        require(lang == Language::english ? cancel == u"Cancel" : cancel != u"Cancel",
            u"Qt standard translation missing"_s);
        dialog->reject();
    });
    button(window, "Add files…")->click();
}

void createWave(const QString& path, quint32 frames = 48000, quint32 rate = 48000)
{
    QFile wave(path);
    require(wave.open(QIODevice::WriteOnly), u"Create PCM fixture"_s);
    QDataStream stream(&wave);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + frames * 2);
    stream.writeRawData("WAVEfmt ", 8);
    stream << quint32(16) << quint16(1) << quint16(1) << rate << rate * 2
           << quint16(2) << quint16(16);
    stream.writeRawData("data", 4);
    stream << quint32(frames * 2);
    for (quint32 i = 0; i < frames; ++i) {
        stream << qint16(int(i % 1000) - 500);
    }
    require(stream.status() == QDataStream::Ok, u"Write PCM fixture"_s);
}

void checkAudioPickers(StudioWindow& window, QSettings& prefs, const QString& folder)
{
    const auto sourceFolder = QDir(folder).filePath(u"音樂 日本語"_s);
    const auto filesFolder = QDir(folder).filePath(u"其他音樂"_s);
    require(QDir().mkpath(sourceFolder) && QDir().mkpath(filesFolder), u"Create audio picker directories"_s);
    const auto singleAudio = QDir(sourceFolder).filePath(u"選取測試.wav"_s);
    createWave(singleAudio, 1000);
    createWave(QDir(filesFolder).filePath(u"測試 一.wav"_s), 1000);
    createWave(QDir(filesFolder).filePath(u"測試 二.wav"_s), 1000);

    const auto open = [&](QPushButton* trigger, QFileDialog::FileMode mode, const QString& expected,
                          const std::function<void(QFileDialog&)>& select = {}) {
        QTimer::singleShot(0, &window, [&] {
            auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            require(dialog && dialog->fileMode() == mode && dialog->directory().absolutePath() == QDir(expected).absolutePath(),
                u"Unexpected audio picker mode or location"_s);
            if (select) {
                select(*dialog);
                static_cast<QDialog*>(dialog)->accept();
            } else {
                dialog->reject();
            }
        });
        trigger->click();
    };

    const auto music = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
    const auto first = !music.isEmpty() && QDir(music).exists() ? music : QDir::homePath();
    auto* addFolder = button(window, "Add folder…");
    prefs.setValue(u"source-folder"_s, QDir(folder).filePath(u"missing"_s));
    open(addFolder, QFileDialog::Directory, first, [&](QFileDialog& dialog) {
        dialog.setDirectory(folder);
        dialog.selectFile(sourceFolder);
    });
    auto* clear = button(window, "Clear queue");
    until([&] { return clear->isEnabled(); }, u"Selected folder did not populate the queue"_s);
    clear->click();

    open(button(window, "Add files…"), QFileDialog::ExistingFiles, sourceFolder, [&](QFileDialog& dialog) {
        require(dialog.selectedNameFilter() == translated("Audio files (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc *.tak)"),
            u"Batch audio filter missing"_s);
        dialog.setDirectory(filesFolder);
        auto* filenames = dialog.findChild<QLineEdit*>(u"fileNameEdit"_s);
        require(filenames != nullptr, u"Find multi-file name input"_s);
        filenames->setText(u"\"測試 一.wav\" \"測試 二.wav\""_s);
    });
    auto* queue = named<QTableWidget>(window, translated("Conversion queue"), &QWidget::accessibleName);
    until([&] { return clear->isEnabled() && queue->rowCount() == 2; }, u"Both selected files must enter the queue"_s);
    open(addFolder, QFileDialog::Directory, filesFolder);
    open(button(window, "Add files…"), QFileDialog::ExistingFiles, filesFolder);
    require(prefs.value(u"source-folder"_s).toString() == filesFolder && queue->rowCount() == 2,
        u"Cancel changed the remembered source folder or queue"_s);
    clear->click();

    auto* output = named<QLineEdit>(window, translated("Output folder"), &QWidget::accessibleName);
    output->setText(QDir::toNativeSeparators(folder));
    open(button(window, "Choose folder…"), QFileDialog::Directory, folder);
    require(output->text() == QDir::toNativeSeparators(folder), u"Cancel changed the output folder"_s);
    output->clear();

    auto* tabs = window.findChild<QTabWidget*>();
    const auto currentTab = tabs->currentIndex();
    auto* input = named<QLineEdit>(window, translated("Choose audio to verify"), &QWidget::accessibleName);
    for (int i = 0; i < tabs->count(); ++i) {
        if (tabs->widget(i)->isAncestorOf(input)) {
            tabs->setCurrentIndex(i);
            break;
        }
    }
    auto* browse = input->parentWidget()->findChild<QPushButton*>();
    input->setText(QDir::toNativeSeparators(singleAudio));
    open(browse, QFileDialog::ExistingFile, sourceFolder);
    require(input->text() == QDir::toNativeSeparators(singleAudio), u"Cancel changed the audio input"_s);
    input->clear();
    open(browse, QFileDialog::ExistingFile, first, [&](QFileDialog& dialog) {
        dialog.setDirectory(sourceFolder);
        dialog.selectFile(singleAudio);
    });
    input->clear();
    open(browse, QFileDialog::ExistingFile, sourceFolder);
    auto* compare = named<QLineEdit>(window, translated("Choose audio to compare"), &QWidget::accessibleName);
    open(compare->parentWidget()->findChild<QPushButton*>(), QFileDialog::ExistingFile, first);
    tabs->setCurrentIndex(currentTab);
}

bool dropFiles(QWidget& target, const QStringList& paths)
{
    QMimeData files;
    QList<QUrl> urls;
    for (const auto& path : paths) {
        urls.append(QUrl::fromLocalFile(path));
    }
    files.setUrls(urls);
    const auto position = QPointF(target.rect().center());
    QDragEnterEvent enter(position, Qt::CopyAction | Qt::MoveAction, &files, Qt::LeftButton, Qt::ShiftModifier);
    QCoreApplication::sendEvent(&target, &enter);
    if (!enter.isAccepted()) {
        return false;
    }
    QDragMoveEvent move(position, Qt::CopyAction | Qt::MoveAction, &files, Qt::LeftButton, Qt::ShiftModifier);
    QCoreApplication::sendEvent(&target, &move);
    require(move.isAccepted() && move.dropAction() == Qt::CopyAction, u"File drag move must remain a copy"_s);
    QDropEvent drop(position, Qt::CopyAction | Qt::MoveAction, &files, Qt::LeftButton, Qt::ShiftModifier);
    QCoreApplication::sendEvent(&target, &drop);
    return drop.isAccepted() && drop.dropAction() == Qt::CopyAction;
}

void checkPlaybackGui(StudioWindow& window, const QString& folder, const QStringList& large = {})
{
    auto* tabs = window.findChild<QTabWidget*>();
    tabs->setCurrentIndex(6);
    auto& page = *tabs->currentWidget();
    auto* devices = named<QComboBox>(page, translated("Audio output device"), &QWidget::accessibleName);
    auto* position = named<QSlider>(page, translated("Playback position"), &QWidget::accessibleName);
    auto* gain = named<QSlider>(page, translated("Volume"), &QWidget::accessibleName);
    auto* status = named<QLabel>(page, translated("Playback status"), &QWidget::accessibleName);
    auto* mute = page.findChild<QCheckBox*>();
    require(mute, u"Find player mute control"_s);
    mute->setChecked(true);
    gain->setValue(25);
    auto* play = button(page, "Play");
    auto* pause = button(page, "Pause");
    auto* stop = button(page, "Stop playback");
    until([devices] { return devices->count() > 0; }, u"Enumerate audio devices"_s);

    const auto load = [&](const QString& audio) {
        require(dropFiles(window, {audio}) && tabs->currentWidget() == &page, u"Drop one supported audio file onto playback"_s);
        until([=] { return play->isEnabled() && position->isEnabled(); }, u"Load seekable audio for playback"_s);
    };
    if (!large.isEmpty()) {
        for (const auto& path : large) {
            load(path);
            for (const int tick : {300000, 840000, 520000, 990000}) {
                position->setValue(tick);
                play->click();
                until([=] { return pause->isEnabled() && position->value() >= tick - 2; },
                    u"Large file must play from the requested position"_s);
                pause->click();
                until([=] { return !pause->isEnabled() && stop->isEnabled(); }, u"Pause large audio"_s);
                stop->click();
                until([=] { return position->value() == 0; }, u"Stop large audio"_s);
            }
            std::cout << QFileInfo(path).fileName().toStdString() << " four playback seeks passed\n";
        }
        return;
    }
    const auto wav = QDir(folder).filePath(u"playback-test.wav"_s);
    createWave(wav, 192000);
    const auto untagged = QDir(folder).filePath(u"playback-test.flac"_s);
    static_cast<void>(studio::convert(wav, untagged));
    const auto picture = QDir(folder).filePath(u"playback-cover.png"_s);
    QImage artwork(20, 20, QImage::Format_RGB32);
    artwork.fill(Qt::darkCyan);
    require(artwork.save(picture), u"Create playback cover fixture"_s);
    studio::FlacEdit changes;
    changes.tags.append({studio::TagAction::set, u"TITLE"_s, {u"播放標籤測試"_s}});
    changes.covers.append({std::nullopt, studio::importFlacCover(picture, 3, {})});
    const auto flac = QDir(folder).filePath(u"playback-tagged.flac"_s);
    static_cast<void>(studio::writeFlacEdit(untagged, flac, changes));
    require(!dropFiles(window, {wav, flac}), u"Reject ambiguous multiple playback files"_s);
    load(flac);
    const auto labels = page.findChildren<QLabel*>();
    require(std::ranges::any_of(labels, [](QLabel* label) { return label->text() == u"播放標籤測試"; }) &&
            std::ranges::any_of(labels, [](QLabel* label) { return !label->pixmap().isNull(); }),
        u"Display FLAC tag and embedded cover on the playback page"_s);
    QTimer::singleShot(0, &window, [&] {
        auto* picker = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
        require(picker && picker->directory().absolutePath() == QDir(folder).absolutePath(),
            u"Playback picker remembers successful drop directory"_s);
        picker->reject();
    });
    button(page, "Open audio…")->click();
    const auto playbackText = [](const char* text) { return QCoreApplication::translate("PlaybackOutput", text); };
    play->click();
    if (devices->count() == 1) {
        until([&] { return status->text() == playbackText("No audio output device is available."); },
            u"Headless device absence must report a recoverable error"_s);
        std::cout << "No output endpoint. Live playback transport checks skipped.\n";
        return;
    }
    until([=] { return pause->isEnabled() && position->value() > 1000; }, u"Start live WASAPI playback"_s);
    pause->click();
    until([=] { return !pause->isEnabled() && play->isEnabled(); }, u"Pause live WASAPI playback"_s);
    const int pausedPosition = position->value();
    QElapsedTimer hold;
    hold.start();
    while (hold.elapsed() < 120) {
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
    require(position->value() == pausedPosition, u"Paused audio must not advance the slider"_s);
    for (const int tick : {750000, 250000, 880000}) {
        position->setValue(tick);
        until([=] { return std::abs(position->value() - tick) < 10; }, u"Seek while paused"_s);
    }
    button(page, "Resume playback")->click();
    until([=] { return pause->isEnabled() && position->value() > 883000; }, u"Resume at the selected frame"_s);
    devices->setCurrentIndex(devices->count() > 2 ? 2 : 1);
    until([&] { return status->text() == playbackText("Playback finished."); },
        u"Switch to a listed output endpoint and finish playback"_s);
    require(position->value() == position->maximum(), u"Playback must finish at the full duration"_s);
    stop->click();
    until([=] { return position->value() == 0; }, u"Stop after EOF resets playback"_s);
    devices->setCurrentIndex(0);
    const auto bw64 = QDir(folder).filePath(u"playback-test.bw64"_s);
    static_cast<void>(studio::convert(flac, bw64));
    for (const auto& path : {wav, bw64}) {
        load(path);
        play->click();
        until([=] { return pause->isEnabled() && position->value() > 1000; },
            u"Start live WASAPI playback of RIFF or BW64 PCM"_s);
        stop->click();
        until([=] { return play->isEnabled() && position->value() == 0; }, u"Stop live PCM playback"_s);
    }
    const auto unsupported = QDir(folder).filePath(u"output-format-unsupported.wav"_s);
    createWave(unsupported, 64, 1048575);
    load(unsupported);
    play->click();
    until([&] { return status->text() == playbackText("The selected audio device does not support this PCM format."); },
        u"Unsupported device PCM format must report an error"_s);
    std::cout << "Live WASAPI transport, device selection and format rejection passed.\n";
}

void checkPageDrops(StudioWindow& window, const QString& wave, const QString& flac)
{
    auto* tabs = window.findChild<QTabWidget*>();
    const auto original = tabs->currentIndex();
    auto* queue = named<QTableWidget>(window, translated("Conversion queue"), &QWidget::accessibleName);
    const auto rows = queue->rowCount();
    auto* input = named<QLineEdit>(window, translated("Choose audio to verify"), &QWidget::accessibleName);
    auto* comparison = named<QLineEdit>(window, translated("Choose audio to compare"), &QWidget::accessibleName);
    tabs->setCurrentIndex(2);
    require(dropFiles(*comparison, {wave}) && comparison->text() == QDir::toNativeSeparators(wave),
        u"Drop directly on the comparison field"_s);
    require(dropFiles(window, {wave, flac}) && input->text() == QDir::toNativeSeparators(wave) &&
            comparison->text() == QDir::toNativeSeparators(flac), u"Drop two audio inputs for verification"_s);
    require(!dropFiles(window, {wave, flac, wave}) && input->text() == QDir::toNativeSeparators(wave),
        u"Reject ambiguous verification drops without changing inputs"_s);
    tabs->setCurrentIndex(3);
    auto* benchmark = named<QLineEdit>(window, translated("Benchmark source"), &QWidget::accessibleName);
    require(dropFiles(*benchmark, {flac}) && benchmark->text() == QDir::toNativeSeparators(flac),
        u"Drop one audio input for benchmarking"_s);
    const auto profile = QFileInfo(wave).absolutePath() + u"/benchmark-test.json"_s;
    studio::saveProfile(profile, studio::parseOptions({}));
    auto* mode = named<QComboBox>(window, translated("Comparison mode"), &QWidget::accessibleName);
    require(dropFiles(window, {profile}) && mode->currentIndex() == 1 &&
            !dropFiles(window, {flac, profile}), u"Route benchmark profiles and reject mixed drops"_s);
    tabs->setCurrentIndex(4);
    require(!dropFiles(window, {wave}) && tabs->currentIndex() == 4 && queue->rowCount() == rows,
        u"Unsupported page must not redirect files to conversion"_s);
    tabs->setCurrentIndex(original);
}

void checkActiveWork(StudioWindow& window, const QString& folder, const QString& screenshots = {})
{
    const auto capture = [&](const QString& state) {
        if (!screenshots.isEmpty()) {
            QCoreApplication::processEvents();
            require(window.grab().save(screenshots + u"-"_s + state + u".png"_s), u"Save GUI screenshot"_s);
        }
    };
    capture(u"empty"_s);
    const auto input = folder + u"/測試 日本語 %1.wav"_s;
    const auto output = folder + u"/測試 日本語 %1.flac"_s;
    const auto discard = folder + u"/ZZ-remove.wav"_s;
    createWave(input, screenshots.isEmpty() ? 48000U : 16000000U);
    createWave(discard);
    named<QLineEdit>(window, translated("Output folder"), &QWidget::accessibleName)->setText(QDir::toNativeSeparators(folder));
    auto* compression = named<QSpinBox>(window, translated("Official compression level"), &QWidget::accessibleName);
    compression->setValue(8);

    QMimeData files;
    files.setUrls({QUrl::fromLocalFile(input), QUrl::fromLocalFile(discard)});
    QDragEnterEvent moveOnly(QPointF(100, 100), Qt::MoveAction, &files, Qt::LeftButton, Qt::ShiftModifier);
    QCoreApplication::sendEvent(&window, &moveOnly);
    require(!moveOnly.isAccepted() && QFile::exists(input), u"Move-only audio drag must be rejected"_s);
    QDragEnterEvent enter(QPointF(100, 100), Qt::CopyAction | Qt::MoveAction, &files, Qt::LeftButton, Qt::ShiftModifier);
    QCoreApplication::sendEvent(&window, &enter);
    require(enter.isAccepted() && enter.dropAction() == Qt::CopyAction, u"Audio drag accepted as copy"_s);
    QDropEvent drop(QPointF(100, 100), Qt::CopyAction | Qt::MoveAction, &files, Qt::LeftButton, Qt::ShiftModifier);
    QCoreApplication::sendEvent(&window, &drop);
    require(drop.isAccepted() && drop.dropAction() == Qt::CopyAction, u"Audio drop accepted as copy"_s);
    auto* start = button(window, "Start conversion");
    until([start] { return start->isEnabled(); }, u"Load queue via drop"_s);
    auto* queue = named<QTableWidget>(window, translated("Conversion queue"), &QWidget::accessibleName);
    require(queue->rowCount() == 2 && queue->item(0, 0)->toolTip() == QDir::toNativeSeparators(discard),
        u"Queue source sorting"_s);
    queue->selectRow(0);
    button(window, "Remove selected")->click();
    require(queue->rowCount() == 1 && queue->item(0, 0)->toolTip() == QDir::toNativeSeparators(input),
        u"Sorted removal or input path changed"_s);
    require(queue->item(0, 3)->text() == u"WAV" &&
            queue->item(0, 4)->data(Qt::UserRole).toUInt() == 48000,
            u"Background audio information"_s);
    queue->setColumnHidden(5, false);
    queue->setColumnWidth(5, 130);
    QCoreApplication::processEvents();
    capture(u"queued"_s);
    auto* language = languages(window);
    auto* stop = button(window, "Cancel current operation");
    if (screenshots.isEmpty()) {
        QFile existing(output);
        require(existing.open(QIODevice::WriteOnly) && existing.write("existing") == 8,
                u"Create conflicting fixture"_s);
        existing.close();
        start->click();
        until([stop] { return stop->isHidden(); }, u"Finish conflicting batch"_s);
        auto* retry = button(window, "Retry failed or canceled");
        require(retry->isEnabled() && queue->item(0, 1)->text() == translated("Failed"),
                u"Expected failed attempt with existing output"_s);
        auto* outputFolder = named<QLineEdit>(window, translated("Output folder"), &QWidget::accessibleName);
        outputFolder->setText(QDir::toNativeSeparators(input));
        retry->click();
        until([stop] { return stop->isHidden(); }, u"Finish invalid retry planning"_s);
        require(retry->isEnabled() && queue->item(0, 1)->text() == translated("Failed") &&
                existing.open(QIODevice::ReadOnly) && existing.readAll() == "existing",
                u"Planning failure changed the retry result or existing output"_s);
        existing.close();
        require(existing.remove(), u"Remove isolated conflict fixture"_s);
        outputFolder->setText(QDir::toNativeSeparators(folder));
    }
    start->click();
    require(language->isEnabled() && !stop->isHidden(), u"Language must remain enabled during conversion"_s);
    if (!screenshots.isEmpty()) {
        auto* progress = named<QProgressBar>(window, translated("File progress"), &QWidget::accessibleName);
        until([progress] { return progress->value() > 0 && progress->value() < 100; },
              u"Capture actual conversion"_s);
        capture(u"converting"_s);
    }
    language->setCurrentIndex(int(Language::japanese));
    require(!stop->isHidden() && !start->isEnabled(), u"Switch disturbed active conversion"_s);
    until([stop] { return stop->isHidden(); }, u"Complete conversion after switching"_s);
    require(QFile::exists(output) && queue->item(0, 1)->text() == translated("Verified"),
        u"Conversion result was lost"_s);
    require(!QFile::exists(folder + u"/ZZ-remove.flac"_s) &&
            queue->item(0, 9)->data(Qt::UserRole).toLongLong() == QFileInfo(output).size(),
        u"Sorted removal left an incorrect job mapping or size"_s);

    auto* verification = named<QLineEdit>(window, translated("Choose audio to verify"), &QWidget::accessibleName);
    verification->setText(QDir::toNativeSeparators(output));
    named<QLineEdit>(window, translated("Choose audio to compare"), &QWidget::accessibleName)
        ->setText(QDir::toNativeSeparators(input));
    button(window, "Start verification")->click();
    require(language->isEnabled() && !stop->isHidden(), u"Language must remain enabled during verification"_s);
    language->setCurrentIndex(int(Language::chinese));
    until([stop] { return stop->isHidden(); }, u"Complete verification after switching"_s);
    language->setCurrentIndex(int(Language::english));
    auto* result = named<QPlainTextEdit>(window, translated("Audio properties, metadata, and verification results"),
                                       &QWidget::accessibleName);
    require(result->toPlainText().contains(translated("\nSample-by-sample comparison passed\n")) &&
            result->toPlainText().contains(u"PCM SHA-256"_s), u"Verification did not survive refresh"_s);
    require(queue->rowCount() == 1 && queue->item(0, 1)->text() == translated("Verified") &&
            compression->value() == 8 && verification->text() == QDir::toNativeSeparators(output),
        u"Live translation reset the queue, encoder options or user text"_s);
    if (screenshots.isEmpty() && qEnvironmentVariable("QT_SCALE_FACTOR") == u"1") {
        auto* formats = named<QComboBox>(window, translated("Output format"), &QWidget::accessibleName);
        for (const auto type : {studio::Format::wav, studio::Format::wavAuto, studio::Format::rf64, studio::Format::bw64}) {
            const auto index = formats->findData(int(type));
            require(index >= 0 && formats->itemText(index) == studio::formatName(type), u"Missing WAV output mode"_s);
        }
        formats->setCurrentIndex(formats->findData(int(studio::Format::bw64)));
        button(window, "Clear queue")->click();
        QMimeData flacFile;
        flacFile.setUrls({QUrl::fromLocalFile(output)});
        QDragEnterEvent flacEnter(QPointF(100, 100), Qt::CopyAction, &flacFile, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&window, &flacEnter);
        QDropEvent flacDrop(QPointF(100, 100), Qt::CopyAction, &flacFile, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&window, &flacDrop);
        until([start] { return start->isEnabled(); }, u"Load FLAC source for BW64"_s);
        start->click();
        until([stop] { return stop->isHidden(); }, u"Complete BW64 conversion"_s);
        const auto bw64 = input.chopped(4) + u".bw64"_s;
        require(QFile::exists(bw64) && queue->item(0, 1)->text() == translated("Verified") &&
                studio::compare(input, bw64).info.format == studio::Format::bw64,
            u"GUI did not save verified BW64 PCM"_s);
        formats->setCurrentIndex(formats->findData(int(studio::Format::flac)));
        checkPageDrops(window, input, output);

        auto* tabs = window.findChild<QTabWidget*>();
        for (int index = 0; index < tabs->count(); ++index) {
            if (tabs->tabText(index) == translated("Audio tags")) {
                tabs->setCurrentIndex(index);
                break;
            }
        }
        require(tabs->tabText(tabs->currentIndex()) == translated("Audio tags"), u"Missing FLAC editor tab"_s);
        const auto chooseFile = [&](const char* action, const QString& path, const QString& expectedDirectory = QString{}) {
            QTimer::singleShot(0, [&] {
                auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
                require(dialog, u"Find FLAC editor file dialog"_s);
                require(expectedDirectory.isEmpty() || dialog->directory().absolutePath() == QDir(expectedDirectory).absolutePath(),
                    u"Wrong FLAC editor dialog directory: "_s + dialog->directory().absolutePath());
                if (path.isEmpty()) {
                    dialog->reject();
                    return;
                }
                dialog->setDirectory(QFileInfo(path).absolutePath());
                dialog->selectFile(QFileInfo(path).fileName());
                static_cast<QDialog*>(dialog)->accept();
            });
            button(window, action)->click();
            until([stop] { return stop->isHidden(); }, u"Finish FLAC editor work"_s);
        };
        const QDir root(folder);
        require(root.mkpath(u"flac-input"_s) && root.mkpath(u"cover-input"_s) &&
                root.mkpath(u"flac-output"_s) && root.mkpath(u"batch-output"_s), u"Separate dialog directories"_s);
        const auto fixture = root.filePath(u"flac-input/標籤.flac"_s);
        studio::FlacEdit initial;
        for (int index = 0; index < 40; ++index) {
            initial.tags.append({studio::TagAction::append, u"FIELD_%1"_s.arg(index), {u"value"_s}});
            if (index == 20) {
                initial.tags.append({studio::TagAction::append, u"ARTIST"_s, {u"保留"_s}});
                initial.tags.append({studio::TagAction::append, u"TRACKNUMBER"_s, {u"01"_s}});
                initial.tags.append({studio::TagAction::append, u"artist"_s, {u"Old value"_s}});
                initial.tags.append({studio::TagAction::append, u"REPLAYGAIN_REFERENCE_LOUDNESS"_s, {u"89.0 dB"_s}});
                initial.tags.append({studio::TagAction::append, u"COMMENT"_s, {u"Remove me"_s}});
            }
        }
        static_cast<void>(studio::writeFlacEdit(output, fixture, initial));
        chooseFile("Open audio tags…", fixture);
        const auto invalid = root.filePath(u"not-really.flac"_s);
        require(QFile::copy(input, invalid), u"Create a file with an invalid FLAC signature"_s);
        chooseFile("Open audio tags…", invalid, QFileInfo(fixture).absolutePath());
        chooseFile("Open audio tags…", {}, QFileInfo(fixture).absolutePath());
        auto* tags = named<QTableWidget>(window, translated("Audio tags"), &QWidget::accessibleName);
        require(tags->rowCount() == 45 && tags->columnWidth(0) >=
                tags->fontMetrics().horizontalAdvance(u"REPLAYGAIN_REFERENCE_LOUDNESS"_s) + 16 &&
                tags->horizontalHeader()->sectionResizeMode(0) == QHeaderView::Interactive &&
                tags->horizontalHeader()->stretchLastSection(), u"Tag name width and stretch configuration"_s);
        tags->setColumnWidth(0, tags->columnWidth(0) + 12);
        const auto nameWidth = tags->columnWidth(0);
        auto* tagValue = named<QPlainTextEdit>(window, translated("Tag value"), &QWidget::accessibleName);
        auto* tagKey = named<QComboBox>(window, translated("Tag name"), &QWidget::accessibleName);
        const auto findRow = [&](QStringView name) {
            for (int row = 0; row < tags->rowCount(); ++row) {
                if (tags->item(row, 0)->text() == name) {
                    return row;
                }
            }
            require(false, u"Missing tag "_s + name.toString());
            return -1;
        };
        const auto artist = findRow(u"ARTIST");
        const auto selected = findRow(u"artist");
        tags->selectRow(selected);
        tags->scrollToItem(tags->item(selected, 0), QAbstractItemView::PositionAtCenter);
        const auto scroll = tags->verticalScrollBar()->value();
        require(scroll > 0, u"Tag edit test needs a scrolled table"_s);
        auto* selectedCell = tags->item(selected, 1);
        const auto revision = u"新值 <tag> & "_s + QString(380, u'x');
        tagValue->setPlainText(revision);
        button(window, "Replace selected value")->click();
        require(tags->currentRow() == selected && tags->item(selected, 1) == selectedCell &&
                selectedCell->text() == revision && selectedCell->toolTip().contains(revision.toHtmlEscaped()) &&
                tags->item(artist, 1)->text() == u"保留" && tags->verticalScrollBar()->value() == scroll &&
                tags->columnWidth(0) == nameWidth, u"Replacing one value keeps row, selection, scroll, width and other values"_s);

        const auto track = findRow(u"TRACKNUMBER");
        tags->selectRow(track);
        tagValue->clear();
        button(window, "Set tag")->click();
        require(tags->currentRow() == track && tags->item(track, 0)->text() == u"TRACKNUMBER" &&
                tags->item(track, 1)->text().isEmpty(), u"Setting an empty value retains the tag in place"_s);
        tags->selectRow(findRow(u"COMMENT"));
        button(window, "Remove tag")->click();
        require(tags->rowCount() == 44 && tags->findItems(u"COMMENT"_s, Qt::MatchExactly).isEmpty(),
            u"Removing a tag deletes the row"_s);
        const auto title = u"臺灣 · 日本語 · Café"_s;
        tagKey->setEditText(u"TITLE"_s);
        tagValue->setPlainText(title);
        button(window, "Set tag")->click();
        require(tags->item(tags->rowCount() - 1, 0)->text() == u"TITLE", u"Only a new tag is appended"_s);

        auto* editor = tabs->currentWidget()->findChild<QTabWidget*>();
        editor->setCurrentIndex(1);
        QCoreApplication::processEvents();
        const auto cover = root.filePath(u"cover-input/編輯封面.png"_s);
        const auto jpeg = root.filePath(u"cover-input/第二張.jpeg"_s);
        QImage image(8, 6, QImage::Format_RGB32);
        image.fill(Qt::blue);
        require(image.save(cover) && image.save(jpeg), u"Create editor cover fixtures"_s);
        auto* covers = named<QTableWidget>(window, translated("Covers"), &QWidget::accessibleName);
        require(!dropFiles(window, {cover, jpeg}) && covers->rowCount() == 0 &&
                dropFiles(window, {cover}) && dropFiles(window, {jpeg}) && covers->rowCount() == 2,
            u"Add one PNG or JPEG per drop and reject extra files explicitly"_s);
        chooseFile("Add cover…", {}, QFileInfo(cover).absolutePath());

        QTimer::singleShot(0, [&] {
            auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            require(dialog && dialog->defaultButton() == dialog->button(QMessageBox::Cancel),
                u"Dirty FLAC drop must prompt with Cancel as the default"_s);
            dialog->button(QMessageBox::Cancel)->click();
        });
        require(!dropFiles(window, {fixture, output}) && tags->rowCount() == 45 && covers->rowCount() == 2,
            u"Declining to switch keeps unsaved tags and covers"_s);
        editor->setCurrentIndex(0);
        const auto copy = root.filePath(u"flac-output/已編輯.flac"_s);
        chooseFile("Save edited copy…", copy);
        require(QFile::exists(copy), u"Save edited FLAC copy"_s);
        const auto metadata = studio::readFlacMetadata(copy);
        require(metadata.comments.size() == 45 && metadata.comments[artist] == u"ARTIST=保留" && metadata.comments[track] == u"TRACKNUMBER=" &&
                metadata.comments[selected] == u"artist="_s + revision && metadata.comments.last() == u"TITLE="_s + title &&
                !metadata.comments.contains(u"COMMENT=Remove me"_s) && metadata.covers.size() == 2 &&
                metadata.covers.first().width == 8 && metadata.covers.first().height == 6 &&
                metadata.covers.last().mime == "image/jpeg" && !studio::previewFlacCover(metadata.covers.first()).isNull(),
            u"Verify GUI tag and cover round trip"_s);
        require(studio::compare(fixture, copy).info.format == studio::Format::flac &&
                studio::readFlacMetadata(fixture).comments[selected] == u"artist=Old value",
            u"GUI FLAC edit preserved PCM and the original tag"_s);
        require(dropFiles(window, {fixture}) && tabs->currentWidget()->isAncestorOf(tags),
            u"Drop one FLAC on the tag page"_s);
        until([stop] { return stop->isHidden(); }, u"Load dropped FLAC tags"_s);
        require(tags->item(selected, 1)->text() == u"Old value", u"Dropped FLAC tags were loaded"_s);
        tags->selectRow(selected);
        tagValue->setPlainText(u"Discard on switch"_s);
        button(window, "Replace selected value")->click();
        chooseFile("Save edited copy…", {}, QFileInfo(copy).absolutePath());
        QTimer::singleShot(0, [&] {
            auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            require(dialog, u"Prompt before switching from one dirty FLAC to batch mode"_s);
            dialog->button(QMessageBox::Yes)->click();
        });
        require(dropFiles(window, {fixture, output}), u"Drop multiple FLAC files to enter batch tag mode"_s);
        until([stop] { return stop->isHidden(); }, u"Load batch tag sources"_s);
        require(tags->rowCount() == 0 && !editor->isTabEnabled(1), u"Multiple FLACs entered batch mode"_s);
        tagKey->setEditText(u"GENRE"_s);
        tagValue->setPlainText(u"Batch test"_s);
        button(window, "Set tag")->click();
        const auto batchDirectory = root.filePath(u"batch-output"_s);
        chooseFile("Save edited copy…", batchDirectory);
        for (const auto& file : {fixture, output}) {
            const auto saved = QDir(batchDirectory).filePath(QFileInfo(file).fileName());
            require(studio::readFlacMetadata(saved).comments.contains(u"GENRE=Batch test"_s) &&
                    studio::compare(file, saved).info.format == studio::Format::flac,
                u"Both dropped FLACs must receive the batch tag and retain PCM"_s);
        }
        tabs->setCurrentIndex(0);
    }
}
void checkCancelAndEmptyState(StudioWindow& window, const QString& folder)
{
    auto* queue = named<QTableWidget>(window, translated("Conversion queue"), &QWidget::accessibleName);
    auto* clear = button(window, "Clear queue");
    auto* retry = button(window, "Retry failed or canceled");
    auto* progress = named<QProgressBar>(window, translated("File progress"), &QWidget::accessibleName);
    window.findChild<QTabWidget*>()->setCurrentIndex(0);
    clear->click();
    QCoreApplication::processEvents();
    require(!queue->isVisible() && retry->isHidden() && !progress->isVisible(),
        u"Empty queue must show guidance and hide retry and progress"_s);
    int guidance = 0;
    for (auto* shortcut : window.findChildren<QPushButton*>()) {
        guidance += shortcut->isVisible() && (shortcut->text() == translated("Add files…") ||
                                              shortcut->text() == translated("Add folder…"));
    }
    require(guidance == 4, u"Empty state must offer add buttons beside the toolbar"_s);

    const auto input = folder + u"/取消測試.wav"_s;
    createWave(input, 16000000U);
    named<QLineEdit>(window, translated("Output folder"), &QWidget::accessibleName)->setText(QDir::toNativeSeparators(folder));
    QMimeData files;
    files.setUrls({QUrl::fromLocalFile(input)});
    QDragEnterEvent enter(QPointF(100, 100), Qt::CopyAction, &files, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &enter);
    require(enter.isAccepted(), u"Drag into empty queue was rejected"_s);
    QDropEvent drop(QPointF(100, 100), Qt::CopyAction, &files, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &drop);
    auto* start = button(window, "Start conversion");
    QElapsedTimer loading;
    loading.start();
    while (!start->isEnabled() && loading.elapsed() < 15000) {
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
    require(start->isEnabled(), u"Load cancel fixture: "_s + window.statusBar()->currentMessage());
    require(window.statusBar()->currentMessage() == u"Added 1 audio file."_s,
        u"English singular form: "_s + window.statusBar()->currentMessage());
    require(queue->isVisible() && !progress->isVisible(), u"Queue must replace guidance before the batch starts"_s);
    QDropEvent again(QPointF(100, 100), Qt::CopyAction, &files, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &enter);
    QCoreApplication::sendEvent(&window, &again);
    const auto skipped = QCoreApplication::translate("StudioWindow", "Added %n audio file(s) · Duplicates skipped: %1",
        nullptr, 0).arg(1);
    until([&] { return window.statusBar()->currentMessage() == skipped; }, u"Duplicate drop must be reported"_s);
    until([start] { return start->isEnabled(); }, u"Finish duplicate scan"_s);
    require(queue->rowCount() == 1, u"Duplicate drop changed the queue"_s);
    start->click();
    until([progress] { return progress->isVisible() && progress->value() > 0; }, u"Batch progress did not appear"_s);
    auto* stop = button(window, "Cancel current operation");
    stop->click();
    until([stop] { return stop->isHidden(); }, u"Finish canceled batch"_s);
    require(queue->item(0, 1)->text() == translated("Canceled") && retry->isVisible() && retry->isEnabled() &&
            !QFile::exists(folder + u"/取消測試.flac"_s),
        u"Cancel must mark the row, keep no output and offer retry"_s);
    clear->click();
    QCoreApplication::processEvents();
    require(!queue->isVisible() && retry->isHidden(), u"Clearing must restore the empty state"_s);
}
void checkTakBatch(StudioWindow& window, const QStringList& paths, bool missingDll)
{
    const auto first = QFileInfo(paths[0]);
    const auto second = QFileInfo(paths[1]);
    const QDir destination(paths[2]);
    const auto firstOutput = destination.filePath(first.completeBaseName() + u".flac"_s);
    const auto secondOutput = destination.filePath(second.completeBaseName() + u".flac"_s);
    auto* queue = named<QTableWidget>(window, translated("Conversion queue"), &QWidget::accessibleName);
    auto* clear = button(window, "Clear queue");
    auto* start = button(window, "Start conversion");
    auto* stop = button(window, "Cancel current operation");
    named<QLineEdit>(window, translated("Output folder"), &QWidget::accessibleName)->setText(paths[2]);
    const auto waitForImport = [&] {
        until([&] { return clear->isEnabled() && queue->rowCount() == 2; }, u"Import both audio files"_s);
    };
    if (!missingDll) {
        QTimer::singleShot(0, &window, [&] {
            auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            require(dialog && dialog->fileMode() == QFileDialog::Directory, u"Open TAK folder dialog"_s);
            dialog->setDirectory(first.dir().absoluteFilePath(u".."_s));
            dialog->selectFile(first.absolutePath());
            static_cast<QDialog*>(dialog)->accept();
        });
        button(window, "Add folder…")->click();
        waitForImport();
        clear->click();
        QTimer::singleShot(0, &window, [&] {
            auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            require(dialog && dialog->selectedNameFilter().contains(u"*.tak"), u"TAK file filter"_s);
            dialog->setDirectory(first.absolutePath());
            auto* names = dialog->findChild<QLineEdit*>(u"fileNameEdit"_s);
            require(names, u"Multi-file name input"_s);
            names->setText(u"\"%1\" \"%2\""_s.arg(first.fileName(), second.fileName()));
            static_cast<QDialog*>(dialog)->accept();
        });
        button(window, "Add files…")->click();
        waitForImport();
        clear->click();
    }
    require(dropFiles(window, {paths[0], paths[1]}), u"Drag and drop both sources"_s);
    waitForImport();
    int takRows = 0;
    for (int row = 0; row < queue->rowCount(); ++row) {
        if (queue->item(row, 3)->text() != u"TAK") {
            continue;
        }
        ++takRows;
        if (missingDll) {
            require(queue->item(row, 1)->toolTip().contains(u"TAK support is unavailable"), u"Missing DLL explanation"_s);
        } else {
            require(queue->item(row, 4)->data(Qt::UserRole).toUInt() == 44100 &&
                    queue->item(row, 5)->data(Qt::UserRole).toUInt() == 8 &&
                    queue->item(row, 6)->data(Qt::UserRole).toUInt() == 1, u"Display source TAK PCM specification"_s);
        }
    }
    require(takRows == (missingDll ? 1 : 2) && start->isEnabled(), u"TAK entries enter the batch"_s);
    if (!missingDll) {
        start->click();
        require(stop->isVisible(), u"Expose cancellation for TAK batch"_s);
        stop->click();
        until([&] { return stop->isHidden(); }, u"Cancel TAK GUI batch"_s);
        require(!QFile::exists(firstOutput) && !QFile::exists(secondOutput), u"Cancel before TAK output commit"_s);
    }
    start->click();
    until([&] { return stop->isHidden(); }, u"Finish TAK GUI conversion batch"_s);
    require(QFile::exists(secondOutput) && studio::compare(paths[1], secondOutput).info.format == studio::Format::flac,
            u"Second conversion PCM must match"_s);
    if (missingDll) {
        require(!QFile::exists(firstOutput), u"Missing TAK DLL cannot commit output"_s);
    } else {
        require(QFile::exists(firstOutput) && studio::compare(paths[0], firstOutput).info.format == studio::Format::flac,
                u"First TAK conversion PCM must match"_s);
    }
}

} // namespace

int main(int argc, char** argv)
{
    const bool nativePickerPreview = argc == 2 && QByteArrayView(argv[1]) == "--native-picker-preview";
    // 讓 Qt 對話方塊在測試程序內可由事件迴圈操作。正式程式使用 Windows 資料夾選取器。
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs, !nativePickerPreview);
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(u"FLAC Studio"_s);
    QCoreApplication::setApplicationVersion(QStringLiteral(STUDIO_VERSION));
    QApplication::setWindowIcon(QIcon(u":/studio/studio-256.png"_s));

    using studio::languageForUiTag;
    require(languageForUiTag(u"zh-TW") == Language::chinese &&
            languageForUiTag(u"zh-Hant-HK") == Language::chinese &&
            languageForUiTag(u"ja-JP") == Language::japanese &&
            languageForUiTag(u"en-US") == Language::english &&
            languageForUiTag(u"de-DE") == Language::english &&
            languageForUiTag(u"zh-Hans-CN") == Language::english, u"System locale mapping"_s);

    QTemporaryDir temp;
    require(temp.isValid(), u"Temporary test directory"_s);
    const auto configPath = temp.filePath(u"settings.ini"_s);
    if (argc == 5 && (app.arguments()[1] == u"--tak-workflow" || app.arguments()[1] == u"--tak-missing")) {
        QSettings prefs(configPath, QSettings::IniFormat);
        prefs.setValue(u"language"_s, u"en-US"_s);
        studio::Translators translations;
        require(translations.select(Language::english), u"Load TAK test language"_s);
        StudioWindow window(translations, prefs);
        window.show();
        const auto missing = app.arguments()[1] == u"--tak-missing";
        const auto inputs = app.arguments().sliced(2);
        checkTakBatch(window, inputs, missing);
        if (!missing) {
            auto* tabs = window.findChild<QTabWidget*>();
            tabs->setCurrentIndex(2);
            require(dropFiles(window, inputs.first(2)), u"Drop two TAK files for verification"_s);
            auto* source = named<QLineEdit>(*tabs->currentWidget(), translated("Choose audio to verify"),
                &QWidget::accessibleName);
            require(source->text() == QDir::toNativeSeparators(inputs.first()), u"TAK verification input"_s);
            tabs->setCurrentIndex(5);
            require(dropFiles(window, {inputs.first()}), u"Drop TAK in audio tags"_s);
            auto* tags = named<QTableWidget>(*tabs->currentWidget(), translated("Audio tags"), &QWidget::accessibleName);
            until([=] { return tags->rowCount() > 0; }, u"Read TAK APEv2 tags in table"_s);
            tabs->setCurrentIndex(6);
            require(dropFiles(window, {inputs.first()}), u"Drop TAK to play"_s);
            auto* play = button(*tabs->currentWidget(), "Play");
            until([=] { return play->isEnabled(); }, u"Load TAK for QAudioSink"_s);
        }
        return EXIT_SUCCESS;
    }
    if (argc == 4 && QByteArrayView(argv[1]) == "--playback-large") {
        QSettings prefs(configPath, QSettings::IniFormat);
        studio::Translators translations;
        require(translations.select(Language::english), u"Load large playback test language"_s);
        prefs.setValue(u"language"_s, u"en-US"_s);
        StudioWindow window(translations, prefs);
        window.show();
        checkPlaybackGui(window, temp.path(), app.arguments().sliced(2));
        return EXIT_SUCCESS;
    }
    if (nativePickerPreview) {
        QSettings prefs(configPath, QSettings::IniFormat);
        prefs.setValue(u"source-folder"_s, temp.path());
        studio::Translators translations;
        require(translations.select(Language::chinese), u"Load preview language"_s);
        StudioWindow window(translations, prefs);
        window.setWindowTitle(u"FLAC Studio - 音訊選取器測試"_s);
        window.show();
        return app.exec();
    }
    {
        QSettings prefs(configPath, QSettings::IniFormat);
        studio::Translators translations;
        require(translations.select(Language::system) && translations.current() == studio::systemUiLanguage(),
            u"Windows preferred display language"_s);
        StudioWindow window(translations, prefs);
        window.show();
        QCoreApplication::processEvents();
        auto* language = languages(window);
        require(language->currentIndex() == int(Language::system), u"Default language option"_s);
        auto* theme = named<QComboBox>(window, translated("Color theme"), &QWidget::accessibleName);
        auto* tabs = window.findChild<QTabWidget*>();
        auto* bar = tabs->tabBar();
        require(tabs->count() == 7, u"All pages"_s);

        for (const auto [lang, tabTitle] : {std::pair{Language::chinese, u"偏好設定"},
                                          {Language::japanese, u"環境設定"},
                                          {Language::english, u"Preferences"}}) {
            language->setCurrentIndex(int(lang));
            require(translations.current() == lang && window.findChild<QDialog*>(u"preferencesDialog"_s)->windowTitle() == QStringView(tabTitle),
                u"Preferences title did not immediately change"_s);
            for (int color : {1, 2}) {
                theme->setCurrentIndex(color);
                window.resize(window.minimumSizeHint().expandedTo(window.minimumSize()));
                require(QApplication::styleHints()->colorScheme() ==
                        (color == 1 ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark), u"Theme did not apply"_s);
                for (int i = 0; i < tabs->count(); ++i) {
                    tabs->setCurrentIndex(i);
                    QCoreApplication::processEvents();
                    const auto tabRect = bar->tabRect(i);
                    require(tabRect.width() >= QFontMetrics(bar->font()).horizontalAdvance(tabs->tabText(i)) &&
                            bar->rect().contains(tabRect), u"Tab clipped: %1"_s.arg(tabs->tabText(i)));
                    checkLayout(*tabs->currentWidget());
                }
                tabs->setCurrentIndex(0);
                checkDialogs(window, lang);
            }
        }

        if (qEnvironmentVariable("QT_SCALE_FACTOR") == u"1") {
            checkAudioPickers(window, prefs, temp.path());
            const auto screenshots = qEnvironmentVariable("STUDIO_GUI_SCREENSHOTS");
            if (screenshots.isEmpty()) {
                checkActiveWork(window, temp.path());
                checkCancelAndEmptyState(window, temp.path());
                checkPlaybackGui(window, temp.path());
            } else {
                require(QDir().mkpath(screenshots), u"Create screenshot directory"_s);
                window.resize(1090, 720);
                for (const auto lang : {Language::chinese, Language::japanese, Language::english}) {
                    QTemporaryDir audio(QDir(screenshots).filePath(u"audio-XXXXXX"_s));
                    require(audio.isValid(), u"Screenshot audio directory"_s);
                    language->setCurrentIndex(int(lang));
                    theme->setCurrentIndex(lang == Language::chinese ? 1 : 2);
                    button(window, "Clear queue")->click();
                    named<QLineEdit>(window, translated("Output folder"), &QWidget::accessibleName)->clear();
                    QCoreApplication::processEvents();
                    checkActiveWork(window, audio.path(), QDir(screenshots).filePath(studio::languageTag(lang)));
                    language->setCurrentIndex(int(lang));
                    for (int i = 1; i < tabs->count(); ++i) {
                        tabs->setCurrentIndex(i);
                        QCoreApplication::processEvents();
                        require(window.grab().save(QDir(screenshots).filePath(u"%1-tab%2.png"_s
                            .arg(studio::languageTag(lang)).arg(i))), u"Save page screenshot"_s);
                    }
                    tabs->setCurrentIndex(0);
                }
            }
        }
        language->setCurrentIndex(int(Language::japanese));
        window.close();
    }
    {
        QSettings prefs(configPath, QSettings::IniFormat);
        studio::Translators translations;
        require(prefs.value(u"language"_s).toString() == u"ja-JP" &&
                translations.select(studio::parseLanguage(prefs.value(u"language"_s).toString()).value_or(Language::system)),
            u"Language option was not stored"_s);
        StudioWindow restarted(translations, prefs);
        require(languages(restarted)->currentIndex() == int(Language::japanese) &&
                restarted.findChild<QDialog*>(u"preferencesDialog"_s)->windowTitle() == u"環境設定",
            u"Language did not survive constructing a fresh window and settings"_s);
        if (qEnvironmentVariable("QT_SCALE_FACTOR") == u"1") {
            require(prefs.value(u"source-folder"_s).toString() == temp.filePath(u"其他音樂"_s),
                u"Source folder was not stored across windows"_s);
            const auto* queue = named<QTableWidget>(restarted, translated("Conversion queue"), &QWidget::accessibleName);
            require(!queue->isColumnHidden(5) && queue->columnWidth(5) == 130,
                u"Queue column settings did not survive restart"_s);
            if (qEnvironmentVariableIsEmpty("STUDIO_GUI_SCREENSHOTS")) {
                require(prefs.value(u"flac-save-folder"_s).toString() == temp.filePath(u"flac-output"_s) &&
                        prefs.value(u"cover-import-folder"_s).toString() == temp.filePath(u"cover-input"_s) &&
                        prefs.value(u"flac-batch-output-folder"_s).toString() == temp.filePath(u"batch-output"_s),
                    u"Independent FLAC and cover directories must survive restart"_s);
                restarted.findChild<QTabWidget*>()->setCurrentIndex(5);
                const auto checkOpenDirectory = [&](const QString& expected) {
                    QTimer::singleShot(0, &restarted, [&] {
                        auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
                        require(dialog && dialog->directory().absolutePath() == QDir(expected).absolutePath(),
                            u"FLAC open directory after restart or fallback"_s);
                        dialog->reject();
                    });
                    button(restarted, "Open audio tags…")->click();
                };
                checkOpenDirectory(temp.filePath(u"flac-input"_s));
                prefs.setValue(u"flac-open-folder"_s, temp.filePath(u"missing-flac-directory"_s));
                const auto music = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
                checkOpenDirectory(!music.isEmpty() && QDir(music).exists() ? music : QDir::homePath());
            }
        }
    }
    std::cout << "3 languages, 2 themes, 7 pages and offline dialogs at DPR "
              << app.primaryScreen()->devicePixelRatio() << '\n';
    return EXIT_SUCCESS;
}
