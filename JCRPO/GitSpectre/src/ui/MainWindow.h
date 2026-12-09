#pragma once

#include "core/Models.h"
#include <QMainWindow>

class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QThread;

namespace gitspectre {

class AnalysisWorker;
class HeatmapWidget;

/**
 * @brief Main desktop window matching SysMLv2 GUIArchitecture (GitSpectreMainWindow).
 */
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onBrowseClicked();
    void onAnalyzeClicked();
    void onSourceModeChanged(bool localSelected);
    void onProgressUpdated(int percent, const QString& stageMessage);
    void onAnalysisFinished(const gitspectre::RepositoryMetrics& metrics);
    void onAnalysisFailed(const QString& errorMessage);

private:
    void setupUi();
    void applyDarkTheme();
    void setState(SystemState state);
    void updateMetricsView(const RepositoryMetrics& metrics);

    SystemState m_state = SystemState::Idle;
    SourceMode m_sourceMode = SourceMode::LocalGit;

    // Top bar widgets
    QPushButton* m_btnLocalMode = nullptr;
    QPushButton* m_btnCloudMode = nullptr;
    QLineEdit* m_pathEdit = nullptr;
    QPushButton* m_btnBrowse = nullptr;
    QPushButton* m_btnAnalyze = nullptr;

    // KPI values
    QLabel* m_valCommits = nullptr;
    QLabel* m_valAuthors = nullptr;
    QLabel* m_valBusFactor = nullptr;
    QLabel* m_valCrunch = nullptr;
    QLabel* m_valHygiene = nullptr;

    // Visualization & lists
    HeatmapWidget* m_heatmap = nullptr;
    QListWidget* m_contributorsList = nullptr;
    QListWidget* m_alertsList = nullptr;

    // Footer
    QLabel* m_statusLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;

    // Async worker thread (ADR-0003)
    QThread* m_workerThread = nullptr;
    AnalysisWorker* m_worker = nullptr;
};

} // namespace gitspectre
