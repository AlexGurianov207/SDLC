#include "core/LocalGitReader.h"
#include "core/ZeroCodeGuard.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>

namespace gitspectre {

namespace {
constexpr char kRecordMarker[] = "__GS_COMMIT__";
constexpr char kFieldSep[] = "\x1f"; // ASCII Unit Separator
}

bool LocalGitReader::isValidGitRepository(const QString& path) {
    const QFileInfo dirInfo(path);
    if (!dirInfo.exists() || !dirInfo.isDir()) {
        return false;
    }
    const QDir dir(path);
    if (dir.exists(QStringLiteral(".git"))) {
        return true;
    }
    // Support bare repositories as well
    return dir.exists(QStringLiteral("HEAD")) && dir.exists(QStringLiteral("objects"));
}

QList<CommitMetadata> LocalGitReader::parseGitLogOutput(const QString& rawOutput) {
    QList<CommitMetadata> rawList;
    const QStringList lines = rawOutput.split(QLatin1Char('\n'));

    CommitMetadata current;
    bool hasCurrent = false;

    for (const QString& rawLine : lines) {
        const QString line = rawLine.endsWith(QLatin1Char('\r'))
            ? rawLine.left(rawLine.size() - 1)
            : rawLine;

        if (ZeroCodeGuard::containsSourceDiffPayload(line)) {
            continue;
        }

        if (line.startsWith(QLatin1String(kRecordMarker))) {
            if (hasCurrent) {
                rawList.append(current);
            }
            current = CommitMetadata{};
            hasCurrent = false;

            const QString payload = line.mid(static_cast<int>(sizeof(kRecordMarker) - 1));
            const QStringList parts = payload.split(QLatin1String(kFieldSep));
            if (parts.size() >= 6) {
                current.hash = parts[0];
                current.authorName = parts[1];
                current.authorEmail = parts[2];
                current.timestamp = QDateTime::fromString(parts[3], Qt::ISODate);
                current.parentHashes = parts[4].split(QLatin1Char(' '), Qt::SkipEmptyParts);
                current.message = parts[5];
                hasCurrent = true;
            }
            continue;
        }

        if (!hasCurrent || line.trimmed().isEmpty()) {
            continue;
        }

        // Numstat line format: "<insertions>\t<deletions>\t<path>" (binary files have "-")
        const QStringList statCols = line.split(QLatin1Char('\t'));
        if (statCols.size() >= 3) {
            bool okIns = false;
            bool okDel = false;
            const int ins = statCols[0].toInt(&okIns);
            const int del = statCols[1].toInt(&okDel);
            if (okIns) {
                current.insertions += ins;
            }
            if (okDel) {
                current.deletions += del;
            }
            ++current.filesChanged;
        }
    }

    if (hasCurrent) {
        rawList.append(current);
    }

    return ZeroCodeGuard::sanitizeStream(rawList);
}

QList<CommitMetadata> LocalGitReader::fetchCommits(const SourceConfig& config,
                                                   QString& errorOut,
                                                   bool& okOut) {
    okOut = false;
    errorOut.clear();

    const QString repoPath = config.pathOrUrl.trimmed();
    if (!isValidGitRepository(repoPath)) {
        errorOut = QStringLiteral("Указанный путь не является корректным Git-репозиторием: %1").arg(repoPath);
        return {};
    }

    QProcess gitProc;
    gitProc.setWorkingDirectory(repoPath);

    // Format strictly captures metadata only — zero file contents read.
    const QString formatArg = QStringLiteral("--format=%1%H%2%an%2%ae%2%aI%2%P%2%s")
        .arg(QLatin1String(kRecordMarker), QLatin1String(kFieldSep));

    const QStringList args = {
        QStringLiteral("log"),
        QStringLiteral("--all"),
        QStringLiteral("--no-renames"),
        QStringLiteral("--numstat"),
        formatArg
    };

    gitProc.start(QStringLiteral("git"), args);
    if (!gitProc.waitForStarted(5000)) {
        errorOut = QStringLiteral("Не удалось запустить процесс git. Убедитесь, что Git добавлен в PATH.");
        return {};
    }

    if (!gitProc.waitForFinished(30000)) {
        gitProc.kill();
        errorOut = QStringLiteral("Превышено время ожидания чтения метаданных репозитория (30 с).");
        return {};
    }

    if (gitProc.exitCode() != 0) {
        const QString stdErr = QString::fromUtf8(gitProc.readAllStandardError()).trimmed();
        // Empty repository with no commits yet
        if (stdErr.contains(QStringLiteral("does not have any commits"), Qt::CaseInsensitive)) {
            okOut = true;
            return {};
        }
        errorOut = stdErr.isEmpty()
            ? QStringLiteral("Ошибка выполнения git log (код %1).").arg(gitProc.exitCode())
            : stdErr;
        return {};
    }

    const QString stdOut = QString::fromUtf8(gitProc.readAllStandardOutput());
    okOut = true;
    return parseGitLogOutput(stdOut);
}

} // namespace gitspectre
