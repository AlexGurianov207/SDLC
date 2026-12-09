#pragma once

#include "core/Models.h"
#include <QList>
#include <QString>

namespace gitspectre {

/**
 * @brief Enforces the Zero-Code Inspection architectural invariant (REQ-SEC-001, ADR-0002).
 * Filters out any accidental diff/patch lines and validates commit metadata fields.
 */
class ZeroCodeGuard {
public:
    static CommitMetadata sanitizeCommit(const CommitMetadata& raw, bool& isValid);
    static QList<CommitMetadata> sanitizeStream(const QList<CommitMetadata>& rawCommits,
                                                int* skippedCountOut = nullptr);
    static bool containsSourceDiffPayload(const QString& line);
};

} // namespace gitspectre
