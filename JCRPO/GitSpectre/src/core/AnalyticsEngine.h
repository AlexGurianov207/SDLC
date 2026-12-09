#pragma once

#include "core/Models.h"
#include <QList>

namespace gitspectre {

/**
 * @brief Core metrics processor (F-02, F-03, F-08).
 * Strictly isolated from QtWidgets for independent CLI & unit testing (ADR-0004).
 */
class AnalyticsEngine {
public:
    static bool isNocturnalOrWeekend(const QDateTime& timestamp);
    static bool isPoorHygieneCommit(const CommitMetadata& commit);

    static RepositoryMetrics analyze(const QList<CommitMetadata>& commits,
                                     const QString& repoLabel = QString());
};

} // namespace gitspectre
