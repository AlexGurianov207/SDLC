#include "core/AnalyticsEngine.h"

#include <QElapsedTimer>
#include <QHash>
#include <QSet>
#include <algorithm>

namespace gitspectre {

bool AnalyticsEngine::isNocturnalOrWeekend(const QDateTime& timestamp) {
    if (!timestamp.isValid()) {
        return false;
    }
    const int dayOfWeek = timestamp.date().dayOfWeek(); // 1=Mon .. 7=Sun
    if (dayOfWeek >= 6) {
        return true;
    }
    const int hour = timestamp.time().hour();
    return (hour >= 22 || hour < 7);
}

bool AnalyticsEngine::isPoorHygieneCommit(const CommitMetadata& commit) {
    static const QSet<QString> kStopWords = {
        QStringLiteral("fix"), QStringLiteral("update"), QStringLiteral("test"),
        QStringLiteral("wip"), QStringLiteral("123"),    QStringLiteral("asdf"),
        QStringLiteral("changes"), QStringLiteral("tmp")
    };

    const QString msg = commit.message.trimmed().toLower();
    if (msg.size() < 10 || kStopWords.contains(msg)) {
        return true;
    }
    if (commit.totalChurn() > 1500) {
        return true;
    }
    return false;
}

RepositoryMetrics AnalyticsEngine::analyze(const QList<CommitMetadata>& commits,
                                           const QString& repoLabel) {
    QElapsedTimer timer;
    timer.start();

    RepositoryMetrics metrics;
    metrics.repositoryLabel = repoLabel;
    metrics.totalCommits = commits.size();

    if (commits.isEmpty()) {
        metrics.analysisDurationMs = timer.elapsed();
        return metrics;
    }

    QHash<QString, ContributorProfile> authorMap;
    qint64 totalRepoChurn = 0;

    for (const CommitMetadata& c : commits) {
        const bool offHours = isNocturnalOrWeekend(c.timestamp);
        if (c.timestamp.isValid()) {
            const int dayIdx = qBound(0, c.timestamp.date().dayOfWeek() - 1, 6);
            const int hourIdx = qBound(0, c.timestamp.time().hour(), 23);
            metrics.heatmap[dayIdx][hourIdx] += 1;
        }
        if (offHours) {
            ++metrics.nocturnalOrWeekendCommits;
        }

        if (isPoorHygieneCommit(c)) {
            ++metrics.poorHygieneCount;
        }

        const QString key = c.authorEmail.isEmpty() ? c.authorName : c.authorEmail;
        auto it = authorMap.find(key);
        if (it == authorMap.end()) {
            ContributorProfile profile;
            profile.authorName = c.authorName;
            profile.authorEmail = c.authorEmail;
            it = authorMap.insert(key, profile);
        }
        it->commitCount += 1;
        it->totalInsertions += c.insertions;
        it->totalDeletions += c.deletions;
        if (offHours) {
            it->nocturnalCommits += 1;
        }
        totalRepoChurn += c.totalChurn();
    }

    metrics.crunchRatePercent =
        (static_cast<double>(metrics.nocturnalOrWeekendCommits) / metrics.totalCommits) * 100.0;
    metrics.poorHygienePercent =
        (static_cast<double>(metrics.poorHygieneCount) / metrics.totalCommits) * 100.0;

    metrics.contributors = authorMap.values();
    std::sort(metrics.contributors.begin(), metrics.contributors.end(),
              [totalRepoChurn](const ContributorProfile& a, const ContributorProfile& b) {
                  if (totalRepoChurn > 0) {
                      return a.totalChurn() > b.totalChurn();
                  }
                  return a.commitCount > b.commitCount;
              });

    metrics.activeContributors = metrics.contributors.size();

    double cumulativeShare = 0.0;
    int busFactor = 0;
    for (ContributorProfile& p : metrics.contributors) {
        if (totalRepoChurn > 0) {
            p.sharePercent = (static_cast<double>(p.totalChurn()) / totalRepoChurn) * 100.0;
        } else {
            p.sharePercent = (static_cast<double>(p.commitCount) / metrics.totalCommits) * 100.0;
        }
        if (cumulativeShare < 65.0) {
            cumulativeShare += p.sharePercent;
            ++busFactor;
        }
    }
    metrics.busFactor = busFactor;

    if (metrics.busFactor <= 2 && metrics.activeContributors > 1) {
        RiskAlert alert;
        alert.severity = AlertSeverity::Critical;
        alert.tag = QStringLiteral("BUS FACTOR");
        alert.title = QStringLiteral("Высокая концентрация знаний (Bus Factor = %1)").arg(metrics.busFactor);
        alert.description = QStringLiteral("Более 65% изменений сосредоточено у %1 разработчик(а/ов).")
                                .arg(metrics.busFactor);
        alert.recommendedAction = QStringLiteral("Внедрить кросс-ревью и парное программирование");
        metrics.alerts.append(alert);
    }

    if (metrics.crunchRatePercent >= 15.0) {
        RiskAlert alert;
        alert.severity = AlertSeverity::Warning;
        alert.tag = QStringLiteral("UNHEALTHY CRUNCH");
        alert.title = QStringLiteral("Повышенная доля переработок (%1%)")
                          .arg(QString::number(metrics.crunchRatePercent, 'f', 1));
        alert.description = QStringLiteral("%1 коммит(ов) выполнено ночью (22:00–07:00) или в выходные дни.")
                                .arg(metrics.nocturnalOrWeekendCommits);
        alert.recommendedAction = QStringLiteral("Проверить нагрузку спринта");
        metrics.alerts.append(alert);
    }

    if (metrics.poorHygieneCount > 0) {
        RiskAlert alert;
        alert.severity = metrics.poorHygienePercent >= 20.0 ? AlertSeverity::Warning : AlertSeverity::Info;
        alert.tag = QStringLiteral("COMMIT HYGIENE");
        alert.title = QStringLiteral("Обнаружено %1 неинформативных/сверхбольших коммитов")
                          .arg(metrics.poorHygieneCount);
        alert.description = QStringLiteral("Короткие сообщения (< 10 символов), стоп-слова или коммиты > 1500 строк.");
        alert.recommendedAction = QStringLiteral("Настроить шаблон commitlint");
        metrics.alerts.append(alert);
    }

    metrics.analysisDurationMs = timer.elapsed();
    return metrics;
}

} // namespace gitspectre
