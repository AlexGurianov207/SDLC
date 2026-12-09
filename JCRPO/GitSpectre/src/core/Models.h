#pragma once

#include <QDateTime>
#include <QList>
#include <QMetaType>
#include <QString>
#include <QStringList>
#include <array>

namespace gitspectre {

enum class SourceMode {
    LocalGit,
    CloudApi
};

enum class SystemState {
    Idle,
    Configured,
    Ingesting,
    Analyzing,
    Ready,
    Exporting,
    Error
};

enum class AlertSeverity {
    Critical,
    Warning,
    Info
};

struct SourceConfig {
    SourceMode mode = SourceMode::LocalGit;
    QString pathOrUrl;
    QString patToken; // Kept in RAM only, cleared via explicit wipe
};

/**
 * @brief Lightweight commit metadata DTO.
 * Zero-Code Inspection invariant: stores ONLY headers & numstat counters,
 * never file contents or diff patches.
 */
struct CommitMetadata {
    QString hash;
    QString authorName;
    QString authorEmail;
    QDateTime timestamp;
    QString message;
    QStringList parentHashes;
    int filesChanged = 0;
    int insertions = 0;
    int deletions = 0;

    bool isMerge() const { return parentHashes.size() > 1; }
    int totalChurn() const { return insertions + deletions; }
};

struct ContributorProfile {
    QString authorName;
    QString authorEmail;
    int commitCount = 0;
    int totalInsertions = 0;
    int totalDeletions = 0;
    int nocturnalCommits = 0;

    int totalChurn() const { return totalInsertions + totalDeletions; }
    double sharePercent = 0.0;
};

struct RiskAlert {
    AlertSeverity severity = AlertSeverity::Info;
    QString tag;
    QString title;
    QString description;
    QString recommendedAction;
};

struct RepositoryMetrics {
    QString repositoryLabel;
    int totalCommits = 0;
    int activeContributors = 0;
    int busFactor = 0;
    double crunchRatePercent = 0.0;
    int nocturnalOrWeekendCommits = 0;
    double poorHygienePercent = 0.0;
    int poorHygieneCount = 0;
    qint64 analysisDurationMs = 0;

    // 7 days (0=Mon .. 6=Sun) x 24 hours (0..23)
    std::array<std::array<int, 24>, 7> heatmap{};
    QList<ContributorProfile> contributors;
    QList<RiskAlert> alerts;
};

} // namespace gitspectre

Q_DECLARE_METATYPE(gitspectre::SourceConfig)
Q_DECLARE_METATYPE(gitspectre::CommitMetadata)
Q_DECLARE_METATYPE(gitspectre::RepositoryMetrics)
