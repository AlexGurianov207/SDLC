#include "ui/MainWindow.h"
#include "core/AnalysisWorker.h"
#include "ui/HeatmapWidget.h"

#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSplitter>
#include <QThread>
#include <QVBoxLayout>

namespace gitspectre {

namespace {
QFrame* createKpiCard(const QString& title, const QString& accentColor, QLabel** valueOut, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("kpiCard"));
    card->setStyleSheet(QStringLiteral(
        "QFrame#kpiCard { background-color: #181E2A; border: 1px solid #263042; border-radius: 8px; border-top: 3px solid %1; }"
    ).arg(accentColor));

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(4);

    auto* lblTitle = new QLabel(title, card);
    lblTitle->setStyleSheet(QStringLiteral("color: #96A5B9; font-size: 11px; border: none;"));

    auto* lblVal = new QLabel(QStringLiteral("—"), card);
    lblVal->setStyleSheet(QStringLiteral("color: #F5FAFF; font-size: 22px; font-weight: bold; border: none;"));

    layout->addWidget(lblTitle);
    layout->addWidget(lblVal);
    *valueOut = lblVal;
    return card;
}
} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("GitSpectre — Анализ метаданных Git [C++20 / Qt 6]"));
    resize(1220, 780);
    setupUi();
    applyDarkTheme();
    setState(SystemState::Idle);
}

MainWindow::~MainWindow() {
    if (m_workerThread) {
        m_workerThread->quit();
        m_workerThread->wait(3000);
    }
}

void MainWindow::setupUi() {
    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(12);

    // 1. Top Control Bar
    auto* topBar = new QFrame(central);
    topBar->setObjectName(QStringLiteral("panel"));
    auto* topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(12, 10, 12, 10);
    topLayout->setSpacing(8);

    m_btnLocalMode = new QPushButton(QStringLiteral("Local .git"), topBar);
    m_btnLocalMode->setCheckable(true);
    m_btnLocalMode->setChecked(true);
    m_btnCloudMode = new QPushButton(QStringLiteral("Cloud API"), topBar);
    m_btnCloudMode->setCheckable(true);

    m_pathEdit = new QLineEdit(topBar);
    m_pathEdit->setPlaceholderText(QStringLiteral("Укажите путь к локальному Git-репозиторию (например, D:/SDLC)"));
    m_pathEdit->setText(QDir::currentPath());

    m_btnBrowse = new QPushButton(QStringLiteral("Обзор..."), topBar);
    m_btnAnalyze = new QPushButton(QStringLiteral("⚡ Analyze"), topBar);
    m_btnAnalyze->setObjectName(QStringLiteral("btnAnalyze"));

    auto* privacyBadge = new QLabel(QStringLiteral("🛡 ZERO-CODE INSPECTION ACTIVE"), topBar);
    privacyBadge->setStyleSheet(QStringLiteral(
        "background-color: #1E2A23; color: #4ADE80; border: 1px solid #2E8555; "
        "border-radius: 6px; padding: 6px 10px; font-weight: bold; font-size: 11px;"
    ));

    topLayout->addWidget(m_btnLocalMode);
    topLayout->addWidget(m_btnCloudMode);
    topLayout->addWidget(m_pathEdit, 1);
    topLayout->addWidget(m_btnBrowse);
    topLayout->addWidget(m_btnAnalyze);
    topLayout->addWidget(privacyBadge);
    root->addWidget(topBar);

    // 2. KPI Cards Row
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);
    kpiRow->addWidget(createKpiCard(QStringLiteral("Total Commits Analyzed"), QStringLiteral("#3B82F6"), &m_valCommits, central));
    kpiRow->addWidget(createKpiCard(QStringLiteral("Active Contributors"), QStringLiteral("#A855F7"), &m_valAuthors, central));
    kpiRow->addWidget(createKpiCard(QStringLiteral("Bus Factor Index"), QStringLiteral("#EF4444"), &m_valBusFactor, central));
    kpiRow->addWidget(createKpiCard(QStringLiteral("Crunch / Overtime Rate"), QStringLiteral("#F59E0B"), &m_valCrunch, central));
    kpiRow->addWidget(createKpiCard(QStringLiteral("Poor Commit Hygiene"), QStringLiteral("#0EA5E9"), &m_valHygiene, central));
    root->addLayout(kpiRow);

    // 3. Middle Visualization Area (Heatmap + Bus Factor Distribution)
    auto* splitter = new QSplitter(Qt::Horizontal, central);

    auto* heatCard = new QFrame(splitter);
    heatCard->setObjectName(QStringLiteral("panel"));
    auto* heatLayout = new QVBoxLayout(heatCard);
    auto* heatTitle = new QLabel(QStringLiteral("24/7 Activity Heatmap (Crunch & Work-Life Balance)"), heatCard);
    heatTitle->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 13px; color: #E6F0FF;"));
    m_heatmap = new HeatmapWidget(heatCard);
    heatLayout->addWidget(heatTitle);
    heatLayout->addWidget(m_heatmap, 1);

    auto* contribCard = new QFrame(splitter);
    contribCard->setObjectName(QStringLiteral("panel"));
    auto* contribLayout = new QVBoxLayout(contribCard);
    auto* contribTitle = new QLabel(QStringLiteral("Bus Factor & Workload Distribution"), contribCard);
    contribTitle->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 13px; color: #E6F0FF;"));
    m_contributorsList = new QListWidget(contribCard);
    contribLayout->addWidget(contribTitle);
    contribLayout->addWidget(m_contributorsList, 1);

    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    root->addWidget(splitter, 3);

    // 4. Risk Alerts Panel
    auto* alertsCard = new QFrame(central);
    alertsCard->setObjectName(QStringLiteral("panel"));
    auto* alertsLayout = new QVBoxLayout(alertsCard);
    auto* alertsTitle = new QLabel(QStringLiteral("Detected Bottlenecks, Crunch & Hygiene Alerts"), alertsCard);
    alertsTitle->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 13px; color: #E6F0FF;"));
    m_alertsList = new QListWidget(alertsCard);
    alertsLayout->addWidget(alertsTitle);
    alertsLayout->addWidget(m_alertsList, 1);
    root->addWidget(alertsCard, 2);

    // 5. Footer Status & Progress
    auto* footer = new QHBoxLayout();
    m_statusLabel = new QLabel(QStringLiteral("Готово к работе. Выберите локальный репозиторий."), central);
    m_statusLabel->setStyleSheet(QStringLiteral("color: #96A5B9; font-size: 11px;"));
    m_progressBar = new QProgressBar(central);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setFixedWidth(240);
    footer->addWidget(m_statusLabel, 1);
    footer->addWidget(m_progressBar);
    root->addLayout(footer);

    setCentralWidget(central);

    connect(m_btnBrowse, &QPushButton::clicked, this, &MainWindow::onBrowseClicked);
    connect(m_btnAnalyze, &QPushButton::clicked, this, &MainWindow::onAnalyzeClicked);
    connect(m_btnLocalMode, &QPushButton::clicked, this, [this]() { onSourceModeChanged(true); });
    connect(m_btnCloudMode, &QPushButton::clicked, this, [this]() { onSourceModeChanged(false); });
}

void MainWindow::applyDarkTheme() {
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background-color: #12161E; color: #DCE6F5; font-family: 'Segoe UI'; }"
        "QFrame#panel { background-color: #181E2A; border: 1px solid #263042; border-radius: 8px; }"
        "QLineEdit { background-color: #0F131A; border: 1px solid #324158; border-radius: 6px; padding: 6px 10px; color: #DCE6F5; }"
        "QPushButton { background-color: #212938; border: 1px solid #324158; border-radius: 6px; padding: 6px 12px; color: #DCE6F5; }"
        "QPushButton:checked { background-color: #3B82F6; color: white; border-color: #3B82F6; font-weight: bold; }"
        "QPushButton#btnAnalyze { background-color: #22C55E; color: #0A1E0F; border: none; font-weight: bold; padding: 7px 16px; }"
        "QPushButton#btnAnalyze:disabled { background-color: #1E3A2A; color: #64748B; }"
        "QListWidget { background-color: #121721; border: 1px solid #232C3C; border-radius: 6px; padding: 4px; }"
        "QProgressBar { background-color: #1E293B; border-radius: 4px; text-align: center; color: white; height: 16px; }"
        "QProgressBar::chunk { background-color: #3B82F6; border-radius: 4px; }"
    ));
}

void MainWindow::onSourceModeChanged(bool localSelected) {
    m_sourceMode = localSelected ? SourceMode::LocalGit : SourceMode::CloudApi;
    m_btnLocalMode->setChecked(localSelected);
    m_btnCloudMode->setChecked(!localSelected);
    m_btnBrowse->setEnabled(localSelected);
    m_pathEdit->setPlaceholderText(localSelected
        ? QStringLiteral("Укажите путь к локальному Git-репозиторию")
        : QStringLiteral("URL репозитория GitHub / GitLab (будет реализовано в Спринте 3)"));
}

void MainWindow::onBrowseClicked() {
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("Выбрать Git-репозиторий"), m_pathEdit->text());
    if (!dir.isEmpty()) {
        m_pathEdit->setText(dir);
        setState(SystemState::Configured);
    }
}

void MainWindow::setState(SystemState state) {
    m_state = state;
    const bool busy = (state == SystemState::Ingesting || state == SystemState::Analyzing);
    m_btnAnalyze->setEnabled(!busy);
    m_btnBrowse->setEnabled(!busy && m_sourceMode == SourceMode::LocalGit);
}

void MainWindow::onAnalyzeClicked() {
    if (m_pathEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Предупреждение"), QStringLiteral("Укажите путь к репозиторию."));
        return;
    }

    if (m_workerThread) {
        m_workerThread->quit();
        m_workerThread->wait(2000);
        m_workerThread->deleteLater();
        m_workerThread = nullptr;
    }

    setState(SystemState::Ingesting);
    m_progressBar->setValue(5);

    SourceConfig cfg;
    cfg.mode = m_sourceMode;
    cfg.pathOrUrl = m_pathEdit->text().trimmed();

    m_workerThread = new QThread(this);
    m_worker = new AnalysisWorker();
    m_worker->moveToThread(m_workerThread);

    connect(m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_worker, &AnalysisWorker::progressUpdated, this, &MainWindow::onProgressUpdated, Qt::QueuedConnection);
    connect(m_worker, &AnalysisWorker::analysisFinished, this, &MainWindow::onAnalysisFinished, Qt::QueuedConnection);
    connect(m_worker, &AnalysisWorker::analysisFailed, this, &MainWindow::onAnalysisFailed, Qt::QueuedConnection);
    connect(m_workerThread, &QThread::started, m_worker, [worker = m_worker, cfg]() {
        worker->startAnalysis(cfg);
    });

    m_workerThread->start();
}

void MainWindow::onProgressUpdated(int percent, const QString& stageMessage) {
    m_progressBar->setValue(percent);
    m_statusLabel->setText(stageMessage);
    if (percent >= 70) {
        setState(SystemState::Analyzing);
    }
}

void MainWindow::onAnalysisFinished(const RepositoryMetrics& metrics) {
    if (m_workerThread) {
        m_workerThread->quit();
    }
    updateMetricsView(metrics);
    setState(SystemState::Ready);
    m_statusLabel->setText(QStringLiteral("Готово: обработано %1 коммитов за %2 мс (Zero-Code Protection)")
                               .arg(metrics.totalCommits)
                               .arg(metrics.analysisDurationMs));
}

void MainWindow::onAnalysisFailed(const QString& errorMessage) {
    if (m_workerThread) {
        m_workerThread->quit();
    }
    setState(SystemState::Error);
    m_progressBar->setValue(0);
    m_statusLabel->setText(QStringLiteral("Ошибка: %1").arg(errorMessage));
    QMessageBox::warning(this, QStringLiteral("Ошибка анализа"), errorMessage);
}

void MainWindow::updateMetricsView(const RepositoryMetrics& metrics) {
    m_valCommits->setText(QString::number(metrics.totalCommits));
    m_valAuthors->setText(QString::number(metrics.activeContributors));
    m_valBusFactor->setText(QString::number(metrics.busFactor));
    m_valCrunch->setText(QStringLiteral("%1%").arg(QString::number(metrics.crunchRatePercent, 'f', 1)));
    m_valHygiene->setText(QStringLiteral("%1%").arg(QString::number(metrics.poorHygienePercent, 'f', 1)));

    m_heatmap->setHeatmapData(metrics.heatmap);

    m_contributorsList->clear();
    for (const auto& c : metrics.contributors) {
        m_contributorsList->addItem(QStringLiteral("%1 — %2 коммитов | %3 строк (%4%)")
                                        .arg(c.authorName)
                                        .arg(c.commitCount)
                                        .arg(c.totalChurn())
                                        .arg(QString::number(c.sharePercent, 'f', 1)));
    }

    m_alertsList->clear();
    if (metrics.alerts.isEmpty()) {
        m_alertsList->addItem(QStringLiteral("✅ Критических узких мест и аномалий не выявлено."));
    } else {
        for (const auto& a : metrics.alerts) {
            const QString icon = (a.severity == AlertSeverity::Critical) ? QStringLiteral("🔴")
                : (a.severity == AlertSeverity::Warning ? QStringLiteral("🟠") : QStringLiteral("🟡"));
            m_alertsList->addItem(QStringLiteral("%1 [%2] %3 — %4 (%5)")
                                      .arg(icon, a.tag, a.title, a.description, a.recommendedAction));
        }
    }
}

} // namespace gitspectre
