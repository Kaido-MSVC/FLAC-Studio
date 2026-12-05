#include "studio_window.hpp"
#include "flac_edit.hpp"
#include "widgets.hpp"

#include <array>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QStandardPaths>

using namespace Qt::StringLiterals;
using namespace studio;

namespace {

constexpr QStringView flacOpenFolder(u"flac-open-folder");
constexpr QStringView flacSaveFolder(u"flac-save-folder");
constexpr QStringView flacBatchFolder(u"flac-batch-output-folder");
constexpr QStringView coverImportFolder(u"cover-import-folder");
constexpr QStringView coverExportFolder(u"cover-export-folder");

struct EditorState {
    QStringList files;
    FlacMetadata metadata;
    FlacEdit edits;
    qint64 pendingTagBytes{};

    bool dirty() const { return !edits.tags.isEmpty() || !edits.covers.isEmpty(); }
    bool single() const { return files.size() == 1; }
};

QTableWidgetItem* cell(const QString& value)
{
    auto* item = new QTableWidgetItem(value);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    return item;
}

void updateTagCell(QTableWidget* table, int row, int column, const QString& value)
{
    auto* item = table->item(row, column);
    if (!item) {
        item = cell(value);
        table->setItem(row, column, item);
    } else if (item->text() == value) {
        return;
    } else {
        item->setText(value);
    }
    item->setToolTip(u"<qt>%1</qt>"_s.arg(value.toHtmlEscaped().replace(u'\n', u"<br>"_s)));
}

void setupTable(QTableWidget* table)
{
    table->verticalHeader()->hide();
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
}

} // namespace

QWidget* StudioWindow::metadataPage()
{
    auto state = std::make_shared<EditorState>();
    auto* page = new QWidget;
    locks_.push_back(page);
    auto* layout = widgets::layout(page);
    auto* toolbar = new QHBoxLayout;
    auto* open = new QPushButton;
    auto* save = new QPushButton;
    auto* source = label({});
    source->setTextFormat(Qt::PlainText);
    source->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    toolbar->addWidget(open);
    toolbar->addWidget(source, 1);
    toolbar->addWidget(save);
    layout->addLayout(toolbar);

    auto* editor = new QTabWidget;
    layout->addWidget(editor, 1);
    auto* tagsPage = new QWidget;
    auto* tagsLayout = widgets::layout(tagsPage);
    auto* tags = new QTableWidget(0, 2);
    setupTable(tags);
    tags->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    tags->setColumnWidth(0, std::max(200, tags->fontMetrics().horizontalAdvance(u"REPLAYGAIN_REFERENCE_LOUDNESS"_s) + 24));
    tagsLayout->addWidget(tags, 1);
    auto* form = new QFormLayout;
    auto* key = new QComboBox;
    key->setEditable(true);
    key->setInsertPolicy(QComboBox::NoInsert);
    key->lineEdit()->setMaxLength(128);
    key->addItems({u"TITLE"_s, u"ARTIST"_s, u"ALBUM"_s, u"ALBUMARTIST"_s, u"DATE"_s,
        u"TRACKNUMBER"_s, u"TRACKTOTAL"_s, u"DISCNUMBER"_s, u"DISCTOTAL"_s, u"GENRE"_s,
        u"COMPOSER"_s, u"COMMENT"_s, u"COPYRIGHT"_s});
    auto* value = new QPlainTextEdit;
    value->setMaximumHeight(64);
    formRow(form, uiText(QT_TR_NOOP("Tag name")), key);
    formRow(form, uiText(QT_TR_NOOP("Tag value")), value);
    tagsLayout->addLayout(form);
    auto* tagButtons = new QHBoxLayout;
    auto* set = new QPushButton;
    auto* append = new QPushButton;
    auto* remove = new QPushButton;
    auto* revise = new QPushButton;
    for (auto* button : {set, append, remove, revise}) {
        tagButtons->addWidget(button);
    }
    tagButtons->addStretch();
    tagsLayout->addLayout(tagButtons);
    editor->addTab(tagsPage, {});

    auto* coversPage = new QWidget;
    auto* coversLayout = widgets::layout(coversPage);
    auto* coverPane = new QHBoxLayout;
    auto* covers = new QTableWidget(0, 4);
    setupTable(covers);
    covers->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    auto* preview = label({});
    preview->setAlignment(Qt::AlignCenter);
    preview->setWordWrap(true);
    preview->setMinimumWidth(160);
    coverPane->addWidget(covers, 1);
    coverPane->addWidget(preview, 1);
    coversLayout->addLayout(coverPane, 1);
    auto* coverForm = new QFormLayout;
    auto* type = new QSpinBox;
    type->setRange(0, 20);
    type->setValue(3);
    auto* description = new QLineEdit;
    description->setMaxLength(1024);
    formRow(coverForm, uiText(QT_TR_NOOP("Picture type (3 = front cover)")), type);
    formRow(coverForm, uiText(QT_TR_NOOP("Picture description")), description);
    coversLayout->addLayout(coverForm);
    auto* coverButtons = new QHBoxLayout;
    auto* addCover = new QPushButton;
    auto* replaceCover = new QPushButton;
    auto* exportCover = new QPushButton;
    auto* removeCover = new QPushButton;
    for (auto* button : {addCover, replaceCover, exportCover, removeCover}) {
        coverButtons->addWidget(button);
    }
    coverButtons->addStretch();
    coversLayout->addLayout(coverButtons);
    editor->addTab(coversPage, {});
    auto* results = new QPlainTextEdit;
    results->setReadOnly(true);
    results->setMaximumHeight(92);
    results->hide();
    layout->addWidget(results);

    const auto refresh = [=, this] {
        const bool single = state->single();
        const auto count = state->files.size();
        source->setText(!count ? tr("Select FLAC or TAK files to edit.")
            : single ? QFileInfo(state->files.first()).fileName()
            : tr("Selected files: %1").arg(count));
        source->setToolTip(state->files.join(u'\n'));
        if (state->metadata.readOnly) {
            source->setText(source->text() + u" · " + tr("Read-only APEv2"));
        }
        save->setEnabled(count && state->dirty() && !state->metadata.readOnly);
        tagsPage->setEnabled(count != 0);
        editor->setTabEnabled(1, single);
        const auto editable = count != 0 && !state->metadata.readOnly;
        for (auto* widget : std::array<QWidget*, 5>{key, value, set, append, remove}) {
            widget->setEnabled(editable);
        }
        revise->setEnabled(editable && single && tags->currentRow() >= 0);
        addCover->setEnabled(single && !state->metadata.readOnly);
        exportCover->setEnabled(single && covers->currentRow() >= 0);
        for (auto* button : {replaceCover, removeCover}) {
            button->setEnabled(single && covers->currentRow() >= 0 && !state->metadata.readOnly);
        }
    };
    const auto showTags = [=, this] {
        const QSignalBlocker blocked(tags);
        tags->setHorizontalHeaderLabels({tr("Tag name"), state->single() ? tr("Tag value") : tr("Pending tag change")});
        int row = 0;
        if (state->single()) {
            tags->setRowCount(int(state->metadata.comments.size()));
            for (const auto& entry : state->metadata.comments) {
                const auto split = entry.indexOf(u'=');
                updateTagCell(tags, row, 0, split < 0 ? QString{} : entry.first(split));
                updateTagCell(tags, row++, 1, entry.sliced(split + 1));
            }
        } else {
            tags->setRowCount(int(state->edits.tags.size()));
            for (const auto& change : state->edits.tags) {
                const auto action = change.action == TagAction::remove ? tr("Remove tag")
                    : change.action == TagAction::set ? tr("Set tag") : tr("Append value");
                updateTagCell(tags, row, 0, change.key);
                updateTagCell(tags, row++, 1, change.values.isEmpty()
                    ? action : u"%1 · %2"_s.arg(action, change.values.join(u'\n')));
            }
        }
        refresh();
    };
    const auto showCovers = [=, this] {
        const QSignalBlocker blocked(covers);
        covers->clearSelection();
        covers->setCurrentCell(-1, -1);
        covers->clearContents();
        covers->setRowCount(int(state->metadata.covers.size()));
        int row = 0;
        for (const auto& image : state->metadata.covers) {
            covers->setItem(row, 0, cell(QString::number(image.type)));
            covers->setItem(row, 1, cell(QString::fromLatin1(image.mime)));
            covers->setItem(row, 2, cell(u"%1 × %2"_s.arg(image.width).arg(image.height)));
            covers->setItem(row, 3, cell(locale().formattedDataSize(image.data.size())));
            ++row;
        }
        refresh();
    };
    const auto showPreview = [=, this] {
        const auto row = covers->currentRow();
        if (row < 0 || row >= state->metadata.covers.size()) {
            preview->setText(tr("Select an embedded cover."));
            refresh();
            return;
        }
        const auto& image = state->metadata.covers[row];
        type->setValue(int(std::min(20U, image.type)));
        description->setText(image.description);
        const auto decoded = previewFlacCover(image);
        if (decoded.isNull()) {
            preview->setText(tr("Preview unavailable."));
        } else {
            preview->setPixmap(QPixmap::fromImage(decoded));
        }
        refresh();
    };

    const auto openFiles = [=, this](QStringList paths) {
        if (state->dirty() && QMessageBox::question(this, tr("Unsaved tag changes"),
                tr("Discard the pending changes and open other files?"),
                QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes) {
            return false;
        }
        startWork([=, this, paths = std::move(paths)](std::stop_token stop) {
            const Control control{stop, {}, {}};
            auto metadata = paths.size() == 1 ? readAudioMetadata(paths.first(), control) : FlacMetadata{};
            control.check();
            post([=, this, paths = std::move(paths), metadata = std::move(metadata)] {
                rememberFileDirectory(flacOpenFolder, paths.first());
                state->files = paths;
                state->metadata = metadata;
                state->edits = {};
                state->pendingTagBytes = 0;
                state->edits.expectedRevision = metadata.revision;
                value->clear();
                results->hide();
                {
                    const QSignalBlocker blocked(tags);
                    tags->setRowCount(0);
                    tags->verticalScrollBar()->setValue(0);
                    tags->horizontalScrollBar()->setValue(0);
                }
                showTags();
                showCovers();
                showPreview();
                editor->setCurrentIndex(0);
            });
        });
        return true;
    };
    action(uiText(QT_TR_NOOP("Open audio tags…")), [=, this] {
        const auto paths = QFileDialog::getOpenFileNames(this, tr("Open audio tags…"),
            pickerDirectory(flacOpenFolder, QStandardPaths::writableLocation(QStandardPaths::MusicLocation)),
            tr("Audio tags (*.flac *.tak)"));
        if (!paths.isEmpty()) {
            openFiles(paths);
        }
    }, open);
    action(uiText(QT_TR_NOOP("Save edited copy…")), [=, this] {
        const auto sourcePaths = state->files;
        const auto edits = state->edits;
        const auto tak = isTakSuffix(QFileInfo(sourcePaths.first()).suffix());
        const auto destination = state->single()
            ? QFileDialog::getSaveFileName(this, tr("Save edited copy…"),
                  pickerDirectory(flacSaveFolder, QFileInfo(sourcePaths.first()).absolutePath()),
                  tak ? tr("TAK files (*.tak)") : tr("FLAC files (*.flac)"),
                  nullptr, QFileDialog::DontConfirmOverwrite)
            : QFileDialog::getExistingDirectory(this, tr("Choose output folder"),
                  pickerDirectory(flacBatchFolder, QFileInfo(sourcePaths.first()).absolutePath()));
        if (destination.isEmpty()) {
            return;
        }
        const auto output = state->single() && QFileInfo(destination).suffix().isEmpty()
            ? destination + (tak ? u".tak"_s : u".flac"_s) : destination;
        results->clear();
        startWork([=, this](std::stop_token stop) {
            const Control control{stop, {}, {}};
            QStringList messages;
            std::optional<FlacMetadata> updated;
            bool saved = false;
            if (sourcePaths.size() == 1) {
                static_cast<void>(writeAudioEdit(sourcePaths.first(), output, edits, control));
                updated = readAudioMetadata(output);
                messages.append(QDir::toNativeSeparators(output));
            } else {
                for (const auto& job : editAudioBatch(sourcePaths, output, edits.tags, control)) {
                    const auto path = QDir::toNativeSeparators(job.result ? job.output : job.source);
                    messages.append(job.result ? path : path + u" — "_s + job.error.display());
                    saved = saved || job.result.has_value();
                }
            }
            post([=, this] {
                results->setPlainText(messages.join(u'\n'));
                results->show();
                state->edits = {};
                state->pendingTagBytes = 0;
                if (updated) {
                    rememberFileDirectory(flacSaveFolder, output);
                    state->files = {output};
                    state->metadata = *updated;
                    state->edits.expectedRevision = updated->revision;
                } else {
                    if (saved) {
                        prefs_.setValue(flacBatchFolder, output);
                    }
                    state->metadata = {};
                }
                showTags();
                showCovers();
                showPreview();
            });
        });
    }, save);

    const auto loadTagSelection = [=] {
        const auto row = tags->currentRow();
        if (state->single() && row >= 0 && tags->item(row, 1)) {
            key->setEditText(tags->item(row, 0)->text());
            value->setPlainText(tags->item(row, 1)->text());
        }
    };
    const auto applyTag = [=] (TagChange change) {
        qint64 bytes = change.key.toUtf8().size();
        for (const auto& value : change.values) {
            bytes += value.toUtf8().size();
        }
        if (state->edits.tags.size() >= 4096 || bytes > 32 * 1024 * 1024 - state->pendingTagBytes) {
            throw Error{uiText(QT_TR_NOOP("Save or reopen the files before adding more edits."))};
        }
        applyFlacTagChange(state->metadata.comments, change);
        const auto vertical = tags->verticalScrollBar()->value();
        const auto horizontal = tags->horizontalScrollBar()->value();
        const QSignalBlocker blocked(tags);
        bool selectionReplaced = false;
        if (state->single() && (change.action == TagAction::set || change.action == TagAction::remove)) {
            const auto previousRow = tags->currentRow();
            const auto previousColumn = tags->currentColumn();
            QList<int> matching;
            for (int row = 0; row < tags->rowCount(); ++row) {
                const auto name = tags->item(row, 0)->text();
                if (name.compare(change.key, Qt::CaseInsensitive) == 0 &&
                    std::ranges::all_of(name, [](QChar ch) { return ch.unicode() < 128; })) {
                    matching.append(row);
                }
            }
            const auto kept = std::min(matching.size(), change.values.size());
            const auto removed = std::ranges::subrange(matching.cbegin() + kept, matching.cend());
            if (!removed.empty()) {
                const bool selectedRemoved = std::ranges::find(removed, previousRow) != removed.end();
                const auto rowsAbove = std::ranges::count_if(removed, [previousRow](int row) { return row < previousRow; });
                for (auto index = matching.size(); index > kept; --index) {
                    tags->removeRow(matching[index - 1]);
                }
                if (previousRow >= 0 && tags->rowCount() > 0) {
                    const auto row = selectedRemoved && kept > 0 ? matching.first()
                        : std::min(previousRow - int(rowsAbove), tags->rowCount() - 1);
                    tags->setCurrentCell(row, previousColumn);
                    selectionReplaced = selectedRemoved;
                }
            }
        }
        state->pendingTagBytes += bytes;
        state->edits.tags.append(std::move(change));
        showTags();
        if (selectionReplaced) {
            loadTagSelection();
        }
        tags->verticalScrollBar()->setValue(vertical);
        tags->horizontalScrollBar()->setValue(horizontal);
    };
    action(uiText(QT_TR_NOOP("Set tag")), [=] {
        applyTag({TagAction::set, key->currentText(), {value->toPlainText()}});
    }, set);
    action(uiText(QT_TR_NOOP("Append value")), [=] {
        applyTag({TagAction::append, key->currentText(), {value->toPlainText()}});
    }, append);
    action(uiText(QT_TR_NOOP("Remove tag")), [=] {
        applyTag({TagAction::remove, key->currentText(), {}});
    }, remove);
    action(uiText(QT_TR_NOOP("Replace selected value")), [=] {
        const auto row = tags->currentRow();
        if (row < 0 || !tags->item(row, 0)) {
            return;
        }
        applyTag({TagAction::replaceValue, tags->item(row, 0)->text(), {value->toPlainText()}, row});
    }, revise);
    connect(tags, &QTableWidget::itemSelectionChanged, this, [=] {
        loadTagSelection();
        refresh();
    });

    const auto import = [=, this](const QString& path, bool replace) {
        const auto selected = covers->currentRow();
        if (!state->single() || (replace && (selected < 0 || selected >= state->metadata.covers.size()))) {
            return;
        }
        auto image = importFlacCover(path, unsigned(type->value()), description->text());
        qint64 pendingBytes = image.data.size();
        for (const auto& change : state->edits.covers) {
            if (change.image) {
                pendingBytes += change.image->data.size();
            }
        }
        if (pendingBytes > 32 * 1024 * 1024 || (!replace && state->metadata.covers.size() >= 64)) {
            throw Error{uiText(QT_TR_NOOP("Save or reopen the files before adding more edits."))};
        }
        const auto row = replace ? selected : int(state->metadata.covers.size());
        if (isTakSuffix(QFileInfo(state->files.first()).suffix()) &&
            ((image.type != 3 && image.type != 4) ||
             std::ranges::any_of(state->metadata.covers, [&](const CoverImage& existing) {
                 return existing.type == image.type &&
                     (!replace || &existing != &state->metadata.covers.at(selected));
             }))) {
            throw Error{uiText(QT_TR_NOOP("TAK supports one front cover (3) and one back cover (4)."))};
        }
        state->edits.covers.append(CoverChange{replace ? std::optional<qsizetype>(row) : std::nullopt, image});
        if (replace) {
            state->metadata.covers[row] = std::move(image);
        } else {
            state->metadata.covers.append(std::move(image));
        }
        showCovers();
        covers->selectRow(row);
        rememberFileDirectory(coverImportFolder, path);
    };
    const auto browseCover = [=, this](bool replace) {
        const auto path = QFileDialog::getOpenFileName(this, tr("Import cover…"),
            pickerDirectory(coverImportFolder, QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)),
            tr("Cover images (*.jpg *.jpeg *.png)"));
        if (!path.isEmpty()) {
            import(path, replace);
        }
    };
    action(uiText(QT_TR_NOOP("Add cover…")), [=] { browseCover(false); }, addCover);
    action(uiText(QT_TR_NOOP("Replace cover…")), [=] { browseCover(true); }, replaceCover);
    dropMetadataFiles_ = [=, this](const QStringList& paths) {
        if (std::ranges::all_of(paths, [](const QString& path) {
                const QFileInfo file(path);
                return file.isFile() && (file.suffix().compare(u"flac", Qt::CaseInsensitive) == 0 || isTakSuffix(file.suffix()));
            })) {
            return openFiles(paths);
        }
        if (editor->currentWidget() == coversPage) {
            const QFileInfo file(paths.first());
            const auto suffix = file.suffix().toLower();
            if (!state->single() || state->metadata.readOnly || paths.size() != 1 || !file.isFile() ||
                (suffix != u"jpg" && suffix != u"jpeg" && suffix != u"png")) {
                notify(uiText(QT_TR_NOOP("Drop one JPEG or PNG image to add a cover.")));
                return false;
            }
            import(paths.first(), false);
            return true;
        }
        notify(uiText(QT_TR_NOOP("Drop FLAC or TAK files to edit their tags.")));
        return false;
    };
    action(uiText(QT_TR_NOOP("Remove cover")), [=] {
        const auto row = covers->currentRow();
        if (row < 0 || row >= state->metadata.covers.size()) {
            return;
        }
        state->edits.covers.append(CoverChange{row, {}});
        state->metadata.covers.removeAt(row);
        showCovers();
        showPreview();
    }, removeCover);
    action(uiText(QT_TR_NOOP("Export cover…")), [=, this] {
        const auto row = covers->currentRow();
        if (row < 0 || row >= state->metadata.covers.size()) {
            return;
        }
        const auto& image = state->metadata.covers[row];
        const auto name = image.mime == "image/png" ? u"cover.png"_s
                        : image.mime == "image/jpeg" ? u"cover.jpg"_s : u"cover.bin"_s;
        const auto path = QFileDialog::getSaveFileName(this, tr("Export cover…"),
            QDir(pickerDirectory(coverExportFolder)).filePath(name), {},
            nullptr, QFileDialog::DontConfirmOverwrite);
        if (!path.isEmpty()) {
            exportFlacCover(image, path);
            rememberFileDirectory(coverExportFolder, path);
            notify(uiText(QT_TR_NOOP("Cover exported.")));
        }
    }, exportCover);
    connect(covers, &QTableWidget::itemSelectionChanged, this, showPreview);
    // 編輯頁整頁鎖定即可。工作完成後保留各按鈕依選取狀態設定的停用狀態。
    std::erase_if(locks_, [page](QWidget* widget) { return widget != page && page->isAncestorOf(widget); });
    bind([=, this] {
        editor->setTabText(0, tr("Tags"));
        editor->setTabText(1, tr("Covers"));
        key->setAccessibleName(tr("Tag name"));
        value->setAccessibleName(tr("Tag value"));
        showTags();
        showCovers();
        covers->setHorizontalHeaderLabels({tr("Type"), tr("Format"), tr("Dimensions"), tr("Size")});
        tags->setAccessibleName(tr("Audio tags"));
        covers->setAccessibleName(tr("Covers"));
        results->setAccessibleName(tr("Metadata edit results"));
        showPreview();
    });
    return page;
}
