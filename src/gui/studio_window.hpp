#pragma once

#include "options.hpp"
#include "language.hpp"
#include "benchmark.hpp"

#include <QMainWindow>
#include <QSettings>
#include <thread>
#include <deque>
#include <QDateTime>
#include <QElapsedTimer>
#include <algorithm>
#include <array>
#include <limits>
#include <map>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QFormLayout;
class QAction;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QTableWidget;
class QTableWidgetItem;
class QTimer;
class QVBoxLayout;
class QStackedLayout;
class QDragLeaveEvent;
class QDragMoveEvent;
namespace fluent {
class DropFrame;
}

class StudioWindow final : public QMainWindow {
    Q_OBJECT
public:
    StudioWindow(studio::Translators& translators, QSettings& prefs);
    ~StudioWindow() override;

protected:
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    enum Column { sourceFile, status, outputPath, format, rate, bits, channels,
                  duration, inputSize, outputSize, ratio, columnCount };
    struct QueueSource {
        studio::Source source;
        std::optional<studio::Format> format;
        studio::AudioSpec spec;
        std::uint64_t frames{};
        qint64 bytes{-1};
        studio::Text probeError;
    };
    struct Entry {
        QueueSource input;
        std::array<QTableWidgetItem*, columnCount> cells{};
        std::optional<studio::JobState> state;
        studio::Text status;
        studio::Text error;
        qint64 outputBytes{-1};
    };
    struct SettingWidget {
        studio::EncoderSetting setting;
        QWidget* widget;
    };

    QWidget* batchPage();
    QWidget* encodePage();
    QWidget* verifyPage();
    QWidget* metadataPage();
    QWidget* playbackPage();
    QWidget* benchmarkPage();
    void startBenchmark();
    void showBenchmark(studio::Benchmark report);
    void renderBenchmark(bool selectBest);
    void setBenchmarkStatus(studio::Text status);
    void setVerificationStatus(studio::Text status);
    void refreshBenchmark();
    QWidget* historyPage();
    QWidget* preferencesPage();
    QWidget* fileLine(QLineEdit*& edit, studio::Text title, QStringView directoryKey, bool folder = false);
    QString pickerDirectory(QStringView key, const QString& fallback = {}) const;
    void rememberFileDirectory(QStringView key, const QString& file);
    QPushButton* action(studio::Text title, std::function<void()> handler, QPushButton* button = nullptr);
    void runAction(const std::function<void()>& handler);
    bool acceptsFileDrag(const QDropEvent& event) const;
    void handleFileDrop(QDropEvent& event, const QPoint& position);
    bool routeDroppedFiles(const QStringList& paths, const QPoint& position);
    void selectBenchmarkProfiles(const QStringList& paths);
    void addPaths(const QStringList& paths);
    void appendSources(std::vector<QueueSource> sources, std::size_t duplicates);
    void removeRows();
    void startBatch(bool retry);
    void startVerify(bool inspectOnly);
    void renderInfo(const studio::AudioInfo& info, const studio::PcmReport* pcm, bool comparison);
    studio::EncoderOptions encoderOptions() const;
    void setEncoderOptions(const QJsonObject& values);
    studio::BatchLimits batchLimits() const;
    void startWork(std::function<void(std::stop_token)> operation);
    void post(std::function<void()> update);
    void setWorking(bool working);
    void notify(studio::Text message);
    void retranslate();
    void setLanguage(int index);
    void setRowStatus(Entry& entry, studio::Text status, bool active = false);
    void fileMenu();
    void renderEntry(const Entry& entry);
    void refreshSummary();
    void refreshStats();
    void refreshProgress();
    void resetProgress();
    void addTab(QWidget* page, studio::Text title);
    QLabel* label(studio::Text title, int headingSize = 0);
    void formRow(QFormLayout* form, studio::Text label, QWidget* field);
    void choices(QComboBox* combo, std::initializer_list<const char*> labels);
    void bind(std::function<void()> translate);
    void helpMenu();
    void showAbout();
    void showLicenses();
    void refreshQueue();
    void exportBatch();
    void setTheme(int index);

    static studio::Text uiText(const char* source) { return studio::Text("StudioWindow", source); }
    static studio::Text uiText(const char* source, std::size_t count)
    {
        return studio::Text("StudioWindow", source,
            int(std::min<std::size_t>(count, std::size_t(std::numeric_limits<int>::max()))));
    }

    studio::Translators& translators_;
    QSettings& prefs_;
    bool applyingLanguage_{};
    QComboBox* language_{};
    std::vector<std::function<void()>> translations_;
    std::deque<std::pair<QDateTime, studio::Text>> historyMessages_;
    studio::Text benchmarkText_;
    studio::Text verificationText_;
    std::optional<studio::AudioInfo> inspected_;
    std::optional<studio::PcmReport> verified_;
    bool compared_{};
    QTabWidget* tabs_{};
    QWidget* batchTab_{};
    QWidget* verifyTab_{};
    QWidget* benchmarkTab_{};
    QWidget* metadataTab_{};
    QWidget* playbackTab_{};
    std::function<bool(const QStringList&)> dropMetadataFiles_;
    std::function<bool(const QString&)> openPlayback_;
    QTableWidget* queue_{};
    QWidget* emptyQueue_{};
    fluent::DropFrame* dropZone_{};
    QStackedLayout* queueStack_{};
    QWidget* queueStats_{};
    QWidget* progressPanel_{};
    QPushButton* addFiles_{};
    QPushButton* addFolder_{};
    QAction* addFilesAction_{};
    QAction* addFolderAction_{};
    QLabel* queueInfo_{};
    QLabel* capacity_{};
    QLabel* summary_{};
    QPushButton* editEncoder_{};
    QLabel* currentFile_{};
    QLabel* timing_{};
    QLineEdit* outputDir_{};
    QComboBox* outputFormat_{};
    QComboBox* collision_{};
    QCheckBox* recursive_{};
    QCheckBox* preserveFolders_{};
    QProgressBar* fileProgress_{};
    QProgressBar* queueProgress_{};
    QPushButton* stop_{};
    QPushButton* start_{};
    QPushButton* retry_{};
    QPushButton* remove_{};
    QPushButton* clear_{};
    QPushButton* export_{};

    QSpinBox* level_{};
    std::vector<SettingWidget> settings_;
    QLineEdit* verifyInput_{};
    QLineEdit* verifyOther_{};
    QPlainTextEdit* verification_{};
    QLineEdit* benchmarkInput_{};
    QComboBox* benchmarkMode_{};
    QPushButton* benchmarkProfiles_{};
    QLabel* benchmarkStatus_{};
    QSpinBox* trialCount_{};
    QSpinBox* timeLimit_{};
    QTableWidget* benchmarkTable_{};
    QPushButton* bestButton_{};
    QPushButton* applyButton_{};
    QPushButton* exportBenchmark_{};
    QStringList profiles_;
    std::optional<studio::Benchmark> benchmarkReport_;

    QPlainTextEdit* history_{};
    QSpinBox* files_{};
    QSpinBox* cpu_{};
    QSpinBox* memory_{};

    std::vector<QWidget*> locks_;
    std::vector<Entry> entries_;
    std::optional<studio::EncoderOptions> runningOptions_;
    std::optional<studio::Format> runningFormat_;
    std::map<int, studio::Progress> activeFiles_;
    QElapsedTimer batchClock_;
    QTimer* batchTimer_{};
    qint64 elapsedMs_{};
    double processedAudioSeconds_{};
    std::size_t batchFinished_{};
    std::size_t batchTotal_{};
    std::vector<studio::BatchResult> lastBatch_;
    bool working_{};
    bool closing_{};
    std::jthread worker_;
};
