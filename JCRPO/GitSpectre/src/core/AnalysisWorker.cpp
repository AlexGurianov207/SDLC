#include "core/AnalysisWorker.h"
#include "core/AnalyticsEngine.h"
#include "core/LocalGitReader.h"

#include <QElapsedTimer>
#include <memory>

namespace gitspectre {

AnalysisWorker::AnalysisWorker(QObject* parent) : QObject(parent) {}

void AnalysisWorker::startAnalysis(const SourceConfig& config) {
    QElapsedTimer totalTimer;
    totalTimer.start();

    emit progressUpdated(10, QStringLiteral("Подготовка источника данных..."));

    std::unique_ptr<IIngestionSource> source;
    if (config.mode == SourceMode::LocalGit) {
        source = std::make_unique<LocalGitReader>();
    } else {
        emit analysisFailed(QStringLiteral("Cloud REST API запланирован на Спринт 3 согласно плану проекта (F-05, F-10)."));
        return;
    }

    emit progressUpdated(30, QStringLiteral("Чтение метаданных коммитов (Zero-Code Guard)..."));

    QString errorMsg;
    bool ok = false;
    const QList<CommitMetadata> commits = source->fetchCommits(config, errorMsg, ok);
    if (!ok) {
        emit analysisFailed(errorMsg);
        return;
    }

    emit progressUpdated(70, QStringLiteral("Расчёт Crunch Heatmap 7×24 и Bus Factor..."));

    RepositoryMetrics metrics = AnalyticsEngine::analyze(commits, config.pathOrUrl);
    metrics.analysisDurationMs = totalTimer.elapsed();

    emit progressUpdated(100, QStringLiteral("Анализ завершён"));
    emit analysisFinished(metrics);
}

} // namespace gitspectre
