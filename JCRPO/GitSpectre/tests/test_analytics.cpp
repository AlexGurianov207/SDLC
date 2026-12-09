#include <QtTest/QtTest>

#include "core/AnalyticsEngine.h"
#include "core/LocalGitReader.h"
#include "core/ZeroCodeGuard.h"

using namespace gitspectre;

class TestAnalytics : public QObject {
    Q_OBJECT

private slots:
    void testZeroCodeGuardRejectsDiffPayloads() {
        QVERIFY(ZeroCodeGuard::containsSourceDiffPayload(QStringLiteral("diff --git a/main.cpp b/main.cpp")));
        QVERIFY(ZeroCodeGuard::containsSourceDiffPayload(QStringLiteral("@@ -1,4 +1,5 @@")));
        QVERIFY(!ZeroCodeGuard::containsSourceDiffPayload(QStringLiteral("12\t4\tsrc/main.cpp")));
    }

    void testCrunchDetectorNightAndWeekend() {
        // Wednesday 14:00 -> normal working hours
        QDateTime workTime(QDate(2026, 12, 9), QTime(14, 0));
        QVERIFY(!AnalyticsEngine::isNocturnalOrWeekend(workTime));

        // Wednesday 23:30 -> nocturnal crunch
        QDateTime nightTime(QDate(2026, 12, 9), QTime(23, 30));
        QVERIFY(AnalyticsEngine::isNocturnalOrWeekend(nightTime));

        // Saturday 15:00 -> weekend crunch
        QDateTime weekendTime(QDate(2026, 12, 12), QTime(15, 0));
        QVERIFY(AnalyticsEngine::isNocturnalOrWeekend(weekendTime));
    }

    void testBusFactorAndMetricsCalculation() {
        QList<CommitMetadata> commits;

        // Author A: 800 lines churn (80%)
        CommitMetadata c1;
        c1.hash = QStringLiteral("1111111");
        c1.authorName = QStringLiteral("Alice");
        c1.authorEmail = QStringLiteral("alice@example.com");
        c1.timestamp = QDateTime(QDate(2026, 12, 9), QTime(11, 0));
        c1.message = QStringLiteral("feat: implement core parser");
        c1.insertions = 600;
        c1.deletions = 200;
        commits.append(c1);

        // Author B: 200 lines churn (20%) at night + poor message
        CommitMetadata c2;
        c2.hash = QStringLiteral("2222222");
        c2.authorName = QStringLiteral("Bob");
        c2.authorEmail = QStringLiteral("bob@example.com");
        c2.timestamp = QDateTime(QDate(2026, 12, 9), QTime(23, 45));
        c2.message = QStringLiteral("fix");
        c2.insertions = 150;
        c2.deletions = 50;
        commits.append(c2);

        const RepositoryMetrics m = AnalyticsEngine::analyze(commits, QStringLiteral("test-repo"));
        QCOMPARE(m.totalCommits, 2);
        QCOMPARE(m.activeContributors, 2);
        QCOMPARE(m.busFactor, 1); // Alice covers 80% >= 65%
        QCOMPARE(m.nocturnalOrWeekendCommits, 1);
        QCOMPARE(m.crunchRatePercent, 50.0);
        QCOMPARE(m.poorHygieneCount, 1);
        QCOMPARE(m.heatmap[2][11], 1); // Wed 11:00
        QCOMPARE(m.heatmap[2][23], 1); // Wed 23:00
    }

    void testParseGitLogOutputAndRealRepo() {
        const QString sep = QStringLiteral("\x1f");
        const QString sampleLog = QStringLiteral("__GS_COMMIT__abc1234") + sep
            + QStringLiteral("Guryanov") + sep
            + QStringLiteral("a@b.by") + sep
            + QStringLiteral("2026-12-08T18:30:00+03:00") + sep
            + QStringLiteral("0000000") + sep
            + QStringLiteral("feat: initial gitspectre core\n"
                             "120\t15\tJCRPO/GitSpectre/src/main.cpp\n"
                             "-\t-\tsdd/images/uml_use_case.png\n");
        const auto parsed = LocalGitReader::parseGitLogOutput(sampleLog);
        QCOMPARE(parsed.size(), 1);
        QCOMPARE(parsed[0].filesChanged, 2);
        QCOMPARE(parsed[0].insertions, 120);
        QCOMPARE(parsed[0].deletions, 15);
        QCOMPARE(parsed[0].authorName, QStringLiteral("Guryanov"));
    }
};

QTEST_MAIN(TestAnalytics)
#include "test_analytics.moc"
