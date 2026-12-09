#pragma once

#include "core/Models.h"
#include <QObject>

namespace gitspectre {

/**
 * @brief Asynchronous QThread Worker executing ingestion & analytics off the GUI thread (ADR-0003).
 */
class AnalysisWorker : public QObject {
    Q_OBJECT
public:
    explicit AnalysisWorker(QObject* parent = nullptr);

public slots:
    void startAnalysis(const gitspectre::SourceConfig& config);

signals:
    void progressUpdated(int percent, const QString& stageMessage);
    void analysisFinished(const gitspectre::RepositoryMetrics& metrics);
    void analysisFailed(const QString& errorMessage);
};

} // namespace gitspectre
