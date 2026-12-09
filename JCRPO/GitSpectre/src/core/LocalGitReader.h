#pragma once

#include "core/IIngestionSource.h"
#include <QString>

namespace gitspectre {

/**
 * @brief Local Git repository metadata reader (F-01, REQ-FUNC-001).
 * Uses `git log --numstat` with strict Zero-Code Inspection (no diff/blob content).
 */
class LocalGitReader : public IIngestionSource {
public:
    QList<CommitMetadata> fetchCommits(const SourceConfig& config,
                                       QString& errorOut,
                                       bool& okOut) override;

    static bool isValidGitRepository(const QString& path);
    static QList<CommitMetadata> parseGitLogOutput(const QString& rawOutput);
};

} // namespace gitspectre
