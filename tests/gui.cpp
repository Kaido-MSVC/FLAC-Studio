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
    auto* menu = window.menuBar()->actions().front()->menu();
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

void checkActiveWork(StudioWindow& window, const QString& folder, const QString& screenshots = {})
{
    const auto capture = [&](const QString& state) {
        if (!screenshots.isEmpty()) {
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
} // namespace

int main(int argc, char** argv)
{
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
            const auto screenshots = qEnvironmentVariable("STUDIO_GUI_SCREENSHOTS");
            if (screenshots.isEmpty()) {
                checkActiveWork(window, temp.path());
            } else {
                require(QDir().mkpath(screenshots), u"Create screenshot directory"_s);
                window.resize(1090, 720);
                for (const auto lang : {Language::chinese, Language::japanese, Language::english}) {
                    QTemporaryDir audio(QDir(screenshots).filePath(u"audio-XXXXXX"_s));
                    require(audio.isValid(), u"Screenshot audio directory"_s);
                    language->setCurrentIndex(int(lang));
                    theme->setCurrentIndex(lang == Language::japanese ? 2 : 1);
                    button(window, "Clear queue")->click();
                    named<QLineEdit>(window, translated("Output folder"), &QWidget::accessibleName)->clear();
                    QCoreApplication::processEvents();
                    checkActiveWork(window, audio.path(), QDir(screenshots).filePath(studio::languageTag(lang)));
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
            const auto* queue = named<QTableWidget>(restarted, translated("Conversion queue"), &QWidget::accessibleName);
            require(!queue->isColumnHidden(5) && queue->columnWidth(5) == 130,
                u"Queue column settings did not survive restart"_s);
        }
    }
    std::cout << "3 languages, 2 themes, 6 pages and offline dialogs at DPR "
              << app.primaryScreen()->devicePixelRatio() << '\n';
    return EXIT_SUCCESS;
}
