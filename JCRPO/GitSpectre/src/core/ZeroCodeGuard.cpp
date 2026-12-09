#include "core/ZeroCodeGuard.h"

namespace gitspectre {

bool ZeroCodeGuard::containsSourceDiffPayload(const QString& line) {
    // Reject unified diff markers or blob headers to guarantee no source code enters memory.
    return line.startsWith("diff --git ")
        || line.startsWith("@@ ")
        || line.startsWith("--- a/")
        || line.startsWith("+++ b/");
}

CommitMetadata ZeroCodeGuard::sanitizeCommit(const CommitMetadata& raw, bool& isValid) {
    if (raw.hash.trimmed().isEmpty() || !raw.timestamp.isValid()) {
        isValid = false;
        return {};
    }

    CommitMetadata clean;
    clean.hash = raw.hash.trimmed().left(40);
    clean.authorName = raw.authorName.trimmed();
    if (clean.authorName.isEmpty()) {
        clean.authorName = QStringLiteral("Unknown");
    }
    clean.authorEmail = raw.authorEmail.trimmed().toLower();
    clean.timestamp = raw.timestamp;
    clean.message = raw.message.trimmed().left(512);
    clean.parentHashes = raw.parentHashes;
    clean.filesChanged = qMax(0, raw.filesChanged);
    clean.insertions = qMax(0, raw.insertions);
    clean.deletions = qMax(0, raw.deletions);

    isValid = true;
    return clean;
}

QList<CommitMetadata> ZeroCodeGuard::sanitizeStream(const QList<CommitMetadata>& rawCommits,
                                                    int* skippedCountOut) {
    QList<CommitMetadata> result;
    result.reserve(rawCommits.size());
    int skipped = 0;

    for (const auto& item : rawCommits) {
        bool valid = false;
        CommitMetadata clean = sanitizeCommit(item, valid);
        if (valid) {
            result.append(clean);
        } else {
            ++skipped;
        }
    }

    if (skippedCountOut) {
        *skippedCountOut = skipped;
    }
    return result;
}

} // namespace gitspectre
