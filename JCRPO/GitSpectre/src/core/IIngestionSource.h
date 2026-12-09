#pragma once

#include "core/Models.h"
#include <QList>
#include <QString>

namespace gitspectre {

/**
 * @brief Strategy interface for commit metadata ingestion (ADR-0004).
 */
class IIngestionSource {
public:
    virtual ~IIngestionSource() = default;

    /**
     * @brief Validates source configuration and extracts metadata-only commits.
     * @param config Source parameters (path or URL + optional PAT).
     * @param errorOut Human-readable error message on failure.
     * @param okOut Output flag set to true if ingestion succeeded.
     */
    virtual QList<CommitMetadata> fetchCommits(const SourceConfig& config,
                                               QString& errorOut,
                                               bool& okOut) = 0;
};

} // namespace gitspectre
