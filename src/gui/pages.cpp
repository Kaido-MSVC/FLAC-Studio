#include "studio_window.hpp"
#include "widgets.hpp"
#include "fluent.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStandardPaths>
#include <QStackedLayout>
#include <QStyle>
#include <QTableWidget>
#include <algorithm>

using namespace Qt::StringLiterals;
using namespace studio;

namespace {
constexpr QStringView sourceFolderKey(u"source-folder");

bool existingDirectory(const QString& path)
{
    return !path.isEmpty() && QDir::isAbsolutePath(path) && QDir(path).exists();
}

QString musicDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
}
} // namespace

QString StudioWindow::pickerDirectory(QStringView key, const QString& fallback) const
{
    const auto previous = prefs_.value(key).toString();
    if (existingDirectory(previous)) {
        return previous;
    }
    return existingDirectory(fallback) ? fallback : QDir::homePath();
}

void StudioWindow::rememberFileDirectory(QStringView key, const QString& file)
{
    prefs_.setValue(key, QFileInfo(file).absolutePath());
}

QWidget* StudioWindow::fileLine(QLineEdit*& edit, Text title, QStringView directoryKey, bool folder)
{
    auto* row = new QWidget;
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    edit = new QLineEdit;
    bind([field = edit, title] { field->setAccessibleName(title.display()); });
    edit->setClearButtonEnabled(true);
    layout->addWidget(edit, 1);
    auto* browse = action(folder ? uiText(QT_TR_NOOP("Choose folder…")) : uiText(QT_TR_NOOP("Browse…")), [this, field = edit, title, directoryKey, folder] {
        const auto current = field->text();
        QString path;
        if (folder) {
            path = QFileDialog::getExistingDirectory(this, title.display(),
                existingDirectory(current) ? current : pickerDirectory(directoryKey), QFileDialog::ShowDirsOnly);
        } else {
            const auto useCurrent = QDir::isAbsolutePath(current) && QFileInfo(current).isFile();
            path = QFileDialog::getOpenFileName(this, title.display(),
                useCurrent ? current : pickerDirectory(directoryKey, musicDirectory()),
                tr("Audio files (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc *.tak)") + u";;"_s + tr("All files (*)"));
        }
        if (!path.isEmpty()) {
            if (folder) {
                prefs_.setValue(directoryKey, path);
            } else {
                rememberFileDirectory(directoryKey, path);
            }
            field->setText(QDir::toNativeSeparators(path));
        }
    });
    browse->setIcon(style()->standardIcon(folder ? QStyle::SP_DirOpenIcon : QStyle::SP_DialogOpenButton));
    layout->addWidget(browse);
    locks_.push_back(edit);
    return row;
}

QWidget* StudioWindow::batchPage()
{
    auto* page = new QWidget;
    auto* layout = widgets::layout(page);
    layout->setSpacing(8);
    auto* toolbar = new QHBoxLayout;
    auto* addFiles = addFiles_ = action(uiText(QT_TR_NOOP("Add files…")), [this] {
        const auto paths = QFileDialog::getOpenFileNames(this, tr("Select audio files"), pickerDirectory(sourceFolderKey, musicDirectory()),
            tr("Audio files (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc *.tak)"));
        if (!paths.isEmpty()) {
            rememberFileDirectory(sourceFolderKey, paths.front());
            addPaths(paths);
        }
    });
    addFiles->setIcon(fluent::icon(fluent::glyph::addFile, fluent::Tone::text, style()->standardIcon(QStyle::SP_FileIcon)));
    toolbar->addWidget(addFiles);
    auto* addFolder = addFolder_ = action(uiText(QT_TR_NOOP("Add folder…")), [this] {
        const auto path = QFileDialog::getExistingDirectory(this, tr("Select a source folder"), pickerDirectory(sourceFolderKey, musicDirectory()),
            QFileDialog::ShowDirsOnly);
        if (!path.isEmpty()) {
            prefs_.setValue(sourceFolderKey, path);
            addPaths({path});
        }
    });
    addFolder->setIcon(fluent::icon(fluent::glyph::addFolder, fluent::Tone::text, style()->standardIcon(QStyle::SP_DirIcon)));
    toolbar->addWidget(addFolder);
    recursive_ = new QCheckBox;
    bind([this] { recursive_->setText(tr("Include subfolders")); });
    recursive_->setChecked(prefs_.value(u"recursive"_s, true).toBool());
    toolbar->addWidget(recursive_);
    locks_.push_back(recursive_);
    toolbar->addStretch();
    remove_ = action(uiText(QT_TR_NOOP("Remove selected")), [this] { removeRows(); });
    remove_->setIcon(fluent::icon(fluent::glyph::remove));
    toolbar->addWidget(remove_);
    clear_ = action(uiText(QT_TR_NOOP("Clear queue")), [this] {
        entries_.clear();
        queue_->setRowCount(0);
        resetProgress();
        refreshQueue();
    });
    clear_->setIcon(fluent::icon(fluent::glyph::clear));
    toolbar->addWidget(clear_);
    auto* columns = new QPushButton;
    auto* columnMenu = new QMenu(columns);
    columns->setMenu(columnMenu);
    bind([this, columns] { columns->setText(tr("Columns")); });
    layout->addLayout(toolbar);

    dropZone_ = new fluent::DropFrame;
    auto* stack = queueStack_ = new QStackedLayout(dropZone_);
    queue_ = new QTableWidget(0, columnCount);
    bind([this] { queue_->setAccessibleName(tr("Conversion queue")); });
    const std::array headers{QT_TR_NOOP("Source file"), QT_TR_NOOP("Status"), QT_TR_NOOP("Output path"),
        QT_TR_NOOP("Format"), QT_TR_NOOP("Sample rate"), QT_TR_NOOP("Bit depth"), QT_TR_NOOP("Channels"),
        QT_TR_NOOP("Duration"), QT_TR_NOOP("Source size"), QT_TR_NOOP("Output size"), QT_TR_NOOP("Size ratio")};
    bind([this, headers] {
        QStringList names;
        for (const auto* header : headers) {
            names.append(tr(header));
        }
        queue_->setHorizontalHeaderLabels(names);
    });
    auto* header = queue_->horizontalHeader();
    header->setMinimumSectionSize(58);
    header->setDefaultSectionSize(100);
    header->setSortIndicator(sourceFile, Qt::AscendingOrder);
    queue_->setColumnWidth(sourceFile, 270);
    queue_->setColumnWidth(status, 150);
    queue_->setColumnWidth(outputPath, 220);
    for (const auto column : {outputPath, bits, channels, duration, inputSize}) {
        queue_->setColumnHidden(column, true);
    }
    header->restoreState(prefs_.value(u"queue-header-v1"_s).toByteArray());
    // 儲存的表頭狀態也包含此旗標，還原後再設定，讓最後一個顯示中的欄位延伸到表格右緣。
    header->setStretchLastSection(true);
    queue_->setColumnHidden(sourceFile, false);
    for (int column = 1; column < columnCount; ++column) {
        auto* item = columnMenu->addAction(QString{});
        bind([this, item, source = headers[column]] { item->setText(tr(source)); });
        item->setCheckable(true);
        item->setChecked(!queue_->isColumnHidden(column));
        connect(item, &QAction::toggled, this, [this, column](bool shown) {
            queue_->setColumnHidden(column, !shown);
        });
    }
    queue_->verticalHeader()->hide();
    queue_->verticalHeader()->setDefaultSectionSize(29);
    queue_->setTextElideMode(Qt::ElideMiddle);
    queue_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    queue_->setSelectionBehavior(QAbstractItemView::SelectRows);
    queue_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    queue_->setAlternatingRowColors(true);
    queue_->setSortingEnabled(true);
    connect(queue_, &QTableWidget::itemSelectionChanged, this, [this] { refreshQueue(); });
    stack->addWidget(queue_);

    emptyQueue_ = new QWidget;
    auto* empty = new QVBoxLayout(emptyQueue_);
    empty->setContentsMargins(16, 16, 16, 16);
    empty->setSpacing(0);
    empty->addStretch();
    auto* glyph = new fluent::IconView(fluent::icon(fluent::glyph::music, fluent::Tone::muted,
        style()->standardIcon(QStyle::SP_FileIcon)), 44);
    empty->addWidget(glyph, 0, Qt::AlignHCenter);
    empty->addSpacing(14);
    auto* emptyTitle = label(uiText(QT_TR_NOOP("Drag WAV, RF64, BW64, FLAC, or AIFF files or folders here")), 13);
    emptyTitle->setAlignment(Qt::AlignCenter);
    empty->addWidget(emptyTitle);
    empty->addSpacing(16);
    auto* emptyActions = new QHBoxLayout;
    emptyActions->setSpacing(8);
    emptyActions->addStretch();
    for (auto* source : {addFiles, addFolder}) {
        auto* shortcut = new QPushButton;
        shortcut->setIcon(source->icon());
        shortcut->setMinimumHeight(32);
        bind([shortcut, source] { shortcut->setText(source->text()); });
        connect(shortcut, &QPushButton::clicked, source, &QPushButton::click);
        locks_.push_back(shortcut);
        emptyActions->addWidget(shortcut);
    }
    emptyActions->addStretch();
    empty->addLayout(emptyActions);
    empty->addStretch();
    stack->addWidget(emptyQueue_);
    stack->setCurrentWidget(emptyQueue_);
    layout->addWidget(dropZone_, 1);

    queueStats_ = new QWidget;
    auto* queueSummary = new QHBoxLayout(queueStats_);
    queueSummary->setContentsMargins(0, 0, 0, 0);
    auto* stats = new QVBoxLayout;
    stats->setSpacing(3);
    queueInfo_ = widgets::label({});
    capacity_ = widgets::label({});
    bind([this] {
        capacity_->setToolTip(tr("Size ratio is output file bytes divided by source file bytes for successful items. Sizes include the containers and metadata."));
    });
    stats->addWidget(queueInfo_);
    stats->addWidget(capacity_);
    queueSummary->addLayout(stats, 1);
    queueSummary->addWidget(columns, 0, Qt::AlignTop);
    layout->addWidget(queueStats_);

    auto* form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    formRow(form, uiText(QT_TR_NOOP("Output folder")), fileLine(outputDir_, uiText(QT_TR_NOOP("Output folder")), u"batch-output-folder", true));
    // startBatch() 不接受空白輸出資料夾，提示文字必須反映這個限制。
    bind([this] { outputDir_->setPlaceholderText(tr("Required: converted files are saved in this folder")); });
    outputDir_->setText(prefs_.value(u"output-dir"_s).toString());
    auto* output = new QWidget;
    auto* controls = new QHBoxLayout(output);
    controls->setContentsMargins(0, 0, 0, 0);
    outputFormat_ = new QComboBox;
    for (const auto type : {Format::flac, Format::wav, Format::wavAuto,
                            Format::rf64, Format::bw64, Format::aiff}) {
        outputFormat_->addItem(formatName(type), int(type));
    }
    bind([this] {
        outputFormat_->setAccessibleName(tr("Output format"));
        for (int i = 0; i < outputFormat_->count(); ++i) {
            outputFormat_->setItemText(i, formatName(Format(outputFormat_->itemData(i).toInt())));
        }
    });
    controls->addWidget(outputFormat_);
    collision_ = new QComboBox;
    bind([this] { collision_->setAccessibleName(tr("Name conflicts")); });
    choices(collision_, {QT_TR_NOOP("Report a conflict"), QT_TR_NOOP("Add a numeric suffix")});
    controls->addWidget(collision_);
    preserveFolders_ = new QCheckBox;
    bind([this] { preserveFolders_->setText(tr("Keep folder structure")); });
    preserveFolders_->setChecked(prefs_.value(u"preserve-folders"_s, true).toBool());
    controls->addWidget(preserveFolders_);
    controls->addStretch();
    locks_.push_back(outputFormat_);
    locks_.push_back(collision_);
    locks_.push_back(preserveFolders_);
    formRow(form, uiText(QT_TR_NOOP("Output options")), output);
    layout->addLayout(form);

    summary_ = widgets::label({});
    summary_->setWordWrap(false);
    summary_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    editEncoder_ = new QPushButton;
    editEncoder_->setFlat(true);
    bind([this] { editEncoder_->setText(tr("Edit encoder settings…")); });
    connect(editEncoder_, &QPushButton::clicked, this, [this] { tabs_->setCurrentIndex(1); });

    progressPanel_ = new QWidget;
    auto* bars = new QGridLayout(progressPanel_);
    bars->setContentsMargins(0, 0, 0, 0);
    bars->setVerticalSpacing(5);
    fileProgress_ = widgets::progress({});
    bind([this] { fileProgress_->setAccessibleName(tr("File progress")); });
    queueProgress_ = widgets::progress({});
    bind([this] { queueProgress_->setAccessibleName(tr("Overall progress")); });
    currentFile_ = new QLabel;
    currentFile_->setTextFormat(Qt::PlainText);
    currentFile_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    timing_ = widgets::label({});
    timing_->setWordWrap(false);
    auto* fileCaption = label(uiText(QT_TR_NOOP("File progress")));
    auto* queueCaption = label(uiText(QT_TR_NOOP("Overall progress")));
    fileCaption->setWordWrap(false);
    queueCaption->setWordWrap(false);
    bars->addWidget(currentFile_, 0, 0, 1, 2);
    bars->addWidget(fileCaption, 1, 0);
    bars->addWidget(fileProgress_, 1, 1);
    bars->addWidget(queueCaption, 2, 0);
    bars->addWidget(queueProgress_, 2, 1);
    bars->addWidget(timing_, 3, 0, 1, 2);
    bars->setColumnStretch(1, 1);
    progressPanel_->hide();
    layout->addWidget(progressPanel_);

    auto* bottom = new QHBoxLayout;
    bottom->setSpacing(8);
    bottom->addWidget(summary_, 1);
    bottom->addWidget(editEncoder_);
    retry_ = action(uiText(QT_TR_NOOP("Retry failed or canceled")), [this] { startBatch(true); });
    retry_->setIcon(fluent::icon(fluent::glyph::retry, fluent::Tone::text, style()->standardIcon(QStyle::SP_BrowserReload)));
    retry_->hide();
    bottom->addWidget(retry_);
    start_ = action(uiText(QT_TR_NOOP("Start conversion")), [this] { startBatch(false); }, new fluent::AccentButton);
    start_->setMinimumHeight(32);
    start_->setMinimumWidth(132);
    start_->setDefault(true);
    start_->setIcon(fluent::icon(fluent::glyph::play, fluent::Tone::onAccent, style()->standardIcon(QStyle::SP_MediaPlay)));
    auto* removeShortcut = new QShortcut(QKeySequence(Qt::Key_Delete), queue_);
    removeShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(removeShortcut, &QShortcut::activated, remove_, &QPushButton::click);
    bottom->addWidget(start_);
    layout->addLayout(bottom);
    return page;
}

QWidget* StudioWindow::encodePage()
{
    auto* page = new QWidget;
    auto* layout = widgets::layout(page);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(action(uiText(QT_TR_NOOP("Reset defaults")), [this] { setEncoderOptions({}); }));
    buttons->addWidget(action(uiText(QT_TR_NOOP("Maximum compression")), [this] { setEncoderOptions(maximumCompression()); }));
    buttons->addWidget(action(uiText(QT_TR_NOOP("Compatibility mode")), [this] { setEncoderOptions({{u"subset"_s, true}}); }));
    buttons->addStretch();
    buttons->addWidget(action(uiText(QT_TR_NOOP("Load profile…")), [this] {
        const auto path = QFileDialog::getOpenFileName(this, tr("Load encoder settings"), pickerDirectory(u"profile-open-folder"),
            u"JSON (*.json)"_s, nullptr, QFileDialog::DontUseNativeDialog);
        if (!path.isEmpty()) {
            startWork([this, path](std::stop_token stop) {
                const Control control{stop, {}, {}};
                control.check();
                auto values = loadProfile(path).values;
                control.check();
                post([this, path, values = std::move(values)] {
                    rememberFileDirectory(u"profile-open-folder", path);
                    setEncoderOptions(values);
                    notify(uiText(QT_TR_NOOP("Encoder settings loaded.")));
                });
            });
        }
    }));
    buttons->addWidget(action(uiText(QT_TR_NOOP("Save profile as…")), [this] {
        const auto path = QFileDialog::getSaveFileName(this, tr("Save encoder settings as"), pickerDirectory(u"profile-save-folder"), u"JSON (*.json)"_s,
            nullptr, QFileDialog::DontConfirmOverwrite | QFileDialog::DontUseNativeDialog);
        if (!path.isEmpty()) {
            const auto options = encoderOptions();
            startWork([this, path, options](std::stop_token stop) {
                saveProfile(path, options, {stop, {}, {}});
                post([this, path] {
                    rememberFileDirectory(u"profile-save-folder", path);
                    notify(uiText(QT_TR_NOOP("Encoder settings saved.")));
                });
            });
        }
    }));
    layout->addLayout(buttons);
    auto* basic = new QFormLayout;
    basic->setRowWrapPolicy(QFormLayout::WrapLongRows);
    level_ = widgets::spin(0, 8, 5, {});
    bind([this] { level_->setAccessibleName(tr("Official compression level")); });
    locks_.push_back(level_);
    formRow(basic, uiText(QT_TR_NOOP("Compression level (0–8)")), level_);
    layout->addLayout(basic);

    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    bind([this, scroll] { scroll->setAccessibleName(tr("Advanced encoder settings")); });
    auto* fields = new QWidget;
    auto* form = new QFormLayout(fields);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setContentsMargins(12, 12, 16, 12);
    form->setVerticalSpacing(12);
    for (const auto& setting : encoderSettings()) {
        if (QLatin1StringView(setting.key) == "level") {
            continue;
        }
        const auto title = coreText(setting.title);
        const auto detail = coreText(setting.help);
        QWidget* widget{};
        if (setting.type == SettingType::number) {
            auto* input = widgets::spin(setting.min - 1, setting.max, setting.min - 1, {});
            bind([this, input] { input->setSpecialValueText(tr("Use default")); });
            widget = input;
        } else if (setting.type == SettingType::boolean) {
            auto* input = new QComboBox;
            choices(input, {QT_TR_NOOP("Use default"), QT_TR_NOOP("On"), QT_TR_NOOP("Off")});
            widget = input;
        } else {
            auto* input = new QLineEdit;
            bind([this, input] { input->setPlaceholderText(tr("Leave blank to use the compression level setting")); });
            input->setMaxLength(2048);
            widget = input;
        }
        bind([widget, title, detail] {
            widget->setAccessibleName(title.display());
            widget->setToolTip(detail.display());
        });
        auto* field = new QWidget;
        auto* stack = new QVBoxLayout(field);
        stack->setContentsMargins(0, 0, 0, 0);
        stack->setSpacing(4);
        stack->addWidget(widget);
        stack->addWidget(label(detail));
        formRow(form, title, field);
        settings_.push_back({setting, widget});
        locks_.push_back(widget);
    }
    scroll->setWidget(fields);
    layout->addWidget(scroll, 1);
    return page;
}

QWidget* StudioWindow::verifyPage()
{
    auto* page = new QWidget;
    auto* layout = widgets::layout(page);
    auto* form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    formRow(form, uiText(QT_TR_NOOP("Audio file")), fileLine(verifyInput_, uiText(QT_TR_NOOP("Choose audio to verify")), u"verify-input-folder"));
    formRow(form, uiText(QT_TR_NOOP("Compare with (optional)")), fileLine(verifyOther_, uiText(QT_TR_NOOP("Choose audio to compare")), u"verify-comparison-folder"));
    layout->addLayout(form);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(action(uiText(QT_TR_NOOP("Read audio information")), [this] { startVerify(true); }));
    buttons->addWidget(action(uiText(QT_TR_NOOP("Start verification")), [this] { startVerify(false); }));
    buttons->addStretch();
    layout->addLayout(buttons);
    verification_ = new QPlainTextEdit;
    verification_->setReadOnly(true);
    bind([this] { verification_->setAccessibleName(tr("Audio properties, metadata, and verification results")); });
    bind([this] { verification_->setPlaceholderText(tr("Audio properties, metadata, and PCM verification results appear here.")); });
    layout->addWidget(verification_, 1);
    return page;
}

QWidget* StudioWindow::historyPage()
{
    auto* page = new QWidget;
    auto* layout = widgets::layout(page);
    auto* row = new QHBoxLayout;
    row->addStretch();
    export_ = action(uiText(QT_TR_NOOP("Export last batch as JSON…")), [this] { exportBatch(); });
    row->addWidget(export_);
    layout->addLayout(row);
    history_ = new QPlainTextEdit;
    history_->setReadOnly(true);
    history_->setMaximumBlockCount(4000);
    bind([this] { history_->setAccessibleName(tr("Activity log")); });
    layout->addWidget(history_, 1);
    return page;
}

QWidget* StudioWindow::preferencesPage()
{
    auto* page = new QWidget;
    auto* layout = widgets::layout(page);
    auto* form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    language_ = new QComboBox;
    language_->addItems({{}, u"繁體中文"_s, u"日本語"_s, u"English"_s});
    bind([this] {
        language_->setItemText(0, tr("System default"));
        language_->setAccessibleName(tr("Language"));
    });
    language_->setCurrentIndex(int(parseLanguage(prefs_.value(u"language"_s).toString()).value_or(Language::system)));
    connect(language_, &QComboBox::currentIndexChanged, this, &StudioWindow::setLanguage);
    formRow(form, uiText(QT_TR_NOOP("Language")), language_);
    auto* theme = new QComboBox;
    bind([this, theme] { theme->setAccessibleName(tr("Color theme")); });
    choices(theme, {QT_TR_NOOP("Follow Windows"), QT_TR_NOOP("Light"), QT_TR_NOOP("Dark")});
    theme->setCurrentIndex(std::clamp(prefs_.value(u"theme"_s).toInt(), 0, 2));
    setTheme(theme->currentIndex());
    connect(theme, &QComboBox::currentIndexChanged, this, [this](int index) { setTheme(index); });
    formRow(form, uiText(QT_TR_NOOP("Color theme")), theme);
    files_ = widgets::spin(1, 64, prefs_.value(u"jobs"_s, 2).toInt(), {});
    bind([this] { files_->setAccessibleName(tr("Maximum parallel files")); });
    formRow(form, uiText(QT_TR_NOOP("Maximum parallel files")), files_);
    cpu_ = widgets::spin(0, 256, prefs_.value(u"cpu"_s, 0).toInt(), {});
    bind([this] { cpu_->setAccessibleName(tr("CPU thread limit")); });
    bind([this] { cpu_->setSpecialValueText(tr("Automatic (%1)").arg(availableCpu())); });
    formRow(form, uiText(QT_TR_NOOP("CPU thread limit")), cpu_);
    memory_ = widgets::spin(16, 65536, prefs_.value(u"memory"_s, 1024).toInt(), {});
    bind([this] { memory_->setAccessibleName(tr("Estimated memory budget")); });
    memory_->setSuffix(u" MiB"_s);
    formRow(form, uiText(QT_TR_NOOP("Estimated memory budget")), memory_);
    layout->addLayout(form);
    layout->addWidget(label(uiText(QT_TR_NOOP("The number of concurrent files depends on encoder threads per file and estimated buffer usage."))));
    layout->addStretch();
    return page;
}
