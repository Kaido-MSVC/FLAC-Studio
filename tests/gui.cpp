#include "studio_window.hpp"
#include "studio_build.hpp"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDataStream>
#include <QDialog>
#include <QDir>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMenu>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScreen>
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
    require(menus.size() == 2 && menus.front()->menu()->title() == translated("&File"), u"File menu was not retranslated"_s);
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

void createWave(const QString& path, quint32 frames = 48000)
{
    QFile wave(path);
    require(wave.open(QIODevice::WriteOnly), u"Create PCM fixture"_s);
    QDataStream stream(&wave);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + frames * 2);
    stream.writeRawData("WAVEfmt ", 8);
    stream << quint32(16) << quint16(1) << quint16(1) << quint32(48000) << quint32(96000)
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
        require(dialog.selectedNameFilter() == translated("Audio files (*.wav *.flac *.aif *.aiff *.aifc)"),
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
    open(browse, QFileDialog::ExistingFile, filesFolder);
    tabs->setCurrentIndex(currentTab);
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
        require(tabs->count() == 6, u"All pages"_s);

        for (const auto [lang, tabTitle] : {std::pair{Language::chinese, u"偏好設定"},
                                          {Language::japanese, u"環境設定"},
                                          {Language::english, u"Preferences"}}) {
            language->setCurrentIndex(int(lang));
            require(translations.current() == lang && tabs->tabText(5) == QStringView(tabTitle),
                u"Preferences text did not immediately change: "_s + tabs->tabText(5));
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
                restarted.findChild<QTabWidget*>()->tabText(5) == u"環境設定",
            u"Language did not survive constructing a fresh window and settings"_s);
        if (qEnvironmentVariable("QT_SCALE_FACTOR") == u"1") {
            require(prefs.value(u"source-folder"_s).toString() == temp.filePath(u"其他音樂"_s),
                u"Source folder was not stored across windows"_s);
            const auto* queue = named<QTableWidget>(restarted, translated("Conversion queue"), &QWidget::accessibleName);
            require(!queue->isColumnHidden(5) && queue->columnWidth(5) == 130,
                u"Queue column settings did not survive restart"_s);
        }
    }
    std::cout << "3 languages, 2 themes, 6 pages and offline dialogs at DPR "
              << app.primaryScreen()->devicePixelRatio() << '\n';
    return EXIT_SUCCESS;
}
