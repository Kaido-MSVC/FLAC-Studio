#include "studio_window.hpp"
#include "widgets.hpp"

#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>

using namespace Qt::StringLiterals;
using namespace studio;

QWidget* StudioWindow::benchmarkPage()
{
    auto* page = new QWidget;
    auto* layout = widgets::layout(page);
    auto* form = new QFormLayout;
    formRow(form, uiText(QT_TR_NOOP("Source file")), fileLine(benchmarkInput_, uiText(QT_TR_NOOP("Benchmark source")), u"benchmark-input-folder"));
    auto* container = new QWidget;
    auto* row = new QHBoxLayout(container);
    row->setContentsMargins(0, 0, 0, 0);
    benchmarkMode_ = new QComboBox;
    choices(benchmarkMode_, {QT_TR_NOOP("Official levels 0–8"), QT_TR_NOOP("Custom profiles"), QT_TR_NOOP("Search for smaller output")});
    bind([this] { benchmarkMode_->setAccessibleName(tr("Comparison mode")); });
    row->addWidget(benchmarkMode_);
    benchmarkProfiles_ = action(uiText(QT_TR_NOOP("Choose profiles…")), [this] {
        const auto paths = QFileDialog::getOpenFileNames(this, tr("Choose FLAC Studio profiles to compare"),
            pickerDirectory(u"benchmark-profiles-folder"), u"JSON (*.json)"_s, nullptr, QFileDialog::DontUseNativeDialog);
        if (!paths.isEmpty()) {
            rememberFileDirectory(u"benchmark-profiles-folder", paths.first());
            selectBenchmarkProfiles(paths);
        }
    });
    row->addWidget(benchmarkProfiles_);
    row->addStretch();
    formRow(form, uiText(QT_TR_NOOP("Comparison mode")), container);
    locks_.push_back(benchmarkMode_);
    connect(benchmarkMode_, &QComboBox::currentIndexChanged, this, [this](int) { refreshBenchmark(); });

    auto* limits = new QWidget;
    auto* limitRow = new QHBoxLayout(limits);
    limitRow->setContentsMargins(0, 0, 0, 0);
    trialCount_ = widgets::spin(1, 64, 18, {});
    bind([this] { trialCount_->setAccessibleName(tr("Maximum trials")); });
    timeLimit_ = widgets::spin(1, 3600, 120, {});
    bind([this] { timeLimit_->setAccessibleName(tr("Time limit")); });
    // 單位依數值套用單複數：取出 %n 譯文中數字以外的部分當作字尾。
    const auto unit = [](QSpinBox* spin, const char* source) {
        const auto apply = [spin, source] {
            const auto value = spin->value();
            spin->setSuffix(tr(source, nullptr, value).remove(QString::number(value)));
        };
        connect(spin, &QSpinBox::valueChanged, spin, apply);
        return apply;
    };
    bind(unit(trialCount_, QT_TR_N_NOOP("%n trial(s)")));
    bind(unit(timeLimit_, QT_TR_N_NOOP("%n second(s)")));
    limitRow->addWidget(trialCount_);
    limitRow->addWidget(timeLimit_);
    limitRow->addStretch();
    limitRow->addWidget(action(uiText(QT_TR_NOOP("Start comparison")), [this] { startBenchmark(); }));
    locks_.push_back(trialCount_);
    locks_.push_back(timeLimit_);
    formRow(form, uiText(QT_TR_NOOP("Trial limits")), limits);
    layout->addLayout(form);

    benchmarkTable_ = new QTableWidget(0, 7);
    bind([this] { benchmarkTable_->setAccessibleName(tr("Benchmark results")); });
    bind([this] { benchmarkTable_->setHorizontalHeaderLabels({tr("Candidate"), tr("Output (bytes)"), tr("Output ratio"), tr("Saved (bytes)"),
        tr("Encode time"), tr("Speed"), tr("PCM check")}); });
    benchmarkTable_->horizontalHeader()->setMinimumSectionSize(88);
    benchmarkTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int i = 1; i < benchmarkTable_->columnCount(); ++i) {
        benchmarkTable_->horizontalHeader()->setSectionResizeMode(i, QHeaderView::ResizeToContents);
    }
    benchmarkTable_->verticalHeader()->hide();
    benchmarkTable_->verticalHeader()->setDefaultSectionSize(31);
    benchmarkTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    benchmarkTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    benchmarkTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    benchmarkTable_->setAlternatingRowColors(true);
    connect(benchmarkTable_, &QTableWidget::itemSelectionChanged, this, [this] { refreshBenchmark(); });
    layout->addWidget(benchmarkTable_, 1);
    benchmarkStatus_ = label(uiText(QT_TR_NOOP("Every candidate is verified. Output sizes include metadata.")));
    layout->addWidget(benchmarkStatus_);

    auto* buttons = new QHBoxLayout;
    bestButton_ = action(uiText(QT_TR_NOOP("Select smallest")), [this] {
        const auto row = int(*benchmarkReport_->best);
        benchmarkTable_->selectRow(row);
        benchmarkTable_->scrollToItem(benchmarkTable_->item(row, 0));
    });
    buttons->addWidget(bestButton_);
    applyButton_ = action(uiText(QT_TR_NOOP("Apply selected settings")), [this] {
        const auto row = std::size_t(benchmarkTable_->currentRow());
        setEncoderOptions(benchmarkReport_->trials[row].candidate.options.values);
        tabs_->setCurrentIndex(1);
        notify(uiText(QT_TR_NOOP("The selected benchmark settings were applied.")));
    });
    buttons->addWidget(applyButton_);
    buttons->addStretch();
    exportBenchmark_ = action(uiText(QT_TR_NOOP("Export JSON…")), [this] {
        const auto path = QFileDialog::getSaveFileName(this, tr("Export benchmark"),
            QDir(pickerDirectory(u"benchmark-export-folder")).filePath(tr("FLAC-Studio-benchmark.json")),
            u"JSON (*.json)"_s, nullptr, QFileDialog::DontConfirmOverwrite | QFileDialog::DontUseNativeDialog);
        if (!path.isEmpty()) {
            startWork([this, path](std::stop_token stop) {
                Control{stop, {}, {}}.check();
                exportJson(path, QJsonDocument(toJson(*benchmarkReport_)));
                post([this, path] {
                    rememberFileDirectory(u"benchmark-export-folder", path);
                    notify(uiText(QT_TR_NOOP("Benchmark report exported.")));
                });
            });
        }
    });
    buttons->addWidget(exportBenchmark_);
    layout->addLayout(buttons);
    refreshBenchmark();
    return page;
}

void StudioWindow::selectBenchmarkProfiles(const QStringList& paths)
{
    profiles_ = paths;
    setBenchmarkStatus(uiText(QT_TR_NOOP("Profiles selected: %1")).arg(paths.size()));
}

void StudioWindow::refreshBenchmark()
{
    if (!exportBenchmark_) {
        return;
    }
    benchmarkProfiles_->setEnabled(!working_ && benchmarkMode_->currentIndex() == 1);
    const auto row = benchmarkTable_->currentRow();
    const auto hasResult = benchmarkReport_ && !benchmarkReport_->trials.empty();
    bestButton_->setEnabled(!working_ && hasResult && benchmarkReport_->best.has_value());
    applyButton_->setEnabled(!working_ && hasResult && row >= 0 &&
        std::size_t(row) < benchmarkReport_->trials.size() &&
        benchmarkReport_->trials[std::size_t(row)].result.has_value());
    exportBenchmark_->setEnabled(!working_ && benchmarkReport_.has_value());
}

void StudioWindow::startBenchmark()
{
    const auto input = benchmarkInput_->text().trimmed();
    const auto index = benchmarkMode_->currentIndex();
    const auto mode = index == 0 ? BenchmarkMode::levels : index == 1 ? BenchmarkMode::profiles : BenchmarkMode::search;
    if (input.isEmpty() || (mode == BenchmarkMode::profiles && profiles_.empty())) {
        throw Error{uiText(QT_TR_NOOP("Choose an audio source and any required custom profiles."))};
    }
    const auto options = mode == BenchmarkMode::profiles ? EncoderOptions{} : encoderOptions();
    const auto profiles = profiles_;
    const auto trials = unsigned(trialCount_->value());
    const auto seconds = unsigned(timeLimit_->value());
    const auto limits = batchLimits();
    benchmarkReport_.reset();
    benchmarkTable_->setRowCount(0);
    setBenchmarkStatus(uiText(QT_TR_NOOP("Preparing candidates…")));

    startWork([this, input, options, profiles, mode, trials, seconds, limits](std::stop_token stop) {
        const Control control{stop, {}, {}};
        try {
            control.check();
            const auto candidates = benchmarkCandidates(mode, options, profiles);
            auto result = benchmark(input, candidates, trials, seconds, limits, control,
                [this](std::size_t completed, std::size_t total) {
                    post([this, completed, total] {
                        setBenchmarkStatus(uiText(QT_TR_N_NOOP("Tested %1 of %n candidate(s)."), total).arg(completed));
                    });
                });
            post([this, result = std::move(result)]() mutable { showBenchmark(std::move(result)); });
        } catch (const Error& error) {
            post([this, message = error.message] { setBenchmarkStatus(message); });
            throw;
        } catch (const Cancelled&) {
            post([this] { setBenchmarkStatus(uiText(QT_TR_NOOP("Canceled."))); });
            throw;
        }
    });
}

void StudioWindow::showBenchmark(Benchmark report)
{
    benchmarkReport_ = std::move(report);
    renderBenchmark(true);
    notify(uiText(QT_TR_NOOP("Benchmark finished.")));
}

void StudioWindow::setBenchmarkStatus(Text status)
{
    benchmarkText_ = std::move(status);
    benchmarkStatus_->setText(benchmarkText_.display());
}

void StudioWindow::renderBenchmark(bool selectBest)
{
    const auto& result = *benchmarkReport_;
    const auto displayLocale = locale();
    benchmarkTable_->setRowCount(int(result.trials.size()));
    for (std::size_t i = 0; i < result.trials.size(); ++i) {
        const auto& trial = result.trials[i];
        QStringList cells{trial.candidate.name.display(), {}, {}, {}, {}, {}, tr("Failed")};
        if (const auto& conversion = trial.result) {
            cells[1] = displayLocale.toString(conversion->outputBytes);
            cells[2] = displayLocale.toString(double(conversion->outputBytes) * 100.0 / double(result.inputBytes), 'f', 2) + u'%';
            cells[3] = displayLocale.toString(result.inputBytes - conversion->outputBytes);
            cells[4] = displayLocale.toString(encodeMilliseconds(*conversion), 'f', 1) + u" ms"_s;
            cells[5] = displayLocale.toString(encodeSpeed(*conversion), 'f', 2) + u"×"_s;
            cells[6] = tr("Passed");
        }
        for (int j = 0; j < cells.size(); ++j) {
            auto* item = new QTableWidgetItem(cells[j]);
            if (j > 0 && j < 6) {
                item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            }
            if (j == 6) {
                item->setToolTip(trial.error.display());
            }
            benchmarkTable_->setItem(int(i), j, item);
        }
    }
    auto summary = tr("Source: %1 bytes · %n trial(s) completed", nullptr, int(result.trials.size()))
        .arg(displayLocale.toString(result.inputBytes));
    if (result.best) {
        const auto best = *result.best;
        if (selectBest) {
            benchmarkTable_->selectRow(int(best));
            benchmarkTable_->scrollToItem(benchmarkTable_->item(int(best), 0));
        }
        summary += tr(" · Smallest: %1 bytes (%2)").arg(
            displayLocale.toString(result.trials[best].result->outputBytes), result.trials[best].candidate.name.display());
    }
    if (result.cancelled) {
        summary += tr(" · Canceled");
    } else if (result.timedOut) {
        summary += tr(" · Time limit reached");
    }
    benchmarkStatus_->setText(summary);
    refreshBenchmark();
}
